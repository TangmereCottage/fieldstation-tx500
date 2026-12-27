# Validation records of the original project

These paragraphs stood in the README of Lab599 Utility up to v2.304. They describe the original project's own checks and releases, in its author's words, and are kept for reference.

For v2.263, the full local suite, 60 real FT8 recordings under AddressSanitizer/UndefinedBehaviorSanitizer, and Xcode Release build and static analysis completed successfully. These checks did not access a physical radio or transmit on air.

The [2.0 validation record](https://github.com/fact0real/Lab599-Utility/blob/main/validation/RELEASE-2.0.md) documents simulated serial tests, build checks and their limits. Current source and tests are available in this repository. The [protocol scope and validation limits](../PROTOCOL-SCOPE.md) separate documented commands from features that still need manufacturer or hardware confirmation. Manufacturer executables and firmware files are not distributed in the current checkout or release package. Historical Git commits and tag archives have separate limitations described below.

### Historical source archives

The 15 release tags published through `2.273` still contain older review documents in their automatically generated source archives; tag `1.2` contains one, the others contain several. The tags have not been rewritten to remove them. GitHub may also retain objects from before the current cleanup commit, even when they are no longer on `main`. Removing those hosted objects is a matter for GitHub Support; the current checkout cannot guarantee their deletion. The release assets are separate app ZIPs.

**Physical-radio result:** EP2AES used the macOS updater on his own TX-500 Discovery to update its firmware from 1.26.10 to 1.30.00. The transfer took about 20 seconds, and the radio restarted on 1.30.00. This is one successful real-radio update; it is separate from the v2.263 automated test run described above, which did not access a physical radio. Compatibility across other hardware revisions, firmware versions, USB adapters and radio models remains unconfirmed. Test firmware updates and transmit control carefully on the target hardware before relying on them. Settings acknowledgement contents and some reply framing remain undocumented. Memory modem-control signals cannot be verified with pseudo-terminals.

## Branding and release status

This is an independent community project, not an official Lab599 application. The project owner confirmed receipt of written permission for the existing Lab599 imagery on 5 November 2026. The app remains independent without a claim of manufacturer endorsement. See [asset provenance and status](../../assets/README.md).
