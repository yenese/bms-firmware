/** @file bsp_gpio.c
 *
 * @brief GPIO erişimi (çıkışlar ve ham pin okuma), HAL üzerinden. Enum -> port/pin eşlemesi tablolardadır.
 */

#include <stddef.h>

#include "bsp_gpio.h"
#include "board.h"

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;
} pin_map_t;

static const pin_map_t led_map[LED_COUNT] =
{
    [LED_HEARTBEAT] = { LED_HEARTBEAT_PORT, LED_HEARTBEAT_PIN },
    [LED_FAULT]     = { LED_FAULT_PORT,     LED_FAULT_PIN },
    [LED_DSG]       = { LED_DSG_PORT,       LED_DSG_PIN },
    [LED_CHG]       = { LED_CHG_PORT,       LED_CHG_PIN },
    [LED_BAL]       = { LED_BAL_PORT,       LED_BAL_PIN }
};

static const pin_map_t pin_map[PIN_COUNT] =
{
    [PIN_L2_FAULT] = { L2_FAULT_PORT, L2_FAULT_PIN },
    [PIN_BQ_ALERT] = { BQ_ALERT_PORT, BQ_ALERT_PIN }
};

static const pin_map_t fet_map[FET_COUNT] =
{
    [FET_DSG]    = { FET_DSG_PORT,    FET_DSG_PIN },
    [FET_CHG]    = { FET_CHG_PORT,    FET_CHG_PIN },
    [FET_PRECHG] = { FET_PRECHG_PORT, FET_PRECHG_PIN }
};

static const pin_map_t latch_rst_map = { BOARD_MCU_LATCH_RST_PORT, BOARD_MCU_LATCH_RST_PIN };

static const pin_map_t bq_rst_map = { BQ_RST_PORT, BQ_RST_PIN };

static void (*volatile fault_cb)(void);
static void (*volatile alert_cb)(void);
static void (*delay_function)(uint32_t ms);

static void write_pin(const pin_map_t *map, bool on)
{
    HAL_GPIO_WritePin(map->port, map->pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static bool read_high(const pin_map_t *map)
{
    return (HAL_GPIO_ReadPin(map->port, map->pin) == GPIO_PIN_SET);
}

void bsp_led_on(led_t led)
{
    if (led < LED_COUNT)
    {
        write_pin(&led_map[led], true);
    }
}

void bsp_led_off(led_t led)
{
    if (led < LED_COUNT)
    {
        write_pin(&led_map[led], false);
    }
}

void bsp_led_toggle(led_t led)
{
    if (led < LED_COUNT)
    {
        HAL_GPIO_TogglePin(led_map[led].port, led_map[led].pin);
    }
}

void bsp_fet_on(fet_t fet)
{
    if (fet < FET_COUNT)
    {
        write_pin(&fet_map[fet], true);
    }
}

void bsp_fet_off(fet_t fet)
{
    if (fet < FET_COUNT)
    {
        write_pin(&fet_map[fet], false);
    }
}

bool bsp_fet_is_on(fet_t fet)
{
    bool on = false;

    if (fet < FET_COUNT)
    {
        on = read_high(&fet_map[fet]);
    }
    return on;
}

uint8_t bsp_pin_read(pin_t pin)
{
    uint8_t level = 0U;

    if (pin < PIN_COUNT)
    {
        level = read_high(&pin_map[pin]) ? 1U : 0U;
    }
    return level;
}

void bsp_latch_reset_on(void)
{
    write_pin(&latch_rst_map, true);
}

void bsp_latch_reset_off(void)
{
    write_pin(&latch_rst_map, false);
}

void bsp_bq_reset_pulse(void)
{
    write_pin(&bq_rst_map, true);
    if (delay_function != NULL)
    {
        delay_function(BQ_RST_PULSE_MS);
    }
    else
    {
        HAL_Delay(BQ_RST_PULSE_MS);
    }
    write_pin(&bq_rst_map, false);
}

void bsp_gpio_set_fault_callback(void (*cb)(void))
{
    fault_cb = cb;
}

void bsp_gpio_set_alert_callback(void (*cb)(void))
{
    alert_cb = cb;
}

void bsp_gpio_set_delay_function(void (*delay_ms)(uint32_t ms))
{
    delay_function = delay_ms;
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    void (*cb)(void);

    if (GPIO_Pin == L2_FAULT_PIN)
    {
        cb = fault_cb;
        if (cb != NULL)
        {
            cb();
        }
    }
    else if (GPIO_Pin == BQ_ALERT_PIN)
    {
        cb = alert_cb;
        if (cb != NULL)
        {
            cb();
        }
    }
}
