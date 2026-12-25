# Board comparison: Inspiron Mini 12 and VAIO P

<figure class="ddk-embed">
<iframe loading="lazy" title="Interactive board comparison and removable module" src="assets/boards/index.html?embedded=1"></iframe>
<figcaption>Interactive board comparison and removable module · <a href="assets/boards/index.html?embedded=1">Open standalone view</a></figcaption>
</figure>

[**Open the side-by-side interactive board maps**](assets/boards/index.html)

The diagrams are newly drawn **approximate module-location maps**, not a traced PCB, a schematic or a battery pinout. Device revisions, optional cards and cable routing differ. The representative Sony models are the 2010 VPCP11 series (VPCP11S1E/115KG public specifications); the exact tester's submodel and board revision have not been independently established.

The first embedded view is an original top-down reconstruction of the Mini 12 main PCB and removable processor/memory module. The silhouette includes the central mechanical opening, lower-left board extension, socket, distinct edge connectors, mounting holes and RTC cell with cable. The gold fingers, pads, passive packages and linework are decorative and intentionally not a measured contact count, pin map, copper routing or boardview. Select a numbered hotspot or component list entry to inspect evidence; open the removable module from its socket, zoom and pan across the drawing, hide hotspots for an unobstructed view, and toggle the separate functional flow panel. The zones derive from visible placement and official service information; the owner identifies the larger left package as Intel US15W (Poulsbo) and the smaller right package as Intel Atom. This identity is owner-reported, not an independent verification of the package markings. The SCH includes the integrated graphics, video, display and shared memory-controller domains. The Atom is the host CPU. Specific signal routing and connector contacts remain unverified. The Sony drawing remains a logical/approximate map, not an exact schematic. No commercial image, sticker, serial, MAC address or brand graphic is published.

## Model-level contrast

| Aspect | Dell Inspiron Mini 12 (1210 / PP40S, 2008) | Sony VAIO P VPCP11 (2010) |
| --- | --- | --- |
| Platform | Atom Z520/Z530 and US15W | US15W; VPCP11S1E example Z540 |
| Memory | 1 GB DDR2, on the combined processor/memory module | 2 GB onboard DDR2 in VPCP115KG |
| Display | 12.1-inch 1280×800 | 8-inch 1600×768 in VPCP115KG |
| Storage | Internal PATA hard drive, capacity varies | SSD options; a public VPCP11 teardown shows compact flex-storage assembly and daughterboard |
| Physical board | Separate system board and combined processor/memory module; separate USB, CRT, power and coin-cell connections | Main PCB plus auxiliary PCB assembly observed in one public teardown; exact revision affects routing |
| Power | Dell setup guide lists 19 V DC adapter output | Sony VPCP11 guide indicates 10.5 V external DC input; VGP-BPS23 standard pack and compatible optional BPL23 |
| Battery | Removable main pack + separate CR2032 clock battery | Removable rear pack; connector and latches visible in Sony manual |
| EC/BMS | General functional model only; exact PCB IC, pin assignments and bus routing unverified | Same limitation; no cross-device battery interchangeability assumed |

The Dell system board connector inventory is supported by the official service manual. The Sony component placement is illustrative and based on the publicly posted VPCP11 teardown by NFM, which describes a modified device: main PCB toward center-right, daughterboard toward center-left, compact flex-storage assembly at the left and wireless card to the right in that teardown orientation. Neither yields a verified boardview. No confidential Sony service documents, proprietary photos or electrical drawings are reproduced.

## Battery and management domains

The battery pack's cells and protection electronics provide power under approved pack/charger control. The logical paths from pack to charging/power-selection circuit and system power rails, and from battery identification/status to EC/ACPI and Linux, are generic descriptions. The schematics and connector pinout of these exact machines remain unverified. Do not assign any pin a polarity or a voltage based on this diagram, connect unlike packs, bypass protection or use an improvised charging circuit.

The main pack is not the clock/RTC coin cell. A reported battery presence or a charging icon does not prove current actually enters the cells, nor does an unknown value alone prove a defective battery. The device may expose battery status, capacity, voltage, energy and AC status through firmware and Linux's power supply class, independently of how the board is electrically wired.

Read-only software inspection, without accessing internal electrical contacts:

```sh
for ps in /sys/class/power_supply/*; do
  [ -d "$ps" ] || continue
  printf '\n%s\n' "${ps##*/}"
  for prop in type present online status capacity voltage_now current_now \
    charge_now charge_full charge_full_design energy_now energy_full energy_full_design; do
    [ ! -r "$ps/$prop" ] || printf '%s=%s\n' "$prop" "$(cat "$ps/$prop")"
  done
done
```

The Linux units are generally microvolts, microamps, microamp-hours or microwatt-hours, with capacity as a percentage; missing attributes should remain unknown. Sign convention and availability follow the specific driver. Do not interpret an EC's exposed battery reading as independently measured battery current.

## Sources and evidence

- [Dell Inspiron 1210 Service Manual, pp. 8–10 and 35](https://dl.dell.com/manuals/all-products/esuprt_laptop/esuprt_inspiron_laptop/inspiron-mini12_service%20manual_en-us.pdf): processor/memory module, connectors and coin cell.
- [Dell Inspiron Mini 12 Setup Guide](https://dl.dell.com/manuals/all-products/esuprt_laptop/esuprt_inspiron_laptop/inspiron-mini12_setup%20guide_en-us.pdf): physical product specifications and removable pack.
- [Sony VPCP115KG official specifications](https://www.sony.jp/products/overseas/contents/english/cp/vpcp115kg.html) and [VPCP11S1E specifications](https://www.sony.co.uk/electronics/support/laptop-pc-vpc-series/vpcp11s1e/specifications).
- [Sony VPCP11 user manual](https://contents.sony.jp/support/vaio/download/man/4193362011.pdf) and [pack installation/removal](https://www.sony.jp/support/vaio/products/manual/vpcp11/contents/01_har/02/01/01.html).
- [NFM's public VPCP11 teardown](https://hackaday.io/project/165134-vaio-palmtop-pc-msata-ssd-upgrade/): one modified unit, broad component grouping only.
- [Intel SCH datasheet](https://www.mouser.com/pdfdocs/82US15Wdatasheet.pdf): logical interfaces, not board-level traces.
- [Linux power_supply class documentation](https://docs.kernel.org/power/power_supply_class.html).

Return to [platform architecture](platform-poulsbo.md) or the [interactive hardware atlas](assets/hardware/index.html#board).
