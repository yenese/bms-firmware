/** @file system.c
 *
 * @brief Açılış sırası, yedi FreeRTOS görevinin statik oluşturulması, heartbeat ve IWDG besleme.
 *
 * Görevler tek tabloda tanımlıdır (öncelik: FreeRTOS numarası, yığın: word). Gövdeler şimdilik yalnızca
 * periyodunda döner; ProtFast ADC kesmesinin bildirimini bekler. ProtFast, Afe ve StateMachine her tur
 * sonunda Supervisor'a bit gönderir; Supervisor üç bit de geldiyse IWDG'yi besler. Bütün UART ve driver
 * init işleri ilk FreeRTOS çağrısından önce yapılır. Supervisor besleme yaptıkça heartbeat LED'ini
 * 1 Hz yakıp söndürür; görev takılırsa LED durur.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "main.h"
#include "system.h"
#include "bms_status.h"
#include "bsp_adc.h"
#include "bsp_flash.h"
#include "bsp_gpio.h"
#include "bsp_iwdg.h"
#include "bsp_uart.h"

#define PROTFAST_STACK_WORDS     256U
#define STATE_STACK_WORDS        256U
#define AFE_STACK_WORDS          512U
#define ESTIMATION_STACK_WORDS   512U
#define COMMS_STACK_WORDS        256U
#define STORAGE_STACK_WORDS      256U
#define SUPERVISOR_STACK_WORDS   256U

#define PROTFAST_PRIORITY        6U
#define STATE_PRIORITY           5U
#define AFE_PRIORITY             4U
#define ESTIMATION_PRIORITY      3U
#define COMMS_PRIORITY           2U
#define STORAGE_PRIORITY         1U
#define SUPERVISOR_PRIORITY      1U

#define PROTFAST_TIMEOUT_MS      5U
#define STATE_PERIOD_MS          10U
#define AFE_PERIOD_MS            63U
#define ESTIMATION_PERIOD_MS     100U
#define COMMS_PERIOD_MS          100U
#define STORAGE_PERIOD_MS        100U
#define SUPERVISOR_PERIOD_MS     100U

#define HEARTBEAT_LED_DIV        5U

#define HB_PROTFAST (1UL << 0)
#define HB_AFE      (1UL << 1)
#define HB_STATE    (1UL << 2)
#define HB_ALL      (HB_PROTFAST | HB_AFE | HB_STATE)

#define MSG_LEN 48U

typedef struct
{
    const char *name;
    TaskFunction_t fn;
    UBaseType_t priority;
    uint32_t stack_words;
    StackType_t *stack;
    StaticTask_t *tcb;
    TaskHandle_t *handle;
} task_def_t;

static StackType_t protfast_stack[PROTFAST_STACK_WORDS];
static StackType_t state_stack[STATE_STACK_WORDS];
static StackType_t afe_stack[AFE_STACK_WORDS];
static StackType_t estimation_stack[ESTIMATION_STACK_WORDS];
static StackType_t comms_stack[COMMS_STACK_WORDS];
static StackType_t storage_stack[STORAGE_STACK_WORDS];
static StackType_t supervisor_stack[SUPERVISOR_STACK_WORDS];

static StaticTask_t protfast_tcb;
static StaticTask_t state_tcb;
static StaticTask_t afe_tcb;
static StaticTask_t estimation_tcb;
static StaticTask_t comms_tcb;
static StaticTask_t storage_tcb;
static StaticTask_t supervisor_tcb;

static TaskHandle_t protfast_handle;
static TaskHandle_t state_handle;
static TaskHandle_t afe_handle;
static TaskHandle_t estimation_handle;
static TaskHandle_t comms_handle;
static TaskHandle_t storage_handle;
static TaskHandle_t supervisor_handle;

static void protfast_task(void *arg);
static void state_task(void *arg);
static void afe_task(void *arg);
static void estimation_task(void *arg);
static void comms_task(void *arg);
static void storage_task(void *arg);
static void supervisor_task(void *arg);

static const task_def_t tasks[] =
{
    { "ProtFast",     protfast_task,   PROTFAST_PRIORITY,   PROTFAST_STACK_WORDS,   protfast_stack,   &protfast_tcb,   &protfast_handle },
    { "StateMachine", state_task,      STATE_PRIORITY,      STATE_STACK_WORDS,      state_stack,      &state_tcb,      &state_handle },
    { "Afe",          afe_task,        AFE_PRIORITY,        AFE_STACK_WORDS,        afe_stack,        &afe_tcb,        &afe_handle },
    { "Estimation",   estimation_task, ESTIMATION_PRIORITY, ESTIMATION_STACK_WORDS, estimation_stack, &estimation_tcb, &estimation_handle },
    { "Comms",        comms_task,      COMMS_PRIORITY,      COMMS_STACK_WORDS,      comms_stack,      &comms_tcb,      &comms_handle },
    { "Storage",      storage_task,    STORAGE_PRIORITY,    STORAGE_STACK_WORDS,    storage_stack,    &storage_tcb,    &storage_handle },
    { "Supervisor",   supervisor_task, SUPERVISOR_PRIORITY, SUPERVISOR_STACK_WORDS, supervisor_stack, &supervisor_tcb, &supervisor_handle }
};

#define TASK_COUNT (sizeof(tasks) / sizeof(tasks[0]))

static void protfast_task(void *arg)
{
    (void)arg;

    for (;;)
    {
        if (0U != ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(PROTFAST_TIMEOUT_MS)))
        {
            (void)xTaskNotify(supervisor_handle, HB_PROTFAST, eSetBits);
        }
    }
}

static void state_task(void *arg)
{
    TickType_t last_wake;

    (void)arg;
    last_wake = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(STATE_PERIOD_MS));
        (void)xTaskNotify(supervisor_handle, HB_STATE, eSetBits);
    }
}

static void afe_task(void *arg)
{
    TickType_t last_wake;

    (void)arg;
    last_wake = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(AFE_PERIOD_MS));
        (void)xTaskNotify(supervisor_handle, HB_AFE, eSetBits);
    }
}

static void estimation_task(void *arg)
{
    TickType_t last_wake;

    (void)arg;
    last_wake = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(ESTIMATION_PERIOD_MS));
    }
}

static void comms_task(void *arg)
{
    TickType_t last_wake;

    (void)arg;
    last_wake = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(COMMS_PERIOD_MS));
    }
}

static void storage_task(void *arg)
{
    TickType_t last_wake;

    (void)arg;
    last_wake = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(STORAGE_PERIOD_MS));
    }
}

static void supervisor_task(void *arg)
{
    TickType_t last_wake;
    uint32_t bits;
    uint32_t hb_count = 0U;

    (void)arg;
    if (BMS_OK != bsp_iwdg_start())
    {
        system_halt();
    }
    last_wake = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SUPERVISOR_PERIOD_MS));

        bits = 0U;
        (void)xTaskNotifyWait(0U, HB_ALL, &bits, 0U);
        if (HB_ALL == (bits & HB_ALL))
        {
            (void)bsp_iwdg_feed();
            hb_count++;
            if (hb_count >= HEARTBEAT_LED_DIV)
            {
                hb_count = 0U;
                bsp_led_toggle(LED_HEARTBEAT);
            }
        }
    }
}

static void adc_isr(void)
{
    BaseType_t woken = pdFALSE;

    if (NULL == protfast_handle)
    {
        return;
    }
    vTaskNotifyGiveFromISR(protfast_handle, &woken);
    portYIELD_FROM_ISR(woken);
}

static void report_init_error(const char *name, bms_status_t status)
{
    char msg[MSG_LEN];

    if (BMS_OK != status)
    {
        (void)snprintf(msg, sizeof(msg), "%s init hata: %d\r\n", name, (int)status);
        (void)bsp_uart_write_str(msg);
    }
}

void system_start(void)
{
    bool iwdg_reset;
    bms_status_t uart_status;
    bms_status_t adc_status;
    bms_status_t flash_status;
    size_t i;

    iwdg_reset = bsp_iwdg_caused_reset();

    uart_status = bsp_uart_init();
    adc_status = bsp_adc_init();
    flash_status = bsp_flash_init();

    if (BMS_OK == uart_status)
    {
        (void)bsp_uart_write_str("BMS acilis\r\n");
        if (iwdg_reset)
        {
            (void)bsp_uart_write_str("Reset nedeni: IWDG\r\n");
        }
        report_init_error("adc", adc_status);
        report_init_error("flash", flash_status);
    }

    for (i = 0U; i < TASK_COUNT; i++)
    {
        *tasks[i].handle = xTaskCreateStatic(tasks[i].fn, tasks[i].name, tasks[i].stack_words, NULL,
                                             tasks[i].priority, tasks[i].stack, tasks[i].tcb);
        if (NULL == *tasks[i].handle)
        {
            system_halt();
        }
    }

    bsp_adc_set_callback(adc_isr);
}

void system_halt(void)
{
    __disable_irq();
    (void)bsp_iwdg_start();
    for (;;)
    {
    }
}
