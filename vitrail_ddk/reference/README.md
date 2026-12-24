---
title: Vitrail DDK hardware reference
tags: [sgx535, ddk, usse, pds, registers, errata, command-stream]
status: incremental-reference
---

# Vitrail DDK — Hardware reference

**Target:** Intel Poulsbo, PowerVR SGX535 revision 121. **Scope:** documented hardware and software contracts, not a complete ISA or production-ready driver.

I organize this as an implementation notebook: exact field references, the evidence for each claim, a machine-readable index, and remaining gaps. You can open these files in Obsidian or browse them on GitHub.

| Document | Purpose |
| --- | --- |
| [USSE ISA Reference](USSE-ISA.md) | Instruction representation, narrow historical MOV/SMP profiles, and operand fields |
| [PDS Reference](PDS.md) | Code/data/task separation, verified public launch registers, known historical fragment/vertex profiles |
| [Register Reference](REGISTERS.md) | Actual public SGX535 offset/mask/shift definitions with cross-checks and data table |
| [Command Stream Reference](COMMAND-STREAM.md) | Historical R110 software metadata grammar, resource roles and boundaries of hardware command encoding |
| [Hardware Errata](ERRATA.md) | Revision-specific published DDK flags and their observed software uses |
| [Source manifest and evidence levels](SOURCES.md) | Pinned source identities, license basis, uncertainty and source-use restrictions |
| [Implementation completeness](COVERAGE.md) | What can be implemented now, what is missing and which tests close each gap |

The [R140 binary metadata reference](../docs/binary-reference.md) extends the historical software contract, and the [ordered coverage plan](COVERAGE.md) defines the remaining hardware reference priorities.

> [!IMPORTANT]
> I distinguish public hardware definitions from a runtime write allowlist, an implementation's byte pattern from an ISA specification, and a successful physical test from source provenance. Unknown values must remain unspecified; I do not fill them from a different SGX generation or from guessed encodings.

A small [host-only launch register helper and fixture](helpers/README.md) is included. It uses the existing documented public-field arithmetic without issuing work.

Machine-readable tables:
- [SGX535 register and field definitions](tables/sgx535-registers.csv): 617 numeric definitions independently verified against the historical GPL-licensed SGX535 header in a 2013 vendor-source import.
- [Linux v5.10 register cross-check](tables/linux-v5.10-registers.csv): 42 literal offsets and their same-name matches.
- [Revision errata](tables/sgx535-errata.csv): revision-specific named flags, not proof of their electrical or architectural root causes.

The [architecture DFDs](../../ARCHITECTURE-DFD.md) explain where these facts enter a driver. For an implementation path, use [Building an independent SGX535 driver](../../vitrail-3D/BUILDING-AN-SGX-DRIVER.md).
