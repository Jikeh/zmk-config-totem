# TOTEM stats widget for Glance

`totem-stats.html` is a [Glance](https://github.com/glanceapp/glance) widget. It shows live stats from the TOTEM dongle:

- battery level of each half
- WPM
- total key presses and dongle uptime
- a per-key heatmap
- presses per layer

There's no extra program. The page talks to the dongle over USB from the browser, using WebHID in Chrome, Edge or another Chromium browser. Glance only serves the file, so it doesn't matter that Glance runs on another machine. The dongle just needs to be plugged into the computer the browser runs on.

Stats live in the dongle's RAM. They reset when the dongle loses power, or with the widget's **reset counts** button.

## Requirements

- The dongle runs `totem_dongle` or `totem_dongle_studio` from this repo. Those builds include the stats firmware (`src/totem_stats.c`).
- A Chromium-based browser. Firefox and Safari don't support WebHID.

## Setup

### 1. Put the file in Glance's assets folder

In `glance.yml`, set an assets folder. Glance serves it under `/assets/`:

```yaml
server:
  assets-path: /app/assets
```

Copy `totem-stats.html` into that folder. With Docker, mount a folder from the host there, for example `./assets:/app/assets`.

### 2. Add the widget

```yaml
- type: iframe
  source: /assets/totem-stats.html
  height: 380   # about 380 in a small column, 440 in a full one
```

Use the relative path `/assets/…`. The page must load from the same address as Glance itself. That lets it use USB inside Glance's iframe and pick up Glance's theme colours.

### 3. Allow USB access over plain http (only if Glance isn't on https)

Chrome only allows WebHID on secure pages: `https://…` or `http://localhost`. For a plain `http://homeserver:8080`:

1. Open `chrome://flags/#unsafely-treat-insecure-origin-as-secure`.
2. Enter the address you open Glance with, exactly, for example `http://homeserver:8080` or `http://192.168.1.10:8080`.
3. Set it to **Enabled** and restart the browser.

This only marks that one address as secure, and only in this browser.

### 4. Connect once

Click **Connect TOTEM dongle** in the widget and choose **TOTEM** in the browser's device list. Chrome remembers the permission, so the widget reconnects automatically on every later visit, and when you plug the dongle back in.

## Notes

- **Combos:** key presses that trigger a combo may not show up in the per-key counts. That depends on whether the combo or the stats code sees the key first.
- **Which half is which:** the dongle tracks the halves by connection, not by name. The widget works out which is left and which is right from the first key press after the dongle starts. Before that, the two battery levels might appear swapped.
- **Protocol:** 32-byte raw HID reports on usage page `0xFF60`, usage `0x61`. See the comment at the top of `src/totem_stats.c`.
