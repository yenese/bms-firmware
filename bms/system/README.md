# system — Sistem

Açılış sırası, görevlerin oluşturulması, kesmeler. `system.h`: `system_start()` (main'de, zamanlayıcıdan önce),
`system_halt()`. Başlık FreeRTOS tipi içermez.

## rtos_obj

`rtos_obj.h/.c`: `rtos_task_t` (görev) ve `rtos_mailbox_t` (tek elemanlı kuyruk) yapıları ile yalnızca
`rtos_task_create()` ve `rtos_mailbox_init()`. Nesneleri oluşturur; başka işlev yoktur. `tasks[]` ve `mailboxes[]`
dizileri `task_id_t` / `mailbox_id_t` enum indisleriyle tutulur. Çalışma anı çağrıları (`xQueueOverwrite`,
`xTaskNotify`, `vTaskNotifyGiveFromISR`) handle üzerinden doğrudan FreeRTOS'a yapılır. `rtos_obj.h` yalnızca
`system/` içinde kullanılır.

## Görevler

`rtos_task_create()` (`xTaskCreateStatic`) ile, `tasks[]` dizisinden (`rtos_task_t`: ad, fonksiyon, öncelik, yığın, statik yığın/TCB, handle).
Öncelik doğrudan FreeRTOS numarasıdır. Yığın boyutları tahmindir; `uxTaskGetStackHighWaterMark` ile ölçülecek.

| Görev | Öncelik | Yığın (word) | Uyanma |
|---|---|---|---|
| ProtFast | 6 | 256 | ADC bildirimi, 5 ms zaman aşımı |
| StateMachine | 5 | 256 | 10 ms |
| Afe | 4 | 512 | 63 ms |
| Estimation | 3 | 512 | 100 ms |
| Comms | 2 | 256 | 100 ms |
| Storage | 1 | 256 | 100 ms |
| Supervisor | 1 | 256 | 100 ms |

Her görevin ayrı fonksiyonu var; uygulama modülleri geldikçe `xxx_step()` çağrılır. Şimdilik yalnızca
ProtFast ve Afe `measurement` çağırır, diğer gövdeler boştur.

## Ölçüm kuyrukları

İki tek elemanlı statik kuyruk (`rtos_mailbox_init()`, `xQueueCreateStatic`, eleman sayısı 1): `mailboxes[MB_ADC]`
(`meas_adc_t`) ve `mailboxes[MB_BQ]` (`meas_bq_t`). Oluşturma `system_start()` içinde, driver init'lerinden sonra ve görevlerden önce;
NULL dönerse `system_halt()`. `measurement_init()` driver init'leriyle birlikte, FreeRTOS öncesi çağrılır.

- ProtFast: ADC bildirimi geldiyse `measurement_adc_step()`, sonucu `xQueueOverwrite`, sonra heartbeat. Zaman
  aşımı turunda ölçüm yapılmaz.
- Afe: `vTaskDelayUntil` sonrası `measurement_bq_step()`, `time_ms = HAL_GetTick()`, `xQueueOverwrite`, sonra
  heartbeat. BQ arızası heartbeat'i engellemez.
- Tüketen modül henüz olmadığı için `xQueuePeek` yok.

## Heartbeat ve IWDG

ProtFast, Afe, StateMachine her tur sonunda Supervisor'a kendi bitini gönderir (`xTaskNotify`, `eSetBits`).
ProtFast, ADC bildirimi zaman aşımına uğradıysa (5 ms, tarama gelmedi) bit göndermez. Supervisor ilk iş
`bsp_iwdg_start()` çağırır (başarısızsa `system_halt()`), sonra 100 ms'de bir bitleri beklemesiz okuyup
temizler; üç bit de varsa `bsp_iwdg_feed()`, yoksa beslemez ve IWDG resetler. Besleme yapılan her 5. turda
(500 ms) heartbeat LED'i (`LED_HEARTBEAT`, PB10, CubeMX etiketi `LED_OK`) `bsp_led_toggle()` ile değişir: 1 Hz.
Besleme yapılmayan turda LED'e dokunulmaz; görev takılırsa LED durur.

## ADC kesme köprüsü

`bsp_adc_set_callback()` ile kaydedilen `adc_isr`, her ADC taramasından sonra DMA kesmesinde ProtFast'a
`vTaskNotifyGiveFromISR` gönderir. Kesme önceliği 5 (`configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`).

## Açılış sırası

1. `bsp_iwdg_caused_reset()`
2. `bsp_uart_init()`, `bsp_adc_init()`, `bsp_flash_init()` (hata olsa da devam), `measurement_init()`; BQ76952
   init `measurement_bq_step()` içinde, Afe görevinin ilk turunda
3. UART'a açılış satırı, IWDG reset nedeni, başarısız init'ler (ad + `bms_status_t` sayısı)
4. İki ölçüm kuyruğunun oluşturulması
5. Yedi görevin oluşturulması
6. `bsp_adc_set_callback(adc_isr)`
7. Zamanlayıcıyı CubeMX'in `osKernelStart()`'ı başlatır

Bütün UART ve driver init işleri ilk FreeRTOS çağrısından önce yapılır.

## Hata yolları

- Driver init hatası: UART'a yazılır, açılış sürer. ADC çalışmazsa ProtFast heartbeat vermez, IWDG resetler.
- `xTaskCreateStatic` NULL dönerse, yığın taşması kancası (`vApplicationStackOverflowHook`) ya da IWDG
  başlatılamazsa `system_halt()`: kesmeler kapanır, IWDG başlatılır, sonsuz döngü, reset.
- CubeMX'in `Error_Handler()` fonksiyonu da `system_halt()` çağırır. `HAL_IWDG_Init` IWDG'yi ilk adımında
  başlattığı için kesmeler kapalıyken tick ilerlemese de reset gelir.

İlgili gereksinimler: REQ-SW-001, REQ-SW-016, REQ-SW-019, REQ-SW-023.
