/*
 * SPDX-License-Identifier: MIT
 *
 * Keyboard stats for the TOTEM dongle, read over raw HID (e.g. from a web page
 * with WebHID). Everything is kept in RAM and resets when the dongle loses power.
 *
 * Protocol: the host sends a 32-byte output report, the dongle answers with a
 * 32-byte input report. Byte 0 of both is the command. Integers are little-endian.
 *
 *   0x01 STATUS     -> 01 'T' ver nkeys nlayers nperiph
 *                      batt[2] side[2] wpm layer uptime_s:u32 total:u32
 *                      (batt 0 = not connected; side 0 = unknown, 1 = left, 2 = right)
 *   0x02 KEYS page  -> 02 page n count[n]:u32      (7 keys per page)
 *   0x03 LAYERS     -> 03 n count[n]:u32           (presses by active layer, max 7)
 *   0x04 RESET      -> 04 00                        (zero all counters)
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/logging/log.h>

#include <raw_hid/events.h>

#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/matrix.h>
#include <zmk/wpm.h>
#include <zmk/split/central.h>

LOG_MODULE_REGISTER(totem_stats, CONFIG_ZMK_LOG_LEVEL);

#define REPORT_SIZE CONFIG_RAW_HID_REPORT_SIZE
#define PROTOCOL_VERSION 1
#define MAX_PERIPHERALS 2
#define KEYS_PER_PAGE 7
#define MAX_LAYERS 7

#define CMD_STATUS 0x01
#define CMD_KEYS 0x02
#define CMD_LAYERS 0x03
#define CMD_RESET 0x04

#define SIDE_UNKNOWN 0
#define SIDE_LEFT 1
#define SIDE_RIGHT 2

#define NUM_LAYERS MIN(ZMK_KEYMAP_LAYERS_LEN, MAX_LAYERS)

BUILD_ASSERT(REPORT_SIZE >= 2 + 1 + KEYS_PER_PAGE * 4, "raw HID report too small");

static uint32_t key_counts[ZMK_KEYMAP_LEN];
static uint32_t layer_counts[NUM_LAYERS];
static uint32_t total_presses;
static uint8_t peripheral_side[MAX_PERIPHERALS];

/* TOTEM key positions 0-4, 10-14, 20-25, 32-34 are on the left half. */
static bool position_is_left(uint32_t pos) {
    return pos <= 4 || (pos >= 10 && pos <= 14) || (pos >= 20 && pos <= 25) ||
           (pos >= 32 && pos <= 34);
}

static int stats_position_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev == NULL || !ev->state) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (ev->position < ZMK_KEYMAP_LEN) {
        key_counts[ev->position]++;
    }
    total_presses++;

    zmk_keymap_layer_index_t layer = zmk_keymap_highest_layer_active();
    if (layer < NUM_LAYERS) {
        layer_counts[layer]++;
    }

    // Learn which connection slot is which half from the keys it sends.
    if (ev->source < MAX_PERIPHERALS) {
        peripheral_side[ev->source] = position_is_left(ev->position) ? SIDE_LEFT : SIDE_RIGHT;
    }

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(totem_stats_position, stats_position_listener);
ZMK_SUBSCRIPTION(totem_stats_position, zmk_position_state_changed);

/*
 * Requests arrive in the USB control-transfer callback, where we can't block,
 * so they are copied and answered from the system work queue.
 */
static uint8_t request[REPORT_SIZE];
static uint8_t reply[REPORT_SIZE];

static uint8_t battery_level(uint8_t source) {
#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
    uint8_t level = 0;
    if (zmk_split_central_get_peripheral_battery_level(source, &level) == 0) {
        return level;
    }
#endif
    return 0;
}

static void build_reply(void) {
    memset(reply, 0, sizeof(reply));
    reply[0] = request[0];

    switch (request[0]) {
    case CMD_STATUS: {
        reply[1] = 'T';
        reply[2] = PROTOCOL_VERSION;
        reply[3] = ZMK_KEYMAP_LEN;
        reply[4] = NUM_LAYERS;
        reply[5] = MAX_PERIPHERALS;
        for (uint8_t i = 0; i < MAX_PERIPHERALS; i++) {
            reply[6 + i] = battery_level(i);
            reply[8 + i] = peripheral_side[i];
        }
        reply[10] = (uint8_t)MIN(zmk_wpm_get_state(), 255);
        reply[11] = zmk_keymap_highest_layer_active();
        sys_put_le32((uint32_t)(k_uptime_get() / 1000), &reply[12]);
        sys_put_le32(total_presses, &reply[16]);
        break;
    }
    case CMD_KEYS: {
        uint8_t page = request[1];
        uint32_t first = page * KEYS_PER_PAGE;
        uint8_t n = 0;
        while (n < KEYS_PER_PAGE && first + n < ZMK_KEYMAP_LEN) {
            sys_put_le32(key_counts[first + n], &reply[3 + n * 4]);
            n++;
        }
        reply[1] = page;
        reply[2] = n;
        break;
    }
    case CMD_LAYERS:
        reply[1] = NUM_LAYERS;
        for (uint8_t i = 0; i < NUM_LAYERS; i++) {
            sys_put_le32(layer_counts[i], &reply[2 + i * 4]);
        }
        break;
    case CMD_RESET:
        memset(key_counts, 0, sizeof(key_counts));
        memset(layer_counts, 0, sizeof(layer_counts));
        total_presses = 0;
        break;
    default:
        reply[0] = 0xFF; // unknown command
        break;
    }
}

static void reply_work_handler(struct k_work *work) {
    build_reply();
    raise_raw_hid_sent_event((struct raw_hid_sent_event){.data = reply, .length = REPORT_SIZE});
}

static K_WORK_DEFINE(reply_work, reply_work_handler);

static int stats_raw_hid_listener(const zmk_event_t *eh) {
    const struct raw_hid_received_event *ev = as_raw_hid_received_event(eh);
    if (ev == NULL || ev->length == 0) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (k_work_is_pending(&reply_work)) {
        return ZMK_EV_EVENT_BUBBLE; // still answering the previous request
    }

    memset(request, 0, sizeof(request));
    memcpy(request, ev->data, MIN(ev->length, sizeof(request)));
    k_work_submit(&reply_work);

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(totem_stats_raw_hid, stats_raw_hid_listener);
ZMK_SUBSCRIPTION(totem_stats_raw_hid, raw_hid_received_event);
