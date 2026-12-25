# SGX535 event and BIF status fields

This original MIT decoder accepts already captured, trusted snapshots of SGX
event status, secondary event status, BIF interrupt status and raw fault
register. It does not read or write MMIO; it never grants execution or
recovery permission.

Public reference: Linux v5.10, exact commit
2c85ebc57b3e1817b6ce1a6b703928e113a90442,
[psb_reg.h](https://github.com/torvalds/linux/blob/2c85ebc57b3e1817b6ce1a6b703928e113a90442/drivers/gpu/drm/gma500/psb_reg.h)
SHA-256 a340d4fb7bb9df2403eb196639d930b8c56463ddc7a3754d152e6ed7ab1daef7.
Intel/Imagination original header GPL-2.0-only; not bundled. The code
extracts public numerical facts without copying implementation bodies.

| Raw field | Interpretation |
| --- | --- |
| Event status bits 31,28,27,25,24,18,14,13,12,3,2,1,0 | Master event; TA DPM fault; 2D completion; ZLS OOM; TA memory free; pixel end; software event; TA finished; TA termination; threshold; global OOM; macrotile OOM; 3D memory free |
| Secondary bit 4 | BIF requester fault |
| BIF bits 1..9 | Cache, TA, VDM, 2D, PBE, TSP, ISP, USSE/PDS, host requester |
| BIF bit 14 | Historical PF_N_RW flag, polarity not inferred |
| BIF bits 0..13 | Fault field, including unnamed values |

A TA-finished event cannot prove color store; pixel-end does not
authenticate the file, buffer, submission or generation. Even coincident
completion and fault bits must not be counted as successful retirement.
Unknown raw bits are retained and are not treated as harmless status.
The caller must associate events with actual hardware ownership and a
verified completion path.

~~~sh
cc -std=c11 -Wall -Wextra -Werror -O2 vitrail_sgx535_event_fields.c test_event_fields.c -o test-event-fields
./test-event-fields
~~~

Optional direct public-header comparison: obtain the exact pinned source
header, confirm its SHA-256, place it in a directory of your choice and
compile with -I pointing to that directory.

~~~sh
cc -std=c11 -Wall -Wextra -Werror -I/path/to/public/header vitrail_sgx535_event_fields.c compare_public_header.c -o compare-public-header
./compare-public-header
~~~

Host tests and ASan/UBSan passed; all 13 event fields, nine requester
fields, and two additional flags were checked directly against the public
header. GPU and interrupt execution were not tested by this module.
