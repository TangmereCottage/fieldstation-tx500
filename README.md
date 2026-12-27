# Field Station

Station software for the Lab599 TX-500 and TX-500MP on the Mac: plug in the radio, start the app, and operate. FT8 and FT4, CW, voice, live audio, SSTV and Winlink email share one connection to the radio, alongside a logbook, DX Cluster, live telemetry, time sync, CAT tools and firmware updates.

Field Station is an independent continuation of [Lab599 Utility](https://github.com/fact0real/Lab599-Utility) by EP2AES (factoreal), under the same GNU GPL version 3. His work is the foundation for everything here, and most of the code is still his.

> **The rename is in progress.** The app is still built as `Lab599 Utility.app`, and this repository is still called `Lab599-Utility`. Both will change to the new name; until then the instructions below use the names as they are today.

## What is different here

The work in this project goes into reliability. The connection to the radio and to its sound device recovers by itself after a cable is pulled, a sound chip fails to start or the Mac's audio system restarts, and when something is wrong the app says what, in plain words. One shared audio input and one shared serial connection replace the separate ones each screen used to open, so that screens no longer take the radio away from one another.

Fixes that seemed useful to everyone were offered to the original project as pull requests in December 2026. This project takes in the original's new releases where they help, and otherwise goes its own way. It is not an official Lab599 product and not the original author's: problems with Field Station should be reported here, not to him.

## Build it yourself (recommended)

The best way to get this app is to download the source and build it on your own Mac. It takes a few minutes and one command. It also means you can look at the code before you run it: this app keys a transmitter, listens to a sound device and talks to the network, so you shouldn't have to take a prebuilt binary on trust.

The only tools needed are Apple's free Command Line Tools (compiler, `git`, `codesign`). Many Macs already have them, and macOS installs them on request; the full Xcode app is not required.

```sh
xcode-select --install     # only if the tools are missing; it says so if they are already installed
git clone https://github.com/TangmereCottage/Lab599-Utility.git
cd Lab599-Utility
sh build-utility.sh        # compiles the app and installs it into /Applications
```

If you want to check what the app does before building, the code is plain Objective-C in `Sources/` and `Headers/`. Two quick starting points: `grep -rhoE "https?://[^\"' )]+" Sources | sort -u` lists every web address the app can contact, and the [Network and privacy](#network-and-privacy) section below says what each connection is for. See [Build and tests](#build-and-tests) for build options, code signing and the test suite.

Prebuilt downloads are not offered here. The original project publishes its own, which do not contain the changes made in this one; its download instructions and release notes up to v2.304, on which this project is based, are kept in [docs/UPSTREAM-RELEASE-HISTORY.md](docs/UPSTREAM-RELEASE-HISTORY.md).

## Supported Hardware

### Audio and CAT connections

The TX-500 uses separate connections for audio and CAT. In the tested Discovery setup, the official AD-508 runs directly from the 7-pin REM/DATA port to Mac USB-C. After an unplug/replug check, macOS enumerated that cable as a TTGK Technology `USB Audio` device with one input channel and two output channels. The stock blue CAT-USB adapter supplied with the radio connects to the separate 4-pin CAT port and appears as a serial device. This observation verifies one cable assembly, not the internal placement of its converter or every AD-508 hardware revision. A generic `USB Audio` device name does not identify the cable model; select and verify the actual audio routes before operating. Lab599's [product catalog](https://downloads.lab599.com/Lab599-Product-Catalog-2025-EN.pdf) lists AD-508 as a USB-C audio-data cable and AD-509 separately as a USB PnP audio interface.

| Model | Firmware catalog | BL20 Model ID |
| --- | --- | --- |
| TX-500 Discovery | v1.30.00, v1.29.06 | `0xc61ab4aa` |
| TX-500MP (Manpack) | v1.30.00, v1.30.00B27 HAM-Bands patch | `0x963bcdf4` |
| TX-500PRO (Tactical) | v1.29.05 | — |
| TX-500PRO ALTAI | v1.29.05 | — |

The updater accepts only firmware whose complete SHA-256 matches a reviewed official Lab599 release. It checks the BL20 model ID for Discovery and MP images and displays the reviewed firmware target. Before loader mode, it checks the normal-mode CAT `ID;` reply against the firmware family on the selected port; an absent or mismatched reply blocks transfer. Then the operator selects the exact model printed on the radio. PRO and ALTAI releases share Discovery's BL20 model ID, so their targets are distinguished by reviewed full-file hashes. CAT `ID500;` identifies only the TX-500 family, and the radio cannot be queried in bootloader mode. Manual selection and the earlier CAT result do not prove the hardware's exact model at transfer time.

## Functions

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

## Network and privacy

PSK Reporter submissions are opt-in. DX Cluster connects only when you select **Connect**; it uses unencrypted public Telnet/TCP nodes and sends a callsign for login, so do not use a password-protected node. Cloud integrations require their own configuration, and credentials are stored in macOS Keychain. Simulation and Demo modes let you explore supported views without transmitting RF.

The app does not read cloud credentials just to open its main window or the Station preferences. It reads cloud Keychain items when you open Logbook, open Cloud & Logbook Accounts, or use a cloud service. The locally signed release may still prompt for access to individual saved items, especially after replacing the app with a new build; macOS controls those prompts. No Keychain access checks are disabled to suppress them.

## Application updates

**In this project, leave automatic update checks off.** The updater described below is the original project's and still looks at its server. An update from there would replace this app with the original, without the changes made here. Checks are off unless you turn them on. The updater will be removed when the rename is done.

Use the Settings → Application Updates → **Check for App Updates…**, under **Settings → Application Updates…** for manual, six-hourly, daily or weekly checks. Automatic checks are
optional and off initially; installation always needs an explicit decision and
an idle radio. Signed feeds and archives are required. This updates the Mac
application, not radio firmware. The first upgrade from 2.285 is manual.
The signed product-server feed delivers reviewed releases; v2.291 establishes
the updater for users upgrading manually from v2.285.
See [application update setup and release procedure](docs/APP-UPDATES.md).

## Use

Open **Lab599 Utility.app**, connect the CAT-USB cable and choose the serial port from the port menu. Tap **Refresh** if the port does not appear. Close other applications using the same port.

- **Firmware Update** — select a reviewed firmware file matching your model. Turn the radio on normally with CAT protocol **LAB599** at 9600 baud, select its port and click **Verify Radio (CAT)**. After a valid ID is shown, power off and enter loader mode according to your model's manual until the display shows *"The loader is waiting..."*. Within ten minutes, click **Update Firmware**, select the model printed on the radio in the confirmation dialog, and keep power and cable connected until completion. New or custom firmware must be reviewed and added to the app's hash list before it can be flashed.
- **Station, DX Cluster tuning, digital/CW/voice operation, Time Sync, CAT Studio, Settings, Memory, Telemetry, Radio Screen** — turn the radio on normally; set its CAT Protocol menu to **LAB599** at 9600 baud. Menu numbering varies by model and firmware. Digital/CW/voice features also need a suitable audio route.
- **Telemetry / Radio Screen Demo Mode** — enable Demo Mode in either panel to explore the UI without a connected radio.

Read and save the current settings/memory before restoring another bank. File-size checks cannot identify which radio model or firmware version created an untagged backup. A failed or interrupted write can leave the radio in a partially changed state; success is reported only after the implemented read-back checks complete.

### FT8 time discipline

Lab599 Utility does not step the macOS system clock. FT8/FT4 slot scheduling and the radio Time Sync command use a process-local UTC clock anchored to `mach_continuous_time`. Its two-state phase/frequency filter learns oscillator error from independent network sources, persists the calibration for offline holdover, and slews corrections while FT8 monitoring is active.

If UDP NTP is blocked, three TLS-authenticated HTTP Date sources provide a lower-precision fallback with an explicit uncertainty. CRC-valid FT8 decodes then refine offline time after at least eight independent callsigns across three slots. Per-callsign baselines are scoped to the selected audio-device UID, one station gets one vote per slot, and a weighted median, MAD rejection and Huber reweighting prevent a mistimed transmitter from moving the clock. Real transmission is blocked whenever estimated UTC uncertainty exceeds one second; receive and decode remain available for recovery.

## Winlink email over radio (VARA modem and Pat)

The **Winlink / VARA** page sends and receives Winlink email through the radio from one window. It uses two separate open-source programs that are **not part of this repository and not included in the app**; each operator obtains them and builds the app locally:

1. **A VARA-compatible modem: [xara](https://github.com/x0rro/xara).** Clone it next to this repository (so that `../xara` exists) and install Rust (`cargo`). `sh build-utility.sh` then builds xara's library and copies it into your local app. Without it the app still builds, and the page reports that the modem is not built in.
2. **A Winlink mail program: [Pat](https://getpat.io).** Install it normally; the app looks for `pat` in `/usr/local/bin` and `/opt/homebrew/bin`.
3. **Build the utility** with `sh build-utility.sh`.

Then open the **Winlink / VARA** page, enter your callsign, choose the radio's audio input and output, tick the licence box and press **Start Modem and Mail**. The app starts the modem and Pat, and stops both when you press Stop, leave the page or quit. Nothing starts when the app launches, and nothing transmits until you start a connection from the **Mailbox** tab. **Mail Only (No Radio)** runs Pat alone for reading, writing and internet (telnet) sessions.

- The modem and Pat tune and key the radio only through the app's own CAT connection, so no second program opens the serial port. Keying is refused unless the radio is in **DIG**, and the app ends any transmission longer than 35 s.
- Pat runs with its own settings and mailbox in `~/Library/Application Support/Lab599 Utility/pat`; an existing Pat setup is not touched. Enter your Winlink password in Pat's own settings in the Mailbox tab.
- All ports listen on this Mac only: VARA command/data 8300/8301, KISS 8100, the modem's display 8073, Pat's pages 8075.
- An app built with xara contains xara's compiled library. Build it for yourself; do not pass the built app on.

**Other modems.** The original VARA (Windows, under Wine or CrossOver) and other programs are not started by the app. They can still share the radio through **File > Allow Rig Control from Other Apps**, which offers a Hamlib `rigctld`-compatible endpoint on `127.0.0.1:4532` (frequency, mode and PTT) while the Station, Logbook, DX Cluster or Winlink page is open.

**Status.** The rig-control endpoint has been checked against a TX-500 for reads. Starting the modem and Pat, and every on-air path, have been tested only against a simulated radio so far.

## Build and tests

With Apple Command Line Tools or Xcode installed, build without replacing the installed app:

```sh
sh build-utility.sh --build-only
```

The output is `Lab599 Utility.app`, a universal `arm64`/`x86_64` bundle. `--build-only` increments the source version and build number. To rebuild the current source version without changing either number, use `sh build-utility.sh --build-current`. Running `sh build-utility.sh` with no option also keeps both numbers, then builds and installs the app into `/Applications`; `sh build-utility.sh --bump` does the same after incrementing them.

Local builds are signed ad hoc unless the login keychain holds a code-signing identity named `Lab599 Local Signing` (or the name given in `LAB599_SIGN_IDENTITY`). With such an identity, for example a self-signed certificate made in Keychain Access, macOS keeps the app's Microphone and Keychain permissions from one build to the next.

```sh
sh build-utility.sh --test-only
```

Tests use pseudo-terminals only. The firmware suite looks for `mtrx1.30.00.fw` in this directory or its parent; that manufacturer file is not redistributed in the release ZIP. See [the build guide](UPDATER-README.md) for release packaging and the optional real-audio test.

For v2.263, the full local suite, 60 real FT8 recordings under AddressSanitizer/UndefinedBehaviorSanitizer, and Xcode Release build and static analysis completed successfully. These checks did not access a physical radio or transmit on air.

The Xcode project is `Lab599-Utility.xcodeproj`; its target and scheme are **Lab599 Utility**.

## Validation

The [2.0 validation record](validation/RELEASE-2.0.md) documents simulated serial tests, build checks and their limits. Current source and tests are available in this repository. The [protocol scope and validation limits](docs/PROTOCOL-SCOPE.md) separate documented commands from features that still need manufacturer or hardware confirmation. Manufacturer executables and firmware files are not distributed in the current checkout or release package. Historical Git commits and tag archives have separate limitations described below.

### Historical source archives

The 15 release tags published through `2.273` still contain older review documents in their automatically generated source archives; tag `1.2` contains one, the others contain several. The tags have not been rewritten to remove them. GitHub may also retain objects from before the current cleanup commit, even when they are no longer on `main`. Removing those hosted objects is a matter for GitHub Support; the current checkout cannot guarantee their deletion. The release assets are separate app ZIPs.

**Physical-radio result:** EP2AES used the macOS updater on his own TX-500 Discovery to update its firmware from 1.26.10 to 1.30.00. The transfer took about 20 seconds, and the radio restarted on 1.30.00. This is one successful real-radio update; it is separate from the v2.263 automated test run described above, which did not access a physical radio. Compatibility across other hardware revisions, firmware versions, USB adapters and radio models remains unconfirmed. Test firmware updates and transmit control carefully on the target hardware before relying on them. Settings acknowledgement contents and some reply framing remain undocumented. Memory modem-control signals cannot be verified with pseudo-terminals.

## Branding and release status

This is an independent community project, not an official Lab599 application. The project owner confirmed receipt of written permission for the existing Lab599 imagery on 5 November 2026. The app remains independent without a claim of manufacturer endorsement. See [asset provenance and status](assets/README.md).

## Project

Independent software, not an official Lab599 product. This project: [TangmereCottage/Lab599-Utility](https://github.com/TangmereCottage/Lab599-Utility). It continues [fact0real/Lab599-Utility](https://github.com/fact0real/Lab599-Utility) by EP2AES ([blog](https://ep2aes.asis.sh/)), who wrote the original and is not responsible for the changes made here.

See [LICENSE](LICENSE) (GNU GPL version 3) and [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for the bundled third-party components. Manufacturer executables and firmware files are not included in the release package.

### Privacy and connection controls

See [PRIVACY.md](PRIVACY.md) for startup destinations, opt-in NTP, cloud upload switches and field-sharing policy. Cloud Settings → Privacy controls automatic and per-service uploads and optional personal fields; unset preferences default off.
