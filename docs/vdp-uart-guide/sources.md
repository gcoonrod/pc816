# Sources

The documents the guide cites, by key. Each is bundled under `datasheets/`, keeping its maker's folder. A citation gives the page **as printed on it**; where that differs from the PDF's page number, the entry says how to convert. Scanned documents without a text layer must be read as page images (for example `pdftoppm -f N -l N -png FILE out`), and the OCR in the others should be checked against the image for anything that matters.

The TMS9118 belongs to TI's TMS9918A family. Its programming model (registers, modes, tables, status) is the family's, documented in `TI-DM` and `TI-VPG`. Its electrical and timing figures are its own, in `TI-9118`, and differ from the TMS9918A's in places: the guide cites `TI-9118` for every timing figure.

## The VDP

### TI-9118
- **Document:** TMS9118/9128/9129 Data Manual, section 4 only (electrical specifications, 15 pages)
- **Revision:** undated; a distributor's scan
- **Bundled at:** `datasheets/ti/TMS9118/TMS9118-datasheetarchive.pdf`
- **Retrieved from:** <https://www.datasheetarchive.com/pdf/download/distributors/Datasheets-8/DSA-152650.pdf?h=1995979d7aa77e3d86ad25058433f136%3Af07e9ddb748e1c8baa%3A185f04909889e54f8f4a1a5554538923>
- **Pages:** printed page 4-n is PDF page n. No text layer: read the images.

### TI-DM
- **Document:** TMS9918A/TMS9928A/TMS9929A Video Display Processors Data Manual
- **Revision:** November 1982
- **Bundled at:** `datasheets/ti/TMS9918A/TMS9918A-28A-29A-data-manual-Nov82.pdf`
- **Retrieved from:** <http://www.bitsavers.org/components/ti/TMS9900/TMS9918A_TMS9928A_TMS9929A_Video_Display_Processors_Data_Manual_Nov82.pdf>
- **Pages:** printed page 2-n is PDF page 9 + n, and 3-n is PDF page 43 + n. OCR text layer.

### TI-VPG
- **Document:** Video Display Processors Programmer's Guide (SPPU004), written for the TMS9118/28/29
- **Revision:** 1984
- **Bundled at:** `datasheets/ti/SPPU004/ti-vdp-programmers-guide.pdf`
- **Retrieved from:** <https://map.grauw.nl/resources/video/ti-vdp-programmers-guide.pdf>
- **Pages:** printed page s-n is PDF page n plus 7 (section 1), 9 (2), 12 (3), 15 (4), 18 (5), 24 (6), 29 (7) or 36 (8). OCR text layer.

## The UART and RS-232

### TI-UART
- **Document:** TL16C550A Asynchronous Communications Element (SLLS057D)
- **Revision:** D, March 1996
- **Bundled at:** `datasheets/ti/TL16C550A/TL16C550A-SLLS057D.pdf`
- **Retrieved from:** <https://ipv4.pccomponents.com/datasheets/TI-TL16C550A.PDF>
- **Pages:** printed pages are the PDF's.

### TI-MAX232
- **Document:** MAX232x Dual EIA-232 Drivers/Receivers (SLLS047N)
- **Revision:** N, February 2024
- **Bundled at:** `datasheets/ti/MAX232/max232.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/max232.pdf>
- **Pages:** printed pages are the PDF's.

## The bus glue

### TI-HCT245
- **Document:** SN74HCT245 Octal Bus Transceivers With 3-State Outputs (SCLS020H)
- **Revision:** H, December 2022
- **Bundled at:** `datasheets/ti/SN74HCT245/sn74hct245.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74hct245.pdf>
- **Pages:** printed pages are the PDF's.

### TI-HCT00
- **Document:** SN74HCT00 Quadruple 2-Input NAND Gates (SCLS062F)
- **Revision:** F, October 2022
- **Bundled at:** `datasheets/ti/SN74HCT00/sn74hct00.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74hct00.pdf>
- **Pages:** printed pages are the PDF's.

### TI-HCT32
- **Document:** SN74HCT32 Quadruple 2-Input OR Gates (SCLS064G)
- **Revision:** G, October 2022
- **Bundled at:** `datasheets/ti/SN74HCT32/sn74hct32.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74hct32.pdf>
- **Pages:** printed pages are the PDF's.

### TI-HCT08
- **Document:** SN74HCT08 Quadruple 2-Input AND Gates (SCLS063G)
- **Revision:** G, August 2024
- **Bundled at:** `datasheets/ti/SN74HCT08/sn74hct08.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74hct08.pdf>
- **Pages:** printed pages are the PDF's.

### TI-HCT139
- **Document:** SN74HCT139 Dual 2-Line to 4-Line Decoders/Demultiplexers (SCLS066)
- **Revision:** August 2022. The bundled copy came through LCSC's listing (C1547110); TI's link gives the latest.
- **Bundled at:** `datasheets/ti/SN74HCT139/sn74hct139.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/sn74hct139.pdf>
- **Pages:** printed pages are the PDF's.

### TI-HCT14
- **Document:** CD74HCT14 High-Speed CMOS Logic Hex Schmitt-Triggered Inverter (SCHS402)
- **Revision:** June 2021
- **Bundled at:** `datasheets/ti/CD74HCT14/cd74hct14.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/cd74hct14.pdf>
- **Pages:** printed pages are the PDF's.

### TI-HCT123
- **Document:** CD54/74HC123, CD54/74HCT123 Dual Retriggerable Monostable Multivibrators with Reset (SCHS142F)
- **Revision:** F, October 2003
- **Bundled at:** `datasheets/ti/CD74HCT123/cd74hc123.pdf`
- **Retrieved from:** <https://www.ti.com/lit/ds/symlink/cd74hc123.pdf>
- **Pages:** printed pages are the PDF's.

## The keyboard

### IBM-CTL
- **Document:** IBM Personal System/2 Hardware Interface Technical Reference, Common Interfaces: "Keyboard and Auxiliary Device Controller"
- **Revision:** October 1990
- **Bundled at:** `datasheets/ibm/PS2/ibm_hitrc07.pdf`
- **Retrieved from:** <http://www.mcamafia.de/pdf/ibm_hitrc07.pdf>
- **Pages:** the PDF page is the printed page plus 4. No text layer. IBM calls a low line "inactive".

### IBM-KBD
- **Document:** the same reference's "Keyboards (101- and 102-Key)"
- **Revision:** October 1990
- **Bundled at:** `datasheets/ibm/PS2/ibm_hitrc11.pdf`
- **Retrieved from:** <http://www.mcamafia.de/pdf/ibm_hitrc11.pdf>
- **Pages:** the PDF page is the printed page plus 4. No text layer.

### MCHP-4809
- **Document:** ATmega4808/4809 Data Sheet (DS40002173A), the MCU that ran rev 2
- **Revision:** A, 2020
- **Bundled at:** `datasheets/microchip/ATmega4809/ATmega4808-4809-DS40002173.pdf`
- **Retrieved from:** <https://ww1.microchip.com/downloads/en/DeviceDoc/ATmega4808-4809-Data-Sheet-DS40002173A.pdf>
- **Pages:** printed pages are the PDF's.

## The terminal

### ECMA-48
- **Document:** ECMA-48, Control Functions for Coded Character Sets
- **Revision:** 5th edition, June 1991
- **Bundled at:** `datasheets/ecma/ECMA-48/ECMA-48_5th_edition_june_1991.pdf`
- **Retrieved from:** <https://ecma-international.org/wp-content/uploads/ECMA-48_5th_edition_june_1991.pdf>
- **Pages:** the printed page is the PDF page minus 14. Cited mostly by section.

### UNICODE-3
- **Document:** The Unicode Standard, Version 15.0, Chapter 3: Conformance
- **Revision:** 15.0, September 2022
- **Bundled at:** `datasheets/unicode/Unicode15.0.0-ch03.pdf`
- **Retrieved from:** <https://www.unicode.org/versions/Unicode15.0.0/ch03.pdf>
- **Pages:** the printed page is the PDF page plus 69.

## The 65C816

### WDC-816
- **Document:** W65C816S 8/16-bit Microprocessor Datasheet
- **Revision:** March 13, 2024
- **Bundled at:** `datasheets/wdc/W65C816S/w65c816s.pdf`
- **Retrieved from:** <https://www.westerndesigncenter.com/wdc/documentation/w65c816s.pdf>
- **Pages:** printed pages are the PDF's. Its DC and AC tables are both labelled Table 4-2; the guide cites them by page.
