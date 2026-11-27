# Copy-on-write fork in xv6

Stock xv6 eagerly duplicates the resident user pages in `fork()`.
This branch initially shares those physical pages and gives each
process a private writable page when it needs one.

## Compare with stock xv6

From the memory-management branch, build a separate stock copy with the
same test.

```sh
stock=$(mktemp -d)
git archive "$(git merge-base riscv HEAD)" | tar -x -C "$stock"
cp Makefile "$stock/Makefile"
cp user/cowtest.c "$stock/user/"
make -C "$stock" qemu CPUS=1
```

At the stock prompt, run `cowtest stock` for a small control and
`cowtest` for the 72 MiB workload. Exit QEMU with Ctrl+A then X.
Back in the branch checkout, run `make qemu CPUS=1` and enter
`cowtest`.

On the default 128 MiB guest, the stock kernel forked with the 8 KiB
control buffer but failed with the 72 MiB resident buffer. The
modified kernel forked with 72 MiB, verified inherited contents, and
confirmed that a user store and a pipe read into the child's buffer
left the parent's pages intact.

## Demo walkthrough

1. Show `uvmcopy()` in `kernel/vm.c`. Both page tables map the same
   physical page. Writable user mappings lose the write permission
   and gain a software copy-on-write bit.
2. Follow a store fault from `usertrap()` through `vmfault()` to
   `cowfault()`. Show why `copyout()` calls the same helper for
   kernel writes to a user buffer.
3. Show how `kernel/kalloc.c` tracks page references and how a sole
   remaining mapping can regain write permission without copying.
   Run both tests and explain why the stock fork needs extra RAM at
   the moment of the call.
