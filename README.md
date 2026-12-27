# Field Station

Station software for the Lab599 TX-500 and TX-500MP on the Mac. Plug in the radio, start the app, and operate.

Field Station is an independent continuation of [Lab599 Utility](https://github.com/fact0real/Lab599-Utility) by EP2AES (factoreal), under the same GNU GPL version 3. His work is the foundation for everything here, and most of the code is still his.

## What it does

- **FT8 and FT4:** live decoding and waterfall, manual or automatic contacts, a world map of who you worked, logging
- **CW:** keying through the sound card, decoding, a contact assistant
- **Voice:** a voice keyer with recorded messages, and live monitoring of the radio's audio
- **Pictures:** SSTV and weather-fax reception
- **Winlink email** through the radio, with the xara modem and Pat, which you install separately
- **Logbook:** local contact records, ADIF import and export, optional uploads to logging services, DX Cluster spots
- **Radio tools:** CAT Studio, settings and memory backup and restore, telemetry, a mirror of the radio's screen, time sync, and firmware updates checked against known file hashes

[What each screen does](docs/FEATURES.md) has the full list.

## What is different here

The work in this project goes into reliability. The connection to the radio and to its sound device recovers by itself after a cable is pulled, a sound chip fails to start or the Mac's audio system restarts. One shared audio input and one shared serial connection replace the separate ones each screen used to open, so screens no longer take the radio away from one another. When something is wrong, **Help > Station Check** says what, in plain words.

## What you need

- A Lab599 TX-500 or TX-500MP, with its CAT Protocol menu set to **LAB599** at 9600 baud. This project is developed on a TX-500MP
- A CAT connection and an audio connection to the Mac. A Digirig Mobile does both over one USB cable; Lab599's own CAT-USB adapter and AD-508 audio cable also work. See [radios, cables and firmware files](docs/HARDWARE.md)
- A Mac with macOS 12 or later, Apple Silicon or Intel

## Build it yourself

The best way to get this app is to download the source and build it on your own Mac. It takes a few minutes and one command. It also means you can look at the code before you run it: this app keys a transmitter, listens to a sound device and talks to the network, so you shouldn't have to take a prebuilt binary on trust.

The only tools needed are Apple's free Command Line Tools (compiler, `git`, `codesign`). Many Macs already have them, and macOS installs them on request; the full Xcode app is not required.

```sh
xcode-select --install     # only if the tools are missing; it says so if they are already installed
git clone https://github.com/TangmereCottage/fieldstation-tx500.git
cd fieldstation-tx500
sh build-utility.sh        # compiles the app and installs it into /Applications
```

To check what the app does before building: the code is plain Objective-C in `Sources/` and `Headers/`, `grep -rhoE "https?://[^\"' )]+" Sources | sort -u` lists every web address it can contact, and [Privacy and network connections](PRIVACY.md) says what each one is for.

There are no prebuilt downloads. [Building and testing](docs/BUILDING.md) covers the options, code signing and the test suites.

## First run

1. Turn the radio on and connect it.
2. Open **Field Station** from Applications. It selects the USB serial port by itself when there is one; choose the radio's sound device on the Station screen.
3. macOS asks for microphone access. Allow it: that is how the app hears the radio.
4. Press ⌘K for Station Check. It lists what is connected and what to do about anything that is not.
5. Enter your callsign in the station profile before you transmit.

If you used Lab599 Utility before, your settings and logbook are picked up as they are. [Using Field Station](docs/USING.md) has the rest, including firmware updates.

## More

- [Using Field Station](docs/USING.md), the [Station](docs/STATION.md), [DX Cluster](docs/DX-CLUSTER.md) and [Voice Keyer](docs/VOICE-KEYER.md) guides
- [Winlink email with xara and Pat](docs/WINLINK.md)
- [How FT8 timing is kept](docs/FT8-TIME.md)
- [Privacy and network connections](PRIVACY.md)
- [Changelog](CHANGELOG.md)
- [The original project's release history and review notes](docs/history/UPSTREAM-RELEASE-HISTORY.md)

## Credits and licence

Lab599 Utility was written by EP2AES ([project](https://github.com/fact0real/Lab599-Utility), [blog](https://ep2aes.asis.sh/)). He is not responsible for the changes made here: report problems with Field Station on [this project's issues page](https://github.com/TangmereCottage/fieldstation-tx500/issues).

Field Station is independent software, not a Lab599 product and not endorsed by Lab599. The icon is Field Station's own. The Lab599 logo and the photographs of the radios shown inside the app came with the original project, whose owner recorded written permission for them; see [where the images came from](assets/README.md).

Licence: [GNU GPL version 3](LICENSE). Bundled third-party components are listed in [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md). No manufacturer firmware or executables are included.
