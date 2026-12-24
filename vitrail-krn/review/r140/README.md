# R140: retire idle CPU mappings before typed 2D operations

This is a **selected kernel source and host regression fixture**, not a standalone buildable DRM driver. No video source, firmware, or binary runtime is included. The original GPL-2.0-only license applies; see the repository's existing license and provenance records.

A resource that had been used as a sampled texture could retain its internal cached CPU virtual mapping after its native job retired. The following typed fill/copy refused that resource even when there were no live jobs, holds or leases. The R140 fix verifies the endpoint and backing are idle, checks for every remaining job reference, retires only that cached view, and still requires the no-cached-view invariant before 2D preparation. Pages, pins, ownership, MMU mappings, payload and UAPI are not changed.

## Selected source

- [Actual kernel include](remesa_render_stage_copy.inc) — matched R140 source. SHA-256: d2c3f1feebd943cc470ede65011b2d41c86b4afb9c6bedc82aac672f13c7bc3b.
- [One-file R140 patch](R140-retired-cached-vmap.patch) — applied to an exact R138/R139 kernel source, not to the legacy review fragments.
- [Host fixture](test-policy.c) and [extracted functions](candidate-extracted.inc) — exercise the admission path without issuing kernel or GPU work.

Run the host fixture locally:

```sh
cc -std=c11 -Wall -Wextra -O2 test-policy.c -o test-policy
./test-policy
```

Qualification: 43 tests passed in host, ASan/UBSan and i386/QEMU. The same change built for 5.10.240-antix.1-486-smp and 6.1.0-53-686-pae with exact expected symbol CRCs. The 6.1 build has not been loaded on the tester.

Physical isolated proof on the SGX535 in a Dell Inspiron Mini 12: two 1024x256 render target comparisons and one 4096-pixel sample comparison, 528,384 pixels total, no mismatch or exterior modification; three native 3D scenes, four GPU 2D copies, no CPU copy. The kernel explicitly reported retirement of the cached surface vmap. Native WebGL local regression also passed with 496 expected pixels and seven native submissions. No general application usability or OpenGL conformance is implied.

More background: [DDK](../../../vitrail_ddk/docs/README.md), [license](../../../LICENSES/GPL-2.0-only.txt).
