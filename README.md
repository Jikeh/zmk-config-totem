# ZMK config for the GEIST TOTEM (wireless)

> **Branch `dongle`:** setup with the keeb.supply wireless dongle (a third XIAO nRF52840 on USB). The dongle connects to the computer and both halves connect to it, which saves battery on the left half. For the setup without a dongle, use the `main` branch.

[TOTEM](https://github.com/GEIGEIGEIST/TOTEM) is a 38-key split keyboard. This config is for the wireless build with two Seeed XIAO nRF52840 (BLE) controllers, on the current ZMK `main`. The keymap is ported from my [Eyelash Corne config](https://github.com/Jikeh/zmk-new_corne/tree/38-experimental).

![Keymap](keymap-drawer/totem.svg)

## Editing the keymap

- **[Keymap editor](https://nickcoutsos.github.io/keymap-editor/):** connect GitHub, pick this repo, edit, and commit. The firmware is rebuilt automatically.
- **[ZMK Studio](https://zmk.studio/):** flash `totem_left_studio` on the left half and connect it over USB. Changes are live, with no reflashing.
- **By hand:** edit [`config/totem.keymap`](config/totem.keymap) and push.

The picture above is regenerated from the keymap on every change by [keymap-drawer](https://github.com/caksoylar/keymap-drawer).

## Flashing

1. Open **Actions**, select the latest **Build ZMK firmware** run for the `dongle` branch, and download the `firmware_totem_dongle` artifact.
2. Plug in one device and double-press its reset button. A USB drive appears.
3. First flash `settings_reset.uf2` on **all three** devices: dongle, left and right. Do this again every time you switch between `main` and `dongle`.
4. Then flash:

| Device     | File |
|------------|------|
| Dongle     | `totem_dongle.uf2`, or `totem_dongle_studio.uf2` for ZMK Studio |
| Left half  | `totem_left_peripheral.uf2` |
| Right half | `totem_right.uf2` |

5. Remove TOTEM from your computer's Bluetooth devices. Plug the dongle into the computer, then switch on both halves. They connect to the dongle by themselves.

The keymap lives on the dongle. To use ZMK Studio, connect the **dongle** over USB, not the left half. The keyboard doesn't work without the dongle. To go back, flash the `main` branch's firmware, after `settings_reset`.

## Switching between the two setups

- `main` and `dongle` share the same keymap file. After editing the keymap on one branch, bring it to the other with `git checkout dongle && git merge main` (or the other way round). On GitHub you can also open a pull request from one branch into the other.
- In the keymap editor, pick the branch to edit in the branch selector.

## Layout of the repo

| Path | What it is |
|------|------------|
| `config/totem.keymap` | Keymap |
| `config/totem.conf` | Firmware options: mouse keys, battery reporting for the halves. Deep sleep is set per device in `boards/shields/totem/*.conf` |
| `config/totem.json` | Key positions for the keymap editor and keymap-drawer |
| `config/west.yml` | ZMK version (`main`) |
| `build.yaml` | Which firmware files GitHub Actions builds |
| `boards/shields/totem/` | TOTEM hardware definition: matrix pins, transform, physical layout (for ZMK Studio), and the dongle (`totem_dongle.*`) |

Matrix pins: rows on XIAO D0–D3. Columns on D4, D5, D10, D9, D8 on the left, and the same pins in reverse order on the right.
