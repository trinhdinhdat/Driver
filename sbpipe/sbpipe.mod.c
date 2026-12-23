#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0xd272d446, "__fentry__" },
	{ 0x9aa6980d, "mutex_lock" },
	{ 0x9aa6980d, "mutex_unlock" },
	{ 0x68a1b6c6, "__wake_up" },
	{ 0x7057d579, "mutex_lock_interruptible" },
	{ 0x96ae11ee, "stream_open" },
	{ 0x9f222e1e, "alloc_chrdev_region" },
	{ 0xe18a7707, "class_create" },
	{ 0xd710adbf, "__kmalloc_noprof" },
	{ 0x9aa6980d, "mutex_init_generic" },
	{ 0xe804603d, "__init_waitqueue_head" },
	{ 0xe7e8e348, "cdev_init" },
	{ 0xa99e6790, "cdev_add" },
	{ 0x7a3e6830, "device_create" },
	{ 0x90a48d82, "__ubsan_handle_out_of_bounds" },
	{ 0xbd03ed67, "__ref_stack_chk_guard" },
	{ 0x7851be11, "__SCT__might_resched" },
	{ 0x7a5ffe84, "init_wait_entry" },
	{ 0xd272d446, "schedule" },
	{ 0xc281f1fb, "prepare_to_wait_event" },
	{ 0xb730487b, "finish_wait" },
	{ 0x5cb46e6d, "validate_usercopy_range" },
	{ 0xa61fd7aa, "__check_object_size" },
	{ 0x092a35a2, "_copy_from_user" },
	{ 0xd272d446, "__stack_chk_fail" },
	{ 0x092a35a2, "_copy_to_user" },
	{ 0x5a844b26, "__x86_indirect_thunk_rax" },
	{ 0x19ec9a71, "param_ops_int" },
	{ 0x19ec9a71, "param_ops_ulong" },
	{ 0xde8bd08a, "device_destroy" },
	{ 0xc919a087, "cdev_del" },
	{ 0xcb8b6ec6, "kfree" },
	{ 0x728daae3, "class_destroy" },
	{ 0x0bc5fb0d, "unregister_chrdev_region" },
	{ 0xe8213e80, "_printk" },
	{ 0xd272d446, "__x86_return_thunk" },
	{ 0x64cdbc79, "module_layout" },
};

static const u32 ____version_ext_crcs[]
__used __section("__version_ext_crcs") = {
	0xd272d446,
	0x9aa6980d,
	0x9aa6980d,
	0x68a1b6c6,
	0x7057d579,
	0x96ae11ee,
	0x9f222e1e,
	0xe18a7707,
	0xd710adbf,
	0x9aa6980d,
	0xe804603d,
	0xe7e8e348,
	0xa99e6790,
	0x7a3e6830,
	0x90a48d82,
	0xbd03ed67,
	0x7851be11,
	0x7a5ffe84,
	0xd272d446,
	0xc281f1fb,
	0xb730487b,
	0x5cb46e6d,
	0xa61fd7aa,
	0x092a35a2,
	0xd272d446,
	0x092a35a2,
	0x5a844b26,
	0x19ec9a71,
	0x19ec9a71,
	0xde8bd08a,
	0xc919a087,
	0xcb8b6ec6,
	0x728daae3,
	0x0bc5fb0d,
	0xe8213e80,
	0xd272d446,
	0x64cdbc79,
};
static const char ____version_ext_names[]
__used __section("__version_ext_names") =
	"__fentry__\0"
	"mutex_lock\0"
	"mutex_unlock\0"
	"__wake_up\0"
	"mutex_lock_interruptible\0"
	"stream_open\0"
	"alloc_chrdev_region\0"
	"class_create\0"
	"__kmalloc_noprof\0"
	"mutex_init_generic\0"
	"__init_waitqueue_head\0"
	"cdev_init\0"
	"cdev_add\0"
	"device_create\0"
	"__ubsan_handle_out_of_bounds\0"
	"__ref_stack_chk_guard\0"
	"__SCT__might_resched\0"
	"init_wait_entry\0"
	"schedule\0"
	"prepare_to_wait_event\0"
	"finish_wait\0"
	"validate_usercopy_range\0"
	"__check_object_size\0"
	"_copy_from_user\0"
	"__stack_chk_fail\0"
	"_copy_to_user\0"
	"__x86_indirect_thunk_rax\0"
	"param_ops_int\0"
	"param_ops_ulong\0"
	"device_destroy\0"
	"cdev_del\0"
	"kfree\0"
	"class_destroy\0"
	"unregister_chrdev_region\0"
	"_printk\0"
	"__x86_return_thunk\0"
	"module_layout\0"
;

MODULE_INFO(depends, "");


MODULE_INFO(srcversion, "8AB9BC557C63C37EA5E9E95");
