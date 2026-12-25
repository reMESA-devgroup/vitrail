# Failure modes and safe recovery

This matrix covers observed failures and known driver safety boundaries, not every possible SGX fault. Never deliberately trigger a fault on a valuable device simply to populate it. Record the exact first error, boot ID, build ID, packet or shader identifier, context, capability gates, fence state, relevant register evidence and pixel oracle before interpreting a later cascade.

| Failure / signal | Stage, meaning or observation | Safe next action | Evidence status |
|---|---|---|---|
| GL shader compile/link failure | R135 first fixture used mismatched uniform profile; no issue reached GPU | Save shader and link log, check advertised limits and validated profile; do not inflate caps | Observed |
| EOPNOTSUPP (95); HRE_GLX_NATIVE_GATE | Unsupported transport, shader/varying or state, often before submission | Identify first gate; implement and test typed route; do not disguise as successful GPU draw | Observed R129/R135 |
| EINVAL (22); depthless_uniform_carrier | Gradient state/pressure exceeded qualified route | Preserve IR; lower temporaries with equivalence and physical oracle | Observed R133/R134 |
| publication_already_failed | Subsequent error after rejected scene | Diagnose very first failure, not every cascade | Observed |
| EACCES (13) | R138/R139 repeated typed copy refused after a render target was sampled as a texture | Instrument the precise ownership/backing guard; preserve isolation and do not bypass the check | R140: physical isolated reproduction passed; application qualification separate |
| EBUSY (16) | Resource or context in use; may be prior Xorg overlap | Keep ownership, inspect users and lifetimes; never force module detach | Observed |
| ENODATA (61) | Readback lacks qualified content, not proof of GPU fault | Audit initialization, retirement and buffer identity | Observed historical GLX |
| EGL_BAD_ALLOC (0x3003) / ENOMEM | Allocation or downstream synchronization problem | Preserve actual allocation size and context; release only known-idle references | Observed/guarded |
| EOWNERDEAD | Uncertain or poisoned ownership state | Retain references and refuse blind retry; isolate affected session | Observed/guarded |
| ESTALE | Stale generation or retirement/resource condition | Verify generation, buffer identity and expected clear; do not resurrect old mappings | Observed |
| Timeout / ETIMEDOUT | Qualified submission or wait did not finish; distinguish network/host timeout | Record issued/retired status; retain DMA-reachable buffers; keep timeout and safe recovery | Guarded; recovery coverage incomplete |
| MMU or address violation | Address/extent or memory access fault, not by itself physical device damage | Capture actual fault and ownership evidence; retain potentially accessible mappings, stop new work, use validated recovery | Guarded; physical fault coverage incomplete |
| GPU completion with wrong pixels | R131 altered pixels outside scissor despite retirement | Disable candidate; compare full pixels including untouched regions; R132/R133 used verified rectangular resolve | Observed |
| Web process crash / null IP | R126/R127 WebKit crash on preserved drawing path after otherwise correct GPU output | Preserve crash and symbols; do not infer GPU defect from user process fault | Observed; fix not qualified |
| Empty application / DNS failure | Browser blocked by network, compositor, or unsupported renderer | Verify DNS and first scene separately; no login needed | Observed |
| Disk space or transfer failure | External environment limitation, not GPU | Stop staging; preserve complete archives elsewhere; only verified inactive duplicates may be removed | Observed |
| Suspend / hibernate / reset | Memory retention and recovery sequencing | Retain stock recovery and validated state; establish regression proof before advertising support | Not fully qualified |

A rejected operation never counts as a physical success. A retired fence alone never proves pixel correctness or final presentation. Host and QEMU tests are evidence for serialization and guards, not proof of SGX execution.

## Diagnose backwards from the first missing guarantee

An empty window has several possible upstream causes. Check whether the consumer received a correctly identified buffer with valid layout and synchronization. If not, establish whether the renderer's target ever became visible. If it did not, identify whether a genuine native receipt was observed; then whether a valid command was issued at all. Only after narrowing that boundary should you change a shader, memory mapping, presentation path or producer. This prevents fixing a symptom by disabling the guard that identified it.

A sample-size or bounds error can arise before hardware. A requester-specific MMU fault arises after a device memory access attempt and may result from a bad relocation, insufficient mapping, stale cache/translation, wrong permission or an earlier malformed command. A raw fault register does not uniquely identify a root cause. Keep the original state and affected resources while determining which validity guarantee failed. Do not repeatedly resubmit uncertain work or lengthen a timeout merely to report fewer failures. A reused numerical handle or stale IRQ is potentially more dangerous than an explicit refusal because it may make the driver release memory owned by another job.
