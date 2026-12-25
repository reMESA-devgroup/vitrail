# Secondary upstream Mesa source constellation

The graph is stored compressed in `mesa-public.json.gz`, an exact lossless copy of the public documentation atlas. 70,462 nodes and 104,862 edges are lexical source relationships derived from upstream Mesa 25.2.0, not hardware execution or the private Vitrail source.

- Original JSON SHA-256: `fb5da96bec2f0e1d7ec931a34295b50f6367ac13b902466ba537552a3a91c3a6`
- Gzip SHA-256: `68d65188d0dc50b6411428e3de1c5a9a37f5d85ecefb49f2d66cfc19e1f07151`

Modern browsers can load the gzip data directly after the static site is built. For older browsers run `python tools/restore_atlas.py` from `vitrail_ddk` before building. The original data can also be independently regenerated from the official Mesa 25.2.0 archive using `tools/build_public_atlas.py` (the script verifies the upstream archive SHA-256).

See [Atlas](../../atlas.md).
