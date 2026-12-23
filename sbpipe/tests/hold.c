#include "tests.h"

int run_hold_test(void)
{
    /* A live descriptor must prevent module removal. */
    int fd = open(DEVICE, O_RDONLY);
    CHECK(fd >= 0);
    int rc = syscall(SYS_delete_module, "sbpipe", O_NONBLOCK);
    int error = errno;
    CHECK(close(fd) == 0);
    CHECK(rc == -1 && (error == EWOULDBLOCK || error == EBUSY));
    puts("T9 PASS  Module busy while descriptor is open");
    return 0;
}
