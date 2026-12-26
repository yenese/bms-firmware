/** @file fake_bsp.h
 *
 * @brief Sahte BSP'nin test kontrol arayüzü. Gövdeler bms/drivers/bsp/ başlıklarını birebir uygular.
 *
 * Her yapı her testten önce kendiliğinden sıfırlanır. `*_status` alanları BMS_OK dışında bir değere
 * çekilirse ilgili çağrı o kodu döndürür. `*_count` alanları çağrı sayar. fake_..._fire / push
 * yardımcıları kesmeyi ya da gelen veriyi benzetir.
 */

#ifndef FAKE_BSP_H
#define FAKE_BSP_H

#include <stdbool.h>
#include <stdint.h>

#include "bsp_adc.h"
#include "bsp_can.h"
#include "bsp_flash.h"
#include "bsp_gpio.h"
#include "bsp_i2c.h"
#include "bsp_iwdg.h"
#include "bsp_pwm.h"
#include "bsp_uart.h"

#define FAKE_FET_LOG_SIZE 256U

typedef struct
{
    fet_t fet;
    bool  on;
} fake_fet_event_t;

typedef struct
{
    bool     led[LED_COUNT];
    uint32_t led_on_count[LED_COUNT];
    uint32_t led_off_count[LED_COUNT];
    uint32_t led_toggle_count[LED_COUNT];

    bool             fet[FET_COUNT];
    uint32_t         fet_on_count[FET_COUNT];
    uint32_t         fet_off_count[FET_COUNT];
    uint32_t         fet_rise_count[FET_COUNT];
    uint32_t         fet_fall_count[FET_COUNT];
    fake_fet_event_t fet_log[FAKE_FET_LOG_SIZE];
    uint32_t         fet_log_count;

    uint8_t  pin[PIN_COUNT];
    uint32_t pin_read_count[PIN_COUNT];

    bool     latch_reset;
    uint32_t latch_reset_on_count;
    uint32_t latch_reset_off_count;
    uint32_t latch_reset_pulse_count;

    uint32_t bq_reset_count;
    uint32_t bq_reset_delay_ms;
    void   (*bq_reset_hook)(void);

    void (*fault_cb)(void);
    void (*alert_cb)(void);
    void (*delay_fn)(uint32_t ms);
} fake_gpio_t;

extern fake_gpio_t fake_gpio;

void fake_gpio_reset(void);
void fake_gpio_fire_fault(void);
void fake_gpio_fire_alert(void);

typedef struct
{
    bms_status_t init_status;
    bms_status_t read_status;
    adc_raw_t    raw;
    uint32_t     vdda_mv;
    bool         initialized;
    uint32_t     init_count;
    uint32_t     read_count;
    void       (*cb)(void);
} fake_adc_t;

extern fake_adc_t fake_adc;

void fake_adc_reset(void);
void fake_adc_set(uint16_t pack, uint16_t current, uint16_t vrefint, bms_time_ms_t time_ms);
void fake_adc_sample(uint16_t pack, uint16_t current, uint16_t vrefint, bms_time_ms_t time_ms);

#define FAKE_CAN_TX_LOG_SIZE 1024U
#define FAKE_CAN_RX_CAPACITY 31U

typedef struct
{
    bms_status_t init_status;
    bms_status_t send_status;
    bms_status_t status_status;
    bms_status_t recover_status;
    bool         initialized;
    uint16_t     rx_id;
    bool         tx_full;
    bool         recover_clears_bus_off;
    can_status_t status;

    can_frame_t tx[FAKE_CAN_TX_LOG_SIZE];
    uint32_t    tx_count;
    uint32_t    send_count;
    uint32_t    recover_count;

    can_frame_t rx[FAKE_CAN_RX_CAPACITY];
    uint32_t    rx_count;
    void      (*rx_cb)(void);
} fake_can_t;

extern fake_can_t fake_can;

void               fake_can_reset(void);
bool               fake_can_push_rx(uint16_t id, uint8_t dlc, const uint8_t *data, bms_time_ms_t time_ms);
void               fake_can_clear_tx(void);
uint32_t           fake_can_tx_count_id(uint16_t id);
const can_frame_t *fake_can_last_tx(uint16_t id);
const can_frame_t *fake_can_tx_nth(uint16_t id, uint32_t n);

#define FAKE_FLASH_PAGE_SIZE  2048U
#define FAKE_FLASH_PAGE_COUNT 128U
#define FAKE_FLASH_SIZE       (FAKE_FLASH_PAGE_SIZE * FAKE_FLASH_PAGE_COUNT)

typedef struct
{
    bms_status_t init_status;
    bms_status_t erase_status;
    bms_status_t write_status;
    bms_status_t read_status;
    bool         initialized;

    int32_t  write_budget_bytes;
    uint32_t read_fail_offset;
    uint32_t read_fail_length;

    uint32_t erase_count[FAKE_FLASH_PAGE_COUNT];
    uint32_t erase_calls;
    uint32_t write_calls;
    uint32_t read_calls;
    uint32_t unerased_write_count;
    uint32_t nmi_count;
    bool     nmi_result;

    uint8_t memory[FAKE_FLASH_SIZE];
} fake_flash_t;

extern fake_flash_t fake_flash;

void fake_flash_reset(void);

typedef struct
{
    bms_status_t (*write)(void *context, uint8_t address, const uint8_t *tx, uint16_t len);
    bms_status_t (*read)(void *context, uint8_t address, uint8_t *rx, uint16_t len);
    bms_status_t (*read_reg)(void *context, uint8_t address, uint8_t reg, uint8_t *rx, uint16_t len);
    bms_status_t (*write_reg)(void *context, uint8_t address, uint8_t reg, const uint8_t *tx, uint16_t len);
    void         (*reset)(void *context);
    void          *context;
} fake_i2c_bus_t;

typedef struct
{
    fake_i2c_bus_t bus;
    bms_status_t   status;
    uint32_t       write_count;
    uint32_t       read_count;
    uint32_t       reset_count;
    uint32_t       last_timeout_ms;
} fake_i2c_t;

extern fake_i2c_t fake_i2c;

void fake_i2c_reset_state(void);

typedef struct
{
    bms_status_t start_status;
    bms_status_t feed_status;
    bool         started;
    uint32_t     start_count;
    uint32_t     feed_count;
    bool         reset_by_watchdog;
    bool         reset_by_power_loss;
    uint32_t     reset_cause_read_count;
    uint32_t     reset_mcu_count;
    void       (*reset_mcu_hook)(void);
} fake_iwdg_t;

extern fake_iwdg_t fake_iwdg;

void fake_iwdg_reset(void);

typedef struct
{
    bms_status_t on_status;
    bms_status_t off_status;
    bool         on;
    uint32_t     on_count;
    uint32_t     off_count;
    uint32_t     start_count;
    uint32_t     stop_count;
} fake_pwm_t;

extern fake_pwm_t fake_pwm;

void fake_pwm_reset(void);

#define FAKE_UART_TX_SIZE 65536U
#define FAKE_UART_RX_SIZE 1024U

typedef struct
{
    bms_status_t init_status;
    bms_status_t write_status;
    bool         initialized;
    char         tx[FAKE_UART_TX_SIZE];
    uint32_t     tx_len;
    uint32_t     write_count;
    uint8_t      rx[FAKE_UART_RX_SIZE];
    uint32_t     rx_head;
    uint32_t     rx_tail;
} fake_uart_t;

extern fake_uart_t fake_uart;

void        fake_uart_reset(void);
void        fake_uart_push_rx(const char *text);
void        fake_uart_clear_tx(void);
const char *fake_uart_tx_text(void);

#endif /* FAKE_BSP_H */
