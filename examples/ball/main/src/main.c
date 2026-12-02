/**
 * @file main.c
 *
 * @brief «Теннисный мячик» на 7 светодиодах платы HLK-W801-KIT-V1.1.
 *
 * Горит ровно один светодиод; он бежит от первого к последнему и обратно,
 * на краях задерживается (удар мяча).
 *
 * Пины: PB5, PB25, PB26, PB18, PB17, PB16, PB11.
 * Светодиоды подключены к +3.3 В, поэтому активный уровень — низкий:
 *   0 на пине = светодиод горит, 1 = погашен.
 *
 * Проект собирается под конфигурацию w801s:
 *   python wm.py set-soc w801s
 *   python wm.py build
 */

#include "wmsdk_config.h"
#include "wm_types.h"
#include "wm_error.h"
#include "wm_drv_gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LOG_TAG "ball"
#include "wm_log.h"

#define LED_NUM 7
#define STEP_MS 120 /* «полёт» между соседними светодиодами */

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

static const char *led_names[LED_NUM] = { "PB5", "PB25", "PB26", "PB18", "PB17", "PB16", "PB11" };

static char line[LED_NUM + 1];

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

/* зажечь ровно один светодиод — «мячик» */
static void ball_show(int pos)
{
    for (int i = 0; i < LED_NUM; i++) {
        if (i == pos) {
            LED_ON(led_pins[i]);
            line[i] = 'O';
        } else {
            LED_OFF(led_pins[i]);
            line[i] = '.';
        }
    }
}

static void ball_task(void *parameters)
{
    int pos = 0;
    int dir = 1;

    line[LED_NUM] = '\0';

    while (1) {
        ball_show(pos);

        wm_log_info("[%s] ball=%d(%s) dir=%d", line, pos, led_names[pos], dir);

        if (pos >= LED_NUM - 1) {
            dir = -1; /* отскок от правого края */
        } else if (pos <= 0) {
            dir = 1; /* отскок от левого края */
        }

        /* на краю мяч «зависает» чуть дольше */
        if (pos == 0 || pos == LED_NUM - 1) {
            vTaskDelay(pdMS_TO_TICKS(STEP_MS * 3));
        } else {
            vTaskDelay(pdMS_TO_TICKS(STEP_MS));
        }

        pos += dir;
    }

    vTaskDelete(NULL);
}

int main(void)
{
    leds_init();

    wm_log_info("tennis ball: PB5 PB25 PB26 PB18 PB17 PB16 PB11");

    xTaskCreate(ball_task, "ball", 512, NULL, 5, NULL);

    return 0;
}
