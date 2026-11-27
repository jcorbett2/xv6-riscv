#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define BLOCK 1024
#define BLOCKS 550
#define STOCK_BLOCKS (12 + BLOCK / sizeof(uint))

static char data[BLOCK];

static void
check(int condition, char *message)
{
  if (!condition) {
    fprintf(2, "largefiletest: %s\n", message);
    exit(1);
  }
}

static char
pattern(int block, int byte)
{
  return (block * 31 + (block / 256) * 17 + byte * 7) & 255;
}

static int
exercise(char *path)
{
  int fd = open(path, O_CREATE | O_TRUNC | O_WRONLY);
  check(fd >= 0, "open for writing failed");

  int written;
  for (written = 0; written < BLOCKS; written++) {
    for (int j = 0; j < BLOCK; j++)
      data[j] = pattern(written, j);
    if (write(fd, data, BLOCK) != BLOCK)
      break;
  }
  close(fd);

  fd = open(path, O_RDONLY);
  check(fd >= 0, "reopen failed");
  for (int i = 0; i < written; i++) {
    check(read(fd, data, BLOCK) == BLOCK, "short read");
    for (int j = 0; j < BLOCK; j++)
      check(data[j] == pattern(i, j), "readback mismatch");
  }
  check(read(fd, data, BLOCK) == 0, "expected EOF");
  close(fd);
  check(unlink(path) == 0, "unlink failed");
  return written;
}

int
main(int argc, char **argv)
{
  int stock = argc == 2 && strcmp(argv[1], "stock") == 0;
  check(argc == 1 || stock, "usage: largefiletest [stock]");
  int expected = stock ? STOCK_BLOCKS : BLOCKS;
  for (int round = 0; round < 2; round++) {
    int written = exercise("largefile.tmp");
    printf("Wrote, verified, and removed %d blocks (%d bytes)\n",
           written, written * BLOCK);
    check(written == expected, "unexpected file size");
  }
  printf("largefiletest passed\n");
  exit(0);
}
