#include "kernel/types.h"
#include "user/user.h"

#define PAGE 4096
#define LARGE (72 * 1024 * 1024)

static void
check(int condition, char *message)
{
  if (!condition) {
    fprintf(2, "cowtest: %s\n", message);
    exit(1);
  }
}

int
main(int argc, char **argv)
{
  int stock = argc == 2 && strcmp(argv[1], "stock") == 0;
  check(argc == 1 || stock, "usage: cowtest [stock]");
  int bytes = stock ? 2 * PAGE : LARGE;
  char *memory = sbrk(bytes);
  check(memory != SBRK_ERROR, "sbrk failed");
  for (int i = 0; i < bytes; i += PAGE)
    memory[i] = 'P';

  int input[2];
  check(pipe(input) == 0, "pipe failed");
  int child = fork();
  if (child < 0) {
    printf("fork failed with a %d MiB resident buffer\n", bytes / (1024 * 1024));
    exit(1);
  }

  if (child == 0) {
    close(input[1]);
    for (int i = 0; i < bytes; i += PAGE)
      check(memory[i] == 'P', "inherited page contents changed");
    memory[0] = 'C';
    check(read(input[0], memory + PAGE, 1) == 1, "kernel copyout failed");
    check(memory[0] == 'C' && memory[PAGE] == 'K', "child writes lost");
    exit(0);
  }

  close(input[0]);
  check(write(input[1], "K", 1) == 1, "pipe write failed");
  close(input[1]);
  int status;
  check(wait(&status) == child && status == 0, "child failed");
  check(memory[0] == 'P' && memory[PAGE] == 'P', "child modified parent");
  memory[0] = 'R';
  check(memory[0] == 'R', "parent write after child exit failed");
  printf("fork with %d resident bytes passed; parent and child writes isolated\n", bytes);
  exit(0);
}
