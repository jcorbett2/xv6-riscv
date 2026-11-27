#include "kernel/types.h"
#include "user/user.h"

// Allow the same source to link against the stock xv6 user library.
extern int waitpid(int, int *) __attribute__((weak));

static void
check(int condition, char *message)
{
  if (!condition) {
    fprintf(2, "waittest: %s\n", message);
    exit(1);
  }
}

int
main(int argc, char **argv)
{
  int any = argc == 2 && strcmp(argv[1], "any") == 0;
  check(argc == 1 || any, "usage: waittest [any]");
  check(any || waitpid != 0, "stock xv6: run waittest any");

  int slow = fork();
  check(slow >= 0, "fork slow child");
  if (slow == 0) {
    pause(12);
    exit(42);
  }

  int fast = fork();
  check(fast >= 0, "fork fast child");
  if (fast == 0)
    exit(7);

  if (!any) {
    check(waitpid(getpid(), 0) == -1, "accepted a non-child PID");
    check(waitpid(0, 0) == -1, "accepted PID zero");
  }

  int start = uptime();
  int status;
  int first = any ? wait(&status) : waitpid(slow, &status);
  check(first == (any ? fast : slow), "wrong child reaped first");
  check(status == (any ? 7 : 42), "wrong first exit status");
  printf("%s reaped the %s child after %d ticks (status %d)\n",
         any ? "wait" : "waitpid", any ? "fast" : "slow",
         uptime() - start, status);

  check(wait(&status) == (any ? slow : fast), "wrong remaining child");
  check(status == (any ? 42 : 7), "wrong remaining exit status");
  if (!any)
    check(waitpid(slow, 0) == -1, "reaped the same PID twice");
  printf("waittest passed\n");
  exit(0);
}
