# 2D-03 — Tests and physical qualification

~~~sh
sh vitrail-2d/beta-core/check.sh
~~~

The public-field test validates 8,192 copy records across object ownership/coordinate combinations, all traversal directions, byte spans and transactional rejections. The fill fixture validates 20 dimension/color pairs and malformed input, bounds and guards. Neither compares a physical GPU pixel.

Historical Mini 12 tests produced exact pixels in selected native copy/fill operations. This is prior evidence, not a new test of the published source. A new physical run must use a qualified backend, verified completion, known source patterns, exact destination and unchanged exterior. Desktop coexistence remains separate.
