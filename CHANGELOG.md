# Changelog

## Unreleased

### The FT8 waterfall

- The receive and transmit markers are bright outlined boxes with a labelled tab on the ruler giving the frequency. They were thin dark brackets that disappeared against the waterfall
- A marker now covers the 50 Hz its signal occupies, starting at its frequency. It was drawn centred on the frequency, so half the signal lay outside it and a gap that looked clear could overlap the station above
- Pressing on a marker and dragging moves that marker. Before, a plain drag always moved the receive marker, and the transmit marker needed a right-click
- The app suggests where to transmit. It remembers what was heard in the last two minutes, decoded signals and energy on the waterfall alike, separately for the two kinds of slot, and marks the stretches that stayed quiet along the ruler in blue. **Clear TX** moves the transmit frequency to the widest one. It is moved only when the button is pressed, never during a contact, and it knows only what this receiver hears
- The finder was tested on made-up bands. It has not yet been compared with a real one

### FT8 with a callsign that is not a standard one

- A station whose callsign carries a suffix FT8 has no room for, such as `K1ABC/AG` (required in the US between passing an upgrade exam and the upgrade appearing in the FCC database), now puts its callsign on the air in full when it calls another station, signs off and says 73. Before, a call to another station carried only a hash of the callsign, which no receiver could read: the station called could not tell who was calling, and nothing reached PSK Reporter. Ten calls on a busy 20 m band went unanswered that way before a CQ, which did carry the callsign, was heard by 85 stations in two minutes
- Replies to such a callsign arrive with it as a hash. The decoder is now told this station's own callsign before every receive slot, so those replies are read as addressed to it
- The exchange follows WSJT-X's for non-standard callsigns: `<W9XYZ> K1ABC/AG` to call, reports in the standard form, `<W9XYZ> K1ABC/AG RR73` and `73` to finish. The grid is not sent, because that message has no room for one. The page still shows these messages in their plain form
- The encoder and decoder were run through the full exchange, message by message, on synthesized audio. No contact has been made with it on the air yet

### FT8 calls that were counted but not sent

- A call now counts as unanswered only if it was transmitted. A QSO started too late for its slot used to lose its first attempt before anything went out, so three attempts were two
- The default is five transmissions per station, up from three. A QSO in which nothing is transmitted for four slots is dropped with a message saying so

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
