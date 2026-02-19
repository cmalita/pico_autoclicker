/*
 * Autoclicker for Raspberry Pi Pico 2 W
 * Presents as Logitech USB Optical Mouse.
 * - 10 second delay after plug-in before any action
 * - Clicks once every 5-15 seconds (random interval)
 */

#include <stdlib.h>
#include <stdbool.h>
#include "bsp/board_api.h"
#include "tusb.h"
#include "usb_descriptors.h"

enum {
  BLINK_NOT_MOUNTED = 250,
  BLINK_MOUNTED     = 1000,
  BLINK_SUSPENDED   = 2500,
};

static uint32_t blink_interval_ms = BLINK_NOT_MOUNTED;

#define BOOT_DELAY_MS          10000u   // 10 seconds after plug-in
#define CLICK_INTERVAL_MIN_MS  5000u    // 5 seconds
#define CLICK_INTERVAL_MAX_MS  15000u   // 15 seconds
#define CLICK_DOWN_MS          50
#define CLICK_UP_MS            50

typedef enum {
  STATE_BOOT_DELAY,
  STATE_CLICK_DOWN,
  STATE_CLICK_UP,
  STATE_WAIT_NEXT,
} autoclick_state_t;

static autoclick_state_t state = STATE_BOOT_DELAY;
static uint32_t state_start_ms = 0;
static bool rand_seeded = false;

static uint32_t random_range(uint32_t lo, uint32_t hi)
{
  if (!rand_seeded) {
    srand((unsigned)board_millis());
    rand_seeded = true;
  }
  if (lo >= hi) return lo;
  uint32_t range = hi - lo + 1;
  return lo + (rand() % range);
}

static void send_mouse_buttons(uint8_t buttons)
{
  if (!tud_hid_ready()) return;
  tud_hid_mouse_report(REPORT_ID_MOUSE, buttons, 0, 0, 0, 0);
}

static void autoclicker_task(void);
static void led_blinking_task(void);

int main(void)
{
  board_init();
  tud_init(BOARD_TUD_RHPORT);
  if (board_init_after_tusb) {
    board_init_after_tusb();
  }

  while (1) {
    tud_task();
    led_blinking_task();
    autoclicker_task();
  }
}

void tud_mount_cb(void)
{
  blink_interval_ms = BLINK_MOUNTED;
  state = STATE_BOOT_DELAY;
  state_start_ms = board_millis();
}

void tud_umount_cb(void)
{
  blink_interval_ms = BLINK_NOT_MOUNTED;
}

void tud_suspend_cb(bool remote_wakeup_en)
{
  (void)remote_wakeup_en;
  blink_interval_ms = BLINK_SUSPENDED;
}

void tud_resume_cb(void)
{
  blink_interval_ms = tud_mounted() ? BLINK_MOUNTED : BLINK_NOT_MOUNTED;
}

static void autoclicker_task(void)
{
  if (!tud_mounted()) return;

  uint32_t now = board_millis();
  uint32_t elapsed = now - state_start_ms;

  switch (state) {
    case STATE_BOOT_DELAY:
      if (elapsed >= BOOT_DELAY_MS) {
        state = STATE_CLICK_DOWN;
        state_start_ms = now;
      }
      break;

    case STATE_CLICK_DOWN:
      if (elapsed >= CLICK_DOWN_MS) {
        send_mouse_buttons(1);  // left button down
        state = STATE_CLICK_UP;
        state_start_ms = now;
      }
      break;

    case STATE_CLICK_UP:
      if (elapsed >= CLICK_UP_MS) {
        send_mouse_buttons(0);  // left button up
        state = STATE_WAIT_NEXT;
        state_start_ms = now;
      }
      break;

    case STATE_WAIT_NEXT: {
      uint32_t wait_ms = random_range(CLICK_INTERVAL_MIN_MS, CLICK_INTERVAL_MAX_MS);
      if (elapsed >= wait_ms) {
        state = STATE_CLICK_DOWN;
        state_start_ms = now;
      }
      break;
    }
  }
}

void tud_hid_report_complete_cb(uint8_t instance, uint8_t const* report, uint16_t len)
{
  (void)instance;
  (void)report;
  (void)len;
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen)
{
  (void)instance;
  (void)report_id;
  (void)report_type;
  (void)buffer;
  (void)reqlen;
  return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize)
{
  (void)instance;
  (void)report_id;
  (void)report_type;
  (void)buffer;
  (void)bufsize;
}

void led_blinking_task(void)
{
  static uint32_t start_ms = 0;
  static bool led_state = false;

  if (!blink_interval_ms) return;
  if (board_millis() - start_ms < blink_interval_ms) return;
  start_ms += blink_interval_ms;
  board_led_write(led_state);
  led_state = !led_state;
}
