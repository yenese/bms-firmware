# system — Sistem

Açılış sırası, görevlerin oluşturulması, kesmeler. `system.h`: `system_start()` (main'de, zamanlayıcıdan önce),
`system_halt()`. Başlık FreeRTOS tipi içermez.

## Görevler

`xTaskCreateStatic` ile, tek tablodan (`task_def_t`: ad, fonksiyon, öncelik, yığın, statik yığın/TCB, handle).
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

Gövdelerde şimdilik iş yok; her görevin ayrı fonksiyonu var, uygulama modülleri gelince `xxx_step()` çağrılacak.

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
2. `bsp_uart_init()`, `bsp_adc_init()`, `bsp_flash_init()` (hata olsa da devam; BQ76952 init Afe görevinde olacak)
3. UART'a açılış satırı, IWDG reset nedeni, başarısız init'ler (ad + `bms_status_t` sayısı)
4. Yedi görevin oluşturulması
5. `bsp_adc_set_callback(adc_isr)`
6. Zamanlayıcıyı CubeMX'in `osKernelStart()`'ı başlatır

Bütün UART ve driver init işleri ilk FreeRTOS çağrısından önce yapılır.

## Hata yolları

- Driver init hatası: UART'a yazılır, açılış sürer. ADC çalışmazsa ProtFast heartbeat vermez, IWDG resetler.
- `xTaskCreateStatic` NULL dönerse, yığın taşması kancası (`vApplicationStackOverflowHook`) ya da IWDG
  başlatılamazsa `system_halt()`: kesmeler kapanır, IWDG başlatılır, sonsuz döngü, reset.
- CubeMX'in `Error_Handler()` fonksiyonu da `system_halt()` çağırır. `HAL_IWDG_Init` IWDG'yi ilk adımında
  başlattığı için kesmeler kapalıyken tick ilerlemese de reset gelir.

İlgili gereksinimler: REQ-SW-001, REQ-SW-016, REQ-SW-019, REQ-SW-023.
