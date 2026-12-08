# Operating Systems Labs (NYCU, 2026)

Kernel-side programming on Linux for RISC-V, cross-compiled with `riscv64-linux-gnu-` and run under QEMU. HW1 and HW2 are written from scratch; in HW3 the course provided the program skeleton and I filled in the marked `TODO` parts.

## HW1 — custom system calls (`hw1-syscalls/`)

Two system calls added to the Linux 6.1 kernel. `revstr-tempbuf.patch` is the full change; `revstr.c` and `tempbuf.c` are the new kernel files extracted from it for reading.

| Syscall | No. | What it does |
|---|---|---|
| `revstr(char __user *str, size_t n)` | 451 | Copies the string into kernel memory (`copy_from_user`), reverses it, logs both versions, and copies it back (`copy_to_user`). |
| `tempbuf(int mode, void __user *data, size_t size)` | 452 | A string buffer that lives in the kernel across calls: `ADD` appends to a kernel linked list (`LIST_HEAD`, `list_add_tail`), `REMOVE` deletes the first exact match, `PRINT` returns all entries joined by spaces. |

Registering a syscall touched four places: the prototype in `include/linux/syscalls.h`, the number and table entry in `include/uapi/asm-generic/unistd.h` (and `__NR_syscalls`), the build rule in `kernel/Makefile`, and the implementation with `SYSCALL_DEFINEn`.

Known limitations of the submitted version: `PRINT` builds its result in a fixed 513-byte stack buffer without checking the total length, and the global list has no lock, so concurrent callers can race.

## HW2 — character-device kernel module (`hw2-kfetch-module/`)

`kfetch_mod.c` is a loadable module that creates `/dev/kfetch`. Reading it returns a short system report next to an ASCII logo: kernel release, online/possible CPUs, CPU architecture, free/total memory, uptime and number of processes. Writing a 4-byte bit mask selects which lines appear.

- Device setup with `alloc_chrdev_region`, `cdev_add`, `class_create`, `device_create`, and cleanup in reverse order on error and on unload.
- The mask is shared module state protected by a mutex; each open file gets its own output buffer.
- Input checks: a write must be exactly `sizeof(int)` and may only set known bits.
- Process count walks `for_each_process` under `rcu_read_lock`.

```bash
make KDIR=/path/to/linux-devkit          # ARCH=riscv CROSS_COMPILE=riscv64-linux-gnu- by default
insmod kfetch_mod.ko && cat /dev/kfetch
```

## HW3 — eBPF (`hw3-ebpf/`)

| File | What it does |
|---|---|
| `sched_trace.bpf.c` | Attaches to the `sched/sched_switch` tracepoint, counts how often each PID is switched in (BPF hash map), and prints switches that involve a target process name set by the loader. |
| `scx_mlfq.bpf.c` | A three-level multi-level feedback queue CPU scheduler on `sched_ext`. Each level is a dispatch queue with its own time slice (2/4/8 ms); a task that uses its whole slice is demoted one level; dispatch always takes from the highest non-empty level; every 200 ms a priority boost moves all waiting tasks back to level 0. The boost is claimed with a compare-and-swap so only one CPU performs it, and per-task state lives in BPF task storage. |

The user-space loaders and test harness belong to the course and are not included.
