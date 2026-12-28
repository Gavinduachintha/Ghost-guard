#include "ui_hud.h"
#include "cybsp.h"
#include "st7789v.h"
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define DEG_TO_RAD (0.0174532925f)
#define RAD_TO_DEG (57.2957795f)
#define DIAL_CX 175
#define DIAL_CY 76
#define DIAL_R 48
#define NEEDLE_LEN 34

#ifndef CYBSP_USER_BTN1_PORT
#define CYBSP_USER_BTN1_PORT CYBSP_USER_BTN_PORT
#define CYBSP_USER_BTN1_PIN  CYBSP_USER_BTN_PIN
#endif

typedef enum {
    SCREEN_OVERVIEW = 0,
    SCREEN_COMPASS  = 1,
    SCREEN_LEVEL    = 2,
    SCREEN_COUNT    = 3
} ui_screen_t;

static cy_stc_scb_spi_context_t tft_spi_ctx;
static ui_screen_t current_screen = SCREEN_OVERVIEW;
static bool display_on = true;

static int16_t prev_nx = DIAL_CX;
static int16_t prev_ny = DIAL_CY - NEEDLE_LEN;
static int16_t prev_sx = DIAL_CX;
static int16_t prev_sy = DIAL_CY + (NEEDLE_LEN / 2);
static int16_t prev_bx = DIAL_CX;
static int16_t prev_by = DIAL_CY;

/* =========================================================
 * UTILITY FUNCTIONS
 * ========================================================= */
static const char *heading_to_cardinal(float deg) {
    static const char *dirs[8] = {"N ", "NE", "E ", "SE", "S ", "SW", "W ", "NW"};
    while (deg < 0.0f) {
        deg += 360.0f;
    }
    return dirs[(int)((deg + 22.5f) / 45.0f) & 7];
}

/* =========================================================
 * WELCOME SCREEN
 * ========================================================= */
static void draw_welcome_screen(void) {
    ST7789_FillScreen(COLOR_BLACK);
    ST7789_FillRect(0, 0, 240, 4, COLOR_CYAN);
    ST7789_FillRect(0, 131, 240, 4, COLOR_CYAN);
    ST7789_FillRect(0, 0, 4, 135, COLOR_CYAN);
    ST7789_FillRect(236, 0, 4, 135, COLOR_CYAN);
    ST7789_DrawCircle(36, 67, 22, COLOR_BLUE);
    ST7789_DrawCircle(36, 67, 14, COLOR_CYAN);
    ST7789_DrawCircle(36, 67, 6, COLOR_GREEN);
    ST7789_DrawLine(36, 67, 54, 52, COLOR_GREEN);
    ST7789_DrawString(68, 36, "GHOSTGUARD", COLOR_WHITE, COLOR_BLACK, 2);
    ST7789_DrawString(68, 60, "PSoC Edge E84", COLOR_CYAN, COLOR_BLACK, 1);
    ST7789_DrawString(68, 74, "Sensor Fusion HUD", COLOR_GRAY, COLOR_BLACK, 1);
    ST7789_DrawString(68, 96, "INITIALIZING...", COLOR_YELLOW, COLOR_BLACK, 1);
    for (uint16_t w = 0; w <= 150; w += 15) {
        ST7789_FillRect(68, 110, w, 6, COLOR_GREEN);
        Cy_SysLib_Delay(80);
    }
    Cy_SysLib_Delay(300);
}

/* =========================================================
 * MAIN OVERVIEW SCREEN TEMPLATE
 * ========================================================= */
static void draw_overview_template(void) {
    ST7789_FillScreen(COLOR_BLACK);

    /* HEADER */
    ST7789_FillRect(0, 0, 240, 19, COLOR_BLUE);
    ST7789_DrawString(5, 5, "GHOSTGUARD", COLOR_WHITE, COLOR_BLUE, 1);
    ST7789_DrawString(172, 5, "SYS: ONLINE", COLOR_GREEN, COLOR_BLUE, 1);

    /* MAGNETOMETER PANEL */
    ST7789_DrawString(5, 25, "MAGNETOMETER", COLOR_CYAN, COLOR_BLACK, 1);
    ST7789_FillRect(5, 38, 230, 1, COLOR_GRAY);
    ST7789_DrawString(5, 43, "X:", COLOR_GRAY, COLOR_BLACK, 1);
    ST7789_DrawString(5, 55, "Y:", COLOR_GRAY, COLOR_BLACK, 1);
    ST7789_DrawString(5, 67, "Z:", COLOR_GRAY, COLOR_BLACK, 1);

    /* IMU PANEL */
    ST7789_FillRect(120, 25, 1, 57, COLOR_GRAY);
    ST7789_DrawString(128, 25, "IMU", COLOR_GREEN, COLOR_BLACK, 1);
    ST7789_FillRect(128, 38, 107, 1, COLOR_GRAY);
    ST7789_DrawString(128, 43, "ACC:", COLOR_GRAY, COLOR_BLACK, 1);
    ST7789_DrawString(128, 57, "GYR:", COLOR_GRAY, COLOR_BLACK, 1);

    /* ENVIRONMENT PANEL */
    ST7789_FillRect(5, 84, 230, 1, COLOR_GRAY);
    ST7789_DrawString(5, 90, "ENVIRONMENT", COLOR_YELLOW, COLOR_BLACK, 1);

    /* FOOTER */
    ST7789_FillRect(0, 117, 240, 18, COLOR_BLUE);
    ST7789_DrawString(5, 122, "SENSOR FUSION", COLOR_WHITE, COLOR_BLUE, 1);
    ST7789_DrawString(158, 122, "01 / 03", COLOR_CYAN, COLOR_BLUE, 1);
}

/* =========================================================
 * SCREEN TEMPLATE
 * ========================================================= */
static void draw_screen_template(ui_screen_t scr) {
    ST7789_FillScreen(COLOR_BLACK);
    prev_nx = DIAL_CX;
    prev_ny = DIAL_CY - NEEDLE_LEN;
    prev_sx = DIAL_CX;
    prev_sy = DIAL_CY + (NEEDLE_LEN / 2);
    prev_bx = DIAL_CX;
    prev_by = DIAL_CY;

    if (scr == SCREEN_OVERVIEW) {
        draw_overview_template();
    } else if (scr == SCREEN_COMPASS) {
        ST7789_FillRect(0, 0, 240, 18, COLOR_BLUE);
        ST7789_DrawString(6, 5, "2/3 DIGITAL COMPASS", COLOR_WHITE, COLOR_BLUE, 1);
        ST7789_DrawString(6, 30, "HEADING:", COLOR_CYAN, COLOR_BLACK, 1);
        ST7789_DrawString(6, 74, "DIR:", COLOR_CYAN, COLOR_BLACK, 1);
        ST7789_DrawCircle(DIAL_CX, DIAL_CY, DIAL_R, COLOR_CYAN);
        ST7789_DrawCircle(DIAL_CX, DIAL_CY, DIAL_R - 1, COLOR_GRAY);
        ST7789_DrawString(DIAL_CX - 3, DIAL_CY - DIAL_R + 4, "N", COLOR_RED, COLOR_BLACK, 1);
        ST7789_DrawString(DIAL_CX - 3, DIAL_CY + DIAL_R - 11, "S", COLOR_WHITE, COLOR_BLACK, 1);
        ST7789_DrawString(DIAL_CX + DIAL_R - 10, DIAL_CY - 4, "E", COLOR_WHITE, COLOR_BLACK, 1);
        ST7789_DrawString(DIAL_CX - DIAL_R + 5, DIAL_CY - 4, "W", COLOR_WHITE, COLOR_BLACK, 1);
    } else if (scr == SCREEN_LEVEL) {
        ST7789_FillRect(0, 0, 240, 18, COLOR_BLUE);
        ST7789_DrawString(6, 5, "3/3 BUBBLE LEVEL", COLOR_WHITE, COLOR_BLUE, 1);
        ST7789_DrawString(6, 32, "ROLL:", COLOR_GREEN, COLOR_BLACK, 1);
        ST7789_DrawString(6, 74, "PITCH:", COLOR_GREEN, COLOR_BLACK, 1);
        ST7789_DrawCircle(DIAL_CX, DIAL_CY, DIAL_R, COLOR_GREEN);
        ST7789_DrawCircle(DIAL_CX, DIAL_CY, 12, COLOR_GRAY);
        ST7789_DrawLine(DIAL_CX - DIAL_R, DIAL_CY, DIAL_CX + DIAL_R, DIAL_CY, COLOR_GRAY);
        ST7789_DrawLine(DIAL_CX, DIAL_CY - DIAL_R, DIAL_CX, DIAL_CY + DIAL_R, COLOR_GRAY);
    }
}

/* =========================================================
 * INITIALIZATION
 * ========================================================= */
void UI_Init(void) {
    const st7789_cfg_t lcd_cfg = {
        .spi_hw = TFT_SPI_HW,
        .spi_cfg = &TFT_SPI_config,
        .spi_ctx = &tft_spi_ctx,
        .cs_port = P16_3_PORT,
        .cs_pin = P16_3_PIN,
        .dc_port = P16_4_PORT,
        .dc_pin = P16_4_PIN,
        .rst_port = P16_5_PORT,
        .rst_pin = P16_5_PIN,
        .blk_port = P16_6_PORT,
        .blk_pin = P16_6_PIN,
    };
    ST7789_Init(&lcd_cfg);
    display_on = true;
    draw_welcome_screen();
    draw_screen_template(current_screen);
}

bool UI_IsDisplayOn(void) {
    return display_on;
}

/* =========================================================
 * BUTTON NAVIGATION & DEEP SLEEP WAKE RECOVERY
 * Short press: Switch screens
 * Long press (~1s): Turn display off and enter Deep Sleep
 * ========================================================= */
bool UI_CheckButtonAndSwitch(void) {
    static uint32_t last_state = 1UL;
    static uint32_t hold_ticks = 0UL;
    static bool long_press_handled = false;

    uint32_t now = Cy_GPIO_Read(CYBSP_USER_BTN1_PORT, CYBSP_USER_BTN1_PIN);
    bool action = false;

    /* Just woke up from Deep Sleep: turn display back on immediately */
    if (!display_on) {
        display_on = true;
        ST7789_SetPower(true);
        draw_screen_template(current_screen);
        long_press_handled = true; /* Ignore this press until button is released */
        last_state = now;
        return true;
    }

    if (now == 0UL) { /* Button held down */
        hold_ticks++;
        if (hold_ticks >= 20UL && !long_press_handled) {
            display_on = false;
            ST7789_SetPower(false);
            long_press_handled = true;
            action = true;
        }
    } else { /* Button released */
        if (last_state == 0UL && !long_press_handled) {
            current_screen = (ui_screen_t)((current_screen + 1) % SCREEN_COUNT);
            draw_screen_template(current_screen);
            action = true;
        }
        hold_ticks = 0UL;
        long_press_handled = false;
    }

    last_state = now;
    return action;
}

/* =========================================================
 * OVERVIEW RENDERER
 * ========================================================= */
static void render_overview(const sensor_state_t *s, bool env_updated) {
    char buf[40];

    /* MAGNETOMETER */
    if (s->mag_ok) {
        snprintf(buf, sizeof(buf), "%6.1f uT", s->mag_x);
        ST7789_DrawString(25, 43, buf, COLOR_WHITE, COLOR_BLACK, 1);
        snprintf(buf, sizeof(buf), "%6.1f uT", s->mag_y);
        ST7789_DrawString(25, 55, buf, COLOR_WHITE, COLOR_BLACK, 1);
        snprintf(buf, sizeof(buf), "%6.1f uT", s->mag_z);
        ST7789_DrawString(25, 67, buf, COLOR_WHITE, COLOR_BLACK, 1);
    } else {
        ST7789_DrawString(25, 43, "READ ERROR", COLOR_RED, COLOR_BLACK, 1);
        ST7789_DrawString(25, 55, "READ ERROR", COLOR_RED, COLOR_BLACK, 1);
        ST7789_DrawString(25, 67, "READ ERROR", COLOR_RED, COLOR_BLACK, 1);
    }

    /* IMU */
    if (s->imu_ok) {
        snprintf(buf, sizeof(buf), "%+.2fg", s->acc_x);
        ST7789_DrawString(165, 43, buf, COLOR_WHITE, COLOR_BLACK, 1);
        float gyr_mag = sqrtf(s->gyr_x * s->gyr_x + s->gyr_y * s->gyr_y + s->gyr_z * s->gyr_z);
        snprintf(buf, sizeof(buf), "%.1f dps", gyr_mag);
        ST7789_DrawString(165, 57, buf, COLOR_WHITE, COLOR_BLACK, 1);
    } else {
        ST7789_DrawString(165, 43, "ERROR", COLOR_RED, COLOR_BLACK, 1);
        ST7789_DrawString(165, 57, "ERROR", COLOR_RED, COLOR_BLACK, 1);
    }

    /* ENVIRONMENT */
    if (env_updated) {
        if (s->env_ok) {
            long temp = s->temp_milli;
            long hum = s->hum_milli;
            snprintf(buf, sizeof(buf), "T: %ld.%02ld C", temp / 1000, labs(temp % 1000) / 10);
            ST7789_DrawString(5, 103, buf, COLOR_YELLOW, COLOR_BLACK, 1);
            snprintf(buf, sizeof(buf), "RH: %ld.%02ld%%", hum / 1000, labs(hum % 1000) / 10);
ST7789_DrawString(128, 103, buf, COLOR_YELLOW, COLOR_BLACK, 1);
} else {
ST7789_DrawString(5, 103, "ENV: ERROR", COLOR_RED, COLOR_BLACK, 1);
ST7789_DrawString(128, 103, "RH: --", COLOR_RED, COLOR_BLACK, 1);
}
}
}
/* =========================================================
• COMPASS RENDERER
• ========================================================= */
static void render_compass(float heading_deg) {
char buf[24];
int hdg10 = (int)(heading_deg * 10.0f + 0.5f) % 3600;
if (hdg10 < 0) {
hdg10 += 3600;
}
snprintf(buf, sizeof(buf), "%3d.%d", hdg10 / 10, hdg10 % 10);
ST7789_DrawString(6, 44, buf, COLOR_YELLOW, COLOR_BLACK, 2);
ST7789_DrawString(6, 88, heading_to_cardinal(heading_deg), COLOR_WHITE, COLOR_BLACK, 2);/* Erase previous needle */
ST7789_DrawLine(DIAL_CX, DIAL_CY, prev_nx, prev_ny, COLOR_BLACK);
ST7789_DrawLine(DIAL_CX, DIAL_CY, prev_sx, prev_sy, COLOR_BLACK);/* Calculate new needle position */
float rad = heading_deg * DEG_TO_RAD;
int16_t nx = DIAL_CX + (int16_t)(sinf(rad) * NEEDLE_LEN);
int16_t ny = DIAL_CY - (int16_t)(cosf(rad) * NEEDLE_LEN);
int16_t sx = DIAL_CX - (int16_t)(sinf(rad) * (NEEDLE_LEN / 2));
int16_t sy = DIAL_CY + (int16_t)(cosf(rad) * (NEEDLE_LEN / 2));ST7789_DrawLine(DIAL_CX, DIAL_CY, nx, ny, COLOR_RED);
ST7789_DrawLine(DIAL_CX, DIAL_CY, sx, sy, COLOR_WHITE);
ST7789_FillRect(DIAL_CX - 2, DIAL_CY - 2, 5, 5, COLOR_YELLOW);prev_nx = nx;
prev_ny = ny;
prev_sx = sx;
prev_sy = sy;
}
/* =========================================================
• BUBBLE LEVEL RENDERER
• ========================================================= */
static void render_level(float acc_x, float acc_y, float acc_z) {
char buf[24];
float roll = atan2f(acc_y, acc_z) * RAD_TO_DEG;
float pitch = atan2f(-acc_x, sqrtf(acc_y * acc_y + acc_z * acc_z)) * RAD_TO_DEG;
int r10 = (int)(roll * 10.0f);
int p10 = (int)(pitch * 10.0f);snprintf(buf, sizeof(buf), "%c%2d.%d", (r10 < 0) ? '-' : '+', abs(r10) / 10, abs(r10) % 10);
ST7789_DrawString(6, 46, buf, COLOR_WHITE, COLOR_BLACK, 2);
snprintf(buf, sizeof(buf), "%c%2d.%d", (p10 < 0) ? '-' : '+', abs(p10) / 10, abs(p10) % 10);
ST7789_DrawString(6, 88, buf, COLOR_WHITE, COLOR_BLACK, 2);/* Restore reference graphics */
ST7789_FillRect(prev_bx - 4, prev_by - 4, 9, 9, COLOR_BLACK);
ST7789_DrawLine(DIAL_CX - DIAL_R, DIAL_CY, DIAL_CX + DIAL_R, DIAL_CY, COLOR_GRAY);
ST7789_DrawLine(DIAL_CX, DIAL_CY - DIAL_R, DIAL_CX, DIAL_CY + DIAL_R, COLOR_GRAY);
ST7789_DrawCircle(DIAL_CX, DIAL_CY, 12, COLOR_GRAY);/* Calculate bubble position */
int16_t bx = DIAL_CX + (int16_t)(roll * (36.0f / 45.0f));
int16_t by = DIAL_CY + (int16_t)(pitch * (36.0f / 45.0f));
if (bx < DIAL_CX - 36) bx = DIAL_CX - 36;
if (bx > DIAL_CX + 36) bx = DIAL_CX + 36;
if (by < DIAL_CY - 36) by = DIAL_CY - 36;
if (by > DIAL_CY + 36) by = DIAL_CY + 36;uint16_t color = (fabsf(roll) < 2.0f && fabsf(pitch) < 2.0f) ? COLOR_GREEN : COLOR_YELLOW;
ST7789_FillRect(bx - 4, by - 4, 9, 9, color);prev_bx = bx;
prev_by = by;
}
/* =========================================================
• MAIN UI RENDERER
• ========================================================= */
void UI_Render(const sensor_state_t *s, bool env_updated) {
if (s == NULL || !display_on) {
return;
}if (current_screen == SCREEN_OVERVIEW) {
render_overview(s, env_updated);
} else if (current_screen == SCREEN_COMPASS && s->mag_ok) {
render_compass(s->heading_deg);
} else if (current_screen == SCREEN_LEVEL && s->imu_ok) {
render_level(s->acc_x, s->acc_y, s->acc_z);
}
}
