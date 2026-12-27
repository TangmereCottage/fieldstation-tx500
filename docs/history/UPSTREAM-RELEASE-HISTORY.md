# Release history of the original project

These are the download instructions and release notes of [Lab599 Utility](https://github.com/fact0real/Lab599-Utility) by EP2AES, as they stood in its README at v2.304 (Build 310), the release this project was last merged with. They are kept unchanged, for reference and with thanks to its author. The downloads they point to are the original project's builds and do not contain the changes made in Field Station.

**Newest pre-release: v2.304 (Build 310) · macOS 12+ · Apple Silicon and Intel · English interface · Persian guide included**

[Download v2.304](https://lab599-utility.asis.sh/releases/Lab599-Utility-2.304.zip) · [Release notes](https://github.com/fact0real/Lab599-Utility/blob/main/RELEASE-NOTES-2.304.md) · [Illustrated guide](../../Resources/Help/index.html) · [Report an issue](https://github.com/fact0real/Lab599-Utility/issues/new)

Version 2.291 bootstraps signed in-app updates from lab599-utility.asis.sh. Users
of 2.285 must install this version manually once. See the original project's application-update notes.

## Included since v2.290 (Build 296)

**Telemetry → Power Calibration…** compares manually recorded TX meter dots
with external wattmeter readings, or imports EA3JIC's v0.7 sweep CSV. It provides
local analysis, measured-range interpolation and CSV/report export. This
workbench does not connect to a radio or start transmission. Conditions and
physical radio labels stay separate; simulated data is excluded. Live
Telemetry shows PC as its raw 10–100 setting, without assuming watts.
See [2.290 notes](https://github.com/fact0real/Lab599-Utility/blob/main/RELEASE-NOTES-2.290.md) and the
[source/security review and hardware limits](POWER-CALIBRATION-REVIEW-20261025.md).
The automatic-transmit script was not integrated due to safety findings.
This workbench is included in the 2.291 pre-release.

## Earlier local review build: v2.285 (Build 291)

The local source includes reviewed CW/FT8 transmit-safety fixes from EA3JIC's
2026-10-15 report. Practice/Sim suppresses CW CAT and radio audio, missing RX
confirmation keeps the transmitter fault latched, and independent watchdogs
bound CW messages and tuning carriers. Local CW sidetone uses built-in Mac audio.
See [2.285 notes](https://github.com/fact0real/Lab599-Utility/blob/main/RELEASE-NOTES-2.285.md) and the
[detailed proposal review and hardware limits](EA3JIC-REVIEW-20261018.md).
The reviewed fixes are included in 2.291.

## Download and install

Download `Lab599-Utility-2.304.zip` from the [project website](https://lab599-utility.asis.sh/). Extract the ZIP and move `Lab599 Utility.app` to `/Applications`. The ZIP contains the app, offline illustrated Help, English and Persian guides, and license notices; manufacturer firmware is not included.

Verify the download before opening the app:

```sh
shasum -a 256 Lab599-Utility-2.304.zip
```

Compare the result with the matching `.zip.sha256` checksum file on the project website. The app is ad-hoc signed, **not Apple notarized**. If macOS blocks the first launch, select this app in **System Settings → Privacy & Security → Open Anyway** after verifying the checksum.

## What's new in v2.284

- **AudioQueue CoreAudio Engine for CW Modulation & Tune Carrier:** Replaced `AVAudioEngine` in `TX500CWKeyer` with low-level Apple `AudioQueue` streaming at 48000 Hz Float32 stereo. This completely eliminates the 0-Watt transmit issue where `AVAudioEngine` locked to default internal speakers and failed to route modulation to external USB DACs.
- **Full 10W Transmit RF Drive in `DIG` Mode:** Morse tones and continuous tuning carriers are now streamed interleaved across both Left and Right channels with calibrated ~0.85 amplitude (-1.4 dBFS) and 4ms raised-cosine envelopes, with live CAT power-meter polling (`RM00009;`). This is a dots reading; an external wattmeter is required to establish actual RF watts.
- **Automatic Audio Input/Output Endpoint Pairing:** CW Station now automatically pairs and binds the matching USB audio output interface when an input audio device is selected or changed.
- **Strict Device Selection Preservation:** Fixed `preserveDeviceSelection` handling in audio device enumeration to prevent missing audio routes from being silently overridden.

## What's new in v2.283

- **Full-Power CW Transmission via REM/DATA (`DIG` Mode):** Solved zero RF output when sending Morse over the REM/DATA audio interface by routing audio in `DIG` mode (`MD6;`) with raised-cosine sine shaping at the nominal pitch (650 Hz), providing RF drive. Actual output watts require an external wattmeter.
- **Automatic Mode Cycling:** When operating in `CW (Paddle Key)` mode, transmissions automatically switch to `MD6;TX;` during transmit and restore `RX;MD3;` on release, keeping hardware keyers and internal CW audio filters fully functional.
- **Live Transmit Telemetry (⚡ PWR & 📶 SWR):** Real-time CAT polling of transmit power (Watts via `RM0`) and calibrated antenna SWR ratio (via `RM1`) with animated level bars and color-coded alerts during TX and manual antenna tuning.
- **Safety Watchdog Cutoff:** Manual `TX (Tune)` is protected by an automatic 10-second safety cutoff timer to prevent accidental transmitter lockup.
- **Interactive Waterfall Click-Tuning:** Clicking signals on the spectrum waterfall immediately retunes the transceiver's VFO dial to center the incoming Morse signal on nominal CW pitch (650 Hz).
- **DSP Filter Improvements:** Added a dedicated CW narrow bandpass filter (500–800 Hz) to eliminate wideband HF noise and background hiss.
- **CI Test Suite Stability:** Relaxed simulated pty transfer acknowledgement timeout in `TransferTests.m` from 0.2s to 0.8s to eliminate CI runner thread scheduler jitter failures on GitHub Actions. See [v2.283 release notes](https://github.com/fact0real/Lab599-Utility/blob/main/RELEASE-NOTES-2.283.md).

## What's new in v2.273

FT8 start now confirms DIG mode and the unchanged radio dial by CAT; the Digital tab exposes custom MHz entry. Live Audio continues across sections. Compact windows and Help resize more reliably, and firmware updates require confirmation that the pictured target matches the connected radio's printed model. See [v2.273 notes](https://github.com/fact0real/Lab599-Utility/blob/main/RELEASE-NOTES-2.273.md) for validation and remaining physical-radio checks.

## What's new in v2.272

- Live Audio and the digital/CW audio selectors now label generic USB audio devices accurately instead of identifying them as AD-508 from their name alone. The tested AD-508 connects directly to Mac USB-C, while the stock blue CAT cable is a separate serial connection.
- FT8 matches separate CoreAudio input and output endpoints by their shared device UID when available. This prevents another device named `USB Audio` from being chosen as the transmit output when the matching endpoint can be identified.
- The in-app Help and Persian quick start document the tested connections and the limits of device-name identification.

## What's new in v2.271

- The Live Audio waterfall palette regression test now renders and checks both 1x and 2x snapshots on every test Mac, sampling the same view point at either scale. This corrects a test-only coordinate error; the app's palette rendering and radio behavior are unchanged.
- Thanks to **EA3JIC** for reporting the Retina failure and providing a focused patch for review.

## What's new in v2.270

- An offline **Help** page is available from the sidebar and Help menu. It includes a topic index, step-by-step instructions, troubleshooting, and 15 genuine screenshots from disconnected, Demo or Simulation app views.
- The guide covers CAT setup, Station, FT8/FT4, CW, Voice Keyer, Live Audio, DX Cluster, Logbook & Cloud, Radio Screen, Telemetry, Settings, Memory, Time Sync, firmware updates, Documentation and Feedback. Screenshots are labeled when data are simulated.
- The bundled guide uses no scripts or remote assets. It opens in a local WebKit view; external links open in the browser only when clicked.

## What's new in v2.269

- Clarifies that CAT needs a working macOS USB-to-serial port. macOS may provide one automatically, but some FT232 or PL2303 adapters need a compatible driver; there is no claim that every Mac works without a driver installation.
- Distinguishes FTDI VCP, which creates a serial port, from D2XX, which this app does not use. The older personal FT8 PDF incorrectly said D2XX was mandatory and is no longer bundled. Use the current in-app CAT Connection guidance and the chip maker's macOS instructions instead.

## What's new in v2.268

- **CAT Connection** replaces the misleading driver-installation screen. It lists possible macOS serial ports, explains how to check the radio in CAT Studio, and links to official [FTDI VCP guidance](https://ftdichip.com/drivers/vcp-drivers/) when an FTDI adapter appears in USB diagnostics but no serial port is available.
- Lab599 Utility uses a macOS serial port; the FTDI D2XX direct-access library is not required. The app no longer bundles that library or offers administrator-level install, Gatekeeper override, or broad uninstall actions. Existing macOS drivers are not modified.
- Model-dependent CAT menu numbering and the distinction between a visible port and a verified radio are now explicit. Related feedback diagnostics no longer claim a D2XX installation is “authorized” merely because a file exists.

### CAT adapter drivers on macOS

For CAT control, the adapter must appear as a working `/dev/cu.*` serial port. macOS may create that port without an extra installation, but this depends on the adapter chipset and macOS setup; some computers require a compatible USB-to-serial driver. Lab599 has shipped both FT232 (blue) and PL2303 (black) CAT adapters. For FT232, check the [FTDI VCP driver guidance](https://ftdichip.com/drivers/vcp-drivers/) if the adapter appears under USB but no serial port appears. For PL2303, use guidance for that adapter from its manufacturer. Identify the chip first; a driver for one chipset does not fix the other.

FTDI [distinguishes VCP from D2XX](https://ftdichip.com/drivers/): VCP exposes a serial port, while D2XX is a direct-access API. This app uses the serial-port path and does not call D2XX. Installing a D2XX library alone does not create the serial port this app needs. The [Lab599 manual](https://downloads.lab599.com/TX500/Lab599-TX500-User-Manual-EN-v1.12.08-04.2022.pdf) says to install a driver manually *if the OS does not install one automatically*; the [current Lab599 downloads page](https://lab599.com/downloads/) labels its FTDI and PL2303 driver packages for Windows. A visible port is only a first check: verify CAT communication in CAT Studio. Digital operation also needs an audio interface, appropriate radio settings, and working audio routing. We have not validated every macOS release and cable combination.

## What's new in v2.267

- Preferences now fit the visible screen, can scroll on shorter displays, and support keyboard Tab navigation through Station fields. The main window no longer shrinks after entering full screen.
- CAT model labels follow Lab599's documented IDs: `ID505;` identifies TX-500MP, while `ID500;` identifies only the TX-500 family. The legacy accepted `ID501;` and `ID502;` replies no longer claim a specific model.
- The Station workspace's **Official region plan** button opens an IARU document for the saved profile's region. The on-screen chart remains the simplified Region 1 reference.
- Changing the Live Audio palette immediately recolors existing waterfall rows, with a synchronized snapshot between the audio callback and drawing.

Thanks to **EA3JIC** for the careful reports and optional patches that prompted these fixes.

## What's new in v2.266

- Opening the main window or Station preferences no longer reads cloud credentials from Keychain. Logbook and cloud-account views load them when opened.
- Switching preference tabs no longer reloads credentials repeatedly. Saving Station preferences without opening the cloud tab leaves cloud credentials untouched.
- A saved 2FA cookie is read once when used, and an inactive session is not sent.

The Keychain still protects each saved item separately. macOS may ask for access when you open Logbook or Cloud & Logbook Accounts, especially after installing a newly signed build. Prompt counts on an existing user's Keychain cannot be verified by the automated tests.

## What's new in v2.265

- **Firmware safety:** Before bootloader mode, the updater reads `ID;` over normal-mode CAT and requires the documented `ID500;` for TX-500-family firmware or `ID505;` for TX-500MP firmware. Missing, malformed or mismatched replies block transfer. The check expires after ten minutes or a port/firmware change.
- **Reviewed firmware only:** Full-file SHA-256 and the known firmware target are checked again immediately before transfer. The operator must also select the exact model printed on the radio.
- **Limits:** CAT `ID500;` does not distinguish Discovery, PRO and ALTAI. The bootloader's own cross-model rejection behavior has not been verified. A CAT check before a manual power cycle cannot prove that the same physical radio remains connected afterward.

Thanks to **u/kantorcodes1** for asking where cross-model enforcement actually happens and prompting this additional check.

## What's new in v2.263

- **Station:** Local operator and audio profiles, frequency presets, guarded CAT tuning with read-back, and optional PSK Reporter uploads.
- **DX Cluster:** Live spots, local filters and alerts, contact-history badges, explicit tuning, and QSO drafts. Incoming spots never tune or transmit by themselves.
- **FT8/FT4:** More reliable receive and transmit recovery, sequencing, waterfall rendering, frequency handling, and audio-device errors.
- **Security and data integrity:** Reviewed firmware download hashes, cloud secrets stored in macOS Keychain, stricter Club Log acknowledgements, and safer WAV parsing and FT8 audio synthesis.

Thanks to **EA3JIC** for the detailed review, bug reports, and contributions behind many of these fixes.

