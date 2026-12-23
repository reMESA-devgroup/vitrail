# Host-only launch-field helpers

The two `vitrail_program_registers` sources are unmodified R110 files; their original SHA-256 identities and source notices are recorded in [SOURCES.md](../SOURCES.md). They implement arithmetic over public register fields and a documented historical CPU planning contract, not raw command execution.

```sh
sh vitrail_ddk/reference/helpers/check.sh
```

The new standalone test verifies field packing/unpacking, alignment refusal, software entry projection and the fact that physical target qualification is not implied. No MMIO, GEM, shader execution or hardware access is performed. The result is not an SGX535 instruction-encoder test. The public register source and restrictions are described in [REGISTERS.md](../REGISTERS.md).

## Recorded validation (23 December 2026)

The published reference at commit [5742a058516faa6e59032826bab94d07ee0a4755](https://github.com/reMESA-devgroup/vitrail/commit/5742a058516faa6e59032826bab94d07ee0a4755) was checked with Debian GCC 14.2.0. The host helper compiled with C11 and strict warnings; its arithmetic fixture passed. A separate CSV consistency check verified 617 unique numeric definitions, 42 Linux offsets and 26 exact cross-source matches. The two historical helper file hashes matched the R110 source archive. These were offline checks; no Mini, hardware, or i386 execution was performed.

The same numeric table was later independently re-extracted from the 2013 historical Imagination header import named in [SOURCES.md](../SOURCES.md). The slot/function helper sources and host test did not change.
