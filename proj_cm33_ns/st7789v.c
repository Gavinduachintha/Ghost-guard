#include "st7789v.h"

/* ST7789V Command Set Definitions */
#define CMD_SWRESET 0x01
#define CMD_SLPIN 0x10
#define CMD_SLPOUT 0x11
#define CMD_NORON 0x13
#define CMD_INVON 0x21
#define CMD_DISPOFF 0x28
#define CMD_DISPON 0x29
#define CMD_CASET 0x2A
#define CMD_RASET 0x2B
#define CMD_RAMWR 0x2C
#define CMD_MADCTL 0x36
#define CMD_COLMOD 0x3A

static st7789_cfg_t dev;
static uint16_t width = ST7789_PORTRAIT_W;
static uint16_t height = ST7789_PORTRAIT_H;
static uint16_t x_offset = 52;
static uint16_t y_offset = 40;

static const uint8_t font5x7[95][5] = {
	{0x00, 0x00, 0x00, 0x00, 0x00}, /* ' ' */
	{0x00, 0x00, 0x5F, 0x00, 0x00}, /* '!' */
	{0x00, 0x07, 0x00, 0x07, 0x00}, /* '"' */
	{0x14, 0x7F, 0x14, 0x7F, 0x14}, /* '#' */
	{0x24, 0x2A, 0x7F, 0x2A, 0x12}, /* '$' */
	{0x23, 0x13, 0x08, 0x64, 0x62}, /* '%' */
	{0x36, 0x49, 0x55, 0x22, 0x50}, /* '&' */
	{0x00, 0x05, 0x03, 0x00, 0x00}, /* ''' */
	{0x00, 0x1C, 0x22, 0x41, 0x00}, /* '(' */
	{0x00, 0x41, 0x22, 0x1C, 0x00}, /* ')' */
	{0x14, 0x08, 0x3E, 0x08, 0x14}, /* '*' */
	{0x08, 0x08, 0x3E, 0x08, 0x08}, /* '+' */
	{0x00, 0x50, 0x30, 0x00, 0x00}, /* ',' */
	{0x08, 0x08, 0x08, 0x08, 0x08}, /* '-' */
	{0x00, 0x60, 0x60, 0x00, 0x00}, /* '.' */
	{0x20, 0x10, 0x08, 0x04, 0x02}, /* '/' */
	{0x3E, 0x51, 0x49, 0x45, 0x3E}, /* '0' */
	{0x00, 0x42, 0x7F, 0x40, 0x00}, /* '1' */
	{0x42, 0x61, 0x51, 0x49, 0x46}, /* '2' */
	{0x21, 0x41, 0x45, 0x4B, 0x31}, /* '3' */
	{0x18, 0x14, 0x12, 0x7F, 0x10}, /* '4' */
	{0x27, 0x45, 0x45, 0x45, 0x39}, /* '5' */
	{0x3C, 0x4A, 0x49, 0x49, 0x30}, /* '6' */
	{0x01, 0x71, 0x09, 0x05, 0x03}, /* '7' */
	{0x36, 0x49, 0x49, 0x49, 0x36}, /* '8' */
	{0x06, 0x49, 0x49, 0x29, 0x1E}, /* '9' */
	{0x00, 0x36, 0x36, 0x00, 0x00}, /* ':' */
	{0x00, 0x56, 0x36, 0x00, 0x00}, /* ';' */
	{0x08, 0x14, 0x22, 0x41, 0x00}, /* '<' */
	{0x14, 0x14, 0x14, 0x14, 0x14}, /* '=' */
	{0x00, 0x41, 0x22, 0x14, 0x08}, /* '>' */
	{0x02, 0x01, 0x51, 0x09, 0x06}, /* '?' */
	{0x32, 0x49, 0x79, 0x41, 0x3E}, /* '@' */
	{0x7E, 0x11, 0x11, 0x11, 0x7E}, /* 'A' */
	{0x7F, 0x49, 0x49, 0x49, 0x36}, /* 'B' */
	{0x3E, 0x41, 0x41, 0x41, 0x22}, /* 'C' */
	{0x7F, 0x41, 0x41, 0x22, 0x1C}, /* 'D' */
	{0x7F, 0x49, 0x49, 0x49, 0x41}, /* 'E' */
	{0x7F, 0x09, 0x09, 0x09, 0x01}, /* 'F' */
	{0x3E, 0x41, 0x49, 0x49, 0x7A}, /* 'G' */
	{0x7F, 0x08, 0x08, 0x08, 0x7F}, /* 'H' */
	{0x00, 0x41, 0x7F, 0x41, 0x00}, /* 'I' */
	{0x20, 0x40, 0x41, 0x3F, 0x01}, /* 'J' */
	{0x7F, 0x08, 0x14, 0x22, 0x41}, /* 'K' */
	{0x7F, 0x40, 0x40, 0x40, 0x40}, /* 'L' */
	{0x7F, 0x02, 0x0C, 0x02, 0x7F}, /* 'M' */
	{0x7F, 0x04, 0x08, 0x10, 0x7F}, /* 'N' */
	{0x3E, 0x41, 0x41, 0x41, 0x3E}, /* 'O' */
	{0x7F, 0x09, 0x09, 0x09, 0x06}, /* 'P' */
	{0x3E, 0x41, 0x51, 0x21, 0x5E}, /* 'Q' */
	{0x7F, 0x09, 0x19, 0x29, 0x46}, /* 'R' */
	{0x46, 0x49, 0x49, 0x49, 0x31}, /* 'S' */
	{0x01, 0x01, 0x7F, 0x01, 0x01}, /* 'T' */
	{0x3F, 0x40, 0x40, 0x40, 0x3F}, /* 'U' */
	{0x1F, 0x20, 0x40, 0x20, 0x1F}, /* 'V' */
	{0x3F, 0x40, 0x38, 0x40, 0x3F}, /* 'W' */
	{0x63, 0x14, 0x08, 0x14, 0x63}, /* 'X' */
	{0x07, 0x08, 0x70, 0x08, 0x07}, /* 'Y' */
	{0x61, 0x51, 0x49, 0x45, 0x43}, /* 'Z' */
	{0x00, 0x7F, 0x41, 0x41, 0x00}, /* '[' */
	{0x02, 0x04, 0x08, 0x10, 0x20}, /* '\\' */
	{0x00, 0x41, 0x41, 0x7F, 0x00}, /* ']' */
	{0x04, 0x02, 0x01, 0x02, 0x04}, /* '^' */
	{0x40, 0x40, 0x40, 0x40, 0x40}, /* '_' */
	{0x00, 0x01, 0x02, 0x04, 0x00}, /* '`' */
	{0x20, 0x54, 0x54, 0x54, 0x78}, /* 'a' */
	{0x7F, 0x48, 0x44, 0x44, 0x38}, /* 'b' */
	{0x38, 0x44, 0x44, 0x44, 0x20}, /* 'c' */
	{0x38, 0x44, 0x44, 0x48, 0x7F}, /* 'd' */
	{0x38, 0x54, 0x54, 0x54, 0x18}, /* 'e' */
	{0x08, 0x7E, 0x09, 0x01, 0x02}, /* 'f' */
	{0x0C, 0x52, 0x52, 0x52, 0x3E}, /* 'g' */
	{0x7F, 0x08, 0x04, 0x04, 0x78}, /* 'h' */
	{0x00, 0x44, 0x7D, 0x40, 0x00}, /* 'i' */
	{0x20, 0x40, 0x44, 0x3D, 0x00}, /* 'j' */
	{0x7F, 0x10, 0x28, 0x44, 0x00}, /* 'k' */
	{0x00, 0x41, 0x7F, 0x40, 0x00}, /* 'l' */
	{0x7C, 0x04, 0x18, 0x04, 0x78}, /* 'm' */
	{0x7C, 0x08, 0x04, 0x04, 0x78}, /* 'n' */
	{0x38, 0x44, 0x44, 0x44, 0x38}, /* 'o' */
	{0x7C, 0x14, 0x14, 0x14, 0x08}, /* 'p' */
	{0x08, 0x14, 0x14, 0x18, 0x7C}, /* 'q' */
	{0x7C, 0x08, 0x04, 0x04, 0x08}, /* 'r' */
	{0x48, 0x54, 0x54, 0x54, 0x20}, /* 's' */
	{0x04, 0x3F, 0x44, 0x40, 0x20}, /* 't' */
	{0x3C, 0x40, 0x40, 0x20, 0x7C}, /* 'u' */
	{0x1C, 0x20, 0x40, 0x20, 0x1C}, /* 'v' */
	{0x3C, 0x40, 0x30, 0x40, 0x3C}, /* 'w' */
	{0x44, 0x28, 0x10, 0x28, 0x44}, /* 'x' */
	{0x0C, 0x50, 0x50, 0x50, 0x3C}, /* 'y' */
	{0x44, 0x64, 0x54, 0x4C, 0x44}, /* 'z' */
	{0x00, 0x08, 0x36, 0x41, 0x00}, /* '{' */
	{0x00, 0x00, 0x7F, 0x00, 0x00}, /* '|' */
	{0x00, 0x41, 0x36, 0x08, 0x00}, /* '}' */
	{0x10, 0x08, 0x08, 0x10, 0x08}	/* '~' */
};

static inline void spi_write_bytes(const uint8_t *buf, uint32_t len) {
	for (uint32_t i = 0; i < len; i++) {
		uint8_t b = buf[i];
		for (uint8_t bit = 0; bit < 8; bit++) {
			Cy_GPIO_Clr(P16_0_PORT, P16_0_PIN); /* SCL Low */
			if (b & 0x80)
				Cy_GPIO_Set(P16_1_PORT, P16_1_PIN); /* SDA High */
			else
				Cy_GPIO_Clr(P16_1_PORT, P16_1_PIN); /* SDA Low */
			Cy_GPIO_Set(P16_0_PORT, P16_0_PIN);		/* SCL High (latch) */
			b <<= 1;
		}
	}
}

static void write_cmd(uint8_t cmd) {
	Cy_GPIO_Clr(dev.dc_port, dev.dc_pin);
	Cy_GPIO_Clr(dev.cs_port, dev.cs_pin);
	spi_write_bytes(&cmd, 1);
	Cy_GPIO_Set(dev.cs_port, dev.cs_pin);
}

static void write_data(const uint8_t *data, uint32_t len) {
	Cy_GPIO_Set(dev.dc_port, dev.dc_pin);
	Cy_GPIO_Clr(dev.cs_port, dev.cs_pin);
	spi_write_bytes(data, len);
	Cy_GPIO_Set(dev.cs_port, dev.cs_pin);
}

static void set_addr_window(uint16_t x0, uint16_t y0, uint16_t x1,
							uint16_t y1) {
	uint16_t xa = x0 + x_offset, xb = x1 + x_offset;
	uint16_t ya = y0 + y_offset, yb = y1 + y_offset;
	uint8_t col_data[4] = {(uint8_t)(xa >> 8), (uint8_t)xa, (uint8_t)(xb >> 8),
						   (uint8_t)xb};
	uint8_t row_data[4] = {(uint8_t)(ya >> 8), (uint8_t)ya, (uint8_t)(yb >> 8),
						   (uint8_t)yb};

	write_cmd(CMD_CASET);
	write_data(col_data, 4);
	write_cmd(CMD_RASET);
	write_data(row_data, 4);
	write_cmd(CMD_RAMWR);
}

void ST7789_SetBacklight(bool on) {
	if (dev.blk_port != NULL) {
		if (on)
			Cy_GPIO_Set(dev.blk_port, dev.blk_pin);
		else
			Cy_GPIO_Clr(dev.blk_port, dev.blk_pin);
	}
}

void ST7789_SetPower(bool on) {
	if (on) {
		write_cmd(CMD_SLPOUT);
		Cy_SysLib_Delay(120);
		write_cmd(CMD_DISPON);
		Cy_SysLib_Delay(20);
		ST7789_SetBacklight(true);
	} else {
		ST7789_SetBacklight(false);
		write_cmd(CMD_DISPOFF);
		Cy_SysLib_Delay(20);
		write_cmd(CMD_SLPIN);
		Cy_SysLib_Delay(5);
	}
}

void ST7789_SetRotation(st7789_rotation_t rot) {
	uint8_t madctl = 0x00;
	switch (rot) {
	case ST7789_ROTATION_0:
		madctl = 0x00;
		width = 135;
		height = 240;
		x_offset = 52;
		y_offset = 40;
		break;
	case ST7789_ROTATION_1:
		madctl = 0x60;
		width = 240;
		height = 135;
		x_offset = 40;
		y_offset = 53;
		break;
	case ST7789_ROTATION_2:
		madctl = 0xC0;
		width = 135;
		height = 240;
		x_offset = 53;
		y_offset = 40;
		break;
	case ST7789_ROTATION_3:
		madctl = 0xA0;
		width = 240;
		height = 135;
		x_offset = 40;
		y_offset = 52;
		break;
	}
	write_cmd(CMD_MADCTL);
	write_data(&madctl, 1);
}

void ST7789_Init(const st7789_cfg_t *cfg) {
	dev = *cfg;

	/* Force P16_0 (SCL) and P16_1 (SDA) to Strong Drive outputs */
	Cy_GPIO_Pin_FastInit(P16_0_PORT, P16_0_PIN, CY_GPIO_DM_STRONG_IN_OFF, 1UL,
						 HSIOM_SEL_GPIO);
	Cy_GPIO_Pin_FastInit(P16_1_PORT, P16_1_PIN, CY_GPIO_DM_STRONG_IN_OFF, 1UL,
						 HSIOM_SEL_GPIO);

	/* Ensure backlight pin is configured as Strong Drive output */
	if (dev.blk_port != NULL) {
		Cy_GPIO_Pin_FastInit(dev.blk_port, dev.blk_pin,
							 CY_GPIO_DM_STRONG_IN_OFF, 1UL, HSIOM_SEL_GPIO);
	}

	Cy_GPIO_Set(dev.cs_port, dev.cs_pin);
	Cy_GPIO_Set(dev.dc_port, dev.dc_pin);

	/* Hardware reset sequence */
	Cy_GPIO_Set(dev.rst_port, dev.rst_pin);
	Cy_SysLib_Delay(10);
	Cy_GPIO_Clr(dev.rst_port, dev.rst_pin);
	Cy_SysLib_Delay(20);
	Cy_GPIO_Set(dev.rst_port, dev.rst_pin);
	Cy_SysLib_Delay(120);

	write_cmd(CMD_SWRESET);
	Cy_SysLib_Delay(150);
	write_cmd(CMD_SLPOUT);
	Cy_SysLib_Delay(120);

	uint8_t colmod = 0x55;
	write_cmd(CMD_COLMOD);
	write_data(&colmod, 1);
	Cy_SysLib_Delay(10);

	ST7789_SetRotation(ST7789_ROTATION_1);
	write_cmd(CMD_INVON);
	Cy_SysLib_Delay(10);
	write_cmd(CMD_NORON);
	Cy_SysLib_Delay(10);
	write_cmd(CMD_DISPON);
	Cy_SysLib_Delay(50);

	ST7789_FillScreen(COLOR_BLACK);
	ST7789_SetBacklight(true);
}

void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
					 uint16_t color) {
	if ((x >= width) || (y >= height) || (w == 0) || (h == 0))
		return;
	if ((x + w) > width)
		w = width - x;
	if ((y + h) > height)
		h = height - y;

	set_addr_window(x, y, x + w - 1, y + h - 1);
	uint8_t hi = (uint8_t)(color >> 8), lo = (uint8_t)(color & 0xFF);
	uint32_t total = (uint32_t)w * (uint32_t)h;
	uint8_t buf[128];
	for (uint32_t i = 0; i < sizeof(buf); i += 2) {
		buf[i] = hi;
		buf[i + 1] = lo;
	}

	Cy_GPIO_Set(dev.dc_port, dev.dc_pin);
	Cy_GPIO_Clr(dev.cs_port, dev.cs_pin);

	uint32_t bytes_left = total * 2;
	while (bytes_left > 0) {
		uint32_t chunk = (bytes_left > sizeof(buf)) ? sizeof(buf) : bytes_left;
		spi_write_bytes(buf, chunk);
		bytes_left -= chunk;
	}
	Cy_GPIO_Set(dev.cs_port, dev.cs_pin);
}
void ST7789_FillScreen(uint16_t color) {
	ST7789_FillRect(0, 0, width, height, color);
}
void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color) {
	if ((x >= width) || (y >= height))
		return;
	set_addr_window(x, y, x, y);
	uint8_t px[2] = {(uint8_t)(color >> 8), (uint8_t)(color & 0xFF)};
	write_data(px, 2);
}
void ST7789_DrawChar(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg,
					 uint8_t scale) {
	if (c < 32 || c > 126)
		c = '?';
	const uint8_t *glyph = font5x7[c - 32];
	for (uint8_t col = 0; col < 6; col++) {
		uint8_t line = (col < 5) ? glyph[col] : 0x00;
		for (uint8_t row = 0; row < 8; row++) {
			uint16_t color = (line & 0x01) ? fg : bg;
			if (scale == 1) {
				ST7789_DrawPixel(x + col, y + row, color);
			} else {
				ST7789_FillRect(x + col * scale, y + row * scale, scale, scale,
								color);
			}
			line >>= 1;
		}
	}
}
void ST7789_DrawString(uint16_t x, uint16_t y, const char *str, uint16_t fg,
					   uint16_t bg, uint8_t scale) {
	uint16_t cursor_x = x, cursor_y = y;
	while (*str) {
		if (*str == '\n') {
			cursor_x = x;
			cursor_y += 8 * scale;
		} else {
			if (cursor_x + 6 * scale > width) {
				cursor_x = x;
				cursor_y += 8 * scale;
			}
			ST7789_DrawChar(cursor_x, cursor_y, *str, fg, bg, scale);
			cursor_x += 6 * scale;
		}
		str++;
	}
}
void ST7789_PushPixels(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
					   const uint16_t *color_p) {
	uint32_t count = (uint32_t)(x2 - x1 + 1) * (uint32_t)(y2 - y1 + 1);
	set_addr_window(x1, y1, x2, y2);
	Cy_GPIO_Set(dev.dc_port, dev.dc_pin);
	Cy_GPIO_Clr(dev.cs_port, dev.cs_pin);
	uint8_t buf[128];
	uint32_t idx = 0;
	while (idx < count) {
		uint32_t batch = 0;
		while (batch < sizeof(buf) && idx < count) {
			uint16_t c = color_p[idx++];
			buf[batch++] = (uint8_t)(c >> 8);
			buf[batch++] = (uint8_t)(c & 0xFF);
		}
		spi_write_bytes(buf, batch);
	}
	Cy_GPIO_Set(dev.cs_port, dev.cs_pin);
}
void ST7789_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
					 uint16_t color) {
	int16_t dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
	int16_t sx = (x0 < x1) ? 1 : -1;
	int16_t dy = (y1 > y0) ? (y0 - y1) : (y1 - y0);
	int16_t sy = (y0 < y1) ? 1 : -1;
	int16_t err = dx + dy;
	for (;;) {
		if (x0 >= 0 && x0 < (int16_t)width && y0 >= 0 && y0 < (int16_t)height) {
			ST7789_DrawPixel((uint16_t)x0, (uint16_t)y0, color);
		}
		if (x0 == x1 && y0 == y1)
			break;
		int16_t e2 = 2 * err;
		if (e2 >= dy) {
			err += dy;
			x0 += sx;
		}
		if (e2 <= dx) {
			err += dx;
			y0 += sy;
		}
	}
}
void ST7789_DrawCircle(int16_t xm, int16_t ym, int16_t r, uint16_t color) {
	int16_t x = -r, y = 0, err = 2 - 2 * r;
	do {
		ST7789_DrawPixel(xm - x, ym + y, color);
		ST7789_DrawPixel(xm - y, ym - x, color);
		ST7789_DrawPixel(xm + x, ym - y, color);
		ST7789_DrawPixel(xm + y, ym + x, color);
		int16_t e2 = err;
		if (e2 <= y) {
			err += ++y * 2 + 1;
			if (-x == y && e2 <= x)
				e2 = 0;
		}
		if (e2 > x) {
			err += ++x * 2 + 1;
		}
	} while (x <= 0);
}