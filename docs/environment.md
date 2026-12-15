# Environment

## Observed on 2026-12-15

| Check | Result in this session |
| --- | --- |
| OS | Debian GNU/Linux 13 (trixie), Linux 6.12.113+deb13-amd64, x86_64 |
| CPU | AMD Ryzen 5 4500U, 6 cores, 6 logical CPUs available |
| Rust | rustup 1.29.3, default rustc and Cargo 1.99.0, x86_64-unknown-linux-gnu. Separate stable rustc 1.100.1 |
| Added to 1.99.0 | rustfmt 1.10.0-stable and Clippy 0.1.99 |
| Native tools | GCC 14.2.0, Clang 19.1.7, Git 2.47.3, Python 3.13.5 |
| Missing from PATH | GDB, strace, perf, cargo-nextest |
| Linux probe | epoll, eventfd and timerfd creation succeeded. Private futex wake succeeded. |
| Performance counters | Opening a per-thread software task clock returned permission denied. Kernel perf_event_paranoid was 3. |

The probe checks syscall access only. It does not verify delivery, timing or
performance. Installing perf alone may leave access restricted. No kernel settings
were changed. Repeat the probe under WSL2 or containers because kernel features
and permissions can differ. The probe requires Linux.

## Setup on a fresh Debian or Ubuntu host

Use Git, a native linker and build tools, and Rust with Cargo, rustfmt and Clippy.
Python 3 is useful for scripting. Skip installed tools. For a fresh Rust installation,
follow [rustup](https://rustup.rs/) or use the installer below.

```sh
sudo apt update
sudo apt install build-essential git curl python3
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
. "$HOME/.cargo/env"
rustup component add rustfmt clippy
```

Optional debugging tools can wait until needed.

```sh
sudo apt install clang gdb strace
sudo apt install linux-perf  # Debian
# Ubuntu with matching kernel packages
sudo apt install linux-tools-common "linux-tools-$(uname -r)"
```

See [deferred Rust tools](../shared/references.md). No external crate is required.

## Verify from the repository root

```sh
cat /etc/os-release
uname -a
lscpu
nproc
rustup show
rustup component list --installed
rustc -V
cargo -V
rustfmt -V
cargo clippy -V
gcc --version
git --version
python3 --version
for tool in clang gdb strace perf cargo-nextest; do command -v "$tool" || echo "$tool missing"; done
cat /proc/sys/kernel/perf_event_paranoid
mkdir -p target
gcc -Wall -Wextra -Werror shared/tools/check-linux.c -o target/check-linux
./target/check-linux
```

The probe exits nonzero on a required facility failure. Perf is informational.
Run the [crate checks](../mini-tokio/README.md) separately.
