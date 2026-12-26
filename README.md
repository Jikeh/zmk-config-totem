# ZMK config for the GEIST TOTEM (wireless)

[TOTEM](https://github.com/GEIGEIGEIST/TOTEM) is a 38-key split keyboard. This config is for the wireless build with two Seeed XIAO nRF52840 (BLE) controllers, on the current ZMK `main`. The keymap is ported from my [Eyelash Corne config](https://github.com/Jikeh/zmk-new_corne/tree/38-experimental).

It builds firmware for two setups side by side:
- **Direct Bluetooth:** the left half connects to the computer.
- **With the keeb.supply wireless dongle:** a third XIAO nRF52840 plugged into USB connects to the computer, and both halves connect to it. The left half then uses less battery.

![Keymap](keymap-drawer/totem.svg)

## Editing the keymap

- **[Keymap editor](https://nickcoutsos.github.io/keymap-editor/):** connect GitHub, pick this repo, edit, and commit. The firmware is rebuilt automatically.
- **[ZMK Studio](https://zmk.studio/):** flash `totem_left_studio` on the left half and connect it over USB. Changes are live, with no reflashing.
- **By hand:** edit [`config/totem.keymap`](config/totem.keymap) and push.

The picture above is regenerated from the keymap on every change by [keymap-drawer](https://github.com/caksoylar/keymap-drawer).

## Flashing

1. Open **Actions**, select the latest **Build ZMK firmware** run, and download the `firmware_totem` artifact.
2. Plug in one device and double-press its reset button. A USB drive appears.
3. Flash `settings_reset.uf2` on **every device** you'll use. Do this the first time, and every time you switch setups.
4. Flash the files for your setup:

| Device     | Direct Bluetooth | With the dongle |
|------------|------------------|-----------------|
| Dongle     | none             | `totem_dongle.uf2`, or `totem_dongle_studio.uf2` for ZMK Studio |
| Left half  | `totem_left.uf2`, or `totem_left_studio.uf2` for ZMK Studio | `totem_left_peripheral.uf2` |
| Right half | `totem_right.uf2` | `totem_right.uf2` (same file) |

5. Remove TOTEM from your computer's Bluetooth devices. For direct Bluetooth, pair with TOTEM. With the dongle, plug the dongle in and switch on both halves. They connect to it by themselves.

The keymap lives on the central, which is the left half or the dongle. For ZMK Studio, connect that device over USB. In the dongle setup, the keyboard doesn't work without the dongle.

## Checking the battery

Each XIAO's onboard RGB LED shows battery level: **green** above 80 %, **yellow** 20–80 %, **red** below 20 %. It uses [zmk-rgbled-widget](https://github.com/caksoylar/zmk-rgbled-widget).

- **On demand:** hold L1 + L2 to reach L3, then press **V** (`&battery_level`).
  - With the dongle, the dongle's LED blinks the left half's level, then the right half's. Magenta means that half isn't connected.
  - Direct Bluetooth: the left half's LED blinks its own level, then the right half's.
- **On power-up**, each half blinks its own level. Below 5 % a half blinks red periodically.

Connection-status blinks are hidden: their colours are set to off in `config/totem.conf`.

## Stats widget (dongle setup)

The dongle firmware also reports stats over USB: battery per half, WPM, key presses, a per-key heatmap and presses per layer. [`glance/totem-stats.html`](glance/totem-stats.html) is a [Glance](https://github.com/glanceapp/glance) widget that reads them straight from the browser (WebHID), with no extra program. See [`glance/README.md`](glance/README.md) for setup.

## Layout of the repo

| Path | What it is |
|------|------------|
| `config/totem.keymap` | Keymap |
| `config/totem.conf` | Firmware options: mouse keys, battery reporting for the halves. Deep sleep is set per device in `boards/shields/totem/*.conf` |
| `config/totem.json` | Key positions for the keymap editor and keymap-drawer |
| `config/west.yml` | ZMK version (`main`), the LED battery-indicator module and the raw HID module |
| `build.yaml` | Which firmware files GitHub Actions builds |
| `src/totem_stats.c`, `Kconfig`, `CMakeLists.txt` | Stats firmware for the dongle (raw HID) |
| `glance/` | Glance widget showing those stats |
| `boards/shields/totem/` | TOTEM hardware definition: matrix pins, transform, physical layout (for ZMK Studio), and the dongle (`totem_dongle.*`) |

Matrix pins: rows on XIAO D0–D3. Columns on D4, D5, D10, D9, D8 on the left, and the same pins in reverse order on the right.
