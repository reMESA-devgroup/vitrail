# Mesa provenance

This record covers source used for the reMESA Mesa integration, not firmware or hardware research references.

| Source used in the earlier implementation | Role |
| --- | --- |
| [Mesa 25.2.0](https://gitlab.freedesktop.org/mesa/mesa/-/tree/mesa-25.2.0) | Base tree for the experimental userspace build; its Mesa/Gallium infrastructure, NIR, EGL and GLX were used by the integration. |

No Mesa source or patches are present on `vitrail-ng` at this checkpoint. The table records the historical release baseline. It does not assert that every historical worktree matched that tag byte for byte. Include the exact baseline commit, upstream-relative path, local changes, and applicable file-level notices with any future import. Hardware investigation sources do not belong in this Mesa code inventory unless material from them is actually used in the implementation.
