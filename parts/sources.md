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
| TI-HCT14 | CD74HCT14 High-Speed CMOS Logic Hex Schmitt-Triggered Inverter (SCHS402) | `ti/CD74HCT14/cd74hct14.pdf` |
| MCHP-4809 | ATmega4808/4809 Data Sheet (DS40002173A) | `microchip/ATmega4809/ATmega4808-4809-DS40002173.pdf` |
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
- **Pages:** printed pages 1–29 are PDF pages 1–29. The package option addendum, which gives the LM2678T-5.0/NOPB's status, is printed "Addendum-Page 1–3" on PDF pages 30–32 and is cited by PDF page. The NDZ0007B package drawing, the TO-220 outline with its formed leads, is PDF page 38, also cited by PDF page.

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

### Board periphery (`design-board-periphery`)

Filed from the spike `research/2026-12-19-periphery-parts-spike.md`, which records each file's SHA-256. Parts the owner didn't choose are filed as alternates, because the spike cites them. Where no page number is printed, an entry says to cite the PDF page.

#### NC-182-113
- **Document:** 182-YYY-113RYY1, right-angle 0.318 in male economy D-sub (NorComp), the drawing for the DE-9 182-009-113R531
- **Revision:** Rev 16; the PDF was modified 2026-04-14
- **Stored at:** `parts/norcomp/182-113/182-yyy-113Ryy1-rev16.pdf`
- **Retrieved from:** <https://content.norcomp.net/rohspdfs/Connectors/18Y/182/182-yyy-113Ryy1.pdf>, on 2026-12-19
- **Pages:** a drawing of two sheets, cited as pp. 1 and 2

#### NC-182-213
- **Document:** 182-YYY-213RYY1, right-angle 0.318 in female economy D-sub (NorComp), the drawing for the DB-25 182-025-213R531
- **Revision:** Rev 18; the PDF was modified 2026-04-14
- **Stored at:** `parts/norcomp/182-213/182-yyy-213Ryy1-rev18.pdf`
- **Retrieved from:** <https://content.norcomp.net/rohspdfs/Connectors/18Y/182/182-yyy-213Ryy1.pdf>, on 2026-12-19
- **Pages:** a drawing of two sheets, cited as pp. 1 and 2

#### KY-KMDGX66
- **Document:** KMDGX-6S/6S-S4N stacked 6/6 mini-DIN, fully shielded (Kycon); not chosen
- **Revision:** B10, 04/25/19
- **Stored at:** `parts/kycon/KMDGX-6S-6S-S4N/KMDGX-6S-6S-S4N-revB10.pdf`
- **Retrieved from:** <https://www.kycon.com/Pub_Eng_Draw/KMDGX-6S-6S-S4N.pdf>, on 2026-12-19
- **Pages:** one unnumbered sheet, cited as p. 1

#### SS-MDSM
- **Document:** MD-SM Series Mini-DIN Connector (Same Sky), which covers the MD-60SM
- **Revision:** 1.09, 09/12/2024
- **Stored at:** `parts/samesky/MD-SM/md-sm-rev1.09.pdf`
- **Retrieved from:** <https://www.sameskydevices.com/product/resource/md-sm.pdf>, on 2026-12-19
- **Pages:** printed as "page N of 5"

#### SS-RCJ01
- **Document:** RCJ-01 Series RCA Jack (Same Sky), which covers the RCJ-014
- **Revision:** 1.06, 08/12/2026
- **Stored at:** `parts/samesky/RCJ-01/rcj-01-rev1.06.pdf`
- **Retrieved from:** <https://www.sameskydevices.com/product/resource/rcj-01.pdf>, on 2026-12-19
- **Pages:** printed as "page N of 3"

#### ED-395
- **Document:** 345/395 Series Card Edge Connectors, 0.100 in pitch, ordering guide and drawing (EDAC)
- **Revision:** none printed; the PDF was made 2020-08-31
- **Stored at:** `parts/edac/345-395/edac-345-395-ordering-guide.pdf`
- **Retrieved from:** <https://files.edac.net/edac/content/series/og/English/EDAC%20345%20395%20Series%20Card%20Edge%20Connectors%20English%20Ordering%20Guide.pdf>, on 2026-12-19
- **Pages:** no numbers are printed. Cite the PDF page, pp. 1–3.

#### SU-C10881
- **Document:** Sullins drawing C10881, Edgecard .100 CC LP, which covers the EBC22DRXH; not chosen
- **Revision:** P, 2/1/2024
- **Stored at:** `parts/sullins/EBC/C10881-revP.pdf`
- **Retrieved from:** <https://drawings-pdf.s3.amazonaws.com/C10881.pdf>, on 2026-12-19
- **Pages:** a drawing of three sheets, cited as pp. 1–3

#### SU-SBH11
- **Document:** Sullins catalog page, .100 in Shrouded (Box) Headers, SBH11 Series
- **Revision:** catalog page 122; the PDF was modified 2018-10-17
- **Stored at:** `parts/sullins/SBH11/sbh11-catalog-p122.pdf`
- **Retrieved from:** <https://s3.amazonaws.com/catalogspreads-pdf/PAGE122%20.100%20SBH11%20SERIES%20MALE%20BOX%20HDR%20ST%20RA%20SMT.pdf>, on 2026-12-19
- **Pages:** one page, printed as catalog p. 122 and cited as p. 122

#### SU-PREC
- **Document:** Sullins drawing 11635, Header Male .100 in Pitch, Straight, which covers the PREC003SAAN-RC
- **Revision:** B, 08/04/2011
- **Stored at:** `parts/sullins/PREC/prec-11635-revB.pdf`
- **Retrieved from:** DigiKey's copy, <https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/2585/z%20RzCzzzSzzN-RC%2C%20ST%2C11635-B.pdf>, on 2026-12-19
- **Pages:** one sheet, cited as p. 1

#### ES-PS1024
- **Document:** PS1024 Panel Mount Push Button Switches (E-Switch)
- **Revision:** none printed; the PDF was modified 2025-01-16
- **Stored at:** `parts/e-switch/PS1024/ps1024.pdf`
- **Retrieved from:** DigiKey's copy, <https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/6531/141_E_Switch_PS1024-1165682.pdf>, on 2026-12-19
- **Pages:** one unnumbered page, cited as p. 1

#### TE-EIS
- **Document:** Economy Interconnection Series (EIS) Connectors brochure (TE Connectivity)
- **Revision:** 1-1773972-5, 03/19
- **Stored at:** `parts/te/EIS/eis-brochure-1-1773972-5.pdf`
- **Retrieved from:** a distributor's mirror, <https://zoro.com/static/cms/enhanced_pdf/Waldom%20Electronics_ENGxxDSxx1xx1773972xx5xxEISxxConnectorsxxBrochurexx0319xxab15c7.pdf>, on 2026-12-19. te.com refused.
- **Pages:** printed pages 2–4 are PDF pages 2–4; page 1, the cover, is unnumbered

#### TE-EIHDR
- **Document:** AMP catalog 1242174, EI Series Post Headers (Board Applied), vertical 2.5 mm
- **Revision:** issued 6-98
- **Stored at:** `parts/te/EI-post-headers/amp-1242174-ei-post-headers-1998.pdf`
- **Retrieved from:** DigiKey's copy, <https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/2590/Post%20Headers%20%28Board%20Applied%29.pdf>, on 2026-12-19
- **Pages:** one page, printed as catalog p. 8 and cited as p. 8. A scan with no text layer: read it as an image.

#### 3M-3417
- **Document:** 3M .100 × .100 in Wiremount Socket for .050 in pitch cable, 3000 Series, which covers the 3417-7640 and names the 3435-0 keying plug
- **Revision:** TS-0718-04, September 17, 1999. A newer 3M copy exists but refused.
- **Stored at:** `parts/3m/3417/ts-0718-04-1999.pdf`
- **Retrieved from:** a mirror at CERN, <https://sy-dep-epc-lpc.web.cern.ch/components/datasheets/epc-lpc%20(converters)/3000%20series%20-%20Wiremont%20socket%20-%203M.pdf>, on 2026-12-19. 3M refused.
- **Pages:** two sheets, cited as pp. 1 and 2

#### 3M-3365
- **Document:** 3M Round Conductor Flat Cable, .050 in, 28 AWG stranded, PVC, 3365 Series
- **Revision:** TS-0080-15, December 12, 2006
- **Stored at:** `parts/3m/3365/ts-0080-15-2006.pdf`
- **Retrieved from:** Farnell's copy, <https://www.farnell.com/datasheets/190363.pdf>, on 2026-12-19. 3M refused. Sections 1.1 and 1.4 of the spike downloaded it separately; the two copies are byte-identical.
- **Pages:** sheets 1 and 2 are PDF pages 1 and 2; PDF page 3 is 3M's notice

#### SAM-HCSD
- **Document:** HCMD, HCMS, HCSD and HCSS series .100 in IDC sockets and cable assemblies (Samtec); not chosen
- **Revision:** F-226 WEB, 14MAY26
- **Stored at:** `parts/samtec/HCSD/hcsd-F-226-14may26.pdf`
- **Retrieved from:** <https://suddendocs.samtec.com/catalog_english/hcsd.pdf>, on 2026-12-19
- **Pages:** no numbers are printed. Cite the PDF page, pp. 1 and 2.

#### MESA-CFADPT
- **Document:** CFADPT-CS Compact Flash Adapter (Mesa Electronics)
- **Revision:** "8-05" (August 2005), in the footer
- **Stored at:** `parts/mesa/CFADPT-CS/cfadptcs-8-05.pdf`
- **Retrieved from:** <https://www.mesanet.com/pdf/diskcard/cfadptcsds.pdf>, linked as the datasheet from <https://www.mesanet.com/diskcardinfo.html>, on 2026-12-19
- **Pages:** no numbers are printed. Cite the PDF page, p. 1 or p. 2.

#### TI-LM386
- **Document:** LM386 Low Voltage Audio Power Amplifier (SNAS545D)
- **Revision:** D, May 2004, revised August 2023. The package addendum is dated 9-Nov-2025.
- **Stored at:** `parts/ti/LM386/lm386-SNAS545D.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/lm386.pdf>, on 2026-12-19
- **Pages:** printed pages 1–21 are PDF pages 1–21. The package option addendum, which gives LM386N-1/NOPB's status, is PDF page 22 and is cited as PDF p. 22. PDF pages 24–34 are unnumbered drawings.

#### TI-HCT125
- **Document:** SNx4HCT125 Quadruple Bus Buffer Gates With 3-State Outputs (SCLS069G)
- **Revision:** G, revised October 2022. The package addendum is dated 9-Nov-2025.
- **Stored at:** `parts/ti/SN74HCT125/sn74hct125-SCLS069G.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74hct125.pdf>, on 2026-12-19
- **Pages:** printed pages 1–10 are PDF pages 1–10. The package option addendum, which gives SN74HCT125N's status, is PDF page 11 and is cited as PDF p. 11. Its VOL row is printed at VCC = 5.5 V, likely a table error (the spike's section 1.3).

#### ON-2N4401
- **Document:** 2N4401 / MMBT4401 NPN General-Purpose Amplifier (onsemi, ex-Fairchild), which lists 2N4401BU, TA, TAR, TF and TFR
- **Revision:** MMBT4401/D, Rev. 2, September 2017
- **Stored at:** `parts/onsemi/2N4401/mmbt4401-d-rev2.pdf`
- **Retrieved from:** <https://www.onsemi.com/pdf/datasheet/mmbt4401-d.pdf>, on 2026-12-19
- **Pages:** printed page N is PDF page N + 1. PDF page 1 is onsemi's cover, and printed page 1, unnumbered, is PDF page 2.

#### ON-2N3904
- **Document:** 2N3904 NPN General-Purpose Amplifier (onsemi), which lists 2N3904BU, TA, TAR and TF; the alternate
- **Revision:** 2N3904/D, Rev. 3, October 2024
- **Stored at:** `parts/onsemi/2N3904/2n3904-d-rev3.pdf`
- **Retrieved from:** <https://www.onsemi.com/pdf/datasheet/2n3904-d.pdf>, on 2026-12-19

#### VS-1N4148
- **Document:** 1N4148 Small Signal Fast Switching Diodes (Vishay Semiconductors), document 81857
- **Revision:** 1.6, 07-Nov-2024
- **Stored at:** `parts/vishay/1N4148/1n4148-81857-rev1.6.pdf`
- **Retrieved from:** <https://www.vishay.com/docs/81857/1n4148.pdf>, on 2026-12-19

#### ON-1N4148
- **Document:** Small Signal Diode, 1N91x, 1N4x48, FDLL914, FDLL4x48 (onsemi); the alternate
- **Revision:** 1N914/D, Rev. 6, September 2024
- **Stored at:** `parts/onsemi/1N4148/1n914-d-rev6.pdf`
- **Retrieved from:** <https://www.onsemi.com/pdf/datasheet/1n914-d.pdf>, on 2026-12-19

#### SS-CMS40558N
- **Document:** CMS-40558N-L152 Speaker (Same Sky)
- **Revision:** 1.05, 02/26/2025
- **Stored at:** `parts/samesky/CMS-40558N-L152/cms-40558n-l152-rev1.05.pdf`
- **Retrieved from:** <https://www.sameskydevices.com/product/resource/cms-40558n-l152.pdf>, on 2026-12-19
- **Pages:** printed as "page N of 5"

#### PUI-AS04008PR
- **Document:** AS04008PR-WR-R Speaker (PUI Audio); the alternate
- **Revision:** C, 9/26/2013
- **Stored at:** `parts/pui/AS04008PR-WR-R/as04008pr-wr-r-revC.pdf`
- **Retrieved from:** <https://puiaudio.com/file/specs-AS04008PR-WR-R.pdf>, on 2026-12-19
- **Pages:** one sheet, printed "1/1" and cited as p. 1

#### BO-3386
- **Document:** 3386 3/8 in Square Trimpot Trimming Potentiometer (Bourns)
- **Revision:** REV. 12/26
- **Stored at:** `parts/bourns/3386/3386-rev12-26.pdf`
- **Retrieved from:** <https://www.bourns.com/docs/Product-Datasheets/3386.pdf>, on 2026-12-19
- **Pages:** no numbers are printed. Cite the PDF page, pp. 1–4.

#### BO-3362
- **Document:** 3362 1/4 in Square Trimpot Trimming Potentiometer (Bourns); the alternate
- **Revision:** REV. 03/25
- **Stored at:** `parts/bourns/3362/3362-rev03-25.pdf`
- **Retrieved from:** <https://www.bourns.com/docs/Product-Datasheets/3362.pdf>, on 2026-12-19
- **Pages:** no numbers are printed. Cite the PDF page, pp. 1–3.

#### IBM-PA
- **Document:** IBM Personal Computer *Technical Reference, Options and Adapters, Volume 2*: the "Printer Adapter" module
- **Revision:** Revised Edition, April 1984
- **Stored at:** `parts/ibm/OptionsAdapters/oa2-1984-printer-adapter.pdf`: pages 254–265 of the volume's PDF, extracted. The whole volume's SHA-256 is `b5bf24ea3e63082d5c637db8b08469c6d4929b4b9f6b7b24c7a211338b42a15f`.
- **Retrieved from:** bitsavers, <http://bitsavers.org/pdf/ibm/pc/cards/Technical_Reference_Options_and_Adapters_Volume_2_Apr84.pdf>, on 2026-12-19
- **Pages:** an extract of the volume's PDF pages 254–265, the module only. Printed page N is the extract's PDF page N + 2. A scan with an OCR layer; read tables and figures from page images.

#### IBM-ATSP
- **Document:** The same volume: the "Personal Computer AT Serial/Parallel Adapter" module, its parallel-port pages
- **Revision:** the module's pages are dated August 31, 1984
- **Stored at:** `parts/ibm/OptionsAdapters/oa2-1984-at-serial-parallel-pp20-25.pdf`: pages 517–522 of the volume's PDF, extracted. The whole volume's SHA-256 is `b5bf24ea3e63082d5c637db8b08469c6d4929b4b9f6b7b24c7a211338b42a15f`.
- **Retrieved from:** the same file as `IBM-PA`, on 2026-12-19
- **Pages:** an extract of the volume's PDF pages 517–522, which are the module's printed pages 20–25: printed page N is the extract's PDF page N − 19. A scan with an OCR layer.

#### IBM-GP
- **Document:** IBM Personal Computer *Technical Reference, Options and Adapters, Volume 1*: the "Graphics Printer" module, its interface pages
- **Revision:** Revised Edition, April 1984
- **Stored at:** `parts/ibm/OptionsAdapters/oa1-1984-graphics-printer-pp29-31.pdf`: pages 130–132 of the volume's PDF, extracted. The whole volume's SHA-256 is `21586244cfbab7cfa47f1c89b63e44c392af03c883eb693c6cd6680c82ccf98c`.
- **Retrieved from:** bitsavers, <http://bitsavers.org/pdf/ibm/pc/cards/Technical_Reference_Options_and_Adapters_Volume_1_Apr84.pdf>, on 2026-12-19
- **Pages:** an extract of the volume's PDF pages 130–132, which are the module's printed pages 29–31: printed page N is the extract's PDF page N − 28. A scan with an OCR layer.

#### T13-ATA6
- **Document:** Working Draft T13/1410D, AT Attachment with Packet Interface – 6 (ATA/ATAPI-6)
- **Revision:** Revision 3a, 14 December 2001. Revision 3b, the last draft, wasn't found.
- **Stored at:** `parts/t13/ATA6/ata-atapi-6-d1410r3a.pdf`
- **Retrieved from:** MIT's course mirror, <https://pdos.csail.mit.edu/6.828/2018/readings/hardware/ATA-d1410r3a.pdf>, on 2026-12-19
- **Pages:** printed page N is PDF page N + 14, checked at pp. 11–20 and 396–403. The front matter is numbered in roman numerals.

#### IN-ATX12V
- **Document:** ATX12V Power Supply Design Guide (Intel)
- **Revision:** Version 2.2, March 2005
- **Stored at:** `parts/intel/ATX12V/atx12v-psdg-2.2.pdf`
- **Retrieved from:** a mirror, <https://xDevs.com/doc/xDevs.com/Neutron/pdf/ATX12V_PSDG_2_2_public_br2.pdf>, on 2026-12-19

#### TE-171826
- **Document:** TE customer drawing C-171826, Post Header Assy (H), EI Series Connector: the right-angle header
- **Revision:** R4, 30 Mar 2023
- **Stored at:** `parts/te/171826/c-171826-R4.pdf`
- **Retrieved from:** TE's document server, <https://www.te.com/commerce/DocumentDelivery/DDEController?Action=srchrtrv&DocNm=171826&DocType=Customer+Drawing&DocLang=English>, on 2026-12-19, through a web-fetch tool, since te.com refused curl
- **Pages:** one sheet, cited as p. 1

#### TE-171822
- **Document:** TE customer drawing C-171822, Housing, AMP EI Series Connector
- **Revision:** L5, 20 Jan 2026
- **Stored at:** `parts/te/171822/c-171822-L5.pdf`
- **Retrieved from:** TE's document server, the same URL as `TE-171826` with `DocNm=171822`, on 2026-12-19, through a web-fetch tool
- **Pages:** one sheet, cited as p. 1

#### MC-SNAP
- **Document:** MPLAB Snap In-Circuit Debugger User's Guide (Microchip, DS50002787C)
- **Revision:** C, 2020
- **Stored at:** `parts/microchip/SNAP/snap-users-guide-DS50002787C.pdf`
- **Retrieved from:** <http://ww1.microchip.com/downloads/en/DeviceDoc/50002787C.pdf>, on 2026-12-19

#### MC-PK4
- **Document:** MPLAB PICkit 4 In-Circuit Debugger User's Guide (Microchip, DS50002751H)
- **Revision:** H, 2023; the copy is footed "Draft User Guide"
- **Stored at:** `parts/microchip/PICkit4/pickit4-users-guide-DS50002751H.pdf`
- **Retrieved from:** SparkFun's mirror, <https://cdn.sparkfun.com/assets/6/4/5/3/9/MPLAB-PICkit-4-In-Circuit-Debugger-Users-Guide-DS50002751.pdf>, on 2026-12-19. microchip.com refused.

#### MC-PK5
- **Document:** MPLAB PICkit 5 In-Circuit Debugger User's Guide (Microchip, DS-50003525B)
- **Revision:** B, 2024
- **Stored at:** `parts/microchip/PICkit5/pickit5-users-guide-DS50003525B.pdf`
- **Retrieved from:** <http://ww1.microchip.com/downloads/aemDocuments/documents/DEV/ProductDocuments/UserGuides/MPLAB-PICkit-5-In-Circuit-Debugger-Users-Guide-50003525.pdf>, on 2026-12-19

### The 5 A supply (`plan-5a-supply`)

Filed from the spike `research/2026-12-19-5a-supply-parts-spike.md`, which records each file's SHA-256. The alternates are filed too, because the spike cites them.

#### BY-BLC
- **Document:** *Board Level Cooling*, Boyd's catalogue of board-level heatsinks. Aavid and Thermalloy parts are now Boyd's.
- **Revision:** none printed. The PDF was created 2024-07-25 and modified 2024-10-16.
- **Stored at:** `parts/boyd/board-level-catalog/boyd-board-level-cooling-2024-10.pdf`
- **Retrieved from:** <https://info.boydcorp.com/hubfs/Thermal/Air-Cooling/Boyd-Board-Level-Heatsinks-Catalog.pdf>, on 2026-12-19
- **Pages:** printed pp. 4–12 are PDF pp. 5–13, and printed pp. 25–61 are PDF pp. 27–63. The 529702B02500G is on printed p. 56.

#### WV-647
- **Document:** 647 and 657 series board-level heatsinks, a catalogue spread (Wakefield-Vette)
- **Revision:** none printed. The PDF was modified 2020-08-18.
- **Stored at:** `parts/wakefield/647/647-657-catalog-2020-08.pdf`
- **Retrieved from:** <https://wakefieldthermal.com/content/data_sheets/647%20%281%29.pdf>, on 2026-12-19
- **Pages:** one PDF page holds printed p. 72 (left half, the 647) and p. 73 (right half)

#### OH-FR
- **Document:** F and R Series Heatsinks (Ohmite)
- **Revision:** none printed. The PDF is dated 2025-08-13.
- **Stored at:** `parts/ohmite/F-R/f-and-r-series-heatsinks-2025-08.pdf`
- **Retrieved from:** DigiKey's copy, <https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/7182/f-and-r-series-heatsinks.pdf>, on 2026-12-19. Ohmite's own link returned a 1-byte file.
- **Pages:** printed pp. 176–177 are PDF pp. 1–2

#### PJ-SBM1045
- **Document:** SBM1045VSS Low VF Schottky Rectifier (Panjit)
- **Revision:** REV.01, April 21, 2016
- **Stored at:** `parts/panjit/SBM1045VSS/sbm1045vss-rev01-2016-04-21.pdf`
- **Retrieved from:** <https://www.panjit.com.tw/upload/datasheet/SBM1045VSS.pdf>, on 2026-12-19
- **Pages:** printed "PAGE . 1–4"

#### PJ-SBM845
- **Document:** SBM845LSS Ultra Low VF Schottky Rectifier (Panjit)
- **Revision:** REV.01, May 4, 2016
- **Stored at:** `parts/panjit/SBM845LSS/sbm845lss-rev01-2016-05-04.pdf`
- **Retrieved from:** <https://www.panjit.com.tw/upload/datasheet/SBM845LSS.pdf>, on 2026-12-19
- **Pages:** printed "PAGE . 1–4"

#### ON-80SQ045N
- **Document:** 80SQ045N Axial Lead Rectifier, 80SQ045N/D (onsemi)
- **Revision:** Rev. 4, October 2024
- **Stored at:** `parts/onsemi/80SQ045N/80sq045n-d-rev4.pdf`
- **Retrieved from:** <https://www.onsemi.com/pdf/datasheet/80sq045n-d.pdf>, on 2026-12-19
- **Pages:** printed pp. 1–3 are PDF pp. 1–3. PDF p. 4 is the case outline and p. 5 the legal page.
