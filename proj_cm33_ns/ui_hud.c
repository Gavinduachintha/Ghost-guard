#include "ui_hud.h"
#include "cy_rtc.h"
#include "cybsp.h"
#include "cycfg.h"
#include "st7789v.h"
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEG_TO_RAD (0.0174532925f)
#define RAD_TO_DEG (57.2957795f)
#define DIAL_CX 175
#define DIAL_CY 76
#define DIAL_R 48
#define NEEDLE_LEN 34

#ifndef CYBSP_USER_BTN1_PORT
#define CYBSP_USER_BTN1_PORT CYBSP_USER_BTN_PORT
#define CYBSP_USER_BTN1_PIN CYBSP_USER_BTN_PIN
#endif

#define EXT_BTN_NEXT_PORT P16_2_PORT
#define EXT_BTN_NEXT_PIN P16_2_PIN
#define EXT_BTN_SLEEP_PORT P16_7_PORT
#define EXT_BTN_SLEEP_PIN P16_7_PIN

extern volatile bool g_builtin_btn_fired;
extern volatile bool g_btn_next_fired;
extern volatile bool g_btn_sleep_fired;

typedef enum {
	SCREEN_HOME = 0,
	SCREEN_OVERVIEW = 1,
	SCREEN_COMPASS = 2,
	SCREEN_LEVEL = 3,
	SCREEN_COUNT = 4
} ui_screen_t;

static cy_stc_scb_spi_context_t tft_spi_ctx;
static ui_screen_t current_screen = SCREEN_HOME;
static bool display_on = true;
static bool clock_synced = false;

static int8_t last_drawn_sec = -1;
static int8_t last_drawn_min = -1;

/* Needle & bubble history */
static int16_t prev_nx = DIAL_CX;
static int16_t prev_ny = DIAL_CY - NEEDLE_LEN;
static int16_t prev_sx = DIAL_CX;
static int16_t prev_sy = DIAL_CY + (NEEDLE_LEN / 2);
static int16_t prev_bx = DIAL_CX;
static int16_t prev_by = DIAL_CY;

/* =========================================================
 * HARDWARE RTC HELPERS (KEEPS COUNTING DURING DEEP SLEEP)
 * ========================================================= */
static uint8_t calc_weekday_1_to_7(uint16_t y, uint8_t m, uint8_t d) {
	static const uint8_t t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
	if (m < 3) {
		y -= 1;
	}
	return (uint8_t)(((y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7) + 1);
}

static void hw_rtc_init_and_seed(void) {
#ifdef CYBSP_RTC_HW
	Cy_RTC_Init(&CYBSP_RTC_config);
#endif

	cy_stc_rtc_config_t rtc_time = {0};
	Cy_RTC_GetDateAndTime(&rtc_time);

	if (rtc_time.year < 25U) {
		static const char *months = "JanFebMarAprMayJunJulAugSepOctNovDec";
		char m_str[4] = {0};
		int d = 30, y = 2026, hh = 17, mm = 8, ss = 0;

		uint8_t mon = 12U;
		if (sscanf(__DATE__, "%3s %d %d", m_str, &d, &y) == 3) {
			const char *p = strstr(months, m_str);
			if (p != NULL) {
				mon = (uint8_t)((p - months) / 3 + 1);
			}
		}
		sscanf(__TIME__, "%d:%d:%d", &hh, &mm, &ss);

		rtc_time.sec = (uint32_t)ss;
		rtc_time.min = (uint32_t)mm;
		rtc_time.hour = (uint32_t)hh;
		rtc_time.hrFormat = CY_RTC_24_HOURS;
		rtc_time.dayOfWeek = calc_weekday_1_to_7((uint16_t)y, mon, (uint8_t)d);
		rtc_time.date = (uint32_t)d;
		rtc_time.month = (uint32_t)mon;
		rtc_time.year = (uint32_t)(y % 100);

		for (uint8_t retry = 0; retry < 10U; retry++) {
			if (Cy_RTC_SetDateAndTime(&rtc_time) == CY_RTC_SUCCESS) {
				break;
			}
			Cy_SysLib_Delay(10);
		}
	}
}

static const char *heading_to_cardinal(float deg) {
	static const char *dirs[8] = {"N ", "NE", "E ", "SE",
								  "S ", "SW", "W ", "NW"};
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
 * SCREEN 1: PHONE-STYLE HOME / LOCK SCREEN TEMPLATE
 * ========================================================= */
static void draw_home_template(void) {
	ST7789_FillScreen(COLOR_BLACK);

	/* Top Phone Status Bar */
	ST7789_FillRect(0, 0, 240, 16, COLOR_BLUE);
	ST7789_DrawString(6, 4, "GHOSTGUARD", COLOR_WHITE, COLOR_BLUE, 1);
	ST7789_DrawString(166, 4, clock_synced ? "WIFI: NTP" : "RTC: BAK",
					  clock_synced ? COLOR_GREEN : COLOR_YELLOW, COLOR_BLUE, 1);

	/* Subtle accent divider above bottom quick-glance bar */
	ST7789_FillRect(12, 108, 216, 1, COLOR_GRAY);

	/* Page indicator dots (4 screens: [o . . .]) */
	ST7789_FillRect(104, 128, 8, 3, COLOR_CYAN);
	ST7789_FillRect(115, 128, 4, 3, COLOR_GRAY);
	ST7789_FillRect(122, 128, 4, 3, COLOR_GRAY);
	ST7789_FillRect(129, 128, 4, 3, COLOR_GRAY);

	last_drawn_sec = -1;
	last_drawn_min = -1;
}

/* =========================================================
 * SCREEN 2: OVERVIEW SCREEN TEMPLATE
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
	ST7789_DrawString(158, 122, "02 / 04", COLOR_CYAN, COLOR_BLUE, 1);
}

/* =========================================================
 * SCREEN TEMPLATE DISPATCHER
 * ========================================================= */
static void draw_screen_template(ui_screen_t scr) {
	ST7789_FillScreen(COLOR_BLACK);
	prev_nx = DIAL_CX;
	prev_ny = DIAL_CY - NEEDLE_LEN;
	prev_sx = DIAL_CX;
	prev_sy = DIAL_CY + (NEEDLE_LEN / 2);
	prev_bx = DIAL_CX;
	prev_by = DIAL_CY;

	if (scr == SCREEN_HOME) {
		draw_home_template();
	} else if (scr == SCREEN_OVERVIEW) {
		draw_overview_template();
	} else if (scr == SCREEN_COMPASS) {
		ST7789_FillRect(0, 0, 240, 18, COLOR_BLUE);
		ST7789_DrawString(6, 5, "3/4 DIGITAL COMPASS", COLOR_WHITE, COLOR_BLUE,
						  1);
		ST7789_DrawString(6, 30, "HEADING:", COLOR_CYAN, COLOR_BLACK, 1);
		ST7789_DrawString(6, 74, "DIR:", COLOR_CYAN, COLOR_BLACK, 1);
		ST7789_DrawCircle(DIAL_CX, DIAL_CY, DIAL_R, COLOR_CYAN);
		ST7789_DrawCircle(DIAL_CX, DIAL_CY, DIAL_R - 1, COLOR_GRAY);
		ST7789_DrawString(DIAL_CX - 3, DIAL_CY - DIAL_R + 4, "N", COLOR_RED,
						  COLOR_BLACK, 1);
		ST7789_DrawString(DIAL_CX - 3, DIAL_CY + DIAL_R - 11, "S", COLOR_WHITE,
						  COLOR_BLACK, 1);
		ST7789_DrawString(DIAL_CX + DIAL_R - 10, DIAL_CY - 4, "E", COLOR_WHITE,
						  COLOR_BLACK, 1);
		ST7789_DrawString(DIAL_CX - DIAL_R + 5, DIAL_CY - 4, "W", COLOR_WHITE,
						  COLOR_BLACK, 1);
	} else if (scr == SCREEN_LEVEL) {
		ST7789_FillRect(0, 0, 240, 18, COLOR_BLUE);
		ST7789_DrawString(6, 5, "4/4 BUBBLE LEVEL", COLOR_WHITE, COLOR_BLUE, 1);
		ST7789_DrawString(6, 32, "ROLL:", COLOR_GREEN, COLOR_BLACK, 1);
		ST7789_DrawString(6, 74, "PITCH:", COLOR_GREEN, COLOR_BLACK, 1);
		ST7789_DrawCircle(DIAL_CX, DIAL_CY, DIAL_R, COLOR_GREEN);
		ST7789_DrawCircle(DIAL_CX, DIAL_CY, 12, COLOR_GRAY);
		ST7789_DrawLine(DIAL_CX - DIAL_R, DIAL_CY, DIAL_CX + DIAL_R, DIAL_CY,
						COLOR_GRAY);
		ST7789_DrawLine(DIAL_CX, DIAL_CY - DIAL_R, DIAL_CX, DIAL_CY + DIAL_R,
						COLOR_GRAY);
	}
}

/* =========================================================
 * INITIALIZATION & POWER STATE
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
	hw_rtc_init_and_seed();
	ST7789_Init(&lcd_cfg);
	display_on = true;
	draw_welcome_screen();
	draw_screen_template(current_screen);
}

bool UI_IsDisplayOn(void) { return display_on; }

/* =========================================================
 * 3-BUTTON HANDLER (BUILT-IN + P16_2 NEXT + P16_7 SLEEP/WAKE)
 * - Built-in USER BTN1: Short press (<1s) = Next screen, Long press (>=1s) =
 * Sleep
 * - External P16_2: Instant single-tap = Next screen
 * - External P16_7: Instant single-tap = Sleep / Wake
 * ========================================================= */
bool UI_CheckButtonAndSwitch(void) {
	/* 1. Woke up from Deep Sleep (via either P16_7 or USER BTN1) */
	if (!display_on) {
		display_on = true;
		ST7789_SetPower(true);
		draw_screen_template(current_screen);

		while (Cy_GPIO_Read(EXT_BTN_SLEEP_PORT, EXT_BTN_SLEEP_PIN) == 0UL) {
			Cy_SysLib_Delay(10);
		}
		Cy_SysLib_Delay(250);
		g_builtin_btn_fired = false;
		g_btn_next_fired = false;
		g_btn_sleep_fired = false;
		return true;
	}

	/* 2. External Sleep Button (P16_7): Instant Sleep */
	if (g_btn_sleep_fired) {
		Cy_SysLib_Delay(25);
		g_btn_sleep_fired = false;
		if (Cy_GPIO_Read(EXT_BTN_SLEEP_PORT, EXT_BTN_SLEEP_PIN) == 0UL) {
			display_on = false;
			ST7789_SetPower(false);
			return true;
		}
	}
	/* 3. External Next-Screen Button (P16_2): Instant Screen Switch */
	if (g_btn_next_fired) {
		Cy_SysLib_Delay(25);
		g_btn_next_fired = false;
		if (Cy_GPIO_Read(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN) == 0UL) {
			current_screen = (ui_screen_t)((current_screen + 1) % SCREEN_COUNT);
			draw_screen_template(current_screen);
			while (Cy_GPIO_Read(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN) == 0UL) {
				Cy_SysLib_Delay(10);
			}
			Cy_SysLib_Delay(20);
			g_btn_next_fired = false;
			return true;
		}
	}
	/* 4. Built-in User Button (CYBSP_USER_BTN1): Short press = Next, 1s hold =
	 * Sleep */
	if (g_builtin_btn_fired) {
		Cy_SysLib_Delay(25);
		g_builtin_btn_fired = false;
		uint32_t pressed_level =
			Cy_GPIO_Read(CYBSP_USER_BTN1_PORT, CYBSP_USER_BTN1_PIN);
		uint32_t held_ms = 25U;
		while (Cy_GPIO_Read(CYBSP_USER_BTN1_PORT, CYBSP_USER_BTN1_PIN) ==
			   pressed_level) {
			Cy_SysLib_Delay(10);
			held_ms += 10U;
			if (held_ms >= 1000U) {
				display_on = false;
				ST7789_SetPower(false);
				g_builtin_btn_fired = false;
				return true;
			}
		}
		Cy_SysLib_Delay(20);
		g_builtin_btn_fired = false;
		current_screen = (ui_screen_t)((current_screen + 1) % SCREEN_COUNT);
		draw_screen_template(current_screen);
		return true;
	}
	return false;
}
/* =========================================================
• HOME / LOCK SCREEN RENDERER (HARDWARE RTC DRIVEN)
• ========================================================= */
static void render_home(const sensor_state_t *s) {
	static const char *wdays[8] = {"---", "SUN", "MON", "TUE",
								   "WED", "THU", "FRI", "SAT"};
	static const char *mnames[13] = {"---", "JAN", "FEB", "MAR", "APR",
									 "MAY", "JUN", "JUL", "AUG", "SEP",
									 "OCT", "NOV", "DEC"};
	char buf[32];
	cy_stc_rtc_config_t now = {0};
	Cy_RTC_GetDateAndTime(
		&now); /* Redraw large HH:MM and Date only when the minute changes */
	if ((int8_t)now.min != last_drawn_min) {
		last_drawn_min = (int8_t)now.min;
		snprintf(buf, sizeof(buf), "%02lu:%02lu", (unsigned long)now.hour,
				 (unsigned long)now.min);
		ST7789_DrawString(38, 34, buf, COLOR_WHITE, COLOR_BLACK, 4);
		uint32_t wd =
			(now.dayOfWeek >= 1U && now.dayOfWeek <= 7U) ? now.dayOfWeek : 0U;
		uint32_t mo = (now.month >= 1U && now.month <= 12U) ? now.month : 0U;
		snprintf(buf, sizeof(buf), "%s, %s %02lu 20%02lu", wdays[wd],
				 mnames[mo], (unsigned long)now.date, (unsigned long)now.year);
		ST7789_DrawString(69, 76, buf, COLOR_CYAN, COLOR_BLACK, 1);
	} /* Update :SS seconds and blinking colon once per second */
	if ((int8_t)now.sec != last_drawn_sec) {
		last_drawn_sec = (int8_t)now.sec;
		char colon[2] = {((now.sec % 2U) == 0U) ? ':' : ' ', '\0'};
		ST7789_DrawString(86, 34, colon, COLOR_CYAN, COLOR_BLACK, 4);
		snprintf(buf, sizeof(buf), ":%02lu", (unsigned long)now.sec);
		ST7789_DrawString(
			164, 50, buf, COLOR_GRAY, COLOR_BLACK,
			2); /* Bottom Lock-Screen Quick Glance (Temp + Compass Heading) */
		if (s->env_ok) {
			long temp = s->temp_milli;
			snprintf(buf, sizeof(buf), "%ld.%01ldC", temp / 1000,
					 labs(temp % 1000) / 100);
			ST7789_DrawString(14, 114, buf, COLOR_YELLOW, COLOR_BLACK, 1);
		} else {
			ST7789_DrawString(14, 114, "--.-C", COLOR_GRAY, COLOR_BLACK, 1);
		}
		if (s->mag_ok) {
			int hdg = ((int)(s->heading_deg + 0.5f)) % 360;
			if (hdg < 0) {
				hdg += 360;
			}
			snprintf(buf, sizeof(buf), "%03d%s", hdg,
					 heading_to_cardinal(s->heading_deg));
			ST7789_DrawString(188, 114, buf, COLOR_GREEN, COLOR_BLACK, 1);
		} else {
			ST7789_DrawString(188, 114, "---", COLOR_GRAY, COLOR_BLACK, 1);
		}
	}
}
/* =========================================================
• OVERVIEW RENDERER
• ========================================================= */
static void render_overview(const sensor_state_t *s, bool env_updated) {
	char buf[40]; /* MAGNETOMETER */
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
	} /* IMU */
	if (s->imu_ok) {
		snprintf(buf, sizeof(buf), "%+.2fg", s->acc_x);
		ST7789_DrawString(165, 43, buf, COLOR_WHITE, COLOR_BLACK, 1);
		float gyr_mag = sqrtf(s->gyr_x * s->gyr_x + s->gyr_y * s->gyr_y +
							  s->gyr_z * s->gyr_z);
		snprintf(buf, sizeof(buf), "%.1f dps", gyr_mag);
		ST7789_DrawString(165, 57, buf, COLOR_WHITE, COLOR_BLACK, 1);
	} else {
		ST7789_DrawString(165, 43, "ERROR", COLOR_RED, COLOR_BLACK, 1);
		ST7789_DrawString(165, 57, "ERROR", COLOR_RED, COLOR_BLACK, 1);
	} /* ENVIRONMENT */
	if (env_updated) {
		if (s->env_ok) {
			long temp = s->temp_milli;
			long hum = s->hum_milli;
			snprintf(buf, sizeof(buf), "T: %ld.%02ld C", temp / 1000,
					 labs(temp % 1000) / 10);
			ST7789_DrawString(5, 103, buf, COLOR_YELLOW, COLOR_BLACK, 1);
			snprintf(buf, sizeof(buf), "RH: %ld.%02ld%%", hum / 1000,
					 labs(hum % 1000) / 10);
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
	ST7789_DrawString(6, 88, heading_to_cardinal(heading_deg), COLOR_WHITE,
					  COLOR_BLACK, 2); /* Erase previous needle */
	ST7789_DrawLine(DIAL_CX, DIAL_CY, prev_nx, prev_ny, COLOR_BLACK);
	ST7789_DrawLine(DIAL_CX, DIAL_CY, prev_sx, prev_sy,
					COLOR_BLACK); /* Calculate new needle position */
	float rad = heading_deg * DEG_TO_RAD;
	int16_t nx = DIAL_CX + (int16_t)(sinf(rad) * NEEDLE_LEN);
	int16_t ny = DIAL_CY - (int16_t)(cosf(rad) * NEEDLE_LEN);
	int16_t sx = DIAL_CX - (int16_t)(sinf(rad) * (NEEDLE_LEN / 2));
	int16_t sy = DIAL_CY + (int16_t)(cosf(rad) * (NEEDLE_LEN / 2));
	ST7789_DrawLine(DIAL_CX, DIAL_CY, nx, ny, COLOR_RED);
	ST7789_DrawLine(DIAL_CX, DIAL_CY, sx, sy, COLOR_WHITE);
	ST7789_FillRect(DIAL_CX - 2, DIAL_CY - 2, 5, 5, COLOR_YELLOW);
	prev_nx = nx;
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
	float pitch =
		atan2f(-acc_x, sqrtf(acc_y * acc_y + acc_z * acc_z)) * RAD_TO_DEG;
	int r10 = (int)(roll * 10.0f);
	int p10 = (int)(pitch * 10.0f);
	snprintf(buf, sizeof(buf), "%c%2d.%d", (r10 < 0) ? '-' : '+', abs(r10) / 10,
			 abs(r10) % 10);
	ST7789_DrawString(6, 46, buf, COLOR_WHITE, COLOR_BLACK, 2);
	snprintf(buf, sizeof(buf), "%c%2d.%d", (p10 < 0) ? '-' : '+', abs(p10) / 10,
			 abs(p10) % 10);
	ST7789_DrawString(6, 88, buf, COLOR_WHITE, COLOR_BLACK,
					  2); /* Restore reference graphics */
	ST7789_FillRect(prev_bx - 4, prev_by - 4, 9, 9, COLOR_BLACK);
	ST7789_DrawLine(DIAL_CX - DIAL_R, DIAL_CY, DIAL_CX + DIAL_R, DIAL_CY,
					COLOR_GRAY);
	ST7789_DrawLine(DIAL_CX, DIAL_CY - DIAL_R, DIAL_CX, DIAL_CY + DIAL_R,
					COLOR_GRAY);
	ST7789_DrawCircle(DIAL_CX, DIAL_CY, 12,
					  COLOR_GRAY); /* Calculate bubble position */
	int16_t bx = DIAL_CX + (int16_t)(roll * (36.0f / 45.0f));
	int16_t by = DIAL_CY + (int16_t)(pitch * (36.0f / 45.0f));
	if (bx < DIAL_CX - 36)
		bx = DIAL_CX - 36;
	if (bx > DIAL_CX + 36)
		bx = DIAL_CX + 36;
	if (by < DIAL_CY - 36)
		by = DIAL_CY - 36;
	if (by > DIAL_CY + 36)
		by = DIAL_CY + 36;
	uint16_t color = (fabsf(roll) < 2.0f && fabsf(pitch) < 2.0f) ? COLOR_GREEN
																 : COLOR_YELLOW;
	ST7789_FillRect(bx - 4, by - 4, 9, 9, color);
	prev_bx = bx;
	prev_by = by;
}
/* =========================================================
• MAIN UI RENDERER
• ========================================================= */
void UI_Render(const sensor_state_t *s, bool env_updated) {
	if (s == NULL || !display_on) {
		return;
	}
	if (current_screen == SCREEN_HOME) {
		render_home(s);
	} else if (current_screen == SCREEN_OVERVIEW) {
		render_overview(s, env_updated);
	} else if (current_screen == SCREEN_COMPASS && s->mag_ok) {
		render_compass(s->heading_deg);
	} else if (current_screen == SCREEN_LEVEL && s->imu_ok) {
		render_level(s->acc_x, s->acc_y, s->acc_z);
	}
}