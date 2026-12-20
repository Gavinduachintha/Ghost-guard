#include "cy_pdl.h"
#include "cybsp.h"
#include "mtb_bmi270.h"
#include "mtb_bmm350.h"
#include "mtb_hal.h"
#include "mtb_sht4x.h"
#include "retarget_io_init.h"
#include "st7789v.h"
#include "xensiv_bgt60trxx_mtb.h"
#include <inttypes.h>
#include <stdio.h>

#define XENSIV_BGT60TRXX_CONF_IMPL

/* Hard-iron calibration offsets (µT) */
#define MAG_OFFSET_X (-35.23f)
#define MAG_OFFSET_Y (-67.84f)
#define MAG_OFFSET_Z (0.0f)

/* BMI270 default sensitivity scale factors (±2g accel, ±2000 °/s gyro) */
#define ACCEL_LSB_PER_G (16384.0f)
#define GYRO_LSB_PER_DPS (16.4f)

/* ANSI colors definition */
#define ANSI_RESET "\033[0m"
#define ANSI_BOLD "\033[1m"
#define ANSI_RED "\033[31m"
#define ANSI_GREEN "\033[32m"
#define ANSI_YELLOW "\033[33m"
#define ANSI_BLUE "\033[34m"
#define ANSI_MAGENTA "\033[35m"
#define ANSI_CYAN "\033[36m"
#define ANSI_WHITE "\033[37m"
#define ANSI_GRAY "\033[90m"
#define ANSI_CLEAR "\033[2J\033[H"
#define ANSI_HOME "\033[H"

/* I3C & BMM350 objects */
cy_stc_i3c_context_t CYBSP_I3C_CONTROLLER_context;
mtb_bmm350_t magnetometer;

/* I2C & BMI270 / SHT40 objects */
cy_stc_scb_i2c_context_t CYBSP_I2C_CONTROLLER_context;
mtb_hal_i2c_t i2c_controller_hal_obj;
mtb_bmi270_t motion_sensor;

/* ST7789V SPI context */
cy_stc_scb_spi_context_t tft_spi_ctx;

void CYBSP_I3C_CONTROLLER_Interrupt(void) {
	Cy_I3C_Interrupt(CYBSP_I3C_CONTROLLER_HW, &CYBSP_I3C_CONTROLLER_context);
}

void CYBSP_I2C_CONTROLLER_Interrupt(void) {
	Cy_SCB_I2C_Interrupt(CYBSP_I2C_CONTROLLER_HW,
						 &CYBSP_I2C_CONTROLLER_context);
}

static void draw_static_ui(void) {
	ST7789_FillScreen(COLOR_BLACK);

	/* Header bar (240x135 landscape) */
	ST7789_FillRect(0, 0, 240, 20, COLOR_BLUE);
	ST7789_DrawString(6, 6, "PSOC EDGE E84 SENSOR HUB", COLOR_WHITE, COLOR_BLUE,
					  1);

	/* Static row labels */
	ST7789_DrawString(4, 28, "MAG:", COLOR_CYAN, COLOR_BLACK, 1);
	ST7789_DrawString(4, 52, "ACC:", COLOR_GREEN, COLOR_BLACK, 1);
	ST7789_DrawString(4, 76, "GYR:", COLOR_MAGENTA, COLOR_BLACK, 1);
	ST7789_DrawString(4, 102, "ENV:", COLOR_YELLOW, COLOR_BLACK, 1);
}

int main(void) {
	cy_rslt_t result;
	cy_en_i3c_status_t i3cStatus;
	cy_en_scb_i2c_status_t i2cStatus;
	cy_en_sysint_status_t sysStatus;

	mtb_bmm350_data_t mag_data;
	mtb_bmi270_data_t imu_data;
	int32_t sht_temp_milli = 0;
	int32_t sht_hum_milli = 0;
	uint32_t loop_count = 0;
	char line_buf[40];

	cy_stc_sysint_t CYBSP_I3C_CONTROLLER_IRQ_cfg = {
		.intrSrc = CYBSP_I3C_CONTROLLER_IRQ, .intrPriority = 2UL};

	cy_stc_sysint_t CYBSP_I2C_CONTROLLER_IRQ_cfg = {
		.intrSrc = CYBSP_I2C_CONTROLLER_IRQ, .intrPriority = 2UL};

	cy_stc_i3c_device_t i3c_device_address = {.staticAddress =
												  MTB_BMM350_ADDRESS_SEC};

	/* Initializes the device and board peripherals. */
	result = cybsp_init();
	if (CY_RSLT_SUCCESS != result) {
		CY_ASSERT(0);
	}

	/* Enables global interrupts. */
	__enable_irq();

	/* Initializes retarget-io middleware. */
	init_retarget_io();

	/* -------------------------------------------------------------------------
	 * 0. Initialize 1.14" ST7789V SPI Display (240x135 Landscape)
	 * -------------------------------------------------------------------------
	 */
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
	draw_static_ui();

	/* -------------------------------------------------------------------------
	 * 1. Initialize I3C and BMM350 Magnetometer
	 * -------------------------------------------------------------------------
	 */
	i3cStatus =
		Cy_I3C_Init(CYBSP_I3C_CONTROLLER_HW, &CYBSP_I3C_CONTROLLER_config,
					&CYBSP_I3C_CONTROLLER_context);
	if (CY_I3C_SUCCESS != i3cStatus) {
		CY_ASSERT(0);
	}

	sysStatus = Cy_SysInt_Init(&CYBSP_I3C_CONTROLLER_IRQ_cfg,
							   &CYBSP_I3C_CONTROLLER_Interrupt);
	if (CY_SYSINT_SUCCESS != sysStatus) {
		CY_ASSERT(0);
	}

	NVIC_EnableIRQ((IRQn_Type)CYBSP_I3C_CONTROLLER_IRQ_cfg.intrSrc);
	Cy_I3C_Enable(CYBSP_I3C_CONTROLLER_HW, &CYBSP_I3C_CONTROLLER_context);

	result =
		mtb_bmm350_init_i3c(&magnetometer, CYBSP_I3C_CONTROLLER_HW,
							&CYBSP_I3C_CONTROLLER_context, &i3c_device_address);
	if (CY_RSLT_SUCCESS != result) {
		printf("BMM350 init FAILED: err=0x%08" PRIx32 "\r\n", result);
		ST7789_DrawString(34, 28, "INIT ERROR", COLOR_RED, COLOR_BLACK, 1);
		CY_ASSERT(0);
	}

	/* -------------------------------------------------------------------------
	 * 2. Initialize Shared I2C Bus (BMI270 + SHT40)
	 * -------------------------------------------------------------------------
	 */
	i2cStatus =
		Cy_SCB_I2C_Init(CYBSP_I2C_CONTROLLER_HW, &CYBSP_I2C_CONTROLLER_config,
						&CYBSP_I2C_CONTROLLER_context);
	if (CY_SCB_I2C_SUCCESS != i2cStatus) {
		CY_ASSERT(0);
	}

	sysStatus = Cy_SysInt_Init(&CYBSP_I2C_CONTROLLER_IRQ_cfg,
							   &CYBSP_I2C_CONTROLLER_Interrupt);
	if (CY_SYSINT_SUCCESS != sysStatus) {
		CY_ASSERT(0);
	}

	NVIC_EnableIRQ((IRQn_Type)CYBSP_I2C_CONTROLLER_IRQ_cfg.intrSrc);
	Cy_SCB_I2C_Enable(CYBSP_I2C_CONTROLLER_HW);

	result = mtb_hal_i2c_setup(&i2c_controller_hal_obj,
							   &CYBSP_I2C_CONTROLLER_hal_config,
							   &CYBSP_I2C_CONTROLLER_context, NULL);
	if (CY_RSLT_SUCCESS != result) {
		printf("I2C HAL setup FAILED: err=0x%08" PRIx32 "\r\n", result);
		CY_ASSERT(0);
	}

	/* Initialize BMI270 Accelerometer + Gyroscope */
	result = mtb_bmi270_init_i2c(&motion_sensor, &i2c_controller_hal_obj,
								 MTB_BMI270_ADDRESS_DEFAULT);
	if (CY_RSLT_SUCCESS != result) {
		printf("BMI270 init FAILED: err=0x%08" PRIx32 "\r\n", result);
		ST7789_DrawString(34, 52, "INIT ERROR", COLOR_RED, COLOR_BLACK, 1);
		CY_ASSERT(0);
	}

	result = mtb_bmi270_config_default(&motion_sensor);
	if (CY_RSLT_SUCCESS != result) {
		printf("BMI270 config FAILED: err=0x%08" PRIx32 "\r\n", result);
		CY_ASSERT(0);
	}

	/* Initialize SHT40 Temperature + Humidity Sensor (0x44) */
	result = mtb_sht4x_init(&i2c_controller_hal_obj, MTB_SHT40_ADDRESS_DEFAULT);
	if (CY_RSLT_SUCCESS != result) {
		printf("SHT40 init FAILED: err=0x%08" PRIx32 "\r\n", result);
		ST7789_DrawString(34, 102, "INIT ERROR", COLOR_RED, COLOR_BLACK, 1);
		CY_ASSERT(0);
	}

	/* -------------------------------------------------------------------------
	 * 3. Main Sensor Read Loop
	 * -------------------------------------------------------------------------
	 */
	for (;;) {
		printf(ANSI_CLEAR);

		/* Read BMM350 Magnetometer & Die Temperature */
		result = mtb_bmm350_read(&magnetometer, &mag_data);
		if (CY_RSLT_SUCCESS == result) {
			float cal_x = mag_data.sensor_data.x - MAG_OFFSET_X;
			float cal_y = mag_data.sensor_data.y - MAG_OFFSET_Y;
			float cal_z = mag_data.sensor_data.z - MAG_OFFSET_Z;

			printf(ANSI_BOLD ANSI_CYAN "Mag  " ANSI_RESET ANSI_CYAN
									   "X: %8.2f  Y: %8.2f  Z: %8.2f" ANSI_RESET
									   "\r\n",
				   (double)cal_x, (double)cal_y, (double)cal_z);

			printf(ANSI_BOLD ANSI_YELLOW "Temp " ANSI_RESET ANSI_YELLOW
										 "%.2f C" ANSI_RESET "\r\n",
				   (double)mag_data.sensor_data.temperature);

			snprintf(line_buf, sizeof(line_buf), "%6.1f %6.1f %6.1f uT ",
					 (double)cal_x, (double)cal_y, (double)cal_z);
			ST7789_DrawString(34, 28, line_buf, COLOR_WHITE, COLOR_BLACK, 1);
		} else {
			printf(ANSI_RED "BMM350 read error!\r\n" ANSI_RESET);
			ST7789_DrawString(34, 28, "READ ERROR            ", COLOR_RED,
							  COLOR_BLACK, 1);
		}

		/* Read BMI270 Accelerometer & Gyroscope */
		result = mtb_bmi270_read(&motion_sensor, &imu_data);
		if (CY_RSLT_SUCCESS == result) {
			float acc_x = (float)imu_data.sensor_data.acc.x / ACCEL_LSB_PER_G;
			float acc_y = (float)imu_data.sensor_data.acc.y / ACCEL_LSB_PER_G;
			float acc_z = (float)imu_data.sensor_data.acc.z / ACCEL_LSB_PER_G;

			float gyr_x = (float)imu_data.sensor_data.gyr.x / GYRO_LSB_PER_DPS;
			float gyr_y = (float)imu_data.sensor_data.gyr.y / GYRO_LSB_PER_DPS;
			float gyr_z = (float)imu_data.sensor_data.gyr.z / GYRO_LSB_PER_DPS;

			printf(ANSI_BOLD ANSI_GREEN
				   "Accel" ANSI_RESET ANSI_GREEN
				   " X: %7.3f  Y: %7.3f  Z: %7.3f g" ANSI_RESET "\r\n",
				   (double)acc_x, (double)acc_y, (double)acc_z);

			printf(ANSI_BOLD ANSI_MAGENTA
				   "Gyro " ANSI_RESET ANSI_MAGENTA
				   " X: %7.2f  Y: %7.2f  Z: %7.2f dps" ANSI_RESET "\r\n",
				   (double)gyr_x, (double)gyr_y, (double)gyr_z);

			snprintf(line_buf, sizeof(line_buf), "%5.2f  %5.2f  %5.2f g   ",
					 (double)acc_x, (double)acc_y, (double)acc_z);
			ST7789_DrawString(34, 52, line_buf, COLOR_WHITE, COLOR_BLACK, 1);

			snprintf(line_buf, sizeof(line_buf), "%6.1f %6.1f %6.1f dps",
					 (double)gyr_x, (double)gyr_y, (double)gyr_z);
			ST7789_DrawString(34, 76, line_buf, COLOR_WHITE, COLOR_BLACK, 1);
		} else {
			printf(ANSI_RED "BMI270 read error!\r\n" ANSI_RESET);
			ST7789_DrawString(34, 52, "READ ERROR            ", COLOR_RED,
							  COLOR_BLACK, 1);
			ST7789_DrawString(34, 76, "READ ERROR            ", COLOR_RED,
							  COLOR_BLACK, 1);
		}
		/* Poll SHT40 every ~1 second (20 x 50ms) */
		if ((loop_count % 20U) == 0U) {
			/* Replace line 277 with: */
			result = mtb_sht4x_measure_high_precision(
				&i2c_controller_hal_obj, &sht_temp_milli, &sht_hum_milli);

			if (CY_RSLT_SUCCESS == result) {
				float temp_c = (float)sht_temp_milli / 1000.0f;
				float hum_rh = (float)sht_hum_milli / 1000.0f;
				snprintf(line_buf, sizeof(line_buf), "%.1f C   %.1f %%RH      ",
						 (double)temp_c, (double)hum_rh);
				ST7789_DrawString(34, 102, line_buf, COLOR_YELLOW, COLOR_BLACK,
								  1);
			}
		}
		loop_count++;
		Cy_SysLib_Delay(50);
	}
}