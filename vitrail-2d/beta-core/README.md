# Vitrail 2D — copy, fill and resource binding

Public field-based subset of the native 2D source: [packer](vitrail_twod.c),
[interface](vitrail_twod.h), [typed copy](vitrail_copy.h), and experimental
[copy](include/remesa/twod_copy_uapi.h) / [fill](include/remesa/twod_fill_uapi.h)
UAPI declarations. Historical alternate stream framing is omitted.
This is not an installable kernel module.

- [Data path and ownership](docs/01-command-path.md)
- [Command-field datasheet](docs/02-command-datasheet.md)
- [Tests and qualification](docs/03-tests.md)

~~~sh
sh vitrail-2d/beta-core/check.sh
~~~

The host script tests packed data, not a GPU, DRM or display session.
