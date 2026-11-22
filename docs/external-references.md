# Manufacturer reference documents

An index of the manufacturer data sheets and manuals that IncuTEC depends on:
which ones are stored in this folder, where they came from, and which are
still missing. Sources were checked in November 2026.

Data sheets remain the property of their manufacturers. Keeping a copy next
to the design protects against dead links, which matters most for the
temperature controller, whose documents are in Chinese and whose website has
changed address.

File names follow one pattern: manufacturer, product, kind of document, in
lower case with hyphens, and a language suffix (`-zh`, `-en`) where the
document is not in English or is a translation.

## CO₂ sensor (GSS ExplorIR-M)

| Document | File | Why it matters | Source |
| --- | --- | --- | --- |
| ExplorIR-M data sheet, revision 4.7 (April 2021) | [gss-explorir-m-co2-sensor-datasheet.pdf](SensorDatasheets/gss-explorir-m-co2-sensor-datasheet.pdf) | Pin drawing (page 5), supply and logic levels, the full command set, pressure compensation. The firmware and the wiring note are built on it. | [DigiKey copy](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/2512/ExplorIR-M%20Data%20Sheet%20Revision%204.7,%206%20April%202021.pdf); current revision on request from [GSS](https://www.gassensing.co.uk/request-data-sheet/?ds=ExplorIR-M) |

## Temperature controller (Chengdu Yexian TCM-M115 and UIM)

The manufacturer's site is now `oeshine.com`. All documents are on the
[technical documents page](https://oeshine.com/html/service/jishuwendang/) and
on the [TCM-M115 product page](https://oeshine.com/html/product/wenkongmokuai/biaozhunbanwenkongmokuai/24.html),
each behind a "本地下载" (local download) button. The PC software EasyHost is
on the [software page](https://oeshine.com/html/service/ruanjianxiazai/).
The Chinese originals below were downloaded in November 2026; the English
files that were already in this folder (`tcm-…-en.pdf`, `uim-…-en.pdf`) are
machine translations of earlier downloads.

| Document (Chinese title) | File | Why it matters |
| --- | --- | --- |
| TCM user manual, 77 pages (TCM 数字温控模块用户手册) | [tcm-user-manual-zh.pdf](tcm-user-manual-zh.pdf) | Terminals, every parameter and menu, protections. An English digest of the parts IncuTEC uses is in the [TCM-M115 quick reference](tcm-m115-quick-reference-en.md). |
| Standard TCM data sheet (标准版温控模块数据手册) | [tcm-standard-datasheet-zh.pdf](tcm-standard-datasheet-zh.pdf) | Ratings of the TCM-X107, TCM-M115 and TCM-M207, connector pin-outs, cooling requirements. |
| TCM-M115 engineering change notice, 21 February 2022 (工程变更通知) | [tcm-m115-engineering-change-notice-2022-02-zh.pdf](tcm-m115-engineering-change-notice-2022-02-zh.pdf) | Differences of hardware V8.10 from V8.0, including the rearranged menu. Explains why a newer controller does not match the manual. |
| Power supply selection (温控模块的电源选择) | [tcm-power-supply-selection-zh.pdf](tcm-power-supply-selection-zh.pdf) | The manufacturer's rules for choosing supply voltage and power. |
| RS-232 protocol, version 3.0 (数控RS232通讯协议) | [tcm-rs232-protocol-zh.pdf](tcm-rs232-protocol-zh.pdf) | Needed for logging or setting the controller from a computer or a microcontroller. |
| Example parser for the RS-232 protocol, C source | [tcm-rs232-protocol-parser-example.c](tcm-rs232-protocol-parser-example.c) | The manufacturer's `publiccmd.c`. Converted from GBK to UTF-8 so that the Chinese comments display correctly; otherwise unchanged. |

## Thermoelectric assembly (Laird SAA-170-24-22)

| Document | File | Why it matters | Source |
| --- | --- | --- | --- |
| Data sheet, 2019 edition | [laird-saa-170-24-22-tec-datasheet-2019.pdf](laird-saa-170-24-22-tec-datasheet-2019.pdf) | States what the 2022 edition omits: fan currents (0.2 A inner, 0.5 A outer), fuse and supply-ripple requirements, mounting notes. | [onlinecomponents.com copy](https://media.onlinecomponents.com/productfiles/mf-lai/saa-170-24-22-datasheet.pdf) |
| Data sheet, 2022 edition | [laird-saa-170-24-22-tec-datasheet.pdf](laird-saa-170-24-22-tec-datasheet.pdf) | Performance curves and the terminal block assignment. | Laird Thermal Systems |
| Incubator application note, 2020 | [laird-incubator-heating-cooling-application-note-2020.pdf](laird-incubator-heating-cooling-application-note-2020.pdf) | Background on heating and cooling incubator chambers, including the fan advice used in the temperature note. | Laird Thermal Systems |

## Power supplies

| Document | File | Why it matters | Source |
| --- | --- | --- | --- |
| HDPLEX 250 W GaN ATX supply, product page saved as PDF | [hdplex-250w-gan-atx-psu-product-page.pdf](hdplex-250w-gan-atx-psu-product-page.pdf) | The supply in the controller box. Shows the rails (+12 V 20 A, +5 V 10 A, +3.3 V 10 A, no 24 V) and the connector pin-out. | [Product page](https://hdplex.com/hdplex-fanless-250w-gan-aio-atx-psu.html) |
| Mean Well LRS-200 series specification | [meanwell-lrs-200-power-supply-datasheet.pdf](meanwell-lrs-200-power-supply-datasheet.pdf) | The 24 V supply for the temperature controller (LRS-200-24). | [LRS-200-SPEC (PDF)](https://www.meanwell.com/Upload/PDF/LRS-200/LRS-200-SPEC.PDF) |

## Still to add

| Document | Why it matters | Source | Save as |
| --- | --- | --- | --- |
| UIM parameter list, Chinese–English (显示模块UIM参数中英对照), xlsx, 25 KB | Resolves the menu names that differ between the manual and the display. | oeshine technical documents page | `uim-parameter-list-zh-en.xlsx` |
| TCM application note 9, measuring on the module (应用笔记9) | Precautions when measuring output voltage and current. | oeshine technical documents page | `tcm-application-note-9-measurement-zh.pdf` |
| English translation of the TCM user manual | The quick reference covers only part of it. | Machine translation of `tcm-user-manual-zh.pdf` | `tcm-user-manual-en.pdf` |
| GSS application note AN001, pressure compensation | Background for the pressure correction in the firmware. | [AN001 (PDF)](https://sstsensing.com/wp-content/uploads/2025/06/AN001-Pressure-Compensating-of-a-CO2-Sensor.pdf) | `SensorDatasheets/gss-an001-pressure-compensation.pdf` |
| GSS application note AN002, zeroing | How to zero or adjust the sensor against fresh air or a known gas. | [AN002 (online viewer)](https://pdf.directindustry.com/pdf/gas-sensing-solutions-gss/zeroing-co2-sensor/181171-963443.html) | `SensorDatasheets/gss-an002-zeroing.pdf` |
| GSS application note AN008, condensation | The incubator is humid; this covers what condensation does to the sensor and how to limit it. | [AN008 (online viewer)](https://pdf.directindustry.com/pdf/gas-sensing-solutions-gss/reducing-impact-condensation-co2-sensors/181171-963449.html) | `SensorDatasheets/gss-an008-condensation.pdf` |
| Data sheets of the microcontroller board, the Grove base shield, the relay module and the gas valve | These parts are not recorded in the repository. | Once the models are identified | — |
