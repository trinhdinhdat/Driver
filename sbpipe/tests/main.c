#include "tests.h"
#include <string.h>
#include <sys/wait.h>

/* Each group owns its descriptors and worker threads. */
static int run_group(const char *name, int (*test)(void))
{
    int status;
    pid_t pid;

    printf("\n========== %s ==========\n", name);
    pid = fork();
    if (pid == 0)
        exit(test());
    if (pid < 0 || waitpid(pid, &status, 0) != pid) {
        perror("run_group");
        return 1;
    }
    int failed = !WIFEXITED(status) || WEXITSTATUS(status) != 0;
    printf("%s: %s\n", name, failed ? "FAIL" : "PASS");
    return failed;
}

int main(int argc, char **argv)
{
    int result = 0;
    setbuf(stdout, NULL);
    if (argc == 2 && !strcmp(argv[1], "functional"))
        return run_group("TEST 1: FUNCTIONAL", run_functional_tests);
    if (argc == 2 && !strcmp(argv[1], "hold"))
        return run_group("TEST 2: HOLD", run_hold_test);
    if (argc == 2 && !strcmp(argv[1], "stress"))
        return run_group("TEST 3: STRESS", run_stress_test);
    if (argc != 1) {
        fprintf(stderr, "Usage: %s [functional|hold|stress]\n", argv[0]);
        return 2;
    }

    if (run_group("TEST 1: FUNCTIONAL", run_functional_tests))
        result = 1;
    if (run_group("TEST 2: HOLD", run_hold_test))
        result = 1;
    if (run_group("TEST 3: STRESS", run_stress_test))
        result = 1;

    puts("\n========== FINAL RESULT (C) ==========");
    puts(result == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return result;
}
