# DDK implementation completeness

I use this matrix to make it clear which parts of a driver another developer can implement from the DDK today. "Partial" is a real engineering gap, not a hidden implementation promise.

| Component | Available in this handbook | Missing target-specific contract / next acceptance gate |
| --- | --- | --- |
| Mesa/Gallium | Design, resource/state responsibilities, documented APIs | Full public Vitrail implementation and actual application regression |
| GEM/resource model | Published host resource fixtures and lifecycle interface, public Linux definitions | Engine MMU, cache, pin/release, isolation and physical recovery validation |
| DRM/UAPI | Selected historical records and precise scene metadata | Complete paired, reviewed production wire/API and validator implementation |
| USSE ISA | Narrow historical MOV/SMP numeric fields; published adjacent-core comparator | Complete target binary spec, register banks, control flow, scheduling, precise effect tests |
| PDS | Public launch-register fields, exact historical bounded carrier sizes, comparator field map | Target instruction/descriptor grammar and all data/task/interpolation variants physically qualified |
| Register reference | 617 target-header records; 26 identical cross-source offsets | Complete TA/ISP/PBE fields, reset/access semantics, permitted masks, target sequencing |
| TA, ISP, PBE | Software resource and command-section grammar | Actual SGX packet layouts, counts, operand fields, relocation rules, depth/packing behavior |
| 2D | Public upstream literal block headers, rectangle/stride fields, source call-site | Complete independent validated runtime path across supported formats/states |
| Errata | Published revision selection and named flag usage | Independent triggering symptoms, safe workaround and regression evidence |
| MSVDX | Separate public PSB sources and detailed video reference | Remaining message/state encodings and verified lifetime/integration |
| Xorg, EGL, Wayland | Architecture, export/acquire/release contracts | End-to-end accelerated desktop and safe display retirement |
| Sync and recovery | Fence/resource state and public MMU/interface references | Physical stop/reset proofs, multi-client recovery, suspend/resume and retained-resource release |

## Priority for filling this DDK

1. Establish hardware facts without incorporating restricted third-party expression. Pin source, core revision and raw output identity.
2. Build independent target encoder fixtures for every **USSE legal instruction form**, including bank/operand variations and invalid cases.
3. Define **PDS program and descriptor families** with the precise input, state, dispatch and output resource contract.
4. Publish a target **VDM/TA/ISP/PBE field ledger** that describes actual GPU-facing words and reserved fields, separately from the software UAPI.
5. Test each claimed behavior on real SGX535 using independently compared RGBA and Z24/state results. Verify repeated jobs, different inputs, failures and recovery. Record exact source and device identities.
6. Only then add a qualified implementation and advertise the associated feature. Keep adjacent-core data and speculative behavior separate.

This first reference is substantially more implementable than the architecture diagram alone, but it is **not yet a complete SGX535 DDK**. I intentionally leave unsupported fields open rather than making this look like a vendor hardware specification.

[Back to reference index](README.md)
