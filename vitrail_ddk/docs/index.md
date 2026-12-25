---
hide:
  - toc
---
# Vitrail DDK

<div class="ddk-hero">
  <p class="ddk-kicker">POWERVR SGX535 · INTEL POULSBO / MENLOW</p>
  <h2>Hardware engineering manual</h2>
  <p>Follow the architecture from API state and geometry to native command production, tile processing, pixel stores, Linux memory management and display consumption.</p>
  <div class="ddk-actions"><a class="ddk-primary" href="./draw/">Read the Draw pipeline</a><a href="./implementation-lab/">Build the public lab</a></div>
  <p class="ddk-caption">Engineering reference · Public source and scoped historical evidence · Not a complete proprietary DDK or installable conformant driver</p>
</div>

## Start with the data path

<div class="ddk-grid">
  <a class="ddk-card" href="./platform-poulsbo/"><span class="ddk-kicker">01 / PLATFORM</span><strong>Inside Menlow</strong><span>Atom, the system controller hub, shared DDR2, board layout and power.</span></a>
  <a class="ddk-card" href="./draw/"><span class="ddk-kicker">02 / GEOMETRY</span><strong>Draw and native dispatch</strong><span>From GL calls and immutable state to shader and vertex execution.</span></a>
  <a class="ddk-card" href="./usse/"><span class="ddk-kicker">03 / PROGRAMMABLE</span><strong>USSE and PDS</strong><span>Shader IR, linking, register roles, data transport and launch-field boundaries.</span></a>
  <a class="ddk-card" href="./isp-pbe/"><span class="ddk-kicker">04 / RENDERER</span><strong>ISP and pixel backend</strong><span>Coverage, interpolation, depth, stencil, blending, target layout and stores.</span></a>
  <a class="ddk-card" href="./kernel-execution/"><span class="ddk-kicker">05 / KERNEL</span><strong>MMU, DMA and IRQ</strong><span>Verified page-table arithmetic, owned buffers, retirement and recovery.</span></a>
  <a class="ddk-card" href="./presentation/"><span class="ddk-kicker">06 / OUTPUT</span><strong>2D and presentation</strong><span>Native transfer, display image layout, synchronization and consumer-visible results.</span></a>
  <a class="ddk-card" href="./msvdx/"><span class="ddk-kicker">07 / VIDEO</span><strong>MSVDX / MTX</strong><span>Independent video reconstruction, picture references, decode and Overlay2.</span></a>
  <a class="ddk-card" href="./native-encoders/"><span class="ddk-kicker">08 / IMPLEMENTATION</span><strong>Native encoder engineering</strong><span>Public numerical codecs, software contracts and precise unresolved native grammar.</span></a>
</div>

## Interactive technical reference

The hardware atlas indexes the platform and operations. It complements the narrative chapters rather than replacing them. The upstream Mesa constellation remains a secondary, lexical source-navigation tool.

<div class="ddk-grid ddk-grid-tools">
  <a class="ddk-card" href="./assets/hardware/index.html"><strong>Hardware operation atlas</strong><span>122 operation contracts, 22 functional units, API lookup, binary inspector and state machines.</span></a>
  <a class="ddk-card" href="./assets/boards/index.html"><strong>Compare physical platforms</strong><span>Logical Dell Mini 12 and Sony VAIO P board layouts, components and batteries.</span></a>
  <a class="ddk-card" href="./assets/hardware/draw.html"><strong>Interactive draw explorer</strong><span>Stage-by-stage rendering and an interpolation model without device access.</span></a>
  <a class="ddk-card" href="./assets/atlas/index.html"><strong>Mesa constellation</strong><span>70,462 upstream nodes and 104,862 relationships. Not a hardware command map.</span></a>
</div>

## Use this manual to develop a driver

Read the [software architecture and data flow](architecture.md), [binary metadata](binary-reference.md), [register sources](public-registers.md), [memory layouts](memory-formats.md), [command catalog](command-catalog.md) and [driver bring-up workflow](bringup-manual.md). The [implementation lab](implementation-lab.md) and [MMU/launch field lab](kernel-execution.md) run on an ordinary development host and intentionally do not execute GPU work.

The public release contains selected source, numerical register and MMU codecs, native 2D record encoders and checked software contracts. The independent full SGX535 USSE/PDS machine-instruction and VDM/TA/ISP/PBE command grammars remain unresolved. A source field, host test, QEMU test, physical native execution, and visible consumer frame are distinct evidence levels.

Consult [testing](testing.md), [physical results](gpu-experiments.md), [conformance](conformance.md), [errors](errors.md) and [performance](performance-and-errata.md) for precise scopes. No result is promoted beyond the revision and route on which it was established. Existing repository source attribution and licensing remain applicable.
