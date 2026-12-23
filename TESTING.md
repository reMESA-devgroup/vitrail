# Testing Vitrail

I keep separate evidence for source inspection, host tests, i386 cross-builds, i386 QEMU execution, and real hardware. See the [architecture DFDs](ARCHITECTURE-DFD.md) and the relevant handbook.

| Level | Required evidence |
| --- | --- |
| Source | File, pinned revision, license, exact claim and uncertainty |
| Host | Reproducible fixture, expected/actual result, return code |
| i386 | Exact compiler, ABI layout and actual execution in the named environment |
| Physical | Hardware identity, boot/module/driver hashes, job and fence status, RGBA/Z24 or NV12/PTS reference comparison |
| Integrated | Real application output and interaction, repeated frames, stability, no hidden software fallback |
| Display | Correct presentation and independently established buffer ownership/retirement |
| Recovery | Fault containment, isolation, no unsafe release, recovery boot preserved |

## Commands for the published review slice

If the video test scripts and their dependencies are present, run them from the video review directory, inspecting their usage first:

```sh
cd vitrail_vc
sh tests/check-review.sh
sh tests/check-commands.sh
```

These host tests do **not** execute MSVDX or SGX hardware. The partial 3D source selection includes small host fixtures and helpers; use their documented dependencies and do not claim a full Mesa build from this snapshot. See each subdirectory's README for scope.

## A physical result should include

- Exact source, kernel, module, firmware and Mesa/DDI build identities and device PCI ID/revision.
- Reference test input and command, expected output and actual output, including bytes or hashes and guards.
- Correlated issue/retirement/fence evidence and refusal reasons.
- Whether readback or any CPU route was used; do not present copying or emulation as hardware rendering.
- Repeated draws or decode sessions, memory ownership/retention, multi-client isolation and relevant regressions.
- Explicit limitations, failed cases and next actions.

A successful build, shader link, returned ioctl or signaled fence is an intermediate result, not a hardware correctness result. For security-related failures see [SECURITY.md](SECURITY.md).

## Recorded portable review check (23 December 2026)

The standalone review fixture from commit [0ed14dcdc0dcab496503ce84a4d13c8f61a14b51](https://github.com/reMESA-devgroup/vitrail/commit/0ed14dcdc0dcab496503ce84a4d13c8f61a14b51) passed locally on a Debian host with GCC 14.2.0.

```text
$ sh vitrail-3D/review/check-review.sh
PASS: portable review packet, resource lifetime and layout (host only)
```

This run compiled the published portable sources with C11, `-Wall -Wextra -Werror`, and exercised packet bounds, resource ownership transitions and layout arithmetic. No i386 emulator or hardware rendering was used. The configured GitHub Actions workflow is a separate result.
