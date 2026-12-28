#ifndef SENSORS_H
#define SENSORS_H

#include <stdbool.h>
#include <stdint.h>
#include "cy_pdl.h"

typedef struct {
    bool mag_ok;
    cy_rslt_t mag_err;
    float mag_x, mag_y, mag_z;
    float mag_temp;
    float heading_deg;

    bool imu_ok;
    cy_rslt_t imu_err;
    float acc_x, acc_y, acc_z;
    float gyr_x, gyr_y, gyr_z;
    uint32_t steps;

    bool env_ok;
    int32_t temp_milli;
    int32_t hum_milli;

    bool radar_ok;
    int32_t radar_err;
    uint32_t radar_main_reg;
    float radar_rms;
    uint32_t radar_frames;
} sensor_state_t;

void Sensors_Init(void);
void Sensors_Update(sensor_state_t *state, bool poll_env);

#endif /* SENSORS_H */
