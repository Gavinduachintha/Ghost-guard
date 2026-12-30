#include "cy_pdl.h"
#include "cybsp.h"
#include "retarget_io_init.h"
#include "sensors.h"
#include "ui_hud.h"
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>

#ifndef CYBSP_USER_BTN1_PORT
#define CYBSP_USER_BTN1_PORT CYBSP_USER_BTN_PORT
#define CYBSP_USER_BTN1_PIN  CYBSP_USER_BTN_PIN
#define CYBSP_USER_BTN1_IRQ  CYBSP_USER_BTN_IRQ
#endif

/* External Push-Buttons (Active-Low to GND with internal pull-up) */
#define EXT_BTN_NEXT_PORT   P16_2_PORT
#define EXT_BTN_NEXT_PIN    P16_2_PIN
#define EXT_BTN_SLEEP_PORT  P16_7_PORT
#define EXT_BTN_SLEEP_PIN   P16_7_PIN
#define EXT_BTN_GPIO_IRQ    ioss_interrupts_gpio_16_IRQn

#define ANSI_RESET   "\033[0m"
#define ANSI_BOLD    "\033[1m"
#define ANSI_RED     "\033[31m"
#define ANSI_GREEN   "\033[32m"
#define ANSI_YELLOW  "\033[33m"
#define ANSI_MAGENTA "\033[35m"
#define ANSI_CYAN    "\033[36m"
#define ANSI_CLEAR   "\033[2J\033[H"

volatile bool g_builtin_btn_fired = false;
volatile bool g_btn_next_fired = false;
volatile bool g_btn_sleep_fired = false;

static void builtin_btn_isr(void) {
    Cy_GPIO_ClearInterrupt(CYBSP_USER_BTN1_PORT, CYBSP_USER_BTN1_PIN);
    NVIC_ClearPendingIRQ(CYBSP_USER_BTN1_IRQ);
    g_builtin_btn_fired = true;
}

static void port16_btn_isr(void) {
    if (Cy_GPIO_GetInterruptStatusMasked(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN) != 0UL) {
        Cy_GPIO_ClearInterrupt(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN);
        g_btn_next_fired = true;
    }
    if (Cy_GPIO_GetInterruptStatusMasked(EXT_BTN_SLEEP_PORT, EXT_BTN_SLEEP_PIN) != 0UL) {
        Cy_GPIO_ClearInterrupt(EXT_BTN_SLEEP_PORT, EXT_BTN_SLEEP_PIN);
        g_btn_sleep_fired = true;
    }
    NVIC_ClearPendingIRQ(EXT_BTN_GPIO_IRQ);
}

static void init_all_buttons_irq(void) {
    /* 1. Built-in User Button (supports both edges for short/long press) */
    Cy_GPIO_SetInterruptEdge(CYBSP_USER_BTN1_PORT, CYBSP_USER_BTN1_PIN, CY_GPIO_INTR_BOTH);
    Cy_GPIO_SetInterruptMask(CYBSP_USER_BTN1_PORT, CYBSP_USER_BTN1_PIN, 1UL);
    Cy_GPIO_ClearInterrupt(CYBSP_USER_BTN1_PORT, CYBSP_USER_BTN1_PIN);

    const cy_stc_sysint_t builtin_irq_cfg = {
        .intrSrc = CYBSP_USER_BTN1_IRQ,
        .intrPriority = 3UL
    };
    Cy_SysInt_Init(&builtin_irq_cfg, builtin_btn_isr);
    NVIC_ClearPendingIRQ(CYBSP_USER_BTN1_IRQ);
    NVIC_EnableIRQ(CYBSP_USER_BTN1_IRQ);

    /* 2. External Buttons on Port 16: P16_2 (Next) and P16_7 (Sleep/Wake) */
    Cy_GPIO_Pin_FastInit(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN,
                         CY_GPIO_DM_PULLUP, 1UL, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(EXT_BTN_SLEEP_PORT, EXT_BTN_SLEEP_PIN,
                         CY_GPIO_DM_PULLUP, 1UL, HSIOM_SEL_GPIO);

    Cy_GPIO_SetInterruptEdge(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN, CY_GPIO_INTR_FALLING);
    Cy_GPIO_SetInterruptMask(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN, 1UL);
    Cy_GPIO_ClearInterrupt(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN);

    Cy_GPIO_SetInterruptEdge(EXT_BTN_SLEEP_PORT, EXT_BTN_SLEEP_PIN, CY_GPIO_INTR_FALLING);
    Cy_GPIO_SetInterruptMask(EXT_BTN_SLEEP_PORT, EXT_BTN_SLEEP_PIN, 1UL);
    Cy_GPIO_ClearInterrupt(EXT_BTN_SLEEP_PORT, EXT_BTN_SLEEP_PIN);

    const cy_stc_sysint_t ext_irq_cfg = {
        .intrSrc = EXT_BTN_GPIO_IRQ,
        .intrPriority = 3UL
    };
    Cy_SysInt_Init(&ext_irq_cfg, port16_btn_isr);
    NVIC_ClearPendingIRQ(EXT_BTN_GPIO_IRQ);
    NVIC_EnableIRQ(EXT_BTN_GPIO_IRQ);
}

static void print_uart_telemetry(const sensor_state_t *s) {
    printf(ANSI_CLEAR);
    if (s->mag_ok) {
        printf(ANSI_BOLD ANSI_CYAN "Mag  " ANSI_RESET ANSI_CYAN "X: %8.2f  Y: %8.2f  Z: %8.2f" ANSI_RESET "\r\n",
               (double)s->mag_x, (double)s->mag_y, (double)s->mag_z);
        printf(ANSI_BOLD ANSI_YELLOW "Temp " ANSI_RESET ANSI_YELLOW "%.2f C" ANSI_RESET "\r\n",
               (double)s->mag_temp);
    } else {
        printf(ANSI_RED "BMM350 read error: 0x%08" PRIx32 "\r\n" ANSI_RESET, s->mag_err);
    }

    if (s->imu_ok) {
        printf(ANSI_BOLD ANSI_GREEN "Accel" ANSI_RESET ANSI_GREEN " X: %7.3f  Y: %7.3f  Z: %7.3f g" ANSI_RESET "\r\n",
               (double)s->acc_x, (double)s->acc_y, (double)s->acc_z);
        printf(ANSI_BOLD ANSI_MAGENTA "Gyro " ANSI_RESET ANSI_MAGENTA " X: %7.2f  Y: %7.2f  Z: %7.2f dps" ANSI_RESET "\r\n",
               (double)s->gyr_x, (double)s->gyr_y, (double)s->gyr_z);
    } else {
        printf(ANSI_RED "BMI270 read error: 0x%08" PRIx32 "\r\n" ANSI_RESET, s->imu_err);
    }
}

int main(void) {
    sensor_state_t state = {0};
    uint32_t loop_count = 0;

    if (CY_RSLT_SUCCESS != cybsp_init()) CY_ASSERT(0);
    __enable_irq();
    init_retarget_io();
    init_all_buttons_irq();

    Sensors_Init();
    UI_Init();

    for (;;) {
        if (UI_CheckButtonAndSwitch()) {
            loop_count = 0;
        }

        /* Enter System Deep Sleep when either button turns off the display */
        if (!UI_IsDisplayOn()) {
            printf("\r\n[SYS] Entering Deep Sleep... Press USER BTN1 or P16_7 to wake.\r\n");
            while (!Cy_SCB_IsTxComplete(CYBSP_DEBUG_UART_HW)) {
            }

            /* Wait for release of P16_7 and give time for built-in button release */
            while (Cy_GPIO_Read(EXT_BTN_SLEEP_PORT, EXT_BTN_SLEEP_PIN) == 0UL) {
                Cy_SysLib_Delay(10);
            }
            Cy_SysLib_Delay(350);

            /* Mask out P16_2 during sleep so only P16_7 or USER BTN1 wakes the unit */
            Cy_GPIO_SetInterruptMask(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN, 0UL);
            Cy_GPIO_ClearInterrupt(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN);
            Cy_GPIO_ClearInterrupt(EXT_BTN_SLEEP_PORT, EXT_BTN_SLEEP_PIN);
            Cy_GPIO_ClearInterrupt(CYBSP_USER_BTN1_PORT, CYBSP_USER_BTN1_PIN);
            NVIC_ClearPendingIRQ(EXT_BTN_GPIO_IRQ);
            NVIC_ClearPendingIRQ(CYBSP_USER_BTN1_IRQ);

            g_builtin_btn_fired = false;
            g_btn_next_fired = false;
            g_btn_sleep_fired = false;

            Cy_SysPm_CpuEnterDeepSleep(CY_SYSPM_WAIT_FOR_INTERRUPT);

            /* Re-enable P16_2 screen-switch interrupt on wakeup */
            Cy_GPIO_ClearInterrupt(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN);
            Cy_GPIO_SetInterruptMask(EXT_BTN_NEXT_PORT, EXT_BTN_NEXT_PIN, 1UL);
            continue;
        }

        bool poll_env = ((loop_count % 20U) == 0U);
        Sensors_Update(&state, poll_env);

        print_uart_telemetry(&state);
        UI_Render(&state, poll_env);

        loop_count++;
        Cy_SysLib_Delay(50);
    }
}
