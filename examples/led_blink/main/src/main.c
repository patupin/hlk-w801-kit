/**
 * @file main.c
 *
 * @brief Мигает один светодиод.
 *
 * Светодиод подключён к +3.3 В, поэтому активный уровень низкий:
 *   ссылка на землю (0) = светится, высокий уровень (1) = погашен.
 *
 * Соберите под w801s:  wm.py set-soc w801s
 */

#include "wmsdk_config.h"
#include "wm_types.h"
#include "wm_error.h"
#include "wm_drv_gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LOG_TAG "blink"
#include "wm_log.h"

#define BLINK_MS 500

/* Можно взять любой светодиод платы — просто поменяйте номер пина:
 * PB5=21, PB25=41, PB26=42, PB18=34, PB17=33, PB16=32, PB11=27 */
#define LED_PIN WM_GPIO_NUM_21 /* PB5 */

/* активный низкий уровень */
#define LED_ON(pin)  wm_drv_gpio_data_reset(pin)
#define LED_OFF(pin) wm_drv_gpio_data_set(pin)

static void led_init(void)
{
    wm_drv_gpio_init("gpio");

    wm_drv_gpio_iomux_func_sel(LED_PIN, WM_GPIO_IOMUX_FUN5);
    wm_drv_gpio_set_pullmode(LED_PIN, WM_GPIO_FLOAT);
    wm_drv_gpio_set_dir(LED_PIN, WM_GPIO_DIR_OUTPUT);
    LED_OFF(LED_PIN);
}

static void blink_task(void *parameters)
{
    int on = 0;

    while (1) {
        if (on) {
            LED_ON(LED_PIN);
        } else {
            LED_OFF(LED_PIN);
        }

        wm_log_info("LED %s", on ? "ON" : "OFF");

        on = !on;
        vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
    }

    vTaskDelete(NULL);
}

int main(void)
{
    led_init();

    wm_log_info("blink: one LED (PB5), %d ms", BLINK_MS);

    xTaskCreate(blink_task, "blink", 512, NULL, 5, NULL);

    return 0;
}
