# Waiting for a specific child in xv6

Stock `wait()` reaps any exited child. The new `waitpid(pid, status)`
system call waits for a specific positive child PID and returns that
PID and its exit status. It returns -1 if the target is absent or is
not a child. `wait()` keeps its existing behavior.

## Compare with stock xv6

From the process-management branch, build a separate stock copy with
the same test.

```sh
stock=$(mktemp -d)
git archive "$(git merge-base riscv HEAD)" | tar -x -C "$stock"
cp Makefile "$stock/Makefile"
cp user/waittest.c "$stock/user/"
make -C "$stock" qemu CPUS=1
```

At the stock prompt, run `waittest any`. Exit QEMU with Ctrl+A then X.
Back in the branch checkout, run `make qemu CPUS=1` and enter
`waittest`. In the observed run, stock `wait()` reaped the fast
child at 0 ticks (status 7). The modified `waitpid()` reaped the
requested slow child after 12 ticks (status 42). A later `wait()`
still collected the fast child.

## Demo walkthrough

1. Show the two child workloads and explain why the parent might need
   to collect a particular exit status.
2. Follow the user stub through `kernel/syscall.c` and
   `sys_waitpid()` in `kernel/sysproc.c` into `kwait()`.
3. In `kernel/proc.c`, show the PID check under the child lock,
   sleeping until a child exits, and reaping a matching zombie. Run
   both cases and compare the child order and statuses.
