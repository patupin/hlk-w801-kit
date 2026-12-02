/**
 * @file main.c
 *
 * @brief Мигание всеми 7 светодиодами платы HLK-W801-KIT-V1.1.
 *
 * Пины: PB5, PB25, PB26, PB18, PB17, PB16, PB11.
 * Светодиоды подключены к +3.3 В, поэтому активный уровень — низкий:
 *   0 на пине = светодиод горит, 1 = погашен.
 *
 * Проект собирается под конфигурацию w801s (только она знает PB16...PB26):
 *   python wm.py set-soc w801s
 *   python wm.py build
 */

#include "wmsdk_config.h"
#include "wm_types.h"
#include "wm_error.h"
#include "wm_drv_gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LOG_TAG "blink"
#include "wm_log.h"

#define LED_NUM  7
#define BLINK_MS 500

/* активный низкий уровень */
#define LED_ON(pin)  wm_drv_gpio_data_reset(pin)
#define LED_OFF(pin) wm_drv_gpio_data_set(pin)

static const wm_gpio_num_t led_pins[LED_NUM] = {
    WM_GPIO_NUM_21, /* PB5  */
    WM_GPIO_NUM_41, /* PB25 */
    WM_GPIO_NUM_42, /* PB26 */
    WM_GPIO_NUM_34, /* PB18 */
    WM_GPIO_NUM_33, /* PB17 */
    WM_GPIO_NUM_32, /* PB16 */
    WM_GPIO_NUM_27, /* PB11 */
};

static void leds_init(void)
{
    wm_drv_gpio_init("gpio");

    for (int i = 0; i < LED_NUM; i++) {
        wm_drv_gpio_iomux_func_sel(led_pins[i], WM_GPIO_IOMUX_FUN5);
        wm_drv_gpio_set_pullmode(led_pins[i], WM_GPIO_FLOAT);
        wm_drv_gpio_set_dir(led_pins[i], WM_GPIO_DIR_OUTPUT);
        LED_OFF(led_pins[i]);
    }
}

static void blink_task(void *parameters)
{
    int frame = 0;
    int on    = 0;

    while (1) {
        for (int i = 0; i < LED_NUM; i++) {
            if (on) {
                LED_ON(led_pins[i]);
            } else {
                LED_OFF(led_pins[i]);
            }
        }

        wm_log_info("frame=%d all %s", frame++, on ? "ON" : "OFF");

        on = !on;
        vTaskDelay(pdMS_TO_TICKS(BLINK_MS));
    }

    vTaskDelete(NULL);
}

int main(void)
{
    leds_init();

    wm_log_info("blink: PB5 PB25 PB26 PB18 PB17 PB16 PB11, %d ms", BLINK_MS);

    xTaskCreate(blink_task, "blink", 512, NULL, 5, NULL);

    return 0;
}
