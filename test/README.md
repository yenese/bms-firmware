# SIL testleri

Gerçek kaynak dosyaları (`bms/`) bilgisayarda gcc ile derlenip sınanır; donanımın yerine sahte HAL, sahte BSP,
sahte BQ76952 ve sahte FreeRTOS konur. Üretim koduna dokunulmaz. Ek test kütüphanesi yoktur (K-35).

## Çalıştırma

Gerekli: MSYS2 ucrt64 gcc (`C:\msys64\ucrt64\bin\gcc.exe`; başka derleyici için `CC=...`). Git Bash'ten:

```bash
./run_tests.sh                  # derleme denetimi + bütün süitler + TEST_RAPORU.md
./run_tests.sh common           # yalnız bu süit (rapor değişmez)
./run_tests.sh --list           # ID | açıklama | gereksinim
./run_tests.sh --check          # yalnız üretim kaynaklarının -Werror derlemesi
```

`mingw32-make test | list | check | clean` aynı işi yapar. Derlenen her süit ayrı bir programdır:
`build/<süit>/<süit>.exe [--list] [--md] [--md-file <yol>] [--run <ID>]`. Çıkış kodu kalan test varsa 1'dir.

## Katmanlar

| Sıra | Süit adı öneki | Ne sınanır | Donanımın yerine |
|---|---|---|---|
| 1 | `common` | `bms/common` | gerekmez |
| 2 | `bsp...` | `bms/drivers/bsp` | `fakes/hal` |
| 3 | `drv...` | `bms/drivers/bq76952` | `fakes/bsp` + `fakes/bq76952` |
| 4 | `app...` | `bms/app/*` | `fakes/bsp` |
| 5 | `sys...` | `pack_cells.c`, `rtos_obj.c` | `fakes/freertos` + `fakes/hal` |

`bms/system/system.c` (görevler, zamanlama) kapsam dışıdır.

## Test kimliği

`T-<KATMAN>-<MODÜL>-<NNN>`; NNN üç hane, modül içinde sıralı. Aynı kimlik iki kez kullanılırsa süit çalışmaz.

| KATMAN | MODÜL |
|---|---|
| `COM` | `TMR` (sw_timer), `BYQ` (byte_queue) |
| `BSP` | `GPIO`, `ADC`, `CAN`, `FLASH`, `I2C`, `IWDG`, `PWM`, `UART` |
| `DRV` | `BQ` (bq76952), `BQPROT` (bq76952_prot) |
| `APP` | `MEAS`, `PROT`, `BQPROT`, `SM`, `BAL`, `EST`, `CAN`, `CLI`, `STOR`, `SUP`, `LED` |
| `SYS` | `CELLS` (pack_cells), `RTOS` (rtos_obj) |

Her testin üç bilgisi vardır: kimlik, bir cümlelik açıklama (hangi durum, ne beklenir) ve bağlı olduğu
gereksinim/karar (`REQ-xxx`, `K-xx`). Hiçbirine bağlanmıyorsa `altyapı` yazılır. Yalnız kartta doğrulanabilen
kısmı olan testlerde `docs/KART_TESTLERI.md` numarası da yazılır (ör. `K-10, KART_TESTLERI 1`).

## Yeni süit ve test ekleme

1. `suites/<ad>/` aç. Betik `suites/*/` tarar; başka hiçbir listeyi güncellemek gerekmez.
2. `suite.txt` yaz. Her satır bir kaynak (proje köküne göre yol) ya da bir grup:

   | Satır | Eklenen |
   |---|---|
   | `@hal` | `fakes/hal/fake_hal.c` |
   | `@bsp` | `fakes/bsp/*.c` |
   | `@bq` | `fakes/bq76952/*.c` (`@bsp` ile birlikte) |
   | `@freertos` | `fakes/freertos/*.c` |
   | `cflags: -DX=1` | yalnız bu süite ek derleyici bayrağı |

   `bq76952.c`'yi derleyen her süit (sürücü, ölçüm) `@hal` da ister: `board.h`'deki `&hi2c1` tutamacı orada tanımlıdır.
   Gerçek bir BSP kaynağı ile `@bsp` aynı süitte listelenemez (aynı fonksiyonlar iki kez tanımlanır); BSP süiti
   sınadığı gerçek dosyaları ve `@hal`'i listeler. `byte_queue.c` isteyen `bsp_uart.c` için onu da ekleyin.
   Aynı anda birden çok kişi/ajan çalışıyorsa herkes yalnız kendi süitini çalıştırır; `build/<süit>/` ayrıdır.

3. Klasördeki bütün `*.c` dosyaları kendiliğinden derlenir (testler ve yerel stub'lar). Klasör include yolundadır.

Başka bir app modülünü stub'lamak için o modülün `.c` dosyasını listelemeyin, fonksiyonlarını süit klasöründe
tanımlayın (ör. `stub_storage.c`). Modülün statik değişkenine ya da fonksiyonuna erişmek gerekirse test dosyasında
`#include "bms/app/.../modul.c"` yapın ve `suite.txt`'ye yazmayın.

```c
#include "bms_test.h"
#include "bsp_gpio.h"
#include "fake_bsp.h"
#include "statemachine.h"

BMS_TEST_SETUP()
{
    /* fake'ler bu noktada sıfırlanmış olur; modülü burada başlat */
}

BMS_TEST(sm_001, "T-APP-SM-001", "Açılışta bütün FET'ler kapalı kalır", "REQ-xxx, K-xx")
{
    CHECK_FALSE(fake_gpio.fet[FET_DSG]);
}
```

(Örnekteki yorum yalnız anlatım içindir; test dosyalarında da yalnız dosya başı açıklaması yazılır.)

### Çerçeve kuralları

- **Her test ayrı bir süreçte koşar.** Modüllerin ve sahtelerin statik durumu her testte sıfırdandır
  (`bsp_adc_init`, `pack_cells_init` gibi "bir kez" fonksiyonları her testte yeniden çağrılabilir). Bir testten
  diğerine bilgi taşınamaz. Çöken test `[KALDI]` sayılır, 20 s'yi aşan test sonlandırılır, diğerleri sürer.
- Sıra: sahte sıfırlamaları, sonra `BMS_SUITE_SETUP()` (bütün süit; en çok bir kez yazın), sonra testin
  dosyasındaki `BMS_TEST_SETUP()`, sonra test.
- İlk başarısız kontrol testi bitirir; yardımcı fonksiyonların içinden de kullanılabilir.
- Kontroller: `CHECK`, `CHECK_TRUE`, `CHECK_FALSE`, `CHECK_EQ_INT`, `CHECK_EQ_UINT`, `CHECK_NEAR(a, b, tol)`,
  `CHECK_MEM_EQ(a, b, len)`, `CHECK_STR_EQ`, `CHECK_CONTAINS(metin, parça)`.
- Derleme `-std=gnu11 -Wall -Wextra -Werror`.
- Bir test üretim kodunda hata gösterirse kod düzeltilmez: test kalır, hata raporlanır, karar Yunus'ta.

## Sahte katmanlar

Hepsi her testten önce kendiliğinden sıfırlanır.

### `fakes/hal` (BSP süitleri)

`main.h`, `adc.h`, `fdcan.h`, ... CubeMX başlıklarının yerine geçer. Durum `fake_hal` yapısındadır
(`fake_hal.h`): her HAL çağrısının `*_status` dönüş değeri ve `*_count` sayacı.

| Konu | Testten kontrol |
|---|---|
| Zaman | `fake_hal_set_tick`, `fake_hal_advance_tick`; `HAL_Delay` tick'i ilerletir ve sayılır |
| GPIO | `fake_hal_gpio_set_input(port, pin, high)`, `fake_hal_gpio_output(port, pin)`; EXTI: `HAL_GPIO_EXTI_Callback(pin)` |
| ADC | `fake_hal_adc_complete(pack, current, vrefint)` (DMA tamamlandı), `fake_hal.vrefint_cal` |
| FDCAN | `can_tx[]`, `can_tx_free`, `can_protocol`, `can_errors`, `can_filter`; `fake_hal_can_push_rx(...)` + `HAL_FDCAN_RxFifo0Callback(&hfdcan1, ...)` |
| Flash | Gerçek adrese eşlenmiş 256 KB; `fake_hal_flash_memory()`, `flash_*_status`, `flash_program_fail_after`; ECC: `dsb_hook` içinde `fake_flash_regs.ECCR` kurup `bsp_flash_nmi()` çağırın; `fake_flash_regs.OPTR` |
| I2C | `i2c_last_op`, `i2c_address`, `i2c_mem_address`, `i2c_tx[]`, `i2c_rx[]`, `i2c_status` |
| IWDG, reset | `iwdg_init_count`, `iwdg_refresh_count`, `reset_flags`, `system_reset_count`, `system_reset_hook` |
| PWM | `pwm_start_count`, `pwm_stop_count`, `htim1.channel_state` |
| UART | `uart_tx[]`, `fake_hal_uart_receive_byte(b)`, `HAL_UART_ErrorCallback(&huart1)` |

`bsp_flash.c` 64 bit bilgisayarda `-Wint-to-pointer-cast` verdiği için süit onun yerine
`test/fakes/hal/bsp_flash_host.c` listeler (aynı kaynak, `BSP_FLASH_BASE` işaretçi genişliğinde; uyarı kapatılmaz).

### `fakes/bsp` (sürücü ve app süitleri)

`bms/drivers/bsp/*.h` içindeki bütün fonksiyonların gövdeleri; kontrol arayüzü `fake_bsp.h`. Parametre ve durum
denetimleri gerçek BSP'ninkine benzer.

| Yapı | İçerik |
|---|---|
| `fake_gpio` | `led[]` ve sayaçları; `fet[]`, `fet_on_count` / `fet_off_count` (çağrı), `fet_rise_count` / `fet_fall_count` (değişim), `fet_log[]` (değişim sırası); `pin[]` (ham seviye; açılışta L2_FAULT 0, BQ_ALERT 1); `latch_reset`, `latch_reset_pulse_count`; `bq_reset_count`; `fake_gpio_fire_fault()`, `fake_gpio_fire_alert()` |
| `fake_adc` | `fake_adc_sample(pack, current, vrefint, time_ms)` (seq artar, callback çağrılır), `fake_adc_set` (callback'siz), `read_status`, `init_status`, `vdda_mv` (3300) |
| `fake_can` | `tx[]`, `tx_count`, `fake_can_tx_count_id`, `fake_can_last_tx`, `fake_can_tx_nth`, `fake_can_clear_tx`; `fake_can_push_rx(id, dlc, veri, ms)` (yalnız init'teki kimlik); `tx_full`, `status.bus_off`, `send_status`, `recover_count` |
| `fake_flash` | `memory[]` (test başında 0xFF); `erase_count[sayfa]`, `write_calls`; `erase_status`, `write_status`, `read_status`; `write_budget_bytes` (güç kesilmesi: bu kadar bayttan sonra yazma ve silme olmaz); `read_fail_offset` / `length` (CRC hatası) |
| `fake_i2c` | bağlı hat yokken her çağrı `status` döner; `reset_count` |
| `fake_iwdg` | `started`, `feed_count`, `feed_status`, `reset_by_watchdog`, `reset_by_power_loss`, `reset_mcu_count`, `reset_mcu_hook` |
| `fake_pwm` | `on`, `on_count`, `off_count`, `start_count`, `stop_count`, `on_status`, `off_status` |
| `fake_uart` | `fake_uart_push_rx("...")`, `fake_uart_tx_text()`, `fake_uart_clear_tx()`, `write_status` |

### `fakes/bq76952` (sürücü süitleri, BQ kullanan app süitleri)

`fake_bq` sahte `bsp_i2c`'ye kendiliğinden bağlanır. Açılışta CRC kapalı, hücreler (VC1–VC7, VC16) 3300 mV,
stack/pack/LD 26400 mV, sıcaklıklar 25,0 °C.

- **Ayarlanır:** `cell_mv[16]` (indeks = giriş − 1; `fake_bq_set_board_cells` 8 hücreyi karta göre yazar),
  `stack_mv`, `pack_mv`, `ld_mv`, `current_ma`, `current_avg_ma`, `temp_dc[]`, `safety_*`, `pf[]`,
  `alarm_status`, `fet_status`, `passq_*`, `device_number`, `reg_override[reg]`.
- **Denetlenir:** `fake_bq_dm_u8/u16/f32(adres)`, `dm_log[]`, `dm_writes_outside_cfgupdate`, `subcmd_log[]`,
  `fake_bq_subcmd_seen`, `alarm_clear_count`, `crc_active`, `cfgupdate`, `chip_reset_count`, `i2c_reset_count`,
  `bad_write_crc_count`, `bad_checksum_count`.
- **Hata:** `fail_count` / `fail_after` / `stuck` (`fail_status` ile), `corrupt_read_crc_count` (yalnız CRC açıkken),
  `corrupt_checksum_count`, `corrupt_dm_address`, `no_subcmd_echo`, `subcmd_busy_reads`, `ignore_cfg_enter`,
  `ignore_cfg_exit`, `ignore_swap`, `crc_applies_on_cfg_exit`, `power_on_crc`.

| Destekler | Desteklemez |
|---|---|
| Direct: 0x02–0x07, 0x0A–0x11, 0x12, 0x14–0x33, 0x34–0x3A, 0x3E–0x61, 0x62 (1 yazınca siler), 0x64, 0x66, 0x68, 0x70–0x74, 0x7F | Diğer direct command'lar 0 okunur |
| Subcommand: 0x0001, 0x0012, 0x0075 (yalnız CC3), 0x0076 (yük, süre), 0x0082, 0x0090, 0x0092, 0x29BC | FET, güvenlik anahtarı, OTP ve diğer subcommand'lar yalnız kaydedilir |
| Veri belleği 0x9100–0x93FF okuma/yazma, checksum ve uzunluk denetimi, CRC'li/CRC'siz I2C | SEALED/UNSEALED kipleri, SPI/HDQ, koruma algoritmalarının kendisi (bayraklar testten kurulur), ölçüm zamanlaması |

Açılışta veri belleği sıfırdır (yalnız DA Configuration 0x05); diğer OTP varsayılanları taklit edilmez.

### `fakes/freertos`

`fake_rtos`: `create_fails`, `take_fails`, `take_count`, `give_count`, görev ve kuyruk oluşturma kayıtları.

## Kart testleriyle ilişki

Bu testler yazılımın mantığını sınar (AS-16'nın SIL kısmı). Zamanlama, gerçek çevre birimi ayarı, I2C/CAN
elektriği, analog ölçekleme ve BQ76952'nin gerçek davranışı burada doğrulanamaz; bunlar PIL/HIL olarak
`docs/KART_TESTLERI.md` listesindedir. Emülatör belgeden yazılmıştır: kartta farklı bir davranış görülürse
(ör. KART_TESTLERI 1, CRC'ye geçiş anı) önce emülatör gerçeğe göre düzeltilir.
