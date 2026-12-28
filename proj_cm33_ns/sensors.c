#include "sensors.h"
#include "cybsp.h"
#include "mtb_bmi270.h"
#include "mtb_bmm350.h"
#include "mtb_hal.h"
#include "mtb_sht4x.h"
#include <inttypes.h>
#include <math.h>
#include <stdio.h>

#define MAG_OFFSET_X (-35.23f)
#define MAG_OFFSET_Y (-67.84f)
#define MAG_OFFSET_Z (0.0f)
#define ACCEL_LSB_PER_G (16384.0f)
#define GYRO_LSB_PER_DPS (16.4f)
#define RAD_TO_DEG (57.2957795f)

cy_stc_i3c_context_t CYBSP_I3C_CONTROLLER_context;
mtb_bmm350_t magnetometer;

cy_stc_scb_i2c_context_t CYBSP_I2C_CONTROLLER_context;
mtb_hal_i2c_t i2c_controller_hal_obj;
mtb_bmi270_t motion_sensor;

void CYBSP_I3C_CONTROLLER_Interrupt(void) {
    Cy_I3C_Interrupt(CYBSP_I3C_CONTROLLER_HW, &CYBSP_I3C_CONTROLLER_context);
}

void CYBSP_I2C_CONTROLLER_Interrupt(void) {
    Cy_SCB_I2C_Interrupt(CYBSP_I2C_CONTROLLER_HW,
                         &CYBSP_I2C_CONTROLLER_context);
}

void Sensors_Init(void) {
    cy_rslt_t res;
    cy_stc_sysint_t i3c_irq_cfg = {.intrSrc = CYBSP_I3C_CONTROLLER_IRQ,
                                   .intrPriority = 2UL};
    cy_stc_sysint_t i2c_irq_cfg = {.intrSrc = CYBSP_I2C_CONTROLLER_IRQ,
                                   .intrPriority = 2UL};
    static cy_stc_i3c_device_t mag_addr = {.staticAddress =
                                               MTB_BMM350_ADDRESS_SEC};

    /* 1. Initialize I3C + BMM350 Magnetometer */
    if (CY_I3C_SUCCESS != Cy_I3C_Init(CYBSP_I3C_CONTROLLER_HW,
                                      &CYBSP_I3C_CONTROLLER_config,
                                      &CYBSP_I3C_CONTROLLER_context)) {
        CY_ASSERT(0);
    }
    if (CY_SYSINT_SUCCESS !=
        Cy_SysInt_Init(&i3c_irq_cfg, &CYBSP_I3C_CONTROLLER_Interrupt)) {
        CY_ASSERT(0);
    }
    NVIC_EnableIRQ((IRQn_Type)i3c_irq_cfg.intrSrc);
    Cy_I3C_Enable(CYBSP_I3C_CONTROLLER_HW, &CYBSP_I3C_CONTROLLER_context);

    res = mtb_bmm350_init_i3c(&magnetometer, CYBSP_I3C_CONTROLLER_HW,
                              &CYBSP_I3C_CONTROLLER_context, &mag_addr);
    if (CY_RSLT_SUCCESS != res) {
        printf("BMM350 init FAILED: 0x%08" PRIx32 "\r\n", res);
        CY_ASSERT(0);
    }
    Cy_SysLib_Delay(25);

    /* 2. Initialize Shared I2C Bus + BMI270 + SHT40 */
    if (CY_SCB_I2C_SUCCESS != Cy_SCB_I2C_Init(CYBSP_I2C_CONTROLLER_HW,
                                              &CYBSP_I2C_CONTROLLER_config,
                                              &CYBSP_I2C_CONTROLLER_context)) {
        CY_ASSERT(0);
    }
    if (CY_SYSINT_SUCCESS !=
        Cy_SysInt_Init(&i2c_irq_cfg, &CYBSP_I2C_CONTROLLER_Interrupt)) {
        CY_ASSERT(0);
    }
    NVIC_EnableIRQ((IRQn_Type)i2c_irq_cfg.intrSrc);
    Cy_SCB_I2C_Enable(CYBSP_I2C_CONTROLLER_HW);

    if (CY_RSLT_SUCCESS != mtb_hal_i2c_setup(&i2c_controller_hal_obj,
                                             &CYBSP_I2C_CONTROLLER_hal_config,
                                             &CYBSP_I2C_CONTROLLER_context,
                                             NULL)) {
        CY_ASSERT(0);
    }
    if (CY_RSLT_SUCCESS != mtb_bmi270_init_i2c(&motion_sensor,
                                               &i2c_controller_hal_obj,
                                               MTB_BMI270_ADDRESS_DEFAULT)) {
        CY_ASSERT(0);
    }
    if (CY_RSLT_SUCCESS != mtb_bmi270_config_default(&motion_sensor)) {
        CY_ASSERT(0);
    }

    /* Enable BMI270 hardware step counter */
    uint8_t step_feat = BMI2_STEP_COUNTER;
    if (BMI2_OK != bmi270_sensor_enable(&step_feat, 1, &motion_sensor.sensor)) {
        printf("BMI270 step counter enable failed\r\n");
    }

    if (CY_RSLT_SUCCESS !=
        mtb_sht4x_init(&i2c_controller_hal_obj, MTB_SHT40_ADDRESS_DEFAULT)) {
        CY_ASSERT(0);
    }
}

void Sensors_Update(sensor_state_t *state, bool poll_env) {
    mtb_bmm350_data_t mag_raw;
    mtb_bmi270_data_t imu_raw;

    /* Read Magnetometer */
    state->mag_err = mtb_bmm350_read(&magnetometer, &mag_raw);
    if (CY_RSLT_SUCCESS == state->mag_err) {
        state->mag_ok = true;
        state->mag_x = mag_raw.sensor_data.x - MAG_OFFSET_X;
        state->mag_y = mag_raw.sensor_data.y - MAG_OFFSET_Y;
        state->mag_z = mag_raw.sensor_data.z - MAG_OFFSET_Z;
        state->mag_temp = mag_raw.sensor_data.temperature;

        float hdg = atan2f(state->mag_y, state->mag_x) * RAD_TO_DEG;
        state->heading_deg = (hdg < 0.0f) ? (hdg + 360.0f) : hdg;
    } else {
        state->mag_ok = false;
    }

    /* Read Accelerometer, Gyroscope & Step Counter */
    state->imu_err = mtb_bmi270_read(&motion_sensor, &imu_raw);
    if (CY_RSLT_SUCCESS == state->imu_err) {
        state->imu_ok = true;
        state->acc_x = (float)imu_raw.sensor_data.acc.x / ACCEL_LSB_PER_G;
        state->acc_y = (float)imu_raw.sensor_data.acc.y / ACCEL_LSB_PER_G;
        state->acc_z = (float)imu_raw.sensor_data.acc.z / ACCEL_LSB_PER_G;
        state->gyr_x = (float)imu_raw.sensor_data.gyr.x / GYRO_LSB_PER_DPS;
        state->gyr_y = (float)imu_raw.sensor_data.gyr.y / GYRO_LSB_PER_DPS;
        state->gyr_z = (float)imu_raw.sensor_data.gyr.z / GYRO_LSB_PER_DPS;

        struct bmi2_feat_sensor_data feat_data = {0};
        feat_data.type = BMI2_STEP_COUNTER;
        if (BMI2_OK == bmi270_get_feature_data(&feat_data, 1, &motion_sensor.sensor)) {
            state->steps = feat_data.sens_data.step_counter_output;
        }
    } else {
        state->imu_ok = false;
    }

    /* Read Temperature & Humidity (polled periodically) */
    if (poll_env) {
        state->env_ok =
            (CY_RSLT_SUCCESS == mtb_sht4x_measure_high_precision(
                                    &i2c_controller_hal_obj, &state->temp_milli,
                                    &state->hum_milli));
    }
}
