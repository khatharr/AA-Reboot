# AA-Reboot

A Nintendo Switch homebrew application that immediately reboots into Hekate.

This repository is an unofficial copy of ThatFinn's original AA-Reboot repository, which is no longer available. It was recovered from a surviving [v1.0 copy](https://github.com/TTghostsemir/AA-Reboot) and manually updated to restore the documented v1.1 behavior and support current libnx and Atmosphère. It is left publicly available in case anyone else finds it useful. Original application and artwork credit belongs to ThatFinn.

## Usage

On an Atmosphère Erista system, launch AA-Reboot from your homebrew menu. It uses `/hekate.bin` if present, otherwise `/bootloader/update.bin`. No confirmation is required. Mariko systems are not supported by this reboot mechanism.

## Build

Build with the current devkitPro Switch toolchain (devkitA64 and libnx) using `make`. The GitHub Actions workflow builds and uploads AA-Reboot.nro as an artifact.

The reboot IPC protocol follows the [Atmosphère reference implementation](https://github.com/Atmosphere-NX/Atmosphere/tree/master/troposphere/reboot_to_payload).
