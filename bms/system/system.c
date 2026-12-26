/** @file system.c
 *
 * @brief Açılış sırası, yedi FreeRTOS görevinin statik oluşturulması, heartbeat ve IWDG besleme.
 *
 * Görevler ve tek elemanlı veri kutuları rtos_obj nesneleriyle tek dizide tutulur (öncelik:
 * FreeRTOS numarası, yığın: word). ProtFast ADC kesmesinin bildirimiyle measurement_adc_step,
 * Afe her 63 ms'de measurement_bq_step çalıştırır; ProtFast bildirim gelmese de 5 ms sonunda aynı
 * adımı koşturur (ADC durması sensör arızası olarak görülür). Her step'ten sonra protection_*_step
 * çağrılır (ProtFast BQ kutusunu da okuyup verir); ölçümler ve arıza maskeleri mailbox'lara yazılır. ProtFast,
 * Afe ve StateMachine her tur sonunda Supervisor'a bit gönderir (BQ arızası Afe'nin bitini
 * engellemez); Estimation da bit gönderir, Supervisor dört bit de geldiyse IWDG'yi besler. Bütün UART ve driver init işleri
 * ile measurement_init ilk FreeRTOS çağrısından önce yapılır. Supervisor her 100 ms turunda kritik
 * görev bitlerini ve arıza kutularını okuyup supervisor_step'i çağırır; besleme ve LED yönetimi
 * app/supervisor içindedir. Watchdog resetinden sonra açılışta iki yön ON komutu bekler (statemachine_init). Normal
 * açılışta kayıtta öğrenilmiş akım ofseti yoksa FET'ler kalibrasyon için 20 s kapalı kalır, sonra kendiliğinden
 * açılır; varsa beklenmez. Bu yüzden estimation_init, statemachine_init'ten önce çağrılır.
 * Estimation her 100 ms'de son BQ ölçümünü ve FET durumunu okuyup estimation_step'i çağırır; sonuç MB_EST'e,
 * hücre SoC/SoH değerleri pack_cells'e yazılır. Kaydetme zamanı gelince kaydı est_record'a kopyalayıp Storage'ı
 * uyandırır; Storage kaydı kendi kalıcı kaydına kopyalar, kopyalayana kadar (est_save_pending) est_record'a
 * dokunulmaz. Açılışta son kalıcı kayıt okunur, kestirim bloğu estimation_init'e verilir (yoksa kestirim kayıtsız
 * başlar) ve açılış sayacı artırılır. Toplam deşarjı Estimation geçerli BQ akımından sayar (discharged_mah).
 * CLI est_reset isteğini Estimation uygular (üç FET kapalıysa): kestirim baştan başlar, discharged_mah sıfırlanır ve
 * yeni kayıt Storage'a hemen verilir.
 * Sıfırlama isteğini (CAN ya da CLI) Storage uygular (üç FET kapalıysa): kalıcı kaydın bir kopyasında yalnız "ofset
 * öğrenildi" bilgisini ya da kestirim bloğunu ve toplam deşarjı siler, yazar ve yazım başarılıysa yazılım reset'i
 * yapar. Yazılamazsa istek düşer, kart çalışmaya devam eder ve güncel kayıt yeniden yazılır.
 * ProtFast ve Afe yeni bir arıza biti görünce tüm maskeyi arıza kuyruğuna yazar. Storage en geç 100 ms'de bir
 * çalışır: arızaları halkaya ekler, MB_LOG'u (CLI için) günceller; yeni kestirim kaydında hemen, yalnız günlük
 * değişmişse en çok LIM_LOG_WRITE_MIN_MS'de bir flash'a yazar.
 * StateMachine arıza maskesi değişince (ProtFast/Afe uyandırır), komut gelince ya da en geç 2 ms'de
 * bir (PC10 darbesi sürerken 1 ms'de bir) çalışır; mailbox'ları okuyup sm_data_t'yi doldurur ve
 * statemachine_step'i çağırır (kutu boşsa veri geçersiz sayılır). system_send_command komutu 4 elemanlı kuyruğa
 * yazar ve görevi uyandırır, kuyruk doluysa atar; her turda bir komut işlenir. StateMachine görevi
 * balancing_step'i de çağırır.
 * Comms görevi CAN çerçevesi gelince, arıza maskesi değişince ya da en geç 5 ms'de bir çalışır: CAN komutlarını
 * kuyruğa gönderir, aynı kutuları ve MB_EST'i okuyup can_msg_step'i çağırır. 100 ms'de bir cli_step'i çağırır;
 * COMMS_DEBUG_CLI 0 ise komut satırı çalışmaz. Flash hazırsa açılışta storage_init çağrılır.
 * PC6 (Katman 2 FAULT) yükselen kenarında fault_isr StateMachine'i ve Comms'u uyandırır.
 * bsp_gpio'ya bekleme fonksiyonu olarak wait_ms verilir: zamanlayıcı çalışıyorsa görev uyur (en az istenen süre
 * olsun diye bir tik fazla), çalışmıyorsa HAL_Delay kullanılır.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "main.h"
#include "system.h"
#include "pack_cells.h"
#include "rtos_obj.h"
#include "bms_limits.h"
#include "bms_status.h"
#include "measurement.h"
#include "estimation.h"
#include "protection.h"
#include "bq_protection.h"
#include "statemachine.h"
#include "balancing.h"
#include "can_msg.h"
#include "cli.h"
#include "storage.h"
#include "supervisor.h"
#include "sw_timer.h"
#include "bsp_adc.h"
#include "bsp_can.h"
#include "bsp_flash.h"
#include "bsp_gpio.h"
#include "bsp_iwdg.h"
#include "bsp_uart.h"

#define PROTFAST_STACK_WORDS     256U
#define STATE_STACK_WORDS        256U
#define AFE_STACK_WORDS          512U
#define ESTIMATION_STACK_WORDS   512U
#define COMMS_STACK_WORDS        512U
#define STORAGE_STACK_WORDS      256U
#define SUPERVISOR_STACK_WORDS   256U

#define PROTFAST_PRIORITY        7U
#define STATE_PRIORITY           6U
#define SUPERVISOR_PRIORITY      5U
#define AFE_PRIORITY             4U
#define ESTIMATION_PRIORITY      3U
#define COMMS_PRIORITY           2U
#define STORAGE_PRIORITY         1U

#define PROTFAST_TIMEOUT_MS      5U
#define STATE_TIMEOUT_MS         2U
#define STATE_LATCH_TIMEOUT_MS   1U
#define AFE_PERIOD_MS            63U
#define ESTIMATION_PERIOD_MS     EST_PERIOD_MS
#define COMMS_TIMEOUT_MS         5U
#define CLI_PERIOD_MS            100U
#define SUPERVISOR_PERIOD_MS     100U
#define STORAGE_POLL_MS          100U

#define HB_PROTFAST (1UL << 0)
#define HB_AFE      (1UL << 1)
#define HB_STATE    (1UL << 2)
#define HB_ESTIMATION (1UL << 3)
#define HB_ALL      (HB_PROTFAST | HB_AFE | HB_STATE | HB_ESTIMATION)

#define COMMAND_QUEUE_DEPTH 4U
#define FAULT_QUEUE_DEPTH   8U

#define MSG_LEN 48U

#define COMMS_DEBUG_CLI 1

typedef enum
{
    TASK_PROTFAST = 0,
    TASK_STATE,
    TASK_AFE,
    TASK_ESTIMATION,
    TASK_COMMS,
    TASK_STORAGE,
    TASK_SUPERVISOR,
    TASK_COUNT
} task_id_t;

typedef enum
{
    MB_ADC = 0,
    MB_BQ,
    MB_PROT_ADC,
    MB_PROT_BQ,
    MB_EST,
    MB_LOG,
    MB_COUNT
} mailbox_id_t;

typedef struct
{
    prot_faults_t mask;
    bms_time_ms_t uptime_ms;
} fault_event_t;

static StackType_t protfast_stack[PROTFAST_STACK_WORDS];
static StackType_t state_stack[STATE_STACK_WORDS];
static StackType_t afe_stack[AFE_STACK_WORDS];
static StackType_t estimation_stack[ESTIMATION_STACK_WORDS];
static StackType_t comms_stack[COMMS_STACK_WORDS];
static StackType_t storage_stack[STORAGE_STACK_WORDS];
static StackType_t supervisor_stack[SUPERVISOR_STACK_WORDS];

static uint8_t adc_mb_storage[sizeof(meas_adc_t)];
static uint8_t bq_mb_storage[sizeof(meas_bq_t)];
static uint8_t prot_adc_mb_storage[sizeof(prot_faults_t)];
static uint8_t prot_bq_mb_storage[sizeof(prot_faults_t)];
static uint8_t est_mb_storage[sizeof(est_out_t)];
static uint8_t log_mb_storage[sizeof(storage_log_t)];

static uint8_t command_queue_storage[COMMAND_QUEUE_DEPTH * sizeof(sm_command_t)];
static StaticQueue_t command_queue_buf;
static QueueHandle_t command_queue;

static uint8_t fault_queue_storage[FAULT_QUEUE_DEPTH * sizeof(fault_event_t)];
static StaticQueue_t fault_queue_buf;
static QueueHandle_t fault_queue;

static uint8_t est_record[EST_SAVE_BYTES];
static volatile bool est_save_pending = false;

static storage_image_t image;
static volatile uint32_t discharged_mah = 0U;

_Static_assert(EST_SAVE_BYTES == STORAGE_EST_SIZE, "kestirim kaydi kalici kayittaki blokla ayni olmali");

static void protfast_task(void *arg);
static void state_task(void *arg);
static void afe_task(void *arg);
static void estimation_task(void *arg);
static void comms_task(void *arg);
static void storage_task(void *arg);
static void supervisor_task(void *arg);

static rtos_task_t tasks[TASK_COUNT] =
{
    [TASK_PROTFAST]   = { .name = "ProtFast",     .fn = protfast_task,   .priority = PROTFAST_PRIORITY,   .stack_words = PROTFAST_STACK_WORDS,   .stack = protfast_stack },
    [TASK_STATE]      = { .name = "StateMachine", .fn = state_task,      .priority = STATE_PRIORITY,      .stack_words = STATE_STACK_WORDS,      .stack = state_stack },
    [TASK_AFE]        = { .name = "Afe",          .fn = afe_task,        .priority = AFE_PRIORITY,        .stack_words = AFE_STACK_WORDS,        .stack = afe_stack },
    [TASK_ESTIMATION] = { .name = "Estimation",   .fn = estimation_task, .priority = ESTIMATION_PRIORITY, .stack_words = ESTIMATION_STACK_WORDS, .stack = estimation_stack },
    [TASK_COMMS]      = { .name = "Comms",        .fn = comms_task,      .priority = COMMS_PRIORITY,      .stack_words = COMMS_STACK_WORDS,      .stack = comms_stack },
    [TASK_STORAGE]    = { .name = "Storage",      .fn = storage_task,    .priority = STORAGE_PRIORITY,    .stack_words = STORAGE_STACK_WORDS,    .stack = storage_stack },
    [TASK_SUPERVISOR] = { .name = "Supervisor",   .fn = supervisor_task, .priority = SUPERVISOR_PRIORITY, .stack_words = SUPERVISOR_STACK_WORDS, .stack = supervisor_stack }
};

static rtos_mailbox_t mailboxes[MB_COUNT] =
{
    [MB_ADC] = { .storage = adc_mb_storage, .item_size = sizeof(meas_adc_t) },
    [MB_BQ]  = { .storage = bq_mb_storage,  .item_size = sizeof(meas_bq_t) },
    [MB_PROT_ADC] = { .storage = prot_adc_mb_storage, .item_size = sizeof(prot_faults_t) },
    [MB_PROT_BQ]  = { .storage = prot_bq_mb_storage,  .item_size = sizeof(prot_faults_t) },
    [MB_EST] = { .storage = est_mb_storage, .item_size = sizeof(est_out_t) },
    [MB_LOG] = { .storage = log_mb_storage, .item_size = sizeof(storage_log_t) }
};

static void report_faults(prot_faults_t faults, mailbox_id_t other_mailbox)
{
    prot_faults_t other = 0U;
    fault_event_t event;

    (void)xQueuePeek(mailboxes[other_mailbox].handle, &other, 0U);

    event.mask = faults | other;
    event.uptime_ms = HAL_GetTick();
    (void)xQueueSend(fault_queue, &event, 0U);
    (void)xTaskNotifyGive(tasks[TASK_STORAGE].handle);
}

static void protfast_task(void *arg)
{
    meas_adc_t adc;
    meas_bq_t bq;
    prot_faults_t faults = 0U;
    prot_faults_t last_faults = 0U;

    (void)arg;

    for (;;)
    {
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(PROTFAST_TIMEOUT_MS));

        measurement_adc_step(&adc);
        if (adc.time_ms == 0U)
        {
            adc.time_ms = HAL_GetTick();
        }

        (void)memset(&bq, 0, sizeof(bq));
        (void)xQueuePeek(mailboxes[MB_BQ].handle, &bq, 0U);

        protection_adc_step(&adc, &bq, &faults);

        (void)xQueueOverwrite(mailboxes[MB_ADC].handle, &adc);
        (void)xQueueOverwrite(mailboxes[MB_PROT_ADC].handle, &faults);

        if (faults != last_faults)
        {
            (void)xTaskNotifyGive(tasks[TASK_STATE].handle);
            (void)xTaskNotifyGive(tasks[TASK_COMMS].handle);
            if ((faults & ~last_faults) != 0U)
            {
                report_faults(faults, MB_PROT_BQ);
            }
            last_faults = faults;
        }

        (void)xTaskNotify(tasks[TASK_SUPERVISOR].handle, HB_PROTFAST, eSetBits);
    }
}

static void state_task(void *arg)
{
    meas_adc_t adc;
    meas_bq_t bq;
    prot_faults_t adc_faults;
    prot_faults_t bq_faults;
    sm_command_t command;
    sm_data_t data;
    uint32_t timeout_ms;

    (void)arg;

    for (;;)
    {
        timeout_ms = statemachine_latch_reset_busy() ? STATE_LATCH_TIMEOUT_MS : STATE_TIMEOUT_MS;
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(timeout_ms));

        (void)memset(&adc, 0, sizeof(adc));
        (void)memset(&bq, 0, sizeof(bq));

        adc_faults = 0U;
        bq_faults = 0U;

        (void)xQueuePeek(mailboxes[MB_ADC].handle, &adc, 0U);
        (void)xQueuePeek(mailboxes[MB_BQ].handle, &bq, 0U);
        (void)xQueuePeek(mailboxes[MB_PROT_ADC].handle, &adc_faults, 0U);
        (void)xQueuePeek(mailboxes[MB_PROT_BQ].handle, &bq_faults, 0U);

        if (xQueueReceive(command_queue, &command, 0U) != pdTRUE)
        {
            command = CMD_NONE;
        }

        data.now_ms = HAL_GetTick();
        data.faults = adc_faults | bq_faults;
        data.adc_valid = adc.valid;
        data.bq_valid = bq.valid;
        data.pack_n_mv = adc.pack_n_mv;
        data.adc_current_ma = adc.current_ma;
        data.command = command;

        statemachine_step(&data);
        balancing_step(&bq, data.faults, data.now_ms);

        (void)xTaskNotify(tasks[TASK_SUPERVISOR].handle, HB_STATE, eSetBits);
    }
}

static void afe_task(void *arg)
{
    meas_bq_t bq;
    meas_bq_alarm_t alarm;
    prot_faults_t bq_faults = 0U;
    prot_faults_t alarm_faults = 0U;
    prot_faults_t faults = 0U;
    prot_faults_t last_faults = 0U;
    sw_timer_t meas_timer;
    TickType_t wait_ticks;
    bms_time_ms_t now_ms;
    bms_time_ms_t elapsed_ms;
    bool timed_out;

    (void)arg;
    (void)memset(&bq, 0, sizeof(bq));
    (void)memset(&alarm, 0, sizeof(alarm));
    sw_timer_start(&meas_timer, HAL_GetTick());

    for (;;)
    {
        now_ms = HAL_GetTick();
        elapsed_ms = sw_timer_elapsed(&meas_timer, now_ms);
        wait_ticks = (elapsed_ms >= AFE_PERIOD_MS) ? 0U : pdMS_TO_TICKS(AFE_PERIOD_MS - elapsed_ms);
        timed_out = (wait_ticks == 0U) || (ulTaskNotifyTake(pdTRUE, wait_ticks) == 0UL);

        now_ms = HAL_GetTick();
        if (timed_out || sw_timer_expired(&meas_timer, now_ms, AFE_PERIOD_MS))
        {
            sw_timer_start(&meas_timer, now_ms);

            measurement_bq_step(&bq);
            bq.time_ms = HAL_GetTick();
            bq.measured_while_balancing = !balancing_cells_are_clean();

            protection_bq_step(&bq, &bq_faults);

            (void)pack_cells_write_voltages_all(bq.cell_mv, bq.time_ms, bq.valid);
            (void)xQueueOverwrite(mailboxes[MB_BQ].handle, &bq);

            (void)xTaskNotify(tasks[TASK_SUPERVISOR].handle, HB_AFE, eSetBits);
        }

        measurement_bq_alarm_step(&alarm);
        bq_protection_step(&alarm, &alarm_faults);

        faults = bq_faults | alarm_faults;
        (void)xQueueOverwrite(mailboxes[MB_PROT_BQ].handle, &faults);

        if (faults != last_faults)
        {
            (void)xTaskNotifyGive(tasks[TASK_STATE].handle);
            (void)xTaskNotifyGive(tasks[TASK_COMMS].handle);
            if ((faults & ~last_faults) != 0U)
            {
                report_faults(faults, MB_PROT_ADC);
            }
            last_faults = faults;
        }
    }
}

static void estimation_task(void *arg)
{
    meas_bq_t bq;
    est_out_t est;
    bool fets_off;
    uint32_t total_mah;
    uint32_t rest_ma_ms = 0U;
    bool save_after_reset = false;
    TickType_t last_wake;

    (void)arg;
    last_wake = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(ESTIMATION_PERIOD_MS));

        (void)memset(&bq, 0, sizeof(bq));
        (void)xQueuePeek(mailboxes[MB_BQ].handle, &bq, 0U);

        fets_off = !bsp_fet_is_on(FET_DSG) && !bsp_fet_is_on(FET_CHG) && !bsp_fet_is_on(FET_PRECHG);

        if (estimation_apply_reset(fets_off))
        {
            discharged_mah = 0U;
            rest_ma_ms = 0U;
            save_after_reset = true;
        }

        estimation_step(&bq, fets_off, HAL_GetTick(), &est);

        (void)xQueueOverwrite(mailboxes[MB_EST].handle, &est);
        (void)pack_cells_write_est_all(est.cell_soc, est.cell_soh);

        if (est.valid)
        {
            total_mah = discharged_mah;
            storage_log_count_discharge(&total_mah, &rest_ma_ms, bq.current_ma, ESTIMATION_PERIOD_MS);
            discharged_mah = total_mah;
        }

        if (!est_save_pending && (estimation_save_due(&est) || save_after_reset) &&
            (estimation_save(est_record, sizeof(est_record)) == BMS_OK))
        {
            save_after_reset = false;
            est_save_pending = true;
            (void)xTaskNotifyGive(tasks[TASK_STORAGE].handle);
        }

        (void)xTaskNotify(tasks[TASK_SUPERVISOR].handle, HB_ESTIMATION, eSetBits);
    }
}

static void comms_task(void *arg)
{
    meas_adc_t adc;
    meas_bq_t bq;
    est_out_t est;
    prot_faults_t adc_faults;
    prot_faults_t bq_faults;
    sm_command_t command;
    bms_time_ms_t now_ms;
#if COMMS_DEBUG_CLI
    storage_log_t log;
    sw_timer_t cli_timer;

    sw_timer_start(&cli_timer, HAL_GetTick());
#endif

    (void)arg;

    for (;;)
    {
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(COMMS_TIMEOUT_MS));
        now_ms = HAL_GetTick();

        while (can_msg_read_command(now_ms, &command))
        {
            system_send_command(command);
        }

        (void)memset(&adc, 0, sizeof(adc));
        (void)memset(&bq, 0, sizeof(bq));
        (void)memset(&est, 0, sizeof(est));

        adc_faults = 0U;
        bq_faults = 0U;

        (void)xQueuePeek(mailboxes[MB_ADC].handle, &adc, 0U);
        (void)xQueuePeek(mailboxes[MB_BQ].handle, &bq, 0U);
        (void)xQueuePeek(mailboxes[MB_EST].handle, &est, 0U);
        (void)xQueuePeek(mailboxes[MB_PROT_ADC].handle, &adc_faults, 0U);
        (void)xQueuePeek(mailboxes[MB_PROT_BQ].handle, &bq_faults, 0U);

        can_msg_step(&adc, &bq, &est, adc_faults | bq_faults, HAL_GetTick());

#if COMMS_DEBUG_CLI
        if (sw_timer_expired(&cli_timer, now_ms, CLI_PERIOD_MS))
        {
            sw_timer_start(&cli_timer, now_ms);
            (void)memset(&log, 0, sizeof(log));
            (void)xQueuePeek(mailboxes[MB_LOG].handle, &log, 0U);
            log.discharged_mah = discharged_mah;
            command = cli_step(&adc, &bq, &est, adc_faults | bq_faults, &log, HAL_GetTick());

            if (command != CMD_NONE)
            {
                system_send_command(command);
            }
        }
#endif
    }
}

static void reset_and_restart(storage_reset_t reset)
{
    static storage_image_t reset_image;

    reset_image = image;
    if (reset == STORAGE_RESET_FULL)
    {
        reset_image.est_len = 0U;
        (void)memset(reset_image.est, 0, sizeof(reset_image.est));
        reset_image.log.discharged_mah = 0U;
    }
    else if (reset_image.est_len != 0U)
    {
        (void)estimation_clear_offset_learned(reset_image.est, reset_image.est_len);
    }

    if (storage_write(&reset_image, (uint16_t)sizeof(reset_image)) == BMS_OK)
    {
        bsp_iwdg_reset_mcu();
    }
}

static void storage_task(void *arg)
{
    fault_event_t event;
    storage_reset_t reset;
    sw_timer_t write_timer;
    bool log_changed = true;
    bool log_unsaved = true;
    bool est_new;
    bms_time_ms_t now_ms;
    uint32_t i;

    (void)arg;
    sw_timer_stop(&write_timer);

    for (;;)
    {
        for (i = 0U; (i < FAULT_QUEUE_DEPTH) && (xQueueReceive(fault_queue, &event, 0U) == pdTRUE); i++)
        {
            storage_log_add_fault(&image.log, event.mask, event.uptime_ms);
            log_changed = true;
            log_unsaved = true;
        }

        est_new = est_save_pending;
        if (est_new)
        {
            (void)memcpy(image.est, est_record, sizeof(image.est));
            image.est_len = sizeof(image.est);
            est_save_pending = false;
        }

        image.log.discharged_mah = discharged_mah;

        reset = storage_take_reset_request();
        if ((reset != STORAGE_RESET_NONE) &&
            !bsp_fet_is_on(FET_DSG) && !bsp_fet_is_on(FET_CHG) && !bsp_fet_is_on(FET_PRECHG))
        {
            reset_and_restart(reset);
            log_unsaved = true;
        }

        if (log_changed)
        {
            (void)xQueueOverwrite(mailboxes[MB_LOG].handle, &image.log);
            log_changed = false;
        }

        now_ms = HAL_GetTick();
        if (est_new ||
            (log_unsaved && (!write_timer.active || sw_timer_expired(&write_timer, now_ms, LIM_LOG_WRITE_MIN_MS))))
        {
            sw_timer_start(&write_timer, now_ms);
            log_unsaved = (storage_write(&image, (uint16_t)sizeof(image)) != BMS_OK);
        }

        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(STORAGE_POLL_MS));
    }
}

static void supervisor_task(void *arg)
{
    TickType_t last_wake;
    uint32_t bits;
    prot_faults_t adc_faults;
    prot_faults_t bq_faults;

    (void)arg;
    if (supervisor_init() != BMS_OK)
    {
        system_halt();
    }

    last_wake = xTaskGetTickCount();

    for (;;)
    {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SUPERVISOR_PERIOD_MS));

        bits = 0U;
        (void)xTaskNotifyWait(0U, HB_ALL, &bits, 0U);

        adc_faults = 0U;
        bq_faults = 0U;

        (void)xQueuePeek(mailboxes[MB_PROT_ADC].handle, &adc_faults, 0U);
        (void)xQueuePeek(mailboxes[MB_PROT_BQ].handle, &bq_faults, 0U);

        supervisor_step((bits & HB_ALL) == HB_ALL, adc_faults | bq_faults, (bms_time_ms_t)last_wake);
    }
}

void system_send_command(sm_command_t command)
{
    if (command_queue != NULL)
    {
        (void)xQueueSend(command_queue, &command, 0U);
        (void)xTaskNotifyGive(tasks[TASK_STATE].handle);
    }
}

static void adc_isr(void)
{
    BaseType_t woken = pdFALSE;

    if (tasks[TASK_PROTFAST].handle == NULL)
    {
        return;
    }

    vTaskNotifyGiveFromISR(tasks[TASK_PROTFAST].handle, &woken);
    portYIELD_FROM_ISR(woken);
}

static void fault_isr(void)
{
    BaseType_t woken = pdFALSE;

    if (tasks[TASK_STATE].handle == NULL)
    {
        return;
    }

    vTaskNotifyGiveFromISR(tasks[TASK_STATE].handle, &woken);
    if (tasks[TASK_COMMS].handle != NULL)
    {
        vTaskNotifyGiveFromISR(tasks[TASK_COMMS].handle, &woken);
    }
    portYIELD_FROM_ISR(woken);
}

static void can_isr(void)
{
    BaseType_t woken = pdFALSE;

    if (tasks[TASK_COMMS].handle == NULL)
    {
        return;
    }

    vTaskNotifyGiveFromISR(tasks[TASK_COMMS].handle, &woken);
    portYIELD_FROM_ISR(woken);
}

static void alert_isr(void)
{
    BaseType_t woken = pdFALSE;

    if (tasks[TASK_AFE].handle == NULL)
    {
        return;
    }

    vTaskNotifyGiveFromISR(tasks[TASK_AFE].handle, &woken);
    portYIELD_FROM_ISR(woken);
}

static void wait_ms(uint32_t ms)
{
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
    {
        vTaskDelay(pdMS_TO_TICKS(ms) + 1U);
    }
    else
    {
        HAL_Delay(ms);
    }
}

static void report_init_error(const char *name, bms_status_t status)
{
    char msg[MSG_LEN];

    if (status != BMS_OK)
    {
        (void)snprintf(msg, sizeof(msg), "%s init hata: %d\r\n", name, (int)status);
        (void)bsp_uart_write_str(msg);
    }
}

void system_start(void)
{
    bool iwdg_reset;
    bool power_reset;
    bms_status_t uart_status;
    bms_status_t adc_status;
    bms_status_t flash_status;
    bms_status_t storage_status = BMS_OK;
    bms_status_t can_status;
    bms_status_t est_status;
    bool est_saved = false;
    bool offset_cal_needed;
    size_t i;

    bsp_iwdg_read_reset_cause(&iwdg_reset, &power_reset);

    uart_status = bsp_uart_init();
    adc_status = bsp_adc_init();
    flash_status = bsp_flash_init();
    if (flash_status == BMS_OK)
    {
        storage_status = storage_init();
    }
    (void)storage_image_load(&image);
    if (image.est_len == sizeof(est_record))
    {
        (void)memcpy(est_record, image.est, sizeof(est_record));
        est_saved = true;
    }
    image.log.boot_count++;
    discharged_mah = image.log.discharged_mah;
    can_status = bsp_can_init(CAN_MSG_HOST_ID);

    measurement_init();
    protection_init(!power_reset);
    bq_protection_init();
    est_status = estimation_init(est_saved ? est_record : NULL, sizeof(est_record));
    offset_cal_needed = !estimation_offset_learned();
    statemachine_init(iwdg_reset, offset_cal_needed);

    if (uart_status == BMS_OK)
    {
        (void)bsp_uart_write_str("BMS acilis\r\n");
        if (iwdg_reset)
        {
            (void)bsp_uart_write_str("Reset nedeni: IWDG\r\n");
        }
        if (offset_cal_needed && !iwdg_reset)
        {
            (void)bsp_uart_write_str("Akim ofseti kayitli degil: 20 s kalibrasyon, FET'ler kapali\r\n");
        }
        report_init_error("adc", adc_status);
        report_init_error("flash", flash_status);
        report_init_error("storage", storage_status);
        report_init_error("can", can_status);
        report_init_error("estimation", est_status);
    }

    if (pack_cells_init() != BMS_OK)
    {
        system_halt();
    }

    for (i = 0U; i < MB_COUNT; i++)
    {
        if (rtos_mailbox_init(&mailboxes[i]) != BMS_OK)
        {
            system_halt();
        }
    }

    command_queue = xQueueCreateStatic(COMMAND_QUEUE_DEPTH, sizeof(sm_command_t),
                                       command_queue_storage, &command_queue_buf);
    if (command_queue == NULL)
    {
        system_halt();
    }

    fault_queue = xQueueCreateStatic(FAULT_QUEUE_DEPTH, sizeof(fault_event_t),
                                     fault_queue_storage, &fault_queue_buf);
    if (fault_queue == NULL)
    {
        system_halt();
    }

    for (i = 0U; i < TASK_COUNT; i++)
    {
        if (rtos_task_create(&tasks[i]) != BMS_OK)
        {
            system_halt();
        }
    }

    bsp_adc_set_callback(adc_isr);
    bsp_gpio_set_fault_callback(fault_isr);
    bsp_gpio_set_alert_callback(alert_isr);
    bsp_can_set_rx_callback(can_isr);
    bsp_gpio_set_delay_function(wait_ms);
}

void system_halt(void)
{
    __disable_irq();

    bsp_fet_off(FET_CHG);
    bsp_fet_off(FET_DSG);
    bsp_fet_off(FET_PRECHG);
    bsp_latch_reset_off();

    (void)bsp_iwdg_start();

    for (;;)
    {
    }
}
