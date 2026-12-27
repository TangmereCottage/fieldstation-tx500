# What each screen does

| View | What it does | Radio mode |
| --- | --- | --- |
| Station | Local operator profiles, audio routes, saved frequencies, verified CAT tuning and opt-in PSK Reporter uploads | Normal operation, CAT 9600 |
| DX Cluster | Displays live spots and local contact history; tuning and QSO drafts require explicit actions | Normal operation, CAT 9600 for tuning |
| FT8 / FT4 Digital | Live decode and waterfall, manual or automatic QSO sequencing, ADIF logging and simulation | Normal operation, CAT 9600 and audio interface |
| CW Station | Soundcard Morse keying with full ~10W power, live PWR/SWR telemetry, audio decoding, QSO assistant and logging | Normal operation, CAT 9600 and audio interface |
| Voice Keyer | Local voice messages, headphone preview, CQ repeat and microphone reply | Normal operation, CAT 9600 and audio interface |
| Logbook & Cloud | Local QSO records, ADIF import/export, callbook enrichment and configured cloud services | Offline for local records |
| Firmware Update | Select a reviewed official `.fw` file or download from the built-in Lab599 catalog; verify normal-mode CAT identity first, then enter the loader; checks the complete file hash and known target, blocks a mismatch with the CAT family or operator-declared radio model, transfers with a two-ACK handshake and TIOCOUTQ-paced streaming, and prevents system sleep during flash | CAT 9600 first, then bootloader — "The loader is waiting..." |
| Time Sync | Disciplines a continuous internal UTC clock from multi-source NTP, TLS/HTTPS fallback, calibrated holdover and robust FT8 timing consensus; sets the radio to local time or UTC and verifies read-back | Normal operation, CAT 9600 |
| Telemetry | Raw PC setting (10–100), TX/RX meter dots, voltage, frequency, mode and state; rolling averages for available readings; Demo Mode; offline Power Calibration with manual wattmeter observations and CSV/report export | Normal operation, CAT 9600 |
| Radio Screen | Real-time 256×128 LCD mirror via CAT; four display themes (Amber, Cool White / Daylight, Green phosphor, OLED); meter bars in the radio's own dots (Live CAT reads no spectrum; the panadapter is shown in Demo Mode); save screenshot to PNG or copy to clipboard; Demo Mode | Normal operation, CAT 9600 |
| CAT Studio | Verified live controls and band presets; named quick-launch CAT macros with safe command validation and read-back; full 1024-byte settings snapshots with model check and pre-restore backup; app-owned CAT protocol monitor with TX/RX/error filters and response timeline; the separate system console starts collapsed | Normal operation, CAT 9600 |
| Settings | Read, save, compare and restore 1024-byte `.set` backups; edit described fields and import/export their JSON representation; read-back comparison after every write | Normal operation, CAT 9600 |
| Memory | Read, edit, save, open and write 100 channels using the original 600-byte `.mem` format; built-in operating profiles (SOTA/POTA, FT8/JS8Call, Contest); CSV import/export; read-back comparison after every write; file editing without a connected radio | Normal operation, CAT 9600 |
| CAT Connection | Lists possible macOS serial ports and gives CAT setup and VCP troubleshooting guidance; radio identity is checked in CAT Studio | CAT adapter for live checks |
| Help | Offline illustrated guide to setup, operation, safety checks and troubleshooting | None |
| Documentation | Embedded Lab599 manuals, schematics and firmware download library | — |
| Feedback & Suggestion | Structured bug report and feature request form; auto-collects macOS version and hardware model (`sysctl hw.model`); generates a pre-filled GitHub issue URL or copies Markdown to clipboard | — |

For operating details, see the [Station](STATION.md), [DX Cluster](DX-CLUSTER.md), and [Voice Keyer](VOICE-KEYER.md) guides.

Only one radio operation runs at a time. Telemetry and Radio Screen stop automatically when switching to another view. CAT Studio, Settings and Memory have a cooperative Stop button; partial writes are reported explicitly. File editing and Demo Mode work without a connected radio. Unsaved memory banks are protected by replacement and exit prompts.

Settings backs up and restores the complete 1024-byte settings block. The origin of the named-field offset mapping is unknown, and this project has no documented validation from Lab599; preserve an unedited raw `.set` backup before editing or importing JSON. JSON is a description and edit format, not a full replacement for the binary backup. Memory exposes frequency, mode and preamplifier/attenuator. DIG uses the same stored code as USB. Writing memory replaces all 100 slots, including empty ones.

## Voice Keyer

The **Voice Keyer** sidebar panel records/imports local voice messages, previews them on a separate headphone output, sends one-shot replies, repeats CQ with adjustable receive gaps, and offers hold-to-talk microphone replies. It has exclusive radio ownership while open, verified CAT TX/RX transitions, cancellation of queued work, selected-device audio routing, and an explicit stop on radio changes or connection loss. [Setup, behavior and hardware validation limits](VOICE-KEYER.md).
