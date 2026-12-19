# Sources

PC816's documents, specs and checks cite sources by key, in the form `[KEY p. N]`. This file defines every key PC816 adds.
- **Page numbers.** A citation gives the page **as printed on it**. Where the PDF's page numbers differ, the entry says how to convert.
- **Storage.** Each document is stored under `parts/<maker>/<part>/`.
- **Scans.** A scanned document with no text layer must be read as page images, for example `pdftoppm -f N -l N -png FILE out`.

## Keys from the VDP and UART guide

These are defined in the guide's [sources.md](../docs/vdp-uart-guide/sources.md), and bundled in its `datasheets/` folder. They aren't copied here. The guide is read-only reference.

| Key | Document | In the guide's `datasheets/` |
|---|---|---|
| WDC-816 | W65C816S 8/16-bit Microprocessor Datasheet | `wdc/W65C816S/w65c816s.pdf` |
| TI-UART | TL16C550A Asynchronous Communications Element (SLLS057D) | `ti/TL16C550A/TL16C550A-SLLS057D.pdf` |
| TI-9118 | TMS9118/9128/9129 Data Manual, section 4 | `ti/TMS9118/TMS9118-datasheetarchive.pdf` |
| TI-DM | TMS9918A/TMS9928A/TMS9929A Video Display Processors Data Manual | `ti/TMS9918A/TMS9918A-28A-29A-data-manual-Nov82.pdf` |
| TI-HCT245 | SN74HCT245 Octal Bus Transceivers (SCLS020H) | `ti/SN74HCT245/sn74hct245.pdf` |
| IBM-CTL | IBM PS/2 Hardware Interface Technical Reference: Keyboard and Auxiliary Device Controller | `ibm/PS2/ibm_hitrc07.pdf` |
| IBM-KBD | IBM PS/2 Hardware Interface Technical Reference: Keyboards (101- and 102-Key) | `ibm/PS2/ibm_hitrc11.pdf` |

Each document's page mapping is in the guide's entry for it.

Rule IDs such as `VDP-7`, `KBD-3` and `SET-3` are not source keys. They name rules in the guide's [rules.md](../docs/vdp-uart-guide/rules.md).

## PC816's own documents

Each entry follows the guide's form. Unless an entry says otherwise:
- the document has a text layer
- its printed page numbers are the PDF's

The logic is TI's parts throughout, because worst-case timing differs between makers. The bill of materials must name the same makers.

### The bus and memory

#### WDC-VIA
- **Document:** W65C22 (W65C22N and W65C22S) Versatile Interface Adapter (VIA) Datasheet
- **Revision:** September 13, 2010
- **Stored at:** `parts/wdc/W65C22/w65c22-2010-09-13.pdf`
- **Retrieved from:** <https://www.westerndesigncenter.com/wdc/documentation/w65c22.pdf>

#### AM-SRAM
- **Document:** AS6C4008 512K × 8 Bit Low Power CMOS SRAM
- **Revision:** v1.4, August 2009
- **Stored at:** `parts/alliance/AS6C4008/AS6C4008-v1.4-2009-08.pdf`
- **Retrieved from:** <https://www.alliancememory.com/products/as6c4008/>, which serves the PDF directly
- **Pages:** printed as "Page N of 14"

#### MC-FLASH
- **Document:** SST39SF010A / SST39SF020A / SST39SF040 Multi-Purpose Flash (DS20005022C)
- **Revision:** C, April 2016
- **Stored at:** `parts/microchip/SST39SF040/SST39SF010A-020A-040-DS20005022C.pdf`
- **Retrieved from:** <https://ww1.microchip.com/downloads/en/DeviceDoc/20005022C.pdf>

#### MC-22V10
- **Document:** ATF22V10C High-performance EE PLD (Atmel 0735)
- **Revision:** 0735U, July 2010
- **Stored at:** `parts/microchip/ATF22V10C/ATF22V10C-0735U.pdf`
- **Retrieved from:** <https://ww1.microchip.com/downloads/en/DeviceDoc/doc0735.pdf>

### The glue

#### TI-AC573
- **Document:** SN74AC573 Octal D-type Transparent Latches with 3-State Outputs (SCAS542H)
- **Revision:** H, February 2024
- **Stored at:** `parts/ti/SN74AC573/sn74ac573-SCAS542H.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74ac573.pdf>

#### TI-ABT573
- **Document:** SN54ABT573, SN74ABT573A Octal Transparent D-type Latches with 3-State Outputs (SCBS190F)
- **Revision:** F, September 2003
- **Stored at:** `parts/ti/SN74ABT573A/sn74abt573a-SCBS190F.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74abt573a.pdf>
- **Pages:** printed pages 1–6 are PDF pages 1–6. The package option addendum, which gives SN74ABT573AN's status, is PDF page 7 and is cited as p. 7.

#### TI-ACT245
- **Document:** SNx4ACT245 Octal Bus Transceivers With 3-State Outputs (SCAS452H)
- **Revision:** H, April 2024
- **Stored at:** `parts/ti/SN74ACT245/sn74act245-SCAS452H.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74act245.pdf>

#### TI-AC244
- **Document:** SNx4AC244 Octal Buffers or Drivers with 3-State Outputs (SCAS514H)
- **Revision:** H, March 2024
- **Stored at:** `parts/ti/SN74AC244/sn74ac244-SCAS514H.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74ac244.pdf>

#### TI-AC74
- **Document:** SNx4AC74 Dual Positive-Edge-Triggered D-Type Flip-Flops with Clear and Preset (SCAS521H)
- **Revision:** H, June 2025
- **Stored at:** `parts/ti/SN74AC74/sn74ac74-SCAS521H.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74ac74.pdf>

#### TI-HCT175
- **Document:** CD54/74HC175, CD54/74HCT175 High-Speed CMOS Logic Quad D-Type Flip-Flop with Reset (SCHS160C), acquired from Harris Semiconductor
- **Revision:** C, October 2003
- **Stored at:** `parts/ti/CD74HCT175/cd74hct175-SCHS160C.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/cd74hct175.pdf>

#### TI-ACT74
- **Document:** SNx4ACT74 Dual Positive-Edge-Triggered D-Type Flip-Flops (SCAS520J)
- **Revision:** J, April 2025
- **Stored at:** `parts/ti/SN74ACT74/sn74act74-SCAS520J.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74act74.pdf>
- **Pages:** printed pages 1–14 are PDF pages 1–14. The package option addendum, which gives SN74ACT74N's status, is printed "Addendum-Page 1" on PDF page 15 and is cited as p. 15.

#### TI-ACT244
- **Document:** SNx4ACT244 Octal Buffers and Drivers With 3-State Outputs (SCAS517G)
- **Revision:** G, March 2024
- **Stored at:** `parts/ti/SN74ACT244/sn74act244-SCAS517G.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74act244.pdf>
- **Pages:** printed pages 1–12 are PDF pages 1–12. The package option addendum, which gives SN74ACT244N's status, is printed "Addendum-Page 1" on PDF page 13 and is cited as p. 13.

#### TI-ACT573
- **Document:** SNx4ACT573 Octal D-Type Transparent Latches With 3-State Outputs (SCAS538G)
- **Revision:** G, March 2024
- **Stored at:** `parts/ti/SN74ACT573/sn74act573-SCAS538G.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74act573.pdf>
- **Pages:** printed pages 1–11 are PDF pages 1–11. The package option addendum, which gives SN74ACT573N's status, is printed "Addendum-Page 1" on PDF page 12 and is cited as p. 12.

### The clock

#### ECS-2100
- **Document:** ECS-2100X Series 8 Pin DIP Clock Oscillator, the current datasheet of the ECS-2100 half-size can. It is marked "Not Recommended for New Designs".
- **Revision:** none printed. The PDF was made on 6 February 2024.
- **Stored at:** `parts/ecs/ECS-2100/ecs-2100x-2024-02-06.pdf`
- **Retrieved from:** <https://ecsxtal.com/store/pdf/ecs-2100x.pdf>, linked as the datasheet from ECS's ECS-2100AX product pages
- **Pages:** no page numbers are printed. Cite the PDF page, p. 1 or p. 2.

#### CTS-MXO45
- **Document:** MXO45 & MXO45HS HCMOS/TTL Clock Oscillators (DOC# 008-0258-0). It covers the full-size DIP-14 MXO45 and the half-size DIP-8 MXO45HS.
- **Revision:** M, © 2017
- **Stored at:** `parts/cts/MXO45/MXO45_MXO45HS-008-0258-0-RevM.pdf`
- **Retrieved from:** <https://www.ctscorp.com/wp-content/uploads/MXO45_MXO45HS.pdf>, which redirects to <https://www.ctscorp.com/Files/DataSheets/Passives/FCP/Clock-Oscillators/clock-ocillators-MXO45_MXO45HS-datasheet.pdf>
- **Pages:** printed as "Page N of 5"

#### AB-ACH
- **Document:** ACH Series Half Size DIP Low Voltage 5.0V Crystal Clock Oscillator
- **Revision:** revised 15 November 2016
- **Stored at:** `parts/abracon/ACH/ACH-2016-11-15.pdf`
- **Retrieved from:** <https://abracon.com/Oscillators/ACH.pdf>. Abracon's product pages refuse automated requests, but the PDF is served directly.
- **Pages:** no page numbers are printed. Cite the PDF page, p. 1 or p. 2.

#### AB-ACO
- **Document:** ACO Full Size DIP Low Voltage 5.0V Crystal Clock Oscillator
- **Revision:** revised 20 January 2016
- **Stored at:** `parts/abracon/ACO/ACO-2016-01-20.pdf`
- **Retrieved from:** <https://abracon.com/Oscillators/ACO.pdf>
- **Pages:** no page numbers are printed. Cite the PDF page, p. 1 or p. 2.

### The RTC

#### NW-12887
- **Document:** Necroware's NW12887 RTC module: the README, the KiCad 5 schematic (`.sch`) and its symbol library (`.lib`)
- **Revision:** commit `ee16698d1ecc4f8c255e0d7b1bd81d3150a934d9`, 21 December 2021
- **Stored at:** `parts/necroware/NW12887/`, with each file named after the commit
- **Retrieved from:** <https://github.com/necroware/nw12887> at that commit
- **Licence:** GPL-3.0, the repository's licence. The files are kept unchanged.
- **Pages:** none. Cite a file and a pin, for example `[NW-12887 sch, pin 20]`. Reading the schematic:
  - U2 is the module's DIP-24 edge; U1 is the bq3285LD chip.
  - U2's pins 2, 3, 16, 20, 21 and 22 carry no-connect flags.

### Storage

#### CF-20
- **Document:** CF+ and CompactFlash Specification, Revision 2.0, CompactFlash Association
- **Revision:** 2.0, © 1998–2003
- **Stored at:** `parts/cfa/CF/CF+_and_CompactFlash_Specification_Rev2.0.pdf`
- **Retrieved from:** the Internet Archive's copy of <https://engineering.purdue.edu/ece477/Archive/2004/Spring/S04-Grp07/documentation/cfspc2_0_compact_flash.pdf>. The original link is dead. The CFA's later revisions, such as 4.1, are open only to members.
- **Pages:** printed page N is PDF page N + 12.

### The keyboard controller

#### USB-HUT
- **Document:** HID Usage Tables for Universal Serial Bus (USB)
- **Revision:** version 1.5
- **Stored at:** `parts/usb/HID/hut1_5.pdf`
- **Retrieved from:** <https://usb.org/sites/default/files/hut1_5.pdf>
- **Pages:** printed page N is PDF page N + 1.

#### USB-HID
- **Document:** Device Class Definition for Human Interface Devices (HID), Firmware Specification
- **Revision:** version 1.11, 27 June 2001
- **Stored at:** `parts/usb/HID/hid1_11.pdf`
- **Retrieved from:** <https://www.usb.org/sites/default/files/hid1_11.pdf>
- **Pages:** printed page N is PDF page N + 10.

### CPLDs (the CPLD spike, `research/2026-12-18-cpld-spike.md`)

#### MC-1504
- **Document:** ATF1504AS and ATF1504ASL High-performance Complex Programmable Logic Device (Atmel-0950P)
- **Revision:** 0950P, March 2014
- **Stored at:** `parts/microchip/ATF1504AS/ATF1504AS-0950P.pdf`
- **Retrieved from:** saved by the owner in `/inbox/`. It is byte-identical (SHA-1 `9f0d57750b23711a0b96b4ff6db882f6bb67eb3f`) to <https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-0950-CPLD-ATF1504AS(L)-Datasheet.pdf>, fetched on 2026-12-18.
- **Pages:** printed pages 1–30 are PDF pages 1–30. PDF page 31 is the unnumbered back cover.

#### MC-1508
- **Document:** ATF1508AS and ATF1508ASL High-performance Complex Programmable Logic Device (Atmel 0784)
- **Revision:** 0784P, July 2005. A later revision exists at <https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-0784-CPLD-ATF1508AS(L)-Datasheet.pdf>, but Microchip's file handler refused automated requests on 2026-12-18. Check the AC tables and ordering codes against it.
- **Stored at:** `parts/microchip/ATF1508AS/ATF1508AS-0784P.pdf`
- **Retrieved from:** <https://ww1.microchip.com/downloads/en/DeviceDoc/doc0784.pdf>, on 2026-12-18
- **Pages:** printed pages 1–30 are PDF pages 1–30. PDF page 31 is the unnumbered back cover.

#### MC-1502
- **Document:** ATF1502AS and ATF1502ASL High-performance Complex Programmable Logic Device (Atmel-0995L)
- **Revision:** 0995L, March 2014
- **Stored at:** `parts/microchip/ATF1502AS/ATF1502AS-0995L.pdf`
- **Retrieved from:** <https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-0995-CPLD-ATF1502AS(L)-Datasheet.pdf>, on 2026-12-18

### Added from the owner's downloads

#### MC-16V8B
- **Document:** ATF16V8B, ATF16V8BQ and ATF16V8BQL High-performance EE PLD (Atmel 0364)
- **Revision:** 0364K, July 2014
- **Stored at:** `parts/microchip/ATF16V8/ATF16V8B-0364K.pdf`
- **Retrieved from:** saved by the owner from microchip.com, which refuses automated downloads

#### MC-16V8C
- **Document:** ATF16V8C High Performance Electrically-Erasable PLD (Atmel 0425)
- **Revision:** 0425I, March 2014
- **Stored at:** `parts/microchip/ATF16V8/ATF16V8C-0425I.pdf`
- **Retrieved from:** saved by the owner from microchip.com

#### MX-RTC
- **Document:** DS12885/DS12887/DS12C887 Real-Time Clocks (19-5213). It covers the DS12885 chip and the DS12887 and DS12C887 modules.
- **Revision:** Rev 4, April 2010
- **Stored at:** `parts/maxim/DS12885/DS12885-DS12C887A-19-5213-Rev4.pdf`
- **Retrieved from:** saved by the owner from analog.com, which doesn't answer automated requests
