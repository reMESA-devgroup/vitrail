# Host-only launch-field helpers

The two `vitrail_program_registers` sources are unmodified R110 files; their original SHA-256 identities and source notices are recorded in [SOURCES.md](../SOURCES.md). They implement arithmetic over public register fields and a documented historical CPU planning contract, not raw command execution.

```sh
sh vitrail_ddk/reference/helpers/check.sh
```

The new standalone test verifies field packing/unpacking, alignment refusal, software entry projection and the fact that physical target qualification is not implied. No MMIO, GEM, shader execution or hardware access is performed. The result is not an SGX535 instruction-encoder test. The public register source and restrictions are described in [REGISTERS.md](../REGISTERS.md).
