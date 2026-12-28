# Changelog

## Unreleased

### The FT8 screen

- **Answering a station by double-clicking it sent every call on top of that station** unless the click came within its own 15 seconds. The app took a slot of its own, in which the station is never heard, for a missed reply, and moved the call into the station's slot. It now stays in the opposite slot
- Below the waterfall there are three panels, each about one thing. Left, the band: everything decoded. Middle, what the app is doing and why, in words: this console used to sit at the bottom of the narrow right-hand panel, where its lines wrapped every four words. Right, the station being worked, with the messages on its frequency under it
- **Abort QSO** stands beside Call CQ. Auto-Hunter, and the six buttons that send the messages of a contact one at a time by hand, moved into a **More** panel
- The button that calls CQ is labelled **Call CQ**. It was labelled ENABLE TX, which read as a switch to turn on before answering a station; pressing it called CQ. The status beside it now says what to do next: "double-click a CQ to answer it, or press Call CQ"
- Band Activity leads with signal strength, distance and the message. The time column is gone: every row of a slot carried the same time, and the line between slots gives it once
- The callsign fields are wide enough for a callsign with a suffix, and the page is titled "FT8 / FT4"
- The main bar holds only what is used while operating: start and stop, mode, band, Clear TX, Tune, Call CQ, the level meter and the transmit readings. Seventeen controls that are set once and left (the sound device, simulation, power, DIG gain, Auto-ALC, the frequencies by number, Lock, Fake It, the slots, and the waterfall's palette, gain, floor and callsign tags) moved into one **Setup** panel, grouped by purpose. They are the same controls with the same actions. The separate Set MHz button is gone: Custom… in the band menu opens the same editor

### The FT8 waterfall

- The receive and transmit markers are bright outlined boxes with a labelled tab on the ruler giving the frequency. They were thin dark brackets that disappeared against the waterfall
- A marker now covers the 50 Hz its signal occupies, starting at its frequency. It was drawn centred on the frequency, so half the signal lay outside it and a gap that looked clear could overlap the station above
- Pressing on a marker and dragging moves that marker. Before, a plain drag always moved the receive marker, and the transmit marker needed a right-click
- A strip between the ruler and the waterfall shows how occupied the band has been in the last minute, as two curves on the waterfall's own frequency scale: blue for the even slots, amber for the odd. Stations transmit in one kind of slot or the other, and a frequency matters only in the kind you transmit in. A station that was decoded shows as a bump even when too weak to see on the waterfall. A dashed line marks the level that counts as a signal, set from the band itself in each slot
- **Clear TX** moves the transmit frequency to the quietest place where nothing was heard in the last minute: in both kinds of slot if there is one, otherwise in the emptier kind, or in the slots already in use once a call has begun. Triangles in the strip mark the candidates. The frequency is moved only when the button is pressed, never during a transmission, and all of this knows only what this receiver hears
- In Band Activity, the distance column now comes third and the time offset (DT) last
- The finder was tested on made-up bands and reworked three times against a full 40 m band in the evening: it first counted noise speckle as signals, then required a place to be quiet for two whole minutes, then used a fixed level for "a signal" that the band's own background exceeded

### FT8 with a callsign that is not a standard one

- A station whose callsign carries a suffix FT8 has no room for, such as `K1ABC/AG` (required in the US between passing an upgrade exam and the upgrade appearing in the FCC database), now puts its callsign on the air in full when it calls another station, signs off and says 73. Before, a call to another station carried only a hash of the callsign, which no receiver could read: the station called could not tell who was calling, and nothing reached PSK Reporter. Ten calls on a busy 20 m band went unanswered that way before a CQ, which did carry the callsign, was heard by 85 stations in two minutes
- Replies to such a callsign arrive with it as a hash. The decoder is now told this station's own callsign before every receive slot, so those replies are read as addressed to it
- The exchange follows WSJT-X's for non-standard callsigns: `<W9XYZ> K1ABC/AG` to call, reports in the standard form, `<W9XYZ> K1ABC/AG RR73` and `73` to finish. The grid is not sent, because that message has no room for one. The page still shows these messages in their plain form
- The encoder and decoder were run through the full exchange, message by message, on synthesized audio. No contact has been made with it on the air yet

### FT8 calls that were counted but not sent

- A call now counts as unanswered only if it was transmitted. A QSO started too late for its slot used to lose its first attempt before anything went out, so three attempts were two
- The default is five transmissions per station, up from three. A QSO in which nothing is transmitted for four slots is dropped with a message saying so
- The output power left on screen after a transmission is the highest reading of that transmission, labelled **Last OUT**. It was the final sample, often taken as the signal ramped down, and read far too low
- Band Activity has no Grid column (a CQ carries its grid in the message); Country has the width instead. The table of the station's frequency shows minutes and seconds, so its messages fit
- The **Auto-CQ** button is gone: it did what Call CQ does. **Call CQ** stops after the number of calls shown beside it, and says so. It used to call until halted, whatever that number was
- The console prints the state when it changes, not twice in every slot
- The row under the waterfall is gone. Its status line is beside Tune, and Alerts and More are beside Setup; the tables are taller by its height
- A station calling you is announced in the console and with the alert sound, whatever the app is doing. If you are working someone else it is answered when that contact ends or is given up; if a run of CQs ended unanswered in the last five minutes it is answered at once. After Halt TX or Abort QSO nothing is sent by itself
- A saved limit of three calls per station, the old default, is raised to five once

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
