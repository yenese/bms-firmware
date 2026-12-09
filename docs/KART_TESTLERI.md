# Kart gelince test edilecekler

Kart olmadan yazılan kodda belgeden doğrulanamayan, belgede çelişkili olan ya da ancak donanımda ölçülebilen noktalar.
Ertelenen tasarım kararları burada değil, `SONRA_BAKILACAK_KARARLAR.md`'de.
Her madde: ne bilinmiyor, nasıl bakılır, sonuca göre kodda ne değişir.
Sonucu "Sonuç" sütununa tarihle yaz.

## BQ76952 (`drivers/bq76952/`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 1 | **CRC'ye ne zaman geçiyor?** EXIT_CFGUPDATE'te mi, SWAP_COMM_MODE ile mi? | TRM çelişkili: s. 73 "CONFIG_UPDATE'ten çıkınca", s. 138 "reset'te ya da SWAP_COMM_MODE ile" | `bq76952_init` içinde `wait_crc_mode`'un ilk çağrısının sonucuna bak (breakpoint). Başarılıysa EXIT ile geçiyor; başarısızsa SWAP yolu çalıştı. | Kullanılmayan yolu sil, init'i sadeleştir. K-10'u güncelle. | |
| 2 | **CRC'ye geçiş kaç denemede oluyor?** | Geçiş süresi belgede yok | `wait_crc_mode` ve `wait_cfgupdate` döngülerinde kaçıncı denemede çıktığını say | 50 deneme sınırını gerçek değere göre ayarla (pay bırakarak) | |
| 3 | **DEVICE_NUMBER = 0x7695 mi?** | Değer TRM'de ve datasheet'te yok, genel bilgi | `bq76952_read_device_number` ile oku | Farklıysa `BQ76952_DEVICE_NUMBER_ID`'yi düzelt | |
| 4 | **Çip açılışta FULLACCESS modunda mı?** | CONFIG_UPDATE yalnızca FULLACCESS'te çalışır (TRM s. 71); açılış modu belgede açıkça yazmıyor | SET_CFGUPDATE sonrası Battery Status[CFGUPDATE] = 1 oluyor mu; Battery Status[SEC1:SEC0] = [0,1] mi | Değilse init'e erişim anahtarı adımı eklenmeli (ayrı karar) | |
| 5 | **Veri belleğine yazdıktan sonra beklemek gerekiyor mu?** | TRM'de süre yok; TI örnek kodu ~2 ms bekliyor, bizim kodumuz beklemiyor | Init'ten sonra Comm Type (0x9239) ve DA Configuration'ı (0x9303) geri oku: 0x12 ve beklenen değer mi? | Yazma kayboluyorsa `subcmd_write` sonrasına bekleme ekle | |
| 6 | **CRC hesabı doğru mu?** | TRM'de CRC-8 için sayısal örnek yok | Lojik analizörle bir okuma ve bir yazma çerçevesine bak; CRC'li okumalar `BMS_ERR_CRC` vermeden geçiyor mu | Hata varsa `crc8` ve çerçeve düzenini düzelt | |
| 7 | **CRC'li çipten CRC'siz 1 bayt okuma doğru veriyor mu?** | Init'te Battery Status bu şekilde okunuyor; belgede açıkça yazmıyor | EXIT sonrası `wait_cfgupdate` doğru sonuç veriyor mu | Vermiyorsa bekleme yöntemini değiştir | |
| 8 | **Akımın işareti:** şarj + mı? | SRP/SRN bağlantı yönüne bağlı (TRM §4.3 s. 20) | Bilinen yönde akım geçir, `read_current_ma` işaretine bak | Ters ise donanım düzeltilir ya da işaret driver'da çevrilir (karar) | |
| 9 | **Hücre giriş listesi doğru mu?** | Hangi 8 girişin kullanılacağı donanım ekibinde (1, 2, 16 zorunlu) | `read_all_cells_mv` ile 8 hücreyi oku; değerler makul mü; toplamları ≈ `read_stack_mv` mi | `board.h`'deki listeyi düzelt | |
| 10 | **MCU reset, BQ açık kalıyor** (BQ zaten CRC modunda) | Kart olmadan denenemedi | Init bittikten sonra MCU'yu resetle, init tekrar başarılı mı | Başarısızsa `detect_mode` akışını düzelt | |
| 11 | **MCU, CONFIG_UPDATE içindeyken resetleniyor** | Kart olmadan denenemedi | SET_CFGUPDATE'ten sonra breakpoint'te resetle; sonraki init takılı modu temizliyor mu | Temizlemiyorsa init'in 2. adımını düzelt | |
| 12 | **Passed charge açılışta sıfırlanıyor mu?** | Belgede açılış davranışı yazmıyor | Açılışta `read_passed_charge` oku | Sıfırlanmıyorsa init'e `reset_passed_charge` eklenmesi düşünülür | |
| 13 | **Passed charge kesir ölçeği** (isteğe bağlı) | Bayt 4–7'nin ölçeği belgede yok (muhtemelen 1/2³²) | Bilinen akımla bir süre biriktir, tam ve kesir kısımlarını karşılaştır | Ölçek bulunursa çözünürlük 10 mAh'ten iyileştirilebilir | |
| 14 | **CC3 ortalaması ne sıklıkla güncelleniyor?** | Belgede yok; ~240 ms türetildi (80 örnek × 3 ms) | `read_current_avg_ma` değerinin değişme aralığını ölç | Afe periyodu seçilirken hesaba kat | |
| 15 | **Sıcaklıklar:** INT ve TS1 makul mü, TS2/TS3 ne okuyor? | TS2/TS3 fabrika ayarında kapalı (TRM §13.3.2.13–14) | `read_temp` ile dördünü de oku | TS pin ayarı kararı (AS-04) | |
| 16 | **PACK ve LD anlamlı değer veriyor mu?** | Pinlerin bağlantısı donanıma bağlı | FET açıkken PACK ≈ stack mı | Kullanılmıyorsa app'te okunmaz | |
| 18 | **Akım kalibrasyonu: CC Gain 7,4768 mı 7,5684 mı?** | TRM iki farklı sabit veriyor (%1,2 fark); şönt toleransı ±%1 | Bilinen akımla (ör. 10 A, multimetre) `read_current_ma` karşılaştır; şartname kabul: ±%2 | Gerekirse CC Gain ölçümle düzeltilir | |
| 19 | **ALERT 0x82 ile çalışıyor mu?** (REG1 kapalıyken) | REG1 gerektirmediği çıkarım, belgede açık değil | Bir alarm tetikle, PC11 düşüyor mu | Düşmüyorsa ALERT ayarı ya da pull-up gözden geçirilir | |
| 20 | **Init sonrası ayarlar yerinde mi?** | Yazmalar kart olmadan denenmedi | Vcell Mode, FET Options, TS Config, CC Gain, Default Alarm Mask, ALERT Pin Config geri okunur | Farklıysa yazma sırası / bekleme kontrol edilir | |

## İç flash (`drivers/bsp/bsp_flash`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 17 | **Flash iki bank modunda mı?** (DBANK option bit) | Varsayılan değer genel bilgiden; K-13 kayıtları bank 2'ye yazıyor | STM32CubeProgrammer > Option Bytes > DBANK = 1 mi | Değilse option bit ayarlanır ya da kayıt alanı yeniden planlanır | |
| 21 | **CubeIDE ile yeniden yükleme bank 2'yi siliyor mu?** | Linker 256K ile sınırlı ama programlayıcının silme davranışı denenmedi | Bank 2'ye bilinen bir kayıt yaz, programı yeniden yükle, kaydı oku | Siliyorsa CubeIDE'de "erase sectors" ayarı / ayrı bölge seçilir | |
| 22 | **ECC/NMI yöntemi çalışıyor mu?** (yarım yazma) | Yöntem genel bilgiden, belgeden okunmadı | Yazma sırasında gücü kes (ya da reset), sonra o adresi `bsp_flash_read` ile oku: `BMS_ERR_CRC` dönüyor ve kart resetlenmiyor mu | Çalışmazsa bozuk kayıt her açılışta NMI → reset döngüsü yapar; okuma yöntemi değişir | |

## ADC (`drivers/bsp/bsp_adc`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 23 | **ADC 1 ms'de tetikleniyor mu?** | TIM7 TRGO + DMA zinciri kart olmadan denenmedi | 1 s içinde `seq` ≈ 1000 artıyor mu; `bsp_adc_read_raw` `BMS_ERR_TIMEOUT` vermiyor mu | Artmıyorsa TIM7/ADC/DMA ayarları kontrol edilir | |
| 24 | **Akımın sıfır noktası (INA241 offset)** | Kart ve şönt toleransına bağlı | Akım yokken `current` ham değerini birkaç saniye kaydet | Offset sabit mi, açılışta mı ölçülecek → measurement kalibrasyon kararı | |
| 25 | **Paket gerilimi ve akım ölçeği** | `board.h` ölçek sabitleri şemadan hesaplandı | Multimetre/akım kaynağıyla karşılaştır | `ADC_PACK_SCALE_*`, `ADC_CURRENT_MA_PER_PIN_MV` düzeltilir | |
| 38 | **Akım yolu nerede doyuyor?** | Pin tam skalası ~577 A ediyor ama INA çıkışı beslemesine bağlı olarak daha erken doyar | Akım kaynağıyla (ya da INA girişine gerilim vererek) akımı artır, ADC ham değerinin artmayı bıraktığı noktayı bul | Anlık aşırı akım eşiği (100 A, K-26) doyma noktasının altında kalmalı; değilse eşik ya da ölçek değişir | |
| 39 | **Katman 2 eşiği yazılım açıkken nasıl ölçülür?** | Yazılım 100 A'de 1 ms'de keser, Katman 2 102,4 A'de; akım yavaşça artırılırsa önce yazılım keser, Katman 2'nin eşiği görülmez. Toleranslar yüzünden 100–105 A'de hangisinin önce keseceği de belli değil | Katman 2 eşiğini 1 ms'den kısa akım darbeleriyle ölç (yazılım iki örnek göremez) ya da yalnızca bu test için anlık aşırı akımı kapatan test sürümü kullan; ayrıca ADC'nin okuduğu akımı referans ölçümle karşılaştır | Katman 2 gerçek eşiği 100 A'e çok yakın ya da altındaysa yazılım eşiği ve K-26 tolerans notu yeniden konuşulur | |

## Dengeleme PWM (`drivers/bsp/bsp_pwm`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 26 | **Debug durdurmada PA8 LOW kalıyor mu?** | `DBGMCU_FREEZE_TIM1` ile gelişmiş timer çıkışının davranışı RM0440'tan doğrulanmadı | PWM açıkken breakpoint'te dur, PA8'i osiloskopla izle | HIGH kalıyorsa MOE/OSSI ayarı ya da breakpoint öncesi `bsp_pwm_off` | |
| 27 | **200 kHz / %40 doğru mu?** | 16 MHz'de PSC 0 / ARR 79 / Pulse 32 hesaptan | Osiloskopla frekans ve doluluk | Değerler düzeltilir (saat değişince yeniden) | |

## Watchdog ve sistem (`drivers/bsp/bsp_iwdg`, `system/`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 28 | **Açılış mesajları** | Kart olmadan denenmedi | UART (115200 8N1) `BMS acilis` geliyor mu; init hatası satırı var mı | Hata varsa ilgili driver incelenir | |
| 29 | **Heartbeat LED 1 Hz** | Kart olmadan denenmedi | Açılıştan ~0,5 s sonra PB10 LED'i 1 Hz yanıp sönüyor mu | Sönmüyorsa Supervisor/heartbeat bitleri incelenir | |
| 30 | **Görev takılınca IWDG reset** | Kart olmadan denenmedi | TIM7'yi durdur (ADC kesilir, ProtFast uyanmaz): LED duruyor, ~0,5 s sonra reset, sonraki açılışta `Reset nedeni: IWDG` | Reset gelmiyorsa heartbeat mantığı yanlış | |
| 31 | **IWDG süresi gerçekte kaç ms?** | LSI toleranslı; ~500 ms hesaptan | #30'da besleme kesildiği andan reset'e kadar geçen süreyi ölç (GPIO + osiloskop) | Supervisor 100 ms payı yetmezse süre/periyot ayarlanır | |
| 32 | **Debug durdurmada IWDG donuyor mu?** | `__HAL_DBGMCU_FREEZE_IWDG` kart olmadan denenmedi | Breakpoint'te 1 s bekle, devam et: reset gelmemeli | Geliyorsa debug ayarı kontrol edilir | |
| 33 | **Yığın kullanımı** | 256/512 word tahmin | Her görev için `uxTaskGetStackHighWaterMark` (ör. Supervisor'dan UART'a) | Yığınlar ölçüm + pay ile küçültülür | |
| 34 | **16 MHz'de işlemci payı** | ProtFast 1 ms'de ne kadar sürecek bilinmiyor | ProtFast başında/sonunda bir GPIO aç/kapa, osiloskopla süre ve boşta kalma oranı | Yetmezse 170 MHz'e geçiş öne alınır | |
| 35 | **Yığın taşması ve `Error_Handler` reset veriyor mu?** | `system_halt` yolu kart olmadan denenmedi | Test sürümünde bir görevde büyük yerel dizi ile taşma tetikle; ayrıca `Error_Handler()`'ı bilerek çağır | İkisinde de ~0,5 s içinde reset gelmeli | |
| 36 | **Reset ve halt sırasında FET pinleri** | DSG/PRECHG yolunda reset pull-down'u şemada doğrulanmadı | MCU reset'te tutulurken ve `system_halt` sırasında PC7/PC8/PC9 ve gate gerilimlerini ölç | `SONRA_BAKILACAK_KARARLAR.md` #1 kararına girdi | |
| 37 | **BQ init ve Afe turu ne kadar sürüyor?** | `bq76952_init` CONFIG_UPDATE + polling bekleme döngüleri; I²C süresi kart olmadan bilinmiyor | Afe turunun başında/sonunda GPIO aç/kapa (osiloskop); ayrıca BQ bağlı değilken ve SDA LOW'a çekiliyken bir tur kaç ms sürüyor, kart reset oluyor mu | 63 ms'yi ve ~400 ms besleme payını aşıyorsa init denemesi seyrekleştirilir / I²C kurtarma eklenir (SONRA_BAKILACAK #22) | |
