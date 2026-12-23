#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/minmax.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/slab.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/poll.h>
#include <linux/sched/signal.h>

#define NDEVS		2
#define ATOMIC_LIMIT	64

static unsigned long capacity = 4096;
module_param(capacity, ulong, 0444);
MODULE_PARM_DESC(capacity, "ring buffer capacity in bytes (default: 4096)");

static int trace;
module_param(trace, int, 0444);
MODULE_PARM_DESC(trace, "log each callback: 0 = off, 1 = on");

struct sbpipe_dev {
	char *buffer;			
	size_t head;			
	size_t tail;			
	size_t count;			
	int writers;			
	int readers;			
	struct mutex lock;		
	wait_queue_head_t read_q;	
	wait_queue_head_t write_q;	
	struct cdev cdev;
};

static struct sbpipe_dev devs[NDEVS];
static dev_t base_dev;
static struct class *sbpipe_class;

static dev_t sbpipe_devt(int i)
{
	return MKDEV(MAJOR(base_dev), MINOR(base_dev) + i);
}

static int sbpipe_open(struct inode *inode, struct file *file)
{
	struct sbpipe_dev *dev =
		container_of(inode->i_cdev, struct sbpipe_dev, cdev);

	file->private_data = dev;

	if (mutex_lock_interruptible(&dev->lock))
		return -ERESTARTSYS;

	if (file->f_mode & FMODE_WRITE)
		dev->writers++;
	if (file->f_mode & FMODE_READ)
		dev->readers++;

	if (trace)
		pr_info("sbpipe: open dev %td (readers=%d, writers=%d)\n",
			dev - devs, dev->readers, dev->writers);

	mutex_unlock(&dev->lock);

	/* Mark as non-seekable stream: lseek() will automatically return -ESPIPE */
	return stream_open(inode, file);
}

static int sbpipe_release(struct inode *inode, struct file *file)
{
	struct sbpipe_dev *dev = file->private_data;

	mutex_lock(&dev->lock);

	if (file->f_mode & FMODE_WRITE) {
		dev->writers--;
		/* Wake up sleeping readers so they can observe EOF if buffer is empty */
		if (dev->writers == 0)
			wake_up_interruptible(&dev->read_q);
	}
	if (file->f_mode & FMODE_READ) {
		dev->readers--;
		if (dev->readers == 0)
			wake_up_interruptible(&dev->write_q);
	}

	if (trace)
		pr_info("sbpipe: release dev %td (readers=%d, writers=%d)\n",
			dev - devs, dev->readers, dev->writers);

	mutex_unlock(&dev->lock);
	return 0;
}

static ssize_t sbpipe_read(struct file *file, char __user *buf,
			   size_t count, loff_t *ppos)
{
	struct sbpipe_dev *dev = file->private_data;
	size_t to_read, chunk1, chunk2;

	if (count == 0)
		return 0;

	if (mutex_lock_interruptible(&dev->lock))
		return -ERESTARTSYS;

	while (dev->count == 0) {
		/* No data and no writers left -> EOF */
		if (dev->writers == 0) {
			mutex_unlock(&dev->lock);
			return 0;
		}
		/* Non-blocking mode -> return -EAGAIN immediately */
		if (file->f_flags & O_NONBLOCK) {
			mutex_unlock(&dev->lock);
			return -EAGAIN;
		}

		/* Release lock before sleeping */
		mutex_unlock(&dev->lock);
#ifdef BROKEN_WAIT
        mutex_lock(&dev->lock);
        wait_event_interruptible_timeout(dev->read_q, READ_ONCE(dev->count) > 0, 3 * HZ);
        mutex_unlock(&dev->lock);
#endif
		if (wait_event_interruptible(dev->read_q,
					     READ_ONCE(dev->count) > 0 || READ_ONCE(dev->writers) == 0))
			return -ERESTARTSYS;

		/* Re-acquire lock and re-verify condition */
		if (mutex_lock_interruptible(&dev->lock))
			return -ERESTARTSYS;
	}

	to_read = min_t(size_t, count, dev->count);
	chunk1 = min_t(size_t, to_read, capacity - dev->tail);
	chunk2 = to_read - chunk1;

	/* Copy to userspace BEFORE advancing tail/count so buffer stays intact on -EFAULT */
	if (copy_to_user(buf, dev->buffer + dev->tail, chunk1)) {
		mutex_unlock(&dev->lock);
		return -EFAULT;
	}
	if (chunk2 > 0) {
		if (copy_to_user(buf + chunk1, dev->buffer, chunk2)) {
			mutex_unlock(&dev->lock);
			return -EFAULT;
		}
	}

	dev->tail = (dev->tail + to_read) % capacity;
	dev->count -= to_read;

	if (trace)
		pr_info("sbpipe: read %zu bytes from dev %td (remaining=%zu)\n",
			to_read, dev - devs, dev->count);

	mutex_unlock(&dev->lock);

	/* Notify writers that buffer space has been freed */
	wake_up_interruptible(&dev->write_q);

	return to_read;
}

static ssize_t sbpipe_write(struct file *file, const char __user *buf,
			    size_t count, loff_t *ppos)
{
	struct sbpipe_dev *dev = file->private_data;
	size_t needed, free_space, to_write, chunk1, chunk2;

	if (count == 0)
		return 0;

	/* Atomic write requirement for messages <= 64 bytes */
	needed = (count <= ATOMIC_LIMIT) ? count : 1;

	if (mutex_lock_interruptible(&dev->lock))
		return -ERESTARTSYS;

	while ((capacity - dev->count) < needed) {
		if (file->f_flags & O_NONBLOCK) {
			mutex_unlock(&dev->lock);
			return -EAGAIN;
		}

		/* Release lock before sleeping */
		mutex_unlock(&dev->lock);
		if (wait_event_interruptible(dev->write_q,
					     (capacity - READ_ONCE(dev->count)) >= needed))
			return -ERESTARTSYS;

		/* Re-acquire lock and re-verify condition */
		if (mutex_lock_interruptible(&dev->lock))
			return -ERESTARTSYS;
	}

	free_space = capacity - dev->count;
	to_write = min_t(size_t, count, free_space);
	chunk1 = min_t(size_t, to_write, capacity - dev->head);
	chunk2 = to_write - chunk1;

	/* Copy from userspace BEFORE updating head/count so buffer stays intact on -EFAULT */
	if (copy_from_user(dev->buffer + dev->head, buf, chunk1)) {
		mutex_unlock(&dev->lock);
		return -EFAULT;
	}
	if (chunk2 > 0) {
		if (copy_from_user(dev->buffer, buf + chunk1, chunk2)) {
			mutex_unlock(&dev->lock);
			return -EFAULT;
		}
	}

	dev->head = (dev->head + to_write) % capacity;
	dev->count += to_write;

	if (trace)
		pr_info("sbpipe: wrote %zu bytes to dev %td (count=%zu)\n",
			to_write, dev - devs, dev->count);

	mutex_unlock(&dev->lock);

	/* Notify readers that new data is available */
	wake_up_interruptible(&dev->read_q);

	return to_write;
}

static __poll_t sbpipe_poll(struct file *file, poll_table *wait)
{
	struct sbpipe_dev *dev = file->private_data;
	__poll_t mask = 0;

	poll_wait(file, &dev->read_q, wait);
	poll_wait(file, &dev->write_q, wait);

	mutex_lock(&dev->lock);

	if (dev->count > 0)
		mask |= EPOLLIN | EPOLLRDNORM;
	if (dev->writers == 0)
		mask |= EPOLLHUP;
	if (dev->count < capacity)
		mask |= EPOLLOUT | EPOLLWRNORM;

	mutex_unlock(&dev->lock);
	return mask;
}

static const struct file_operations sbpipe_fops = {
	.owner		= THIS_MODULE,
	.open		= sbpipe_open,
	.release	= sbpipe_release,
	.read		= sbpipe_read,
	.write		= sbpipe_write,
	.poll		= sbpipe_poll,
};

static int __init sbpipe_init(void)
{
	struct device *d;
	int ret, i;

	if (capacity < ATOMIC_LIMIT) {
		pr_err("sbpipe: capacity must be >= %d, got %lu\n",
		       ATOMIC_LIMIT, capacity);
		return -EINVAL;
	}
	if (trace != 0 && trace != 1) {
		pr_err("sbpipe: trace must be 0 or 1, got %d\n", trace);
		return -EINVAL;
	}

	ret = alloc_chrdev_region(&base_dev, 0, NDEVS, "sbpipe");
	if (ret)
		return ret;

	sbpipe_class = class_create("sbpipe");
	if (IS_ERR(sbpipe_class)) {
		ret = PTR_ERR(sbpipe_class);
		goto err_unregister;
	}

	for (i = 0; i < NDEVS; i++) {
		devs[i].buffer = kmalloc(capacity, GFP_KERNEL);
		if (!devs[i].buffer) {
			ret = -ENOMEM;
			goto err_devices;
		}
		devs[i].head = 0;
		devs[i].tail = 0;
		devs[i].count = 0;
		devs[i].writers = 0;
		devs[i].readers = 0;
		mutex_init(&devs[i].lock);
		init_waitqueue_head(&devs[i].read_q);
		init_waitqueue_head(&devs[i].write_q);

		cdev_init(&devs[i].cdev, &sbpipe_fops);
		devs[i].cdev.owner = THIS_MODULE;
		ret = cdev_add(&devs[i].cdev, sbpipe_devt(i), 1);
		if (ret) {
			kfree(devs[i].buffer);
			goto err_devices;
		}

		d = device_create(sbpipe_class, NULL, sbpipe_devt(i),
				  NULL, "sbpipe%d", i);
		if (IS_ERR(d)) {
			ret = PTR_ERR(d);
			cdev_del(&devs[i].cdev);
			kfree(devs[i].buffer);
			goto err_devices;
		}
	}

	pr_info("sbpipe: loaded %d devices at %u:%u (capacity=%lu, trace=%d)\n",
		NDEVS, MAJOR(base_dev), MINOR(base_dev), capacity, trace);
	return 0;

err_devices:
	while (--i >= 0) {
		device_destroy(sbpipe_class, sbpipe_devt(i));
		cdev_del(&devs[i].cdev);
		kfree(devs[i].buffer);
	}
	class_destroy(sbpipe_class);
err_unregister:
	unregister_chrdev_region(base_dev, NDEVS);
	return ret;
}

static void __exit sbpipe_exit(void)
{
	int i = NDEVS;

	while (--i >= 0) {
		device_destroy(sbpipe_class, sbpipe_devt(i));
		cdev_del(&devs[i].cdev);
		kfree(devs[i].buffer);
	}
	class_destroy(sbpipe_class);
	unregister_chrdev_region(base_dev, NDEVS);
	pr_info("sbpipe: unloaded\n");
}

module_init(sbpipe_init);
module_exit(sbpipe_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("23020800");
MODULE_DESCRIPTION("sbpipe: concurrent pipe-like character device driver");
