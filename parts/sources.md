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

### Power and reset (`design-power-and-reset`)

#### TI-LM2676
- **Document:** LM2676 SIMPLE SWITCHER Power Converter, High Efficiency, 3A, Step-Down Voltage Regulator (SNVS031N)
- **Revision:** N, June 2025
- **Stored at:** `parts/ti/LM2676/lm2676-SNVS031N.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/lm2676.pdf>, on 2026-12-18. The owner's copy in `/inbox/` is byte-identical (SHA-256 `2f3085e42097cc93be2afc041c6feea9fc1ea056239841dddd39607770bcffc5`).

#### TR-TSR3
- **Document:** Non-Isolated DC/DC Converter (POL), TSR 3 Series, 3 A, Traco Power
- **Revision:** October 8, 2026. It carries no revision number.
- **Stored at:** `parts/traco/TSR3/tsr3-2026-10-08.pdf`
- **Retrieved from:** <https://www.tracopower.com/sites/default/files/products/datasheets/tsr3_datasheet.pdf>, on 2026-12-18

#### MX-DS1813
- **Document:** DS1813 5V EconoReset with Pushbutton (Dallas Semiconductor, Maxim)
- **Revision:** REV 022306, 2006
- **Stored at:** `parts/maxim/DS1813/DS1813-REV022306.pdf`
- **Retrieved from:** saved by the owner from <https://www.analog.com/media/en/technical-documentation/data-sheets/DS1813.pdf>. analog.com doesn't answer automated requests.

#### TI-TL7705A
- **Document:** TL77xxA Supply-Voltage Supervisors (SLVS028K). It covers the TL7702A, TL7705A, TL7709A, TL7712A and TL7715A.
- **Revision:** K, September 2016
- **Stored at:** `parts/ti/TL7705A/tl7705a-SLVS028K.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/tl7705a.pdf>, on 2026-12-18

#### MC-MCP130
- **Document:** MCP120/130 Microcontroller Supervisory Circuit with Open Drain Output (DS11184D)
- **Revision:** D, 2001
- **Stored at:** `parts/microchip/MCP130/MCP120-130-DS11184D.pdf`
- **Retrieved from:** <https://ww1.microchip.com/downloads/en/DeviceDoc/11184d.pdf>, on 2026-12-18

#### TI-LM2678
- **Document:** LM2678 SIMPLE SWITCHER Power Converter, High Efficiency, 5A, Step-Down Voltage Regulator (SNVS029L)
- **Revision:** L, June 2025
- **Stored at:** `parts/ti/LM2678/lm2678-SNVS029L.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/lm2678.pdf>, on 2026-12-19
- **Pages:** printed pages 1–29 are PDF pages 1–29. The package option addendum, which gives the LM2678T-5.0/NOPB's status, is printed "Addendum-Page 1–3" on PDF pages 30–32 and is cited by PDF page.

#### TI-MAX232E
- **Document:** MAX232E Dual RS-232 Driver and Receiver With IEC61000-4-2 Protection (SLLS723D)
- **Revision:** D, February 2024. Package option addendum dated 5 December 2026.
- **Stored at:** `parts/ti/MAX232E/max232e-SLLS723D.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/max232e.pdf>, on 2026-12-19
- **Pages:** printed pages 1–15 are PDF pages 1–15. The package option addendum, which gives each order code's status, is printed "Addendum-Page 1–2" on PDF pages 16–17 and is cited as pp. 16–17.

#### TI-4416
- **Document:** TMS4416, SMJ4416 16,384-Word by 4-Bit Dynamic RAM, in Texas Instruments' *MOS Memory Data Book* (1984)
- **Revision:** August 1980, revised January 1984
- **Stored at:** `parts/ti/TMS4416/tms4416-1984-mos-memory-data-book-pp4-85-4-106.pdf`: the sheet's 22 pages only, extracted from the book's PDF pages 125–146. The whole book is 15 MB, SHA-256 `c36a2f30927a1b3c6e9df3bdfa7d895a970051e2a8baf6138f93431db65c3b89`.
- **Retrieved from:** <https://bitsavers.mirrorservice.org/components/ti/_dataBooks/1984_TI_MOS_Memory_Data_Book.pdf>, on 2026-12-19
- **Pages:** cited by the book's printed page, 4-85 to 4-106, which are the extract's PDF pages 1–22. The book is a scan with an OCR layer; read figures from page images.

#### BO-MFR
- **Document:** MF-R Series – PTC Resettable Fuses (Bourns)
- **Revision:** REV. AR, 09/26
- **Stored at:** `parts/bourns/MF-R/mf-r-REV-AR.pdf`
- **Retrieved from:** <https://www.bourns.com/docs/Product-Datasheets/mfr.pdf>, on 2026-12-19
- **Pages:** no page numbers are printed; cite PDF pages. The electrical table is p. 1, the thermal derating p. 4.

#### BO-MFRHT
- **Document:** MF-RHT Series – High Temperature PTC Resettable Fuses (Bourns)
- **Revision:** REV. X, 09/26
- **Stored at:** `parts/bourns/MF-RHT/mf-rht-REV-X.pdf`
- **Retrieved from:** <https://www.bourns.com/docs/Product-Datasheets/mfrht.pdf>, on 2026-12-19
- **Pages:** no page numbers are printed; cite PDF pages. The electrical table is p. 1, the thermal derating p. 2.

#### LF-RXEF
- **Document:** PPTC Datasheet, RXEF Series, Radial Leaded (Littelfuse PolySwitch)
- **Revision:** GD, 09/21/22
- **Stored at:** `parts/littelfuse/RXEF/rxef-GD-2022-09-21.pdf`
- **Retrieved from:** a distributor's mirror, <https://store.comet.bg/download-file.php?id=28452>, on 2026-12-19. littelfuse.com refuses automated requests, so a newer revision may exist.

#### LF-RUEF
- **Document:** PPTC Datasheet, RUEF Series, Radial Leaded (Littelfuse PolySwitch)
- **Revision:** GD, 07/16/21
- **Stored at:** `parts/littelfuse/RUEF/ruef-GD-2021-07-16.pdf`
- **Retrieved from:** a distributor's mirror (LCSC), <https://atta.szlcsc.com/upload/public/pdf/source/20230529/DA264F2BEEFC9E6B92C0F3F7D2F1D9D2.pdf>, on 2026-12-19. littelfuse.com refuses automated requests.

#### LF-RUSBF
- **Document:** PPTC Datasheet, RUSBF Series, Radial Leaded (Littelfuse PolySwitch)
- **Revision:** GD, 10/26/22
- **Stored at:** `parts/littelfuse/RUSBF/rusbf-GD-2022-10-26.pdf`
- **Retrieved from:** a distributor's mirror of Farnell's datasheet 1895856, <https://novapart.co/media/D/5/B/2E69750D05E9BB5D.pdf>, on 2026-12-19. littelfuse.com refuses automated requests.

#### PU-SPM2007
- **Document:** Power Inductors for National Semiconductor SIMPLE SWITCHER (Pulse; PE-5xxxx, LM259X-Lxx)
- **Revision:** SPM2007_47, 08/20
- **Stored at:** `parts/pulse/SPM2007/spm2007-47.pdf`
- **Retrieved from:** a mirror, <https://static.chipdip.ru/lib/439/DOC012439133.pdf>, on 2026-12-19. Pulse's own copy wasn't reachable.
- **Pages:** printed pages 1–4 are PDF pages 1–4. PDF page 5 is a distributor's cover.

#### BO-2100LL
- **Document:** 2100LL Series High Current Toroidal Inductors (Bourns)
- **Revision:** REV. 01/11
- **Stored at:** `parts/bourns/2100LL/2100LL-REV-01-11.pdf`
- **Retrieved from:** <https://www.bourns.com/docs/Product-Datasheets/2100LL_series.pdf>, on 2026-12-19
- **Pages:** cited by the catalog page printed on it: p. 23.3 is PDF page 1.

#### MU-1400
- **Document:** 1400 Series Radial Lead Inductors (Murata Power Solutions)
- **Revision:** KMP_1400C_E01
- **Stored at:** `parts/murata/1400/kmp-1400c-e01.pdf`
- **Retrieved from:** <https://pim.murata.com/asset/pim4/inductor/KMP_1400_PDF_INDUCTOR>, on 2026-12-19

#### WE-7447017
- **Document:** WE-FI Line Choke 7447017 (Würth Elektronik)
- **Revision:** 008.000, 2020-12-14
- **Stored at:** `parts/wurth/7447017/7447017-rev008.pdf`
- **Retrieved from:** <https://www.we-online.com/components/products/datasheet/7447017.pdf>, on 2026-12-19

#### NI-UPM
- **Document:** Aluminum Electrolytic Capacitors, UPM series (Nichicon)
- **Revision:** CAT.8100M
- **Stored at:** `parts/nichicon/UPM/e-upm-CAT8100M.pdf`
- **Retrieved from:** <https://www.nichicon.co.jp/english/series_items/catalog_pdf/e-upm.pdf>, on 2026-12-19
- **Pages:** no page numbers are printed; cite PDF pages. The series' specifications are p. 1, the 10 V ratings p. 3, the 35 V ratings p. 6.

#### VS-SB5xx
- **Document:** SB520 thru SB560 Schottky Barrier Rectifiers (Vishay General Semiconductor), document 88721
- **Revision:** 19-Oct-09
- **Stored at:** `parts/vishay/SB5xx/sb520-88721.pdf`
- **Retrieved from:** <https://www.vishay.com/docs/88721/sb520.pdf>, on 2026-12-19

#### SS-PJ002AH
- **Document:** PJ-002AH DC Power Jack (Same Sky)
- **Revision:** 09/12/2024
- **Stored at:** `parts/samesky/PJ-002AH/pj-002ah-2024-09-12.pdf`
- **Retrieved from:** <https://www.sameskydevices.com/product/resource/pj-002ah.pdf>, on 2026-12-19

#### SS-PJ102AH
- **Document:** PJ-102AH DC Power Jack (Same Sky)
- **Revision:** 09/12/2024
- **Stored at:** `parts/samesky/PJ-102AH/pj-102ah-2024-09-12.pdf`
- **Retrieved from:** <https://www.sameskydevices.com/product/resource/pj-102ah.pdf>, on 2026-12-19

#### SS-PJ002A
- **Document:** PJ-002A DC Power Jack (Same Sky)
- **Revision:** 03/11/2025
- **Stored at:** `parts/samesky/PJ-002A/pj-002a-2025-03-11.pdf`
- **Retrieved from:** <https://www.sameskydevices.com/product/resource/pj-002a.pdf>, on 2026-12-19

#### ES-100
- **Document:** 100 Series Toggle Switches (E-Switch)
- **Revision:** the sheet is dated 11.4.2025, and its drawings 2024
- **Stored at:** `parts/e-switch/100/100-series.pdf`
- **Retrieved from:** E-Switch's datasheet host, <https://configured-product-images.s3.amazonaws.com/Datasheets/100.pdf>, on 2026-12-19

#### WE-74276032
- **Document:** WE-WAFB Sleeve Choke 74276032 (Würth Elektronik)
- **Revision:** 004.000, 2024-12-27
- **Stored at:** `parts/wurth/74276032/74276032-rev004.pdf`
- **Retrieved from:** <https://www.we-online.com/components/products/datasheet/74276032.pdf>, on 2026-12-19

#### VS-TLL440
- **Document:** TLLG440x / TLLx440x Low Current LED in Ø 3 mm Tinted Diffused Package (Vishay Semiconductors), document 83029
- **Revision:** 2.7, 05-Jul-2022
- **Stored at:** `parts/vishay/TLLx440x/tllx440x-83029-rev2.7.pdf`
- **Retrieved from:** <https://www.vishay.com/docs/83029/tllx440x.pdf>, on 2026-12-19

#### AA-576802
- **Document:** 576802B00000G, a TO-220 plug-in heatsink with four spring clips: Aavid's product printout (Aavid is now Boyd)
- **Revision:** a web printout made in 2017, not a formal datasheet
- **Stored at:** `parts/boyd/576802B00000G/576802B00000G-aavid-printout-2017.pdf`
- **Retrieved from:** Farnell's copy, <https://www.farnell.com/datasheets/2552796.pdf>, on 2026-12-19. Boyd's site refuses automated requests.
