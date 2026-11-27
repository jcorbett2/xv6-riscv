# Larger files in xv6

The stock inode holds twelve direct pointers and one single-indirect
pointer, for a maximum of 268 data blocks. This branch uses eleven
direct pointers, one single-indirect pointer, and one double-indirect
pointer. The inode stays the same size. The disk image has 4,000 blocks
so the experiment has room for larger files alongside the installed
programs.

## Compare with stock xv6

From the file-systems branch, build a separate stock copy with the same
test. Keep any existing xv6 disk image you want to preserve. This branch
uses a new filesystem magic value because it interprets inode pointers
differently. Build a fresh image with `make -B fs.img` if the image in
your checkout belongs to another branch.

```sh
stock=$(mktemp -d)
git archive "$(git merge-base riscv HEAD)" | tar -x -C "$stock"
cp Makefile "$stock/Makefile"
cp user/largefiletest.c "$stock/user/"
make -C "$stock" qemu CPUS=1
```

At the stock prompt, run `largefiletest stock`. Exit QEMU with Ctrl+A
then X. Back in the branch checkout, run `make qemu CPUS=1` and enter
`largefiletest`. Both runs attempt 550 blocks, read back all written
bytes, and remove the file twice. Stock stopped at 268 blocks (274,432
bytes). The modified kernel wrote and verified all 550 blocks (563,200
bytes), crossing into a second leaf of the double-indirect tree.

## Demo walkthrough

1. Show the stock and modified inode layouts in `kernel/fs.h`.
2. Follow `writei()` into `bmap()` in `kernel/fs.c`. For a
   double-indirect block, the quotient selects a leaf pointer and the
   remainder selects the data block within that leaf. Show how
   `itrunc()` frees the data and pointer blocks.
3. Explain that `mkfs/mkfs.c` uses the same pointer layout to build
   the disk image. Run both tests and compare their block counts. The
   number of blocks available on the disk still bounds actual file size.
