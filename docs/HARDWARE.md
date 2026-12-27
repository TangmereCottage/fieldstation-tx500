# Radios, cables and firmware files

Field Station is developed and tested on a TX-500MP with a Digirig Mobile, which carries both CAT and audio over one USB cable. The notes below on Lab599's own cables and on the firmware catalog come from the original project.

### Audio and CAT connections

The TX-500 uses separate connections for audio and CAT. In the tested Discovery setup, the official AD-508 runs directly from the 7-pin REM/DATA port to Mac USB-C. After an unplug/replug check, macOS enumerated that cable as a TTGK Technology `USB Audio` device with one input channel and two output channels. The stock blue CAT-USB adapter supplied with the radio connects to the separate 4-pin CAT port and appears as a serial device. This observation verifies one cable assembly, not the internal placement of its converter or every AD-508 hardware revision. A generic `USB Audio` device name does not identify the cable model; select and verify the actual audio routes before operating. Lab599's [product catalog](https://downloads.lab599.com/Lab599-Product-Catalog-2025-EN.pdf) lists AD-508 as a USB-C audio-data cable and AD-509 separately as a USB PnP audio interface.

| Model | Firmware catalog | BL20 Model ID |
| --- | --- | --- |
| TX-500 Discovery | v1.30.00, v1.29.06 | `0xc61ab4aa` |
| TX-500MP (Manpack) | v1.30.00, v1.30.00B27 HAM-Bands patch | `0x963bcdf4` |
| TX-500PRO (Tactical) | v1.29.05 | — |
| TX-500PRO ALTAI | v1.29.05 | — |

The updater accepts only firmware whose complete SHA-256 matches a reviewed official Lab599 release. It checks the BL20 model ID for Discovery and MP images and displays the reviewed firmware target. Before loader mode, it checks the normal-mode CAT `ID;` reply against the firmware family on the selected port; an absent or mismatched reply blocks transfer. Then the operator selects the exact model printed on the radio. PRO and ALTAI releases share Discovery's BL20 model ID, so their targets are distinguished by reviewed full-file hashes. CAT `ID500;` identifies only the TX-500 family, and the radio cannot be queried in bootloader mode. Manual selection and the earlier CAT result do not prove the hardware's exact model at transfer time.
