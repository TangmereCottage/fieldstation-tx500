# Using Field Station

Open **Field Station.app**, connect the CAT-USB cable and choose the serial port from the port menu. Tap **Refresh** if the port does not appear. Close other applications using the same port.

- **Firmware Update** — select a reviewed firmware file matching your model. Turn the radio on normally with CAT protocol **LAB599** at 9600 baud, select its port and click **Verify Radio (CAT)**. After a valid ID is shown, power off and enter loader mode according to your model's manual until the display shows *"The loader is waiting..."*. Within ten minutes, click **Update Firmware**, select the model printed on the radio in the confirmation dialog, and keep power and cable connected until completion. New or custom firmware must be reviewed and added to the app's hash list before it can be flashed.
- **Station, DX Cluster tuning, digital/CW/voice operation, Time Sync, CAT Studio, Settings, Memory, Telemetry, Radio Screen** — turn the radio on normally; set its CAT Protocol menu to **LAB599** at 9600 baud. Menu numbering varies by model and firmware. Digital/CW/voice features also need a suitable audio route.
- **Telemetry / Radio Screen Demo Mode** — enable Demo Mode in either panel to explore the UI without a connected radio.

Read and save the current settings/memory before restoring another bank. File-size checks cannot identify which radio model or firmware version created an untagged backup. A failed or interrupted write can leave the radio in a partially changed state; success is reported only after the implemented read-back checks complete.

## Where the app keeps its files

Settings, the logbook, FT8 logs, voice messages and the Winlink mailbox are in `~/Library/Application Support/Lab599 Utility`, the folder the original app used, so an existing setup carries on unchanged. A later version will copy them to a folder under Field Station's own name.

## Updates

The app does not update itself and does not check for updates. To get a newer version, run `git pull` and then `sh build-utility.sh`.
