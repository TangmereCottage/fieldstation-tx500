# Winlink email over radio (VARA modem and Pat)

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
