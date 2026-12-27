# Changelog

## 1.0 (2026-12-27)

The first version under the name Field Station. It continues Lab599 Utility by EP2AES from that project's v2.304; the original's own release notes are in [its repository](https://github.com/fact0real/Lab599-Utility) and summarised in [docs/history](docs/history/UPSTREAM-RELEASE-HISTORY.md).

What changed since 2.304:

### The connection to the radio

- One shared audio input serves Live Audio, FT8 and the CW decoder, in place of a separate stream opened by each screen. It notices a stalled stream, waits for a missing sound device and carries on when the device returns
- One shared serial connection, with a supervisor that checks the cable, the port, the radio's answers and the sound device every three seconds and says which of them is wrong
- When a Digirig's sound chip is left unstarted by macOS at plug-in, the app restarts that one USB device by itself. `tools/usbkick.c` does the same from Terminal
- After a cable is pulled and put back, the serial port is picked up again without a restart, and FT8 resumes monitoring
- Tool screens that need the serial port to themselves (CAT Studio, firmware, time sync and others) now keep it: an operating screen running behind them no longer takes it back
- Help > Station Check lists what is connected and what to do about what is not

### Operating

- FT8: a false multi-second clock offset that stopped decoding is fixed; the page says when it is waiting for the radio's sound device; the alert menu starts on "All Countries (Alert Disabled)"; the screen redraws only when something changed, which roughly halved the main thread's load
- A world map of FT8 contacts, drawn from a map stored in the app, with no network needed
- Live Audio starts on the radio's actual frequency and survives the first microphone-permission prompt
- A Winlink page that runs the xara modem and Pat, both installed separately, through the app's own connection to the radio
- CAT Studio accepts the read commands the app itself uses, `MA;` and `RM;` among them
- The station profile says which callsign goes on the air

### The project

- The app is named Field Station, version 1.0, and reports that name to PSK Reporter and in logbook files
- A new icon, drawn for this project, replaces the original's Lab599-branded one
- The original project's self-updater is removed: it fetched that project's builds, which would have replaced this app
- Feedback opens an issue on this project's page, not the original author's
- The repository holds source, tests and current documents; the original's release notes and validation logs are no longer carried here

Not yet done: the app still keeps its files in `~/Library/Application Support/Lab599 Utility` and uses the original's bundle identifier.
