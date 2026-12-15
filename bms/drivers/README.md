# drivers — Çip sürücüleri

Donanıma özel kod: BQ76952, ADC, GPIO, UART, PWM, flash, watchdog (CAN henüz yok). Uygulama modülleri donanıma yalnızca buradan erişir.

## bsp/

Çip katmanının altındaki ince HAL katmanı (K-04, K-08). Çip sürücüleri HAL'i görmez, yalnızca buradaki başlıkları çağırır.

- `bsp_i2c.h/.c`: bloklayan, zaman aşımlı I2C. Cihaz `bsp_i2c_dev_t` (hat, 7 bit adres, zaman aşımı); `bsp_i2c_write()`, `bsp_i2c_read()`, `bsp_i2c_read_reg()`. CRC ve tekrar deneme yoktur.
- `bsp_uart.h/.c`: yalnızca hata ayıklama UART'ı (USART1). `bsp_uart_init()`, `bsp_uart_write()`, `bsp_uart_write_str()` (bloklayan, 100 ms), `bsp_uart_read()` (tamponda ne varsa okur, veri yoksa 0); alma kesmeyle `queue_t` tamponuna. USART1 global interrupt açık olmalı. Matriste gereksinimi yoktur (geliştirme aracı, K-17).
- `bsp_gpio.h/.c`: LED ve FET çıkışları (K-16). `led_t` (`LED_HEARTBEAT` PB10, CubeMX etiketi `LED_OK`, Supervisor 1 Hz heartbeat için kullanır, K-24; `LED_FAULT` PB11, kırmızı arıza LED'i; `LED_DSG` PE2, `LED_CHG` PE3, `LED_BAL` PE4), `fet_t` (`FET_DSG` PC7 `MCU_EN`, `FET_CHG` PC8, `FET_PRECHG` PC9). `bsp_led_on/off/toggle()`, `bsp_fet_on/off()`, `bsp_fet_is_on()` (pin durumu). Çıkışlar aktif-yüksek; geçersiz enum değerinde hiçbir şey yapılmaz (`bsp_fet_is_on` → `false`). Başlık HAL tipi ve `board.h` içermez; enum → port/pin tablosu `bsp_gpio.c`'de, pinler `board.h`'de. `pin_t` (`PIN_L2_FAULT` PC6, `PIN_BQ_ALERT` PC11), `bsp_pin_read()` (ham seviye: HIGH 1U, LOW 0U, geçersiz enum 0U; aktif seviye çevirisi yoktur, polariteyi okuyan bilir: PC6 1 = mandal tetiklendi, PC11 0 = BQ alarmı). `bsp_gpio_set_fault_callback(cb)`: PC6 yükselen kenarında EXTI kesmesinde çağrılır, NULL kaldırır; yalnız bildirim, FET'e dokunulmaz (CubeMX'te EXTI line[9:5] kesmesi açık, öncelik 5 olmalı). BQ reset darbesi ve PC11 kesmesi için kod yoktur; PC10 `MCU_LATCH_RST` için kod yazılmaz (AS-10). Gereksinimler: REQ-SYS-017.
- `bsp_adc.h/.c`: ham ADC verisi (K-18); ortalama, VDDA düzeltmesi ve mA/mV hesabı driver'da değil `app/measurement`'tadır. `adc_raw_t` (`pack`, `current`, `vrefint` ham 12 bit; `seq` her taramada +1; `time_ms`), `bsp_adc_init()` (ikinci çağrı `BMS_ERR_STATE`), `bsp_adc_read_raw()` (son örnek; NULL `BMS_ERR_PARAM`, henüz örnek yok ya da init yok `BMS_ERR_STATE`, 10 ms'den eski `BMS_ERR_TIMEOUT`; hatada çıkışa yazılmaz), `bsp_adc_vdda_mv(vrefint)` (fabrika kalibrasyonundan; 0 girişte 0), `bsp_adc_set_callback(cb)` (her taramadan sonra DMA kesmesinde çağrılır; NULL kaldırır; BSP FreeRTOS görmez). TIM7 tetiklemeli 1 ms tarama, dairesel DMA; okuma kesmeleri kısa süre kapatıp tutarlı kopyalar. Ölçek sabitleri `board.h`'de (`ADC_CURRENT_MA_PER_PIN_MV`, `ADC_PACK_SCALE_NUM/DEN`) measurement içindir. Analog watchdog ve sıfır noktası kalibrasyonu yoktur. REQ-SW-003, REQ-SW-005, REQ-SW-010, REQ-SW-012, REQ-SW-014, REQ-SW-019 (ortalamasız örnek, 1 ms); REQ-PRT-012 (bayat veri tespiti).
- `bsp_pwm.h/.c`: Share Bus balans saati (K-19), TIM1 CH1 / PA8. `bsp_pwm_on()`, `bsp_pwm_off()` (açıkken `on`, kapalıyken `off` `BMS_OK`; durum HAL kanal durumundan okunur), `bsp_pwm_is_on()`. Frekans (200 kHz) ve doluluk (%40) CubeMX'te sabit, ayar fonksiyonu yoktur. `bsp_pwm_on` ilk satırda `__HAL_DBGMCU_FREEZE_TIM1()` çağırır. ΔV histerezisi, NTC ve hücre gerilimi koşulları uygulama katmanındadır. Gereksinimler: REQ-HW-007, REQ-HW-013.
- `bsp_iwdg.h/.c`: bağımsız watchdog (K-21), süre CubeMX'te sabit (~500 ms, LSI). `bsp_iwdg_start()` (ilk satırda `__HAL_DBGMCU_FREEZE_IWDG()`, sonra `started = true`, sonra `MX_IWDG_Init()`; ikinci çağrı `BMS_ERR_STATE`; başlatma bir kez denenir, `MX_IWDG_Init` içinden hata yoluyla yeniden çağrılırsa da `BMS_ERR_STATE` döner çünkü IWDG `HAL_IWDG_Init`'in ilk adımında başlamıştır; durdurulamaz), `bsp_iwdg_feed()` (başlamadan `BMS_ERR_STATE`), `bsp_iwdg_caused_reset()` (IWDGRST bayrağını okur, bütün reset bayraklarını temizler; açılışta bir kez). Kimin ve ne zaman besleyeceği Supervisor task'ının işidir. Gereksinimler: REQ-SW-016, REQ-SW-023, REQ-SW-020.
- `bsp_flash.h/.c`: iç flash bank 2 ham erişimi (K-22), `BSP_FLASH_BASE` 0x08040000, 128 x 2 KB sayfa; adresler offset'tir. `bsp_flash_init()` (FLASH_OPTR DBANK kontrolü, option byte yazmaz; kapalıysa `BMS_ERR_STATE` ve diğer fonksiyonlar da `BMS_ERR_STATE`), `bsp_flash_erase(page)` (alan dışı `BMS_ERR_PARAM`), `bsp_flash_write()` (offset ve len 8'in katı, double word'ler, silinmiş alana; ilk hatada durur), `bsp_flash_read()` (okuma sırasında ECC çift hata olursa `BMS_ERR_CRC`), `bsp_flash_nmi()` (NMI_Handler'dan; ECCD'yi temizler, `true` döner). Kayıt biçimi ve CRC `app/storage`'ın işidir; kilit yok, yalnızca Storage task'ı kullanır. Linker script'te `FLASH LENGTH = 256K` (kod bank 2'ye taşamaz). Gereksinimler: REQ-COM-005, REQ-SW-016, REQ-SW-021.
- SPI/FRAM K-13 ile kaldırıldı, kod arsiv/2026-12-01_port_spi'de.
- `board.h`: mantıksal hat -> HAL tutamacı (`BSP_I2C_AFE` -> `hi2c1`).

Karşılanan gereksinimler: REQ-SW-003, REQ-SW-010, REQ-SW-017.

## bq76952/

BQ76952 AFE çip sürücüsü (K-10). Yalnızca `bsp_i2c` üzerinden haberleşir, HAL'i görmez.

- `bq76952_regs.h`: kullanılan direct command, subcommand ve veri belleği adresleri (SLUUBY2B).
- `bq76952.h/.c`: `bq76952_dev_t` (I2C cihazı + `crc_on`). I2C CRC-8 çerçeveleme; çekirdek `cmd_read/cmd_write`,
  `subcmd`, `subcmd_read/subcmd_write` (0x3E/0x40/0x60/0x61 checksum); `bq76952_init()` (CRC kipi yalnızca
  Battery Status'u CRC'li okuyarak algılanır, CONFIG_UPDATE içinde Comm Type = 0x12 ve DA Configuration:
  10 mA / 10 mV, gerekirse SWAP_COMM_MODE); ölçüm: hücre (tek giriş ya da `read_all_cells_mv`: 16 giriş tek seferde
  okunur, çağıranın verdiği giriş listesi 1..16 seçilir), stack/PACK/LD gerilimi (mV), CC2 akımı (mA, şarj +),
  iç ve TS1-3 sıcaklığı (0,1 °C). Akım grubu: `read_current_avg_ma` (CC3 ortalama akımı, DASTATUS5, mA),
  `read_passed_charge` (biriken yük, DASTATUS6 tam kısmı, mAh, 10 mAh çözünürlük; süre s),
  `reset_passed_charge` (RESET_PASSQ).
- Kart ayarları (K-14): `bq76952_init` CONFIG_UPDATE içinde sırayla Vcell Mode (0x807F, hücre 1-7 -> VC1-7, hücre 8 -> VC16),
  FET Options, Chg Pump Control, REG12 Config (hepsi 0x00), ALERT Pin Config (0x82), TS1-3 Config (0x07), CC Gain ve
  Capacity Gain (float, `BOARD_AFE_SHUNT_UOHM`'dan: 0,5 mΩ -> 14,9536 ve ~4 460 084,9), Default Alarm Mask (0xE000:
  SSBC, SSA, PF) yazar; Alarm Enable (0x66) yazılmaz, EXIT_CFGUPDATE'te maskeden yüklenir. Hata yolunda EXIT yoktur.
  Init sonunda Alarm Status temizlenir. CC Gain kartta kalibrasyonla doğrulanacak.
- Alarm grubu: `read_alarm_status`, `clear_alarm` (1 yazılan bit temizlenir), `read_safety` (Safety Alert/Status A-C,
  0x02-0x07, `bq76952_safety_t`), `read_pf` (PF Alert/Status A-D, 0x0A-0x11, `bq76952_pf_t`). Bit maskeleri `bq76952_regs.h`'de.
- BQ koruma eşikleri, OTP, DFETOFF/CFETOFF yazılmaz.

Karşılanan gereksinimler: REQ-SW-003, REQ-SW-005, REQ-SW-010, REQ-SYS-003 (Katman 1 AFE ölçümü); REQ-PRT-005,
REQ-PRT-006, REQ-PRT-007, REQ-PRT-012 (BQ yedek alarm okuma, K-14).
