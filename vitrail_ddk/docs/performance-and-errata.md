# Architecture bottlenecks, performance and errata

## Physical constraints

Poulsbo combines CPU access, integrated graphics/video, display and I/O through an SCH memory controller; bandwidth is shared rather than dedicated GPU VRAM. A tile-based renderer can reduce unnecessary pixel traffic, but retained scene parameters, texture uploads, resolves and display reads still compete for memory.

The target is not just a fast shader. Break a frame into API and compiler CPU time, validation, BO pin/map, hardware issue, waits/retirement, transfer, display presentation and actual consumer release. Measure separately; a 255 ms ioctl is not a 255 ms USSE shader measurement.

| Example | Observation | Engineering implication |
| --- | --- | --- |
| R142 triangle campaign | 64 native triangles, roughly 255 ms median ioctl in this test | Most observed dispatch interval was inside kernel submission; internal stage attribution still missing |
| Historical matched two-draw comparison | roughly 495→265 ms in one bounded route | batching can reduce dispatch overhead, not guarantee a universal 46% FPS gain |
| R77 Minecraft | physical menu, about 269 ms median ioctl in prior campaign | large numbers of tiny draws can make menu navigation slow; gameplay remains unqualified |
| R140 render/sample/reuse | exact 528,384 pixel comparisons, no CPU copies | preserve cached mapping and backing ownership separately |
| R143 Pbuffer | correct pixels and DRI3 exports | producer/consumer integration can fail even when native renderer succeeds |

An adaptive scheduler should only batch compatible work, respect barriers and deadlines, and avoid more live buffers than needed. Frame targets under 16.7 ms correspond to 60 Hz but are goals, not a demonstrated property of this GPU. Separate CPU-accelerated desktop operations selected by measured cost from CPU fallback used to disguise missing native 3D.

## Errata register: known implementation failures

| ID | Trigger and result | Classification | Corrective action / evidence |
| --- | --- | --- | --- |
| R131 | viewport reparameterization corrupted 1,049 exterior pixels | implementation defect; not proven silicon erratum | native full pre-copy + clipped resolve R132/R133 |
| R132 | canonical empty scissor suppressed by zero frontend state cache | frontend defect | R133 explicitly publishes empty state; no scene/copy |
| R135 | complex coverage shader over qualified TEMP count | compiler/resource constraint | lower register pressure, unchanged capability bounds |
| R138/R139 | second typed copy denied after sampling target | ownership/cached view issue | R140 releases verified idle cached vmap only; physical oracle |
| R140 | pbuffer readback prerequisites fail through shared BGRA / DRI3 | integration defect | R143 qualified selected clear and ordinary pixmap export |
| R143 | official triangle rendering still rejected on another shared BGRA route | admission/coverage gap | scope new validator and compare target; do not drop checks |
| Runtime low disk / swap | installation or launch fails, network may time out | environment, not GPU | preserve backups, use small bounded test and verified recovery |

These are project observations, not a vendor-published list of silicon defects. To establish a hardware erratum, demonstrate reproducibility on exact stepping, a correct independently specified command contract, condition/outcome, isolation from software defects, and a qualified workaround. Document both positive and negative results.

[Errors and recovery](errors.md) · [Testing and performance](testing.md) · [Conformance](conformance.md) · [Intel SCH datasheet](https://www.mouser.com/pdfdocs/82US15Wdatasheet.pdf).
