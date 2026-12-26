# system — Sistem

Açılış sırası, görevlerin oluşturulması, kesmeler. `system.h`: `system_start()` (main'de, zamanlayıcıdan önce),
`system_halt()`, `system_send_command()`. Başlık FreeRTOS tipi içermez.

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
| ProtFast | 7 | 256 | ADC bildirimi ya da 5 ms zaman aşımı (hangisi önce) |
| StateMachine | 6 | 256 | Arıza maskesi değişince, komut gelince ya da en geç 2 ms |
| Supervisor | 5 | 256 | 100 ms |
| Afe | 4 | 512 | `PC11 BQ_ALERT` düşen kenarı veya 63 ms |
| Estimation | 3 | 512 | 100 ms (`EST_PERIOD_MS`) |
| Comms | 2 | 512 | CAN çerçevesi gelince, arıza maskesi değişince ya da en geç 5 ms; CLI 100 ms |
| Storage | 1 | 256 | Estimation ya da yeni arıza uyandırınca, en geç 100 ms (`STORAGE_POLL_MS`) |

Her görevin ayrı fonksiyonu var; uygulama modülleri geldikçe `xxx_step()` çağrılır. Şimdilik ProtFast ve Afe
`measurement` ve `protection`, StateMachine `statemachine_step` çağırır, Comms beş kutuyu okuyup
`can_msg_step` ve `cli_step` (`app/comms`) çağırır, gelen komutları `system_send_command()` ile gönderir, Estimation
`estimation_step` çağırır; kaydetme zamanı gelince kaydı `est_record`'a koyup Storage'ı uyandırır, Storage kalıcı kayda (`storage_image_t`) kopyalayıp
flash'a yazar. Sıfırlama isteğini de Storage uygular: kaydı sıfırlayıp yazar, başarılıysa `bsp_iwdg_reset_mcu()` ile kartı
yeniden başlatır (`app/storage/README.md`).

## Ölçüm kuyrukları

Altı tek elemanlı statik kuyruk (`rtos_mailbox_init()`, `xQueueCreateStatic`, eleman sayısı 1): `mailboxes[MB_ADC]`
(`meas_adc_t`), `mailboxes[MB_BQ]` (`meas_bq_t`), `mailboxes[MB_PROT_ADC]` ve `mailboxes[MB_PROT_BQ]` (`prot_faults_t`),
`mailboxes[MB_EST]` (`est_out_t`), `mailboxes[MB_LOG]` (`storage_log_t`, Storage yazar, Comms CLI için okur). Oluşturma `system_start()` içinde, driver init'lerinden sonra ve görevlerden önce;
NULL dönerse `system_halt()`. `measurement_init()` driver init'leriyle birlikte, FreeRTOS öncesi çağrılır.

- ProtFast: ADC bildirimi gelse de 5 ms zaman aşımı dolsa da `measurement_adc_step()`, `MB_BQ`'yu
  `xQueuePeek` ile okur (kutu boşsa `valid = false` kalır),
  `protection_adc_step(&adc, &bq, &faults)`, ölçümü `MB_ADC`'ye, maskeyi `MB_PROT_ADC`'ye
  `xQueueOverwrite`, maske değiştiyse StateMachine'i uyandırır (`xTaskNotifyGive`), sonra heartbeat. ADC durursa ölçüm geçersiz sayılır, `time_ms` 0 ise `HAL_GetTick()` yazılır ve 100 ms (`LIM_ADC_FAULT_MS`)
  sonra ADC sensör arızası bildirilir; reset olmaz.
- Afe: `ulTaskNotifyTake` ile `PC11 BQ_ALERT` kesmesini ya da 63 ms dolmasını bekler. 63 ms dolunca
  `measurement_bq_step()`, `time_ms = HAL_GetTick()`, `protection_bq_step()`, `pack_cells_write_voltages_all()`,
  `MB_BQ` ve heartbeat işlenir; her uyanışta (PC11 dahil) `measurement_bq_alarm_step()` + `bq_protection_step()`
  çalışır. İki maskenin birleşimi `MB_PROT_BQ`'ya yazılır, değiştiyse StateMachine uyandırılır. BQ arızası heartbeat'i engellemez.
- Estimation: her 100 ms `MB_BQ`'yu `xQueuePeek` ile okur (kutu boşsa `valid = false` kalır), FET pinlerinden `fets_off`
  üretir, `estimation_step()` çağırır; sonucu `MB_EST`'e, hücre SoC/SoH'sini `pack_cells_write_est_all()` ile tabloya
  yazar, geçerli adımda BQ deşarj akımını `discharged_mah`'a ekler, sonra heartbeat. `MB_EST`'i Comms okur (`0x100`).
- Arıza kuyruğu: ProtFast ve Afe maskelerinde yeni bit görünce `ADC | BQ` maskesini ve `HAL_GetTick()`'i statik
  kuyruğa (`FAULT_QUEUE_DEPTH` = 8, doluysa atılır) yazıp Storage'ı uyandırır. Yazım kuralı `app/storage/README.md`.
- `MB_PROT_ADC` ve `MB_PROT_BQ`: tek elemanlı kuyruk, eleman `prot_faults_t`. Okuyan StateMachine, Comms ve
  Supervisor (LED'ler).

## StateMachine görevi ve komut kuyruğu

- `state_task`: `ulTaskNotifyTake(pdTRUE, 2 ms)` (`STATE_TIMEOUT_MS`). Her uyanışta `meas_adc_t`, `meas_bq_t` ve iki
  maske sıfırlanır, dört kutu `xQueuePeek` ile okunur; kutu henüz boşsa `valid = false` kalır ve hiçbir FET açılmaz.
  Komut kuyruğundan en fazla bir komut alınır (yoksa `CMD_NONE`). `sm_data_t` doldurulur (`now_ms = HAL_GetTick()`,
  `faults = ADC | BQ`, `adc_valid`, `bq_valid`, `pack_n_mv = adc.pack_n_mv`, `adc_current_ma = adc.current_ma`, `command`), `statemachine_step()`
  çağrılır, sonra heartbeat. `statemachine_step()`'in hemen ardından aynı `meas_bq_t`, `faults` ve `now_ms` ile
  `balancing_step()` (`app/balancing`) çağrılır.
- Uyandıranlar: ProtFast ve Afe (maske değişince), `system_send_command()`, PC6 yükselen kenarı (`fault_isr`,
  `bsp_gpio_set_fault_callback` ile görevlerden sonra kaydedilir); hiçbiri yoksa 2 ms zaman aşımı (PC10 darbesi
  sürerken 1 ms).
- Komut kuyruğu: statik, `COMMAND_QUEUE_DEPTH` = 4 eleman `sm_command_t` (`xQueueCreateStatic`, görevlerden önce;
  NULL → `system_halt()`). `system_send_command(cmd)` görev bağlamından çağrılır: kuyruğa yazar (doluysa komut atılır)
  ve StateMachine'i uyandırır. Her turda bir komut işlenir. Çağıran: Comms görevi (CAN `0x200` ve UART CLI).
- Bu bağlantıyla kart açılınca ilk geçerli veride FET'ler açılır (DSG ön şarjla); ilk deneme yüksüz ya da akım
  sınırlı kaynakla.

## pack_cells — hücre tablosu (K-27)

`pack_cells.h/.c`: 8 hücrenin `bms_cell_t` kaydı (`id` 0xC1–0xC8, `afe_input`, `voltage_mv`, `voltage_time_ms`,
`voltage_valid`, `soc`, `soh`), tek kopya, statik mutex ile korunur. App modülleri görmez.

- `pack_cells_init()`: açılışta, mutex'i kurar, `id` ve `afe_input`'u `board.h`'taki listelerden (`BOARD_CELL_IDS`,
  `BOARD_AFE_CELL_INPUTS`) doldurur; hata →
  `system_halt()`.
- Adlandırma: `_all` = 8 hücrenin hepsi, `_by_id` = ID'si verilen tek hücre (ID tabloda aranır, örn. 0xC5 =
  hücre 5; yoksa `BMS_ERR_PARAM`, hiçbir şey okunmaz/yazılmaz). `id` ve `afe_input` hiçbir fonksiyonla değişmez.
- `pack_cells_read_all(out)` / `pack_cells_read_by_id(id, &cell)`: kopya verir (yazdırma, CAN, kestirim için).
- `pack_cells_write_voltages_all(mv, time_ms, valid)`: Afe her tur yazar; geçersiz turda gerilimler 0 ve
  `voltage_valid = false`. 8 gerilim tek kilitte birlikte değişir, okuyan karışık tablo görmez. Okuyan bayat veriyi
  `voltage_valid` / `voltage_time_ms`'ten anlar.
- `pack_cells_write_voltage_by_id(id, mv, time_ms, valid)`: tek hücre (test, hata ayıklama).
- `pack_cells_write_est_all(soc, soh)` / `pack_cells_write_est_by_id(id, soc, soh)`: Estimation her 100 ms.
- Mutex yalnızca kopyalama süresince tutulur, alma ve bırakma aynı fonksiyonda (REQ-SW-007); bekleme en çok 2 ms
  (`PACK_CELLS_LOCK_TIMEOUT_MS`), dolarsa `BMS_ERR_TIMEOUT`. Projede kullanılan tek mutex.
- Koruma hücre gerilimlerini bu tablodan değil `MB_BQ`'dan alır.

## Heartbeat ve IWDG

ProtFast, Afe, StateMachine ve Estimation her tur sonunda Supervisor'a kendi bitini gönderir (`xTaskNotify`, `eSetBits`).
ProtFast ADC bildirimi gelmese de 5 ms sonunda bit gönderir. Supervisor görevi açılışta `supervisor_init()`
çağırır (IWDG başlatır; başarısızsa `system_halt()`), sonra her 100 ms'de bir bitleri beklemesiz okuyup
temizler (Estimation da 100 ms periyotlu, IWDG süresi ~500 ms), `MB_PROT_ADC` ve `MB_PROT_BQ`'yu `xQueuePeek` ile okur ve `supervisor_step()` (`app/supervisor`)
çağırır. IWDG besleme, 1 Hz `LED_HEARTBEAT` ve `leds_step()` `app/supervisor` içindedir.

## ADC kesme köprüsü

`bsp_adc_set_callback()` ile kaydedilen `adc_isr`, her ADC taramasından sonra DMA kesmesinde ProtFast'a
`vTaskNotifyGiveFromISR` gönderir. Kesme önceliği 5 (`configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`).

## Açılış sırası

1. `bsp_iwdg_read_reset_cause()` (IWDG ve güç açılışı/BOR bayrakları)
2. `bsp_uart_init()`, `bsp_adc_init()`, `bsp_flash_init()` (hata olsa da devam), flash hazırsa `storage_init()`, sonra `storage_image_load()` ve açılış sayacının artırılması,
   `bsp_can_init(CAN_MSG_HOST_ID)` (hatta açılışta katılır),
   `measurement_init()`,
   `protection_init(!power_reset)`, `bq_protection_init()`, `estimation_init()` (son kayıtla, yoksa kayıtsız),
   `statemachine_init(iwdg_reset, offset_cal_needed)` (watchdog resetinden sonra FET'ler ON komutu bekler; kayıtta
   öğrenilmiş akım ofseti yoksa (`estimation_offset_learned()`) normal açılışta 20 s kapalı kalır); BQ76952
   init `measurement_bq_step()` içinde, Afe görevinin ilk turunda
3. UART'a açılış satırı, IWDG reset nedeni, 20 s bekleme yapılacaksa bunu bildiren satır, başarısız init'ler (ad + `bms_status_t` sayısı)
4. `pack_cells_init()`, altı tek elemanlı kuyruğun, komut ve arıza kuyruklarının oluşturulması
5. Yedi görevin oluşturulması
6. `bsp_adc_set_callback(adc_isr)`, PC6, PC11 ve CAN kesme fonksiyonları, `bsp_gpio_set_delay_function(wait_ms)`
   (BQ yeniden başlatma darbesinde Afe görevi uyur; zamanlayıcı çalışmıyorsa `HAL_Delay`)
7. Zamanlayıcıyı CubeMX'in `osKernelStart()`'ı başlatır

Bütün UART ve driver init işleri ilk FreeRTOS çağrısından önce yapılır.

## Hata yolları

- Driver init hatası: UART'a yazılır, açılış sürer. ADC çalışmazsa ProtFast yine heartbeat verir; ADC sensör arızası
  koruma maskesinde görünür.
- `xTaskCreateStatic` NULL dönerse, yığın taşması kancası (`vApplicationStackOverflowHook`) ya da IWDG
  başlatılamazsa `system_halt()`: kesmeler kapanır, CHG/DSG/PRECHG FET'leri kapatılır, IWDG başlatılır, sonsuz döngü,
  reset.
- CubeMX'in `Error_Handler()` fonksiyonu da `system_halt()` çağırır. `HAL_IWDG_Init` IWDG'yi ilk adımında
  başlattığı için kesmeler kapalıyken tick ilerlemese de reset gelir.

İlgili gereksinimler: REQ-SW-001, REQ-SW-007, REQ-SW-016, REQ-SW-019, REQ-SW-023, REQ-SW-026, REQ-PRT-012.
