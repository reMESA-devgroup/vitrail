# Security policy

Vitrail is experimental. No public snapshot is currently designated a supported stable security release.

Kernel memory ownership, MMU mappings, cross-client isolation, command validation, DMA retirement, fence error propagation and recovery are security boundaries.

If you discover a suspected vulnerability, use GitHub private vulnerability reporting if it is enabled for this repository, or contact the repository maintainers privately. If neither private route is available, open a brief issue requesting a private contact method without posting exploitable details.

Please include the affected device, kernel and driver revision, exact reproduction conditions, observed failure and potential impact. Use a minimal non-destructive reproduction. Do not post credentials, arbitrary memory dumps, proprietary firmware, or unrelated user data.

I will distinguish ordinary unsupported rendering from security-relevant failures. A fault or timeout does not prove a vulnerability, and a successful test is not a security certification. Do not use this development snapshot on a machine that cannot tolerate loss of the experimental graphics session.
