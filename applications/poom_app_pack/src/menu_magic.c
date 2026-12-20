// MAGIC POOM BALL, by Jay Chugstein
// SPDX-License-Identifier: MIT
//
// The hardware side: the motion chip, the screen, the lights, the buzzer, the buttons and the save.
// The die, the liquid and the answers are in magic_core.c, which can also be tested on a computer.
//
// The screen and the motion chip share one wire, which the firmware runs at 100 kHz. Both are made for
// 400, so while this is open they get their own 400 kHz connection. If that doesn't answer cleanly, it
// carries on at the firmware's speed.

#include "menu_magic.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "Arduboy2.h"
#include "bsp_pong.h"
#include "button_driver.h"
#include "buzzer.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2c.h"
#include "input_events.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "poom_imu_stream.h"
#include "poom_led_rainbow.h"
#include "poom_sbus.h"
#include "magic_core.h"
#include "ws2812.h"

#define MGX_TAG "magicpoom"
#define MGX_STACK (8192U)
#define MGX_PRIO (4U)
#define MGX_FRAME_US (20000LL)      /* 50 pictures a second, when there's time */
#define MGX_MENU_RESUME "poom/menu/resume"
#define MGX_NVS "magicpoom"
#define MGX_LED_MOST (3800U)         /* all the light values added up: about 300 mA. Full white on all nine would be 540 */
#define MGX_WIRE_HZ (400000U)
#define MGX_WIRE_MS (20)

#define IMU_ADDR (0x6BU)
#define IMU_WHO_AM_I (0x0FU)
#define IMU_ID (0x6AU)
#define IMU_GYRO (0x22U)

#define SCREEN_ADDR (0x3CU)
#define SCREEN_FIRST_COLUMN (2U)     /* this screen's memory is a little wider than its glass */

static TaskHandle_t s_task;
static volatile bool s_active;
static bool s_subscribed;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static uint8_t s_press[16];
static volatile uint8_t s_head, s_tail;
static mg_t *s_g;
static uint8_t *s_shown;             /* what's on the screen now */
static bool s_shown_ok;
static i2c_master_dev_handle_t s_imu, s_screen;
static ws2812_strip_t s_strip;
static bool s_strip_ok, s_rainbow_was;
static uint8_t s_led_last[MG_LEDS][3];

/* ------------------------------------------------------------------ the wire */

static bool imu_read_(uint8_t reg, uint8_t *to, uint16_t len)
{
    bool ok;
    i2c_lock();
    if (s_imu != NULL)
    {
        ok = (i2c_master_transmit_receive(s_imu, &reg, 1U, to, len, MGX_WIRE_MS) == ESP_OK);
    }
    else
    {
        i2c_start();
        ok = (i2c_tx_dev(IMU_ADDR, &reg, 1U, false, true) == 0U) && (i2c_rx_dev(IMU_ADDR, to, len) == 0U);
    }
    i2c_unlock();
    return ok;
}

static bool imu_write_(uint8_t reg, uint8_t value)
{
    uint8_t b[2] = {reg, value};
    bool ok;
    i2c_lock();
    if (s_imu != NULL)
    {
        ok = (i2c_master_transmit(s_imu, b, sizeof(b), MGX_WIRE_MS) == ESP_OK);
    }
    else
    {
        i2c_start();
        ok = (i2c_tx_dev(IMU_ADDR, b, sizeof(b), true, true) == 0U);
    }
    i2c_unlock();
    return ok;
}

static void wire_slow_(void)
{
    i2c_lock();
    if (s_imu != NULL)
    {
        (void)i2c_master_bus_rm_device(s_imu);
        s_imu = NULL;
    }
    if (s_screen != NULL)
    {
        (void)i2c_master_bus_rm_device(s_screen);
        s_screen = NULL;
    }
    i2c_unlock();
}

/* opens the fast connection, and only keeps it if the chip answers right every time */
static bool wire_fast_(void)
{
    i2c_master_bus_handle_t bus = NULL;
    if ((i2c_master_get_bus_handle(I2C_PORT_NUM, &bus) != ESP_OK) || (bus == NULL))
    {
        return false;
    }
    i2c_device_config_t cfg = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = IMU_ADDR, .scl_speed_hz = MGX_WIRE_HZ};
    i2c_lock();
    bool ok = (i2c_master_bus_add_device(bus, &cfg, &s_imu) == ESP_OK);
    cfg.device_address = SCREEN_ADDR;
    ok = ok && (i2c_master_bus_add_device(bus, &cfg, &s_screen) == ESP_OK);
    i2c_unlock();
    for (int i = 0; ok && (i < 60); ++i)
    {
        uint8_t id = 0U;
        ok = imu_read_(IMU_WHO_AM_I, &id, 1U) && (id == IMU_ID);
    }
    static const uint8_t nop[2] = {0x00U, 0xE3U};
    for (int i = 0; ok && (i < 20); ++i)
    {
        i2c_lock();
        ok = (i2c_master_transmit(s_screen, nop, sizeof(nop), MGX_WIRE_MS) == ESP_OK);
        i2c_unlock();
    }
    if (!ok)
    {
        wire_slow_();
    }
    return ok;
}

/* ------------------------------------------------------------------ the motion chip */

static bool imu_start_(void)
{
    return imu_write_(0x0AU, 0x00U) &&      /* nothing stored up: only what's happening now matters */
           imu_write_(0x12U, 0x44U) &&      /* whole readings only, and let long reads run on */
           imu_write_(0x10U, 0x58U) &&      /* movement: 208 a second, up to 4 g */
           imu_write_(0x17U, 0x00U) &&
           imu_write_(0x11U, 0x5CU) &&      /* turning: 208 a second, up to 2000 degrees a second */
           imu_write_(0x16U, 0x00U);
}

static bool imu_now_(mg_t *g)
{
    int16_t r[6];
    if (!imu_read_(IMU_GYRO, (uint8_t *)r, sizeof(r)))
    {
        return false;
    }
    const float a[3] = {(float)r[3] * 0.000122f, (float)r[4] * 0.000122f, (float)r[5] * 0.000122f};
    const float d[3] = {(float)r[0] * 0.07f, (float)r[1] * 0.07f, (float)r[2] * 0.07f};
    mg_motion(g, a, d);
    return true;
}

/* ------------------------------------------------------------------ the screen */

static bool screen_send_(int page, int x, const uint8_t *from, int n)
{
    static uint8_t b[MG_W + 1];
    const uint8_t col = (uint8_t)(x + SCREEN_FIRST_COLUMN);
    const uint8_t at[4] = {0x00U, (uint8_t)(col & 0x0FU), (uint8_t)(0x10U | (col >> 4)), (uint8_t)(0xB0U | page)};
    b[0] = 0x40U;
    (void)memcpy(&b[1], from, (size_t)n);
    i2c_lock();
    const bool ok = (i2c_master_transmit(s_screen, at, sizeof(at), MGX_WIRE_MS) == ESP_OK) &&
                    (i2c_master_transmit(s_screen, b, (size_t)n + 1U, MGX_WIRE_MS) == ESP_OK);
    i2c_unlock();
    return ok;
}

/* sends only what changed */
static void screen_push_(const uint8_t *fb)
{
    if (s_screen == NULL)
    {
        (void)memcpy(poom_arduboy_get_buffer(), fb, MG_W * MG_H / 8);
        poom_arduboy_display();
        return;
    }
    for (int page = 0; page < (MG_H / 8); ++page)
    {
        const uint8_t *now = &fb[page * MG_W];
        uint8_t *was = &s_shown[page * MG_W];
        int x = 0;
        while (x < MG_W)
        {
            while (s_shown_ok && (x < MG_W) && (now[x] == was[x]))
            {
                ++x;
            }
            if (x >= MG_W)
            {
                break;
            }
            const int start = x;
            int last = x;
            for (; (x < MG_W) && ((x - last) < 8); ++x)
            {
                if (!s_shown_ok || (now[x] != was[x]))
                {
                    last = x;
                }
            }
            if (!screen_send_(page, start, &now[start], last - start + 1))
            {
                s_shown_ok = false;          /* send it all again next time */
                return;
            }
            (void)memcpy(&was[start], &now[start], (size_t)(last - start + 1));
        }
    }
    s_shown_ok = true;
}

/* ------------------------------------------------------------------ lights */

static void leds_begin_(void)
{
    s_rainbow_was = poom_led_rainbow_deinit();
    s_strip_ok = (ws2812_init(&s_strip, PIN_NUM_WS2812, PIN_NUM_LEDS, false, (10 * 1000 * 1000)) == ESP_OK);
    if (s_strip_ok)
    {
        ws2812_set_brightness(&s_strip, 255U);
        ws2812_clear(&s_strip);
        (void)ws2812_show(&s_strip);
    }
    (void)memset(s_led_last, 0, sizeof(s_led_last));
}

static void leds_push_(const mg_t *g)
{
    if (!s_strip_ok || (memcmp(s_led_last, g->leds, sizeof(s_led_last)) == 0))
    {
        return;
    }
    (void)memcpy(s_led_last, g->leds, sizeof(s_led_last));
    /* as bright as they go, unless so many are lit at once that it would ask too much of the battery */
    uint32_t sum = 0U;
    for (int i = 0; i < MG_LEDS; ++i)
    {
        sum += (uint32_t)g->leds[i][0] + g->leds[i][1] + g->leds[i][2];
    }
    const uint32_t k = (sum > MGX_LED_MOST) ? ((MGX_LED_MOST * 256U) / sum) : 256U;
    for (int i = 0; (i < MG_LEDS) && (i < PIN_NUM_LEDS); ++i)
    {
        ws2812_set_pixel(&s_strip, i, (uint8_t)((g->leds[i][0] * k) >> 8), (uint8_t)((g->leds[i][1] * k) >> 8), (uint8_t)((g->leds[i][2] * k) >> 8), 0);
    }
    (void)ws2812_show(&s_strip);
}

static void leds_end_(void)
{
    if (s_strip_ok)
    {
        ws2812_clear(&s_strip);
        (void)ws2812_show(&s_strip);
        ws2812_deinit(&s_strip);
        s_strip_ok = false;
    }
    poom_led_rainbow_init();
    if (s_rainbow_was)
    {
        (void)poom_led_rainbow_start();
    }
}

/* ------------------------------------------------------------------ the buzzer */

/* the firmware's own buzzer call waits for each note to end. This sets the note and carries on */
static void buzz_(uint16_t hz, uint8_t loud)
{
    static uint16_t was_hz;
    static uint8_t was_loud;
    if ((hz == was_hz) && (loud == was_loud))
    {
        return;
    }
    if ((hz >= 100U) && (hz != was_hz))
    {
        (void)ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, hz);
    }
    (void)ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, (hz >= 100U) ? ((4096U * loud * loud) / 10000U) : 0U);
    (void)ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    was_hz = hz;
    was_loud = loud;
}

/* ------------------------------------------------------------------ buttons and the save */

static void button_cb_(const poom_sbus_msg_t *msg, void *ctx)
{
    button_event_msg_t ev;
    (void)ctx;
    if (!s_active || (msg == NULL) || (msg->len < sizeof(ev)))
    {
        return;
    }
    (void)memcpy(&ev, msg->data, sizeof(ev));
    if (ev.event != BUTTON_PRESS_DOWN)
    {
        return;
    }
    uint8_t b;
    switch (ev.button)
    {
        case BUTTON_A: b = MG_A; break;
        case BUTTON_B: b = MG_B; break;
        case BUTTON_UP: b = MG_UP; break;
        case BUTTON_DOWN: b = MG_DOWN; break;
        case BUTTON_LEFT: b = MG_LEFT; break;
        case BUTTON_RIGHT: b = MG_RIGHT; break;
        default: return;
    }
    portENTER_CRITICAL(&s_lock);
    const uint8_t next = (uint8_t)((s_head + 1U) % sizeof(s_press));
    if (next != s_tail)
    {
        s_press[s_head] = b;
        s_head = next;
    }
    portEXIT_CRITICAL(&s_lock);
}

static void save_(const mg_t *g)
{
    nvs_handle_t h;
    if (nvs_open(MGX_NVS, NVS_READWRITE, &h) == ESP_OK)
    {
        (void)nvs_set_u8(h, "mute", g->mute ? 1U : 0U);
        (void)nvs_set_u8(h, "way", g->up_known ? (uint8_t)(g->up + 1) : 0U);
        (void)nvs_commit(h);
        nvs_close(h);
    }
}

static void load_(mg_t *g)
{
    nvs_handle_t h;
    uint8_t mute = 0U;
    uint8_t way = 0U;
    if (nvs_open(MGX_NVS, NVS_READONLY, &h) == ESP_OK)
    {
        (void)nvs_get_u8(h, "mute", &mute);
        (void)nvs_get_u8(h, "way", &way);
        nvs_close(h);
    }
    g->mute = (mute == 1U);
    g->up_known = (way >= 1U) && (way <= 4U);
    g->up = g->up_known ? (int8_t)(way - 1U) : 2;
}

/* ------------------------------------------------------------------ running it */

static void finish_(void)
{
    s_active = false;
    if (s_subscribed)
    {
        (void)poom_sbus_unsubscribe_cb("input/button", button_cb_, "menu_magic");
        s_subscribed = false;
    }
    heap_caps_free(s_shown);
    s_shown = NULL;
    heap_caps_free(s_g);
    s_g = NULL;
    const uint8_t token = 1U;
    (void)poom_sbus_publish(MGX_MENU_RESUME, &token, sizeof(token), 0);
}

static void task_(void *arg)
{
    mg_t *const g = s_g;
    (void)arg;
    leds_begin_();
    const bool found = poom_imu_stream_try_init();     /* wakes the chip, and puts it on the firmware's list */
    const bool fast = wire_fast_();
    bool chip = found && imu_start_();
    load_(g);
    mg_init(g, esp_random(), (uint32_t)(esp_timer_get_time() / 1000LL));
    buzzer_init(PIN_NUM_BUZZER);
    g->no_chip = !chip;
    s_shown_ok = false;
    ESP_LOGI(MGX_TAG, "wire %s, motion chip %s", fast ? "fast" : "slow", chip ? "ok" : "missing");

    int64_t next = esp_timer_get_time();
    int64_t last = next - MGX_FRAME_US;
    int64_t retry = 0;
    uint8_t misses = 0U;
    while (!g->quit)
    {
        const int64_t t = esp_timer_get_time();
        if (chip)
        {
            if (imu_now_(g))
            {
                misses = 0U;
            }
            else if (++misses > 10U)
            {
                chip = false;
                g->no_chip = true;
                retry = t + 3000000LL;
            }
        }
        else if (t > retry)
        {
            retry = t + 3000000LL;
            chip = imu_start_();
            g->no_chip = !chip;
            misses = 0U;
        }
        for (;;)
        {
            portENTER_CRITICAL(&s_lock);
            const bool any = (s_tail != s_head);
            const uint8_t b = s_press[s_tail];
            if (any)
            {
                s_tail = (uint8_t)((s_tail + 1U) % sizeof(s_press));
            }
            portEXIT_CRITICAL(&s_lock);
            if (!any)
            {
                break;
            }
            mg_press(g, b, (uint32_t)(esp_timer_get_time() / 1000LL));
        }
        const int64_t at = esp_timer_get_time();
        mg_tick(g, (float)(at - last) * 1e-6f, (uint32_t)(at / 1000LL));
        last = at;
        buzz_(g->tone, g->loud);
        leds_push_(g);
        if (chip)
        {
            (void)imu_now_(g);           /* a second look, so a quick shake isn't missed */
        }
        screen_push_(g->fb);

        if (g->save_dirty)
        {
            g->save_dirty = false;       /* saved right away, in case it's just switched off */
            save_(g);
        }
        const int64_t end = esp_timer_get_time();
        next += MGX_FRAME_US;
        if (next < end)
        {
            next = end;
        }
        const TickType_t rest = pdMS_TO_TICKS((uint32_t)((next - end) / 1000LL));
        vTaskDelay((rest > 0U) ? rest : 1U);
    }

    /* ---- leaving: everything back the way it was ---- */
    s_active = false;
    save_(g);
    buzz_(0U, 0U);
    wire_slow_();
    (void)poom_imu_stream_try_init();
    leds_end_();
    poom_arduboy_set_x_shift((int8_t)POOM_ARDUBOY_OLED_X_SHIFT);   /* also makes the firmware redraw everything */
    poom_arduboy_clear();
    poom_arduboy_display();
    s_task = NULL;
    finish_();
    vTaskDelete(NULL);
}

void menu_magic_show(void)
{
    if (s_task != NULL)
    {
        return;
    }
    s_g = (mg_t *)heap_caps_calloc(1U, sizeof(mg_t), MALLOC_CAP_8BIT);
    s_shown = (uint8_t *)heap_caps_calloc(1U, MG_W * MG_H / 8, MALLOC_CAP_8BIT);
    s_head = 0U;
    s_tail = 0U;
    if ((s_g == NULL) || (s_shown == NULL))
    {
        finish_();
        return;
    }
    s_active = true;
    s_subscribed = poom_sbus_subscribe_cb("input/button", button_cb_, "menu_magic");
    if (!s_subscribed || (xTaskCreate(task_, "magicpoom", MGX_STACK, NULL, MGX_PRIO, &s_task) != pdPASS))
    {
        s_task = NULL;
        finish_();
    }
}
