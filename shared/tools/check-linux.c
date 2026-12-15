#define _GNU_SOURCE
#include <errno.h>
#include <linux/futex.h>
#include <linux/perf_event.h>
#include <stdio.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/syscall.h>
#include <sys/timerfd.h>
#include <unistd.h>

static int check_fd(const char *name, int fd) {
    if (fd < 0) {
        printf("%s: %s\n", name, strerror(errno));
        return 1;
    }
    close(fd);
    printf("%s: OK\n", name);
    return 0;
}

int main(void) {
    int failures = check_fd("epoll", epoll_create1(EPOLL_CLOEXEC));
    failures += check_fd("eventfd", eventfd(0, EFD_CLOEXEC));
    failures += check_fd("timerfd", timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC));

    int word = 0;
    if (syscall(SYS_futex, &word, FUTEX_WAKE_PRIVATE, 1, NULL, NULL, 0) < 0) {
        perror("futex");
        failures++;
    } else {
        puts("futex: OK");
    }

    struct perf_event_attr event = {
        .type = PERF_TYPE_SOFTWARE,
        .size = sizeof(event),
        .config = PERF_COUNT_SW_TASK_CLOCK,
        .disabled = 1,
        .exclude_kernel = 1,
        .exclude_hv = 1,
    };
    check_fd("perf_event_open (optional)",
             syscall(SYS_perf_event_open, &event, 0, -1, -1, 0));
    return failures != 0;
}
