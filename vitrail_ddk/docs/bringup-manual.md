# Build and bring-up: an independent driver workflow

The goal is a reviewable modern Linux driver, not a copy of a proprietary DDK. Choose the exact device and source baseline. Poulsbo SGX535 revision 121 is one target; GMA600 and Cedar Trail are different hardware/ABI tracks.

## 1. Read-only platform inventory

On a Linux test system, these commands inspect the environment without changing the boot or loading a module:

```sh
uname -a
uname -m
lspci -nnk
ls -l /dev/dri
modinfo gma500_gfx
cat /proc/meminfo
df -h /
cat /proc/cmdline
cat /sys/power/state
cat /sys/power/mem_sleep
cat /sys/power/resume
```

Record exact PCI subsystem and revision, bound kernel driver, kernel release, render node permission, screen mode, available RAM/disk and power. Don't publish unique identifiers, secrets or private sessions. Intel's published SCH logical diagram is not a board-specific electrical schematic.

## 2. Build without replacing the system

Use a pinned Mesa release, matching kernel headers and i386 toolchain. [Build reference](build.md) contains verified project build options and commands. Review the architecture and API scope before advertising any versions.

Inspect a built module and runtime before installation:
- ELF32 architecture, expected Build ID and vermagic.
- Exact imports, exported loader entry points and symbol version compatibility.
- SHA-256 manifest for source, kernel and all members of matching userspace runtime.
- Private DRI/EGL/GLES/GLX path with paired runtime; do not substitute one Gallium library into an unrelated loader.
- Preserve distro stock recovery, avoid forced module loads/detaches, never run two owners of the same PCI function.
- A DKMS package should select tested compatibility adapters against actual kernel headers; build validates compatibility but not physical behavior.

## 3. Qualification order

| Phase | Evidence required | Failure action |
| --- | --- | --- |
| API/IR semantics | source, test input, expected values | record unsupported operation, do not advertise |
| ABI and serializer | exact offsets, sizes, negative test, host and target i386 | stop before hardware |
| Kernel resource handling | ownership, bounded ranges, generations, pins/fences, negative cases | refuse invalid operation |
| Native control | real SGX receipt, independently verified color/depth pixels, known-good unchanged | preserve reference, isolate first failing change |
| Draw families | topology, attributes, varying linkage, format and fixed state, full comparison | narrow failing condition |
| Desktop/consumer | Xorg / native Wayland with actual buffer ownership and visible update | distinguish GPU/consumer/network failures |
| Performance | matched workload, number of submissions/copies, timings, FPS and memory | measure bottleneck, do not weaken safety |
| Suspend / resume | ACPI state plus successful wake and post-resume known GPU/desktop workload | retain recovery boot |
| Release | exact revision, reproducible source and build, license and limitations | no universal release claim until evidence |

## 4. Troubleshoot without a hardware write

If a program fails to open a context, record GL/EGL error, advertised profile and paired loader versions. If a draw is refused, capture the first native gate and source of errno; distinguish not-issued vs issued-unknown. If the GPU retires but the screen is black, compare the target and consumer import, fence and scanout status. A window in Xorg and a successful ioctl do not necessarily establish physical display presentation.

On a 1 GB system, memory pressure and slow disk can dominate; inspect actual live RAM, swap and resident object count. Hibernation requires verified resume device/offset and safe swap space, see [kernel software-suspend documentation](https://www.kernel.org/doc/html/latest/power/swsusp.html). The observed Mini had S3 available and a swapfile, but no qualified hibernation resume configuration. Do not trigger a suspend just because sysfs lists a state.

## 5. Independently implement another backend

Use [operation atlas](atlas.md) to choose one bounded operation. Start from an API conformance oracle, identify functional units and required resource contract, then record each public source or permitted experiment. Bring up the exact known reference, change a single independent feature, test positive and malformed cases, compare full pixels and depth, and preserve recovery. In the absence of a complete SGX ISA and command specification a developer cannot reproduce the entire driver from the current public manual alone; the gaps are explicitly catalogued.
