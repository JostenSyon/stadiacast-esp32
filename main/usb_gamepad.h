/* Multi-mode USB Gamepad (Stadia HID, XInput, DualShock 4 v2, Switch Pro, PS3) + UAC1 Audio
 * + Experimental 1..4 Player Multi-Controller Co-Op support. */
#ifndef USB_GAMEPAD_H
#define USB_GAMEPAD_H

#include <stdbool.h>
#include <stdint.h>

#define USB_MAX_PLAYERS 4

typedef enum {
    USB_GAMEPAD_MODE_STADIA_HID = 0,
    USB_GAMEPAD_MODE_XINPUT     = 1,
    USB_GAMEPAD_MODE_DS4        = 2,
    USB_GAMEPAD_MODE_SWITCH_PRO = 3,
    USB_GAMEPAD_MODE_PS3        = 4,
    USB_GAMEPAD_MODE_COUNT      = 5,
} usb_gamepad_mode_t;

typedef void (*usb_rumble_cb_t)(uint16_t left_strong, uint16_t right_weak);
typedef void (*usb_rumble_slot_cb_t)(int slot, uint16_t left_strong, uint16_t right_weak);

void               usb_gamepad_init(usb_rumble_cb_t rumble_cb);
void               usb_gamepad_set_rumble_slot_cb(usb_rumble_slot_cb_t cb);
usb_gamepad_mode_t usb_gamepad_get_mode(void);
const char        *usb_gamepad_mode_name(usb_gamepad_mode_t mode);
bool               usb_gamepad_mode_has_audio(usb_gamepad_mode_t mode);
bool               usb_gamepad_save_mode(usb_gamepad_mode_t mode);

/* Configurable mode-switch hotkeys: one button bitmask per usb_gamepad_mode_t
 * (bit numbers as in the Stadia input report: 0-3 D-pad, 4 Menu, 5 Options, 6 L3, 7 R3,
 * 8 L1, 9 R1, 10 Assistant, 11 Capture, 12 A, 13 B, 14 X, 15 Y, 16 Stadia).
 * The combo must be held exactly (no other button) for 2 s. Persisted in NVS. */
#define USB_HOTKEY_COUNT        8   /* 5 USB modes + Auto-OTA + USB bootloader + Home Wi-Fi uplink */
#define USB_HOTKEY_OTA          5
#define USB_HOTKEY_BOOTLOADER   6
#define USB_HOTKEY_UPLINK       7
void usb_gamepad_get_hotkeys(uint32_t out[USB_HOTKEY_COUNT]);
bool usb_gamepad_hotkey_check(int idx, uint32_t mask, const char **why, int *conflict);
bool usb_gamepad_set_hotkey(int idx, uint32_t mask, bool force, const char **why, int *conflict);
void usb_gamepad_reset_hotkeys(void);
/* While recording from the Web UI, mode-switch combos are suspended (auto-expires after 60 s). */
void usb_gamepad_hotkey_rec(bool on);
bool usb_gamepad_hotkey_rec_active(void);

uint8_t            usb_gamepad_get_max_players(void);
bool               usb_gamepad_save_max_players(uint8_t count);

void               usb_gamepad_set_deadzone(uint16_t dz);
uint16_t           usb_gamepad_get_deadzone(void);
/* Stick center calibration: sample the sticks at rest, store the offset, subtract it before the deadzone. */
void               usb_gamepad_center_cal_start(void);
int                usb_gamepad_center_cal_finish(int *rejected_mask); /* returns bitmask of calibrated slots */
void               usb_gamepad_center_reset(void);
void               usb_gamepad_get_center(int slot, int16_t out[4]);  /* lx, ly, rx, ry */
void               usb_gamepad_set_battery(int pct);
void               usb_gamepad_set_battery_slot(int slot, int pct);
void               usb_gamepad_set_headset(bool plugged);
void               usb_gamepad_disconnect(void);
void               usb_gamepad_uninstall(void);

void usb_gamepad_send(uint32_t stadia_buttons,
                      int32_t lx, int32_t ly,
                      int32_t rx, int32_t ry,
                      uint32_t lt, uint32_t rt);
void usb_gamepad_send_slot(int slot,
                           uint32_t stadia_buttons,
                           int32_t lx, int32_t ly,
                           int32_t rx, int32_t ry,
                           uint32_t lt, uint32_t rt);
void usb_gamepad_get_latest_input(uint32_t *buttons,
                                  int32_t *lx, int32_t *ly,
                                  int32_t *rx, int32_t *ry,
                                  uint8_t *lt, uint8_t *rt);
void usb_gamepad_get_latest_input_slot(int slot,
                                       uint32_t *buttons,
                                       int32_t *lx, int32_t *ly,
                                       int32_t *rx, int32_t *ry,
                                       uint8_t *lt, uint8_t *rt);
void usb_gamepad_reset(void);
void usb_gamepad_reset_slot(int slot);
void usb_gamepad_keepalive_tick(void);

#endif /* USB_GAMEPAD_H */
