#ifndef ST7789V_H
#define ST7789V_H

#include <stdint.h>
#include <stdbool.h>
#include "cy_pdl.h"
#include "cycfg.h"

/* Screen dimensions for 1.14-inch 135x240 panel */
#define ST7789_PORTRAIT_W   135
#define ST7789_PORTRAIT_H   240

/* GhostGuard - Aerospace Instrumentation Palette */
/* RGB565 */
#define COLOR_BLACK         0x1082  // Deep charcoal
#define COLOR_WHITE         0xEF7D  // Soft white

#define COLOR_RED           0xD124  // Critical alert
#define COLOR_GREEN         0x4E66  // Operational green
#define COLOR_BLUE          0x29B2  // Steel blue

#define COLOR_YELLOW        0xF6A0  // Warning amber
#define COLOR_CYAN          0x5D9F  // Muted cyan
#define COLOR_MAGENTA       0xA2B7  // Muted violet

#define COLOR_ORANGE        0xFC00  // Signal orange
#define COLOR_GRAY          0x632C  // Slate gray

typedef enum {
    ST7789_ROTATION_0 = 0, /* Portrait (135x240) */
    ST7789_ROTATION_1 = 1, /* Landscape (240x135) */
    ST7789_ROTATION_2 = 2, /* Portrait Inverted (135x240) */
    ST7789_ROTATION_3 = 3  /* Landscape Inverted (240x135) */
} st7789_rotation_t;

typedef struct {
    CySCB_Type *spi_hw;
    const cy_stc_scb_spi_config_t *spi_cfg;
    cy_stc_scb_spi_context_t *spi_ctx;
    GPIO_PRT_Type *dc_port;  uint32_t dc_pin;
    GPIO_PRT_Type *rst_port; uint32_t rst_pin;
    GPIO_PRT_Type *cs_port;  uint32_t cs_pin;
    GPIO_PRT_Type *blk_port; uint32_t blk_pin;
} st7789_cfg_t;

void ST7789_Init(const st7789_cfg_t *cfg);
void ST7789_SetRotation(st7789_rotation_t rot);
void ST7789_SetBacklight(bool on);
void ST7789_SetPower(bool on);
void ST7789_FillScreen(uint16_t color);
void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7789_DrawChar(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
void ST7789_DrawString(uint16_t x, uint16_t y, const char *str, uint16_t fg, uint16_t bg, uint8_t scale);

/* Optional helper if you integrate LVGL later */
void ST7789_PushPixels(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, const uint16_t *color_p);
void ST7789_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void ST7789_DrawCircle(int16_t xm, int16_t ym, int16_t r, uint16_t color);

#endif /* ST7789V_H */