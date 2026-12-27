# Building and testing

Field Station builds on macOS 12 or later, on Apple Silicon and Intel Macs, with Apple's Command Line Tools. The README has the short version; this page has the options.

With Apple Command Line Tools or Xcode installed, build without replacing the installed app:

```sh
sh build-utility.sh --build-only
```

The output is `Field Station.app`, a universal `arm64`/`x86_64` bundle. `--build-only` increments the source version and build number. To rebuild the current source version without changing either number, use `sh build-utility.sh --build-current`. Running `sh build-utility.sh` with no option also keeps both numbers, then builds and installs the app into `/Applications`; `sh build-utility.sh --bump` does the same after incrementing them.

Local builds are signed ad hoc unless the login keychain holds a code-signing identity named `Lab599 Local Signing` (or the name given in `LAB599_SIGN_IDENTITY`). With such an identity, for example a self-signed certificate made in Keychain Access, macOS keeps the app's Microphone and Keychain permissions from one build to the next.

```sh
sh build-utility.sh --test-only
```

Tests use pseudo-terminals only. The firmware suite looks for `mtrx1.30.00.fw` in this directory or its parent; that manufacturer file is not redistributed in the release ZIP. The tests do not verify physical-radio or on-air behaviour.

The Xcode project is `Lab599-Utility.xcodeproj`; its target and scheme are still named **Lab599 Utility**, though the app they produce is `Field Station.app`. The project file is kept in step by hand and is not what this project is tested with: `build-utility.sh` is.

## The optional real-audio FT8 suite

A regression suite decodes separately downloaded, pinned FT8 recordings:

```sh
sh tests/run-ft8-real-audio-tests.sh
```

## Building in Xcode

```sh
xcodebuild -project Lab599-Utility.xcodeproj -scheme 'Lab599 Utility' \
  -configuration Release -derivedDataPath build/xcode-utility \
  ARCHS='arm64 x86_64' ONLY_ACTIVE_ARCH=NO CODE_SIGN_IDENTITY=- build
```

This has not been tried since the project became Field Station.
