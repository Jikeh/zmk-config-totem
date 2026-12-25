# ZMK config for the GEIST TOTEM (wireless)

[TOTEM](https://github.com/GEIGEIGEIST/TOTEM) is a 38-key split keyboard. This config is for the wireless build with two Seeed XIAO nRF52840 (BLE) controllers, on the current ZMK `main`. The keymap is ported from my [Eyelash Corne config](https://github.com/Jikeh/zmk-new_corne/tree/38-experimental).

![Keymap](keymap-drawer/totem.svg)

## Editing the keymap

- **[Keymap editor](https://nickcoutsos.github.io/keymap-editor/):** connect GitHub, pick this repo, edit, and commit. The firmware is rebuilt automatically.
- **[ZMK Studio](https://zmk.studio/):** flash `totem_left_studio` on the left half and connect it over USB. Changes are live, with no reflashing.
- **By hand:** edit [`config/totem.keymap`](config/totem.keymap) and push.

The picture above is regenerated from the keymap on every change by [keymap-drawer](https://github.com/caksoylar/keymap-drawer).

## Flashing

1. Open **Actions**, select the latest **Build ZMK firmware** run, and download the `firmware_totem` artifact.
2. Plug in one half and double-press its reset button. A USB drive appears.
3. Copy the matching file onto it:

| Half  | File |
|-------|------|
| Left  | `totem_left-xiao_ble__zmk-zmk.uf2`, or `totem_left_studio.uf2` for ZMK Studio |
| Right | `totem_right-xiao_ble__zmk-zmk.uf2` |

The left half is the one that connects to your computer. The right half connects to the left.

**Pairing problems, or first flash after other firmware:** flash `settings_reset-xiao_ble__zmk-zmk.uf2` on **both** halves, then the normal files. Then remove TOTEM from your computer's Bluetooth devices and pair again.

## Layout of the repo

| Path | What it is |
|------|------------|
| `config/totem.keymap` | Keymap |
| `config/totem.conf` | Firmware options: mouse keys, sleep, right-half battery reporting |
| `config/totem.json` | Key positions for the keymap editor and keymap-drawer |
| `config/west.yml` | ZMK version (`main`) |
| `build.yaml` | Which firmware files GitHub Actions builds |
| `boards/shields/totem/` | TOTEM hardware definition: matrix pins, transform and physical layout (for ZMK Studio) |

Matrix pins: rows on XIAO D0–D3. Columns on D4, D5, D10, D9, D8 on the left, and the same pins in reverse order on the right.
