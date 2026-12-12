#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        _exit(0);
    }

    printf("Parent PID: %d\n", (int)getpid());
    printf("Child PID: %d\n", (int)pid);

    printf("Press Enter to call waitpid()...\n");
    fflush(stdout);

    getchar();

    if (waitpid(pid, NULL, 0) == -1) {
        perror("waitpid");
        return 1;
    }

    printf("Child status collected. Press Enter to exit...\n");
    fflush(stdout);

    getchar();

    return 0;
}