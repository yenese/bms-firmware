# Kart gelince test edilecekler

Kart olmadan yazılan kodda belgeden doğrulanamayan, belgede çelişkili olan ya da ancak donanımda ölçülebilen noktalar.
Ertelenen tasarım kararları burada değil, `SONRA_BAKILACAK_KARARLAR.md`'de.
Her madde: ne bilinmiyor, nasıl bakılır, sonuca göre kodda ne değişir.
Sonucu "Sonuç" sütununa tarihle yaz. Son temizlik: 2026-12-14. Numaralar sabittir (yeni madde sona eklenir).

**Testler en sona bırakıldı** (Yunus, 2026-12-14): tüm kod bitince her durum tek tek. İlk denemeler yüksüz ya da akım
sınırlı kaynakla yapılır; kart açılınca ilk geçerli ölçümde FET'ler kendiliğinden açılır.

## Şartname kabul maddeleri (Rev 3.4 §5)

| T | Kabul kriteri (özet) | Kodda durum | Eksik | Testler | Sonuç |
|---|---|---|---|---|---|
| T1 | ST-Link ile yükleme; PA15/PB7 boşta 3,30 V; LED_OK 1 Hz; kilitlenmede 500 ms içinde reset; 8 MHz HSE → 170 MHz; PC7–PC10 açılışta 0 | BSP, IWDG, güvenli açılış var | 170 MHz/HSE (#9 listesinde) | 28–32, 55 | |
| T2 | 8 hücre ±5 mV; 10 A kalibrasyon sonrası akım ≤ ±%0,5; 3 NTC ±1,5 °C | Hücre, akım, TS1 okunuyor | TS2/TS3 okuma, PC11 kesmesi, PC12 darbesi, SoC | 3–20, 54 | |
| T3 | 26,4 V'ta PACK_N hatası ≤ ±0,2 V; 10 A yükte J4 çekilince ≤ 120 ms'de DSG/CHG kapanır | Ölçüm ve `SHUNT_OPEN` var | ADC ortalaması (karar açık) | 23–25, 43 | |
| T4 | 1000 µF yükte latch tetiklemeden açılış (< 50 ms); kısa devrede 100 ms içinde PC9 = 0; −2 °C'de CHG açılmaz | Ön şarj ve sıcaklık koruması var | — | 45, 46 | |
| T5 | PC6 tetiklenince < 1 ms'de PC7/8/9 = 0 ve LED_FAULT 5 Hz; PC10 10 ms ±1 ms darbe | Kapatma, LED, CAN 0x101 ve PC10 darbesi var | — | 48, 69, 71 | |
| T6 | PA8 200 kHz ±%0,5, %40 ±1; arıza / debug durdurma / ΔV ≤ 10 mV'de 0 V | Dengeleme var | 170 MHz'de timer değerleri | 26, 27, 49, 50 | |
| T7 | 500 kbps CAN 1 saat 0 hata; 0x200 komutları, yanlış anahtar reddi; `.dbc` | Sürücü ve mesajlar (`can_msg`) var | — | 57–62, 68–70 | |
| T8 | UART özet ve test komutları; test kanıt raporu | CLI var | `prechg`, `latch_rst`, `can_tx`, SoC; rapor | 51 | |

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
| 15 | **Sıcaklıklar:** INT ve TS1 makul mü, TS2/TS3 ne okuyor? | Init TS1–TS3'e 0x07 yazıyor; kod yalnız TS1 ve iç sıcaklığı okuyor | `read_temp` ile dördünü de oku | TS pin ayarı kararı (AS-04) | |
| 16 | **PACK ve LD anlamlı değer veriyor mu?** | Pinlerin bağlantısı donanıma bağlı | FET açıkken PACK ≈ stack mı | Kullanılmıyorsa app'te okunmaz | |
| 18 | **Akım kalibrasyonu: CC Gain 7,4768 mı 7,5684 mı?** | TRM iki farklı sabit veriyor (%1,2 fark); şönt toleransı ±%1 | Bilinen akımla (ör. 10 A, multimetre) `read_current_ma` karşılaştır; şartname T2: kalibrasyon sonrası ≤ ±%0,5 | Gerekirse CC Gain ölçümle düzeltilir | |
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
| 27 | **200 kHz / %40 doğru mu?** | 170 MHz'de PSC 0 / ARR 849 / Pulse 340 hesaptan; OSSI/OSSR = 1, PA8 Medium | Osiloskopla frekans ve doluluk; PWM dururken ve debugger'da halt edince PA8'in 0 V'ta kaldığına bak | Değerler düzeltilir | |

## Watchdog ve sistem (`drivers/bsp/bsp_iwdg`, `system/`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 28 | **Açılış mesajları** | Kart olmadan denenmedi | UART (115200 8N1) `BMS acilis` geliyor mu; init hatası satırı var mı | Hata varsa ilgili driver incelenir | |
| 29 | **Heartbeat LED 1 Hz** | Kart olmadan denenmedi | Açılıştan ~0,5 s sonra PB10 LED'i 1 Hz yanıp sönüyor mu (FET açıkken de; şartnameden sapma) | Sönmüyorsa Supervisor/heartbeat bitleri incelenir | |
| 30 | **Görev takılınca IWDG reset** | Kart olmadan denenmedi | TIM7'yi durdur (ADC kesilir, ProtFast uyanmaz): LED duruyor, ~0,5 s sonra reset, sonraki açılışta `Reset nedeni: IWDG` | Reset gelmiyorsa heartbeat mantığı yanlış | |
| 31 | **IWDG süresi gerçekte kaç ms?** | LSI toleranslı; ~500 ms hesaptan | #30'da besleme kesildiği andan reset'e kadar geçen süreyi ölç (GPIO + osiloskop) | Supervisor 100 ms payı yetmezse süre/periyot ayarlanır | |
| 32 | **Debug durdurmada IWDG donuyor mu?** | `__HAL_DBGMCU_FREEZE_IWDG` kart olmadan denenmedi | Breakpoint'te 1 s bekle, devam et: reset gelmemeli | Geliyorsa debug ayarı kontrol edilir | |
| 33 | **Yığın kullanımı** | 256/512 word tahmin | Her görev için `uxTaskGetStackHighWaterMark` (ör. Supervisor'dan UART'a) | Yığınlar ölçüm + pay ile küçültülür | |
| 34 | **170 MHz'de işlemci payı ve saat açılışı** | ProtFast 1 ms'de ne kadar sürecek bilinmiyor; 8 MHz kristal başlayacak mı | ProtFast başında/sonunda bir GPIO aç/kapa, osiloskopla süre ve boşta kalma oranı; kart açılıyor mu, UART'ta ilk mesaj geliyor mu | Kristal başlamazsa Error_Handler → reset döngüsü: şemada kristal ve yük kapasiteleri kontrol edilir | |
| 35 | **Yığın taşması ve `Error_Handler` reset veriyor mu?** | `system_halt` yolu kart olmadan denenmedi | Test sürümünde bir görevde büyük yerel dizi ile taşma tetikle; ayrıca `Error_Handler()`'ı bilerek çağır | İkisinde de ~0,5 s içinde reset gelmeli | |
| 36 | **Reset ve halt sırasında FET pinleri** | DSG/PRECHG yolunda reset pull-down'u şemada doğrulanmadı; `system_halt` artık FET'leri kapatıyor | MCU reset'te tutulurken ve `system_halt` sırasında PC7/PC8/PC9 ve gate gerilimlerini ölç | Reset'te HIGH kalan varsa donanım ekibine (`SONRA_BAKILACAK` #33) | |
| 37 | **BQ init ve Afe turu ne kadar sürüyor?** | `bq76952_init` CONFIG_UPDATE + polling bekleme döngüleri; I²C süresi kart olmadan bilinmiyor | Afe turunun başında/sonunda GPIO aç/kapa (osiloskop); ayrıca BQ bağlı değilken ve SDA LOW'a çekiliyken bir tur kaç ms sürüyor, kart reset oluyor mu | 63 ms'yi ve ~400 ms besleme payını aşıyorsa init denemesi seyrekleştirilir / I²C kurtarma eklenir (SONRA_BAKILACAK #22) | |
| 56 | **Afe (63 ms) – Supervisor (100 ms) marjı (37 ms pay)** | `Afe` 63 ms, `Supervisor` 100 ms periyotlu; kötü fazda `Afe`'nin bitişi için ~37 ms kalıyor | #37'de I²C okuma + init süresi ve görev kayması `37 ms`'ye yaklaşıyor mu bakılır; `HB_AFE` eksik kaldığı için `LED_HEARTBEAT` tekliyor mu izlenir | Tekleme / dar marj görülürse `HB_AFE` için `Supervisor`'da 2 tur (200 ms) toleransı eklenir | |

## Koruma (`app/protection`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 40 | **Gerilim ve sıcaklık eşikleri, gecikme, toparlanma** | Yalnız PC'de denendi | Her koruma için eşiğin iki yanı: OV 3,65/3,45 V, UV 2,50/2,90 V, şarj 0…45 °C, deşarj −30…55 °C; 1 s gecikme (hücre simülatörü / NTC yerine direnç) | Sapma varsa `bms_limits.h` ya da ölçüm düzeltilir | |
| 41 | **Şarj aşırı akımı ve şarj zaman aşımı** | Aynı | 10,5 A üstü 1 s → CHG kapanır, komut bekler; zaman aşımı (90 dk) için süre kısaltılmış test sürümü | — | |
| 42 | **I²t ve 100 A anlık aşırı akım** | Akım kaynağı sınırı; hücreyle denenmez | Elektronik yük / INA girişine gerilim: 60–90 A'de süre, 100 A'de ~1 ms | Süreler tutmuyorsa ölçek ve eşik | |
| 43 | **`SHUNT_OPEN`: J4 çekilmesi ve sahte tetikleme** | BQ akımının ADC'ye göre gecikmesi bilinmiyor | 10 A yükte J4'ü çek (≤ 120 ms); J4 takılıyken hızlı yük basamakları (0↔30 A) | Sahte tetiklerse fark eşiği / süre yeniden | |
| 44 | **Sensör arızaları** | Kart olmadan denenmedi | BQ I²C'yi ayır (1 s → CHG+DSG kapanır); ADC'yi durdur (100 ms → DSG kapanır); geri bağla, komutla açılıyor mu | — | |

## StateMachine ve ön şarj (`app/state_machine`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 45 | **Açılış sırası** | Kart olmadan denenmedi | Geçerli ölçüm gelmeden FET açılmıyor mu; DSG önce PRECHG ile mi; BQ takılı değilken hiçbir şey açılmıyor mu | — | |
| 46 | **Ön şarj süresi ve zaman aşımı** | Direnç ve yük kondansatörüne bağlı | 1000–2000 µF yükte PC9/PC7 ve PACK_N osiloskop; çıkış kısa iken 100 ms'de PC9 = 0, `dsg 1` olmadan tekrar yok | Süre yetmezse `LIM_PRECHG_TIMEOUT_MS` / 2 V eşiği | |
| 47 | **Kendiliğinden açılan / komut bekleyen arızalar** | Kart olmadan denenmedi | OV, UV, sıcaklık, I²t geçince kendiliğinden açılır; 100 A, şarj OC, zaman aşımı, ADC/BQ, `SHUNT_OPEN` `dsg 1`/`chg 1` bekler; arıza sürerken komut reddedilir | — | |

## Katman 2 tepkisi (PC6)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 48 | **PC6 → FET kapanma süresi ve LED** | EXTI + görev uyandırma süresi ölçülmedi | TP10/PC6 ile PC7/8/9'u osiloskopta ölç (< 1 ms); LED_FAULT 5 Hz; PC6 düşünce komut bekliyor mu | Yavaşsa FET'i kesmede kapatma yeniden konuşulur | |

## Dengeleme (`app/balancing`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 49 | **Saat durunca hücre gerilimi ne zaman temiz?** | 30 ms bekleme öneri, doğrulanmadı | 100 ms duraklamada BQ okumalarının oturma süresine bak | `LIM_BAL_SETTLE_MS` düzeltilir | |
| 50 | **Aç/kapa kuralları** | Kart olmadan denenmedi | ΔV ≥ 20 mV aç, ≤ 10 mV kapat, V_max < 3,30 V kapalı, TS1 ≤ 0 °C veya ≥ 50 °C kapalı, arızada kapalı, 10 s / 100 ms | — | |

## CLI, kayıt, LED, pinler

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 51 | **UART komutları** | Kart olmadan denenmedi | `help`, `status`, `cells`, `chg`, `dsg`, `bal`, `tel`; 1 Hz özet; `COMMS_DEBUG_CLI 0` ile derleyip komut çalışmadığını gör | — | |
| 52 | **Flash kaydı reset ve güç kesmede korunuyor mu?** | Kestirim kaydı 2026-12-19'da yazıldı, yalnız PC'de denendi | SoC'yi 1 puandan fazla değiştir, reset at / gücü kes; açılışta SoC aynı mı (%95'e dönmemeli), yazma Afe'yi geciktiriyor mu; açılışta yuva tarama süresini ölç | Süre uzunsa tarama değişir (bkz. 17, 21, 22) | |
| 53 | **LED davranışları** | LED'ler karta henüz eklenmedi | DSG/CHG/BAL sabit; LED_FAULT: PC6 5 Hz, arıza sürerken sabit, arıza geçip komut beklerken 1 Hz; elle `dsg 0` yakmıyor | — | |
| 54 | **I²C hızı ve kararlılığı** | Timing `0x40E2192F` 170 MHz'e göre elle hesaplandı (hedef ~395 kHz, hesapla; kartta ölçülmedi); şartname ilk deneme 100 kHz, sonra 400 kHz | SCL frekansını ölç; uzun süre CRC/iletişim hatası sayısına bak | Gerekirse Timing değişir | |
| 55 | **Boş pinler, PB8, pull'lar** | CubeMX ayarı | Kullanılmayan pinler analog, PB8 giriş, PA15/PB7 boşta 3,30 V ±0,05 | CubeMX düzeltilir | |

## CAN (`drivers/bsp/bsp_can`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 57 | **Gönderme ve bit hızı** | FDCAN, transceiver ve 500 kbit/s kart olmadan denenmedi | USB-CAN adaptörü (500 kbit/s, 120 Ω sonlandırma) bağla; test kodunda `bsp_can_send` ile bilinen bir çerçeve gönder; osiloskopta bit süresi 2 µs mi | Gelmiyorsa pin/AF, transceiver STB/EN pini, sonlandırma, bit zamanlaması kontrol edilir | |
| 58 | **Alma ve kesme** | `FDCAN1_IT0` kesmesi ve RX FIFO0 bildirimi kart olmadan denenmedi | Adaptörden 11 bit çerçeveler gönder; `bsp_can_read` aynı `id`/`dlc`/veriyi döndürüyor mu; 29 bit ve remote çerçeve gelmiyor mu | Gelmiyorsa NVIC, ILE/ILS ve global filtre kontrol edilir | |
| 59 | **Yoğun alma: kayıp sayaçları** | Kesme gecikmesi ve kuyruk yetmesi ölçülmedi | Adaptörden %100 hat yüküyle çerçeve gönder, Comms okumazken ve okurken `rx_dropped` / `rx_lost` artışına bak | `rx_lost` artıyorsa kesme önceliği / süresi; `rx_dropped` artıyorsa kuyruk boyu ya da Comms okuma sıklığı (SONRA_BAKILACAK #40) | |
| 60 | **DLC 9-15 çerçevesi** | Klasik CAN'de geçerli, HAL 64 bayt kopyalar; kart olmadan denenmedi | Adaptör izin veriyorsa DLC 15'li klasik çerçeve gönder; kart çökmüyor ve `dlc` 8 okunuyor mu | Çöküyorsa alma tamponu ve DLC çevirimi incelenir | |
| 61 | **Bus-off ve çıkış** | Bus-off kesmesi ve Stop/Start ile çıkış kart olmadan denenmedi | Gönderirken CANH-CANL'yi kısa devre et: `bus_off` true, `bus_off_count` +1, `bsp_can_send` `BMS_ERR_COMM`; kısayı kaldır, `bsp_can_recover` çağır: hatta dönüyor mu, eski çerçeve gidiyor mu | Dönmüyorsa çıkış yolu düzeltilir; bayat çerçeve gidiyorsa CCE varsayımı yanlış | |
| 62 | **Tek düğümde (ACK yok) davranış** | Otomatik yeniden gönderme açık; ACK yokken TEC error passive'de kalmalı | Adaptör bağlı değilken gönder: `error_passive` true, `bus_off` false mu; kuyruk dolunca `BMS_ERR_BUSY` mi | Farklıysa Comms'ta gönderme kararı gözden geçirilir | |

## Kestirim (`app/estimation`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 63 | **`estimation_step` süresi ve yığını** | Kartta yazılım `double` ile ölçülmedi | DWT CYCCNT ile en kötü adım; saatler sonra `uxTaskGetStackHighWaterMark` | 10 ms'yi aşarsa -O2; yığın ölçüme göre ayarlanır | |
| 64 | **Akım işareti ve ofset** | BQ işareti ve adaptör çevirisi birlikte denenmedi | 2-5 A deşarjda `soc` azalıyor, şarjda artıyor mu; FET'ler kapalı 500 ms sonra `EST_F_OFFSET_CAL` geliyor, 60 s sonra kalkıyor mu | İşaret ters ise measurement'ta düzeltilir | |
| 65 | **Kartın kendi tüketimi (kestirimde 50 mA)** | Rehberde 35-60 mA, ölçülmedi; BQ bunu görmez | FET'ler kapalı, pil artısına seri ampermetre; dengeleme açık ve kapalı ayrı ayrı | Ölçülen değer Oğuzhan'a iletilir; Simulink modelinde değiştirilip `core/` yeniden üretilir | |
| 66 | **Coulomb sayımı** | CC Gain ve örnekleme etkisi | 2,5 A x 1 saat: `soc` değişimi x 2,5 Ah, geçen Ah'ye eşit mi | %1'den büyük farkta CC Gain kalibrasyonu | |
| 67 | **Dinlenme ve gerçek hücre OCV/R0** | Tablolar Simscape'ten | Tam şarj sonrası akımsız bekle: `EST_F_RESTED` geliyor mu; ayrıca C/20 OCV ve HPPC | Tablolar MATLAB'de yeniden üretilir | |

## CAN mesajları (`app/comms/can_msg`)

| # | Ne test edilecek | Neden bilinmiyor | Nasıl bakılır | Sonuca göre ne yapılacak | Sonuç |
|---|---|---|---|---|---|
| 68 | **Beş mesajın periyodu ve değerleri** | Yalnız PC'de denendi | USB-CAN ile 1 saat kaydet, `docs/BMS_8S1P_Avionics.dbc` ile aç: periyotlar 100/100/200/200/500 ms, hata çerçevesi 0; değerler multimetre ve `status` ile aynı mı, deşarjda akım + mı | Ölçek ya da işaret `can_msg.c`'de düzeltilir | |
| 69 | **Acil `0x101` gecikmesi** | Afe'nin I²C okuması Comms'u bekletebilir | PC6'yı tetikle, osiloskopta PC6 ile CAN TX arası; en az 50 deneme, en kötüsü < 5 ms mi | Aşıyorsa Comms önceliği (SONRA_BAKILACAK #41) | |
| 70 | **`0x200` komutları** | FET'lerle birlikte denenmedi | Önce yüksüz: ENABLE_DSG/CHG/BOTH, SAFE_OFF, BAL; yanlış anahtar yok sayılıyor mu; göndermeyi kes, 3 s sonra b10 geliyor mu | — | |
| 71 | **Katman 2 mandalını silme (`0x200` komut 5)** | PC10 → Q1 → `~CLR` yolu yalnız şartnameden biliniyor | Yük bağlı değilken TP10/PC6 ile mandalı tetikle; osiloskopta PC10 10 ms ±1 ms mi, sonra LOW mu, PC6 LOW'a dönüyor mu; darbe sürerken PC7/8/9 = 0 mı; 3 s dolmadan ve 3 denemeden sonra komut reddediliyor mu | PC10 LOW'a dönmüyorsa kart kullanılmaz: 102 A koruması kapalı kalır | |
| 72 | **NTC2 ve NTC3** | Yerleri ve takılı olup olmadıkları bilinmiyor (SONRA_BAKILACAK #18) | Her NTC'yi ayrı ısıt, `0x104` bayt 1 ve 2 değişiyor mu; sökülünce 0 (-40 °C) ve ölçüm geçerli kalıyor mu | Karışıksa `measurement.c`'de sıra değişir | |
| 73 | **Takılan BQ'nun PC12 ile yeniden başlatılması** | Hat kilidinde 1 s sonra FET kapanması ve PC12 darbesi kartta görülmedi | SDA'yı GND'ye kısa süre çekip bırak; osiloskopta PC12 | 1 s'de FET'ler kapanır, PC12'de 10–11 ms darbe görülür (flash yazımı ya da üst öncelikli görev denk gelirse biraz uzayabilir; 1 s'ye yaklaşmamalı); hat bırakılınca ~0,5 s içinde ölçüm geri gelir, FET'ler komut bekler | Ölçüm gelmiyorsa darbe sayısı ve I²C sıfırlama gözden geçirilir | |
| 74 | **Watchdog resetinden sonra FET'ler komut bekler** | Reset sonrası açılış davranışı kartta görülmedi | FET'ler açıkken watchdog resetini zorla (hata ayıklayıcı bağlı değilken); ayrıca enerjiyi kesip ver | Açılışta FET'ler kapalı kalır, UART'ta "Reset nedeni: IWDG" yazar, ON komutuyla açılır; enerji kesip verince kendiliğinden açılır (akım ofseti kayıtlı değilse 20 s sonra, #80) | Açılıyorsa `system_start` içindeki `iwdg_reset` değeri kontrol edilir | |
| 75 | **CAN kimlik süzme** | Yalnız `0x200` alınmalı (K-29) | Hatta `0x200` dışı kimlikler (ör. `0x201`, `0x100`) bas; FDCAN kesmesi tetikleniyor mu, komut uygulanıyor mu | Yalnız `0x200` işlenir, diğerleri hiç kesme üretmez | |
| 76 | **I²t kovasının reset'te korunması** | `.noinit` RAM ve reset nedeni kartta görülmedi (K-29) | Yüksek akımla kovayı doldur (CLI), watchdog reset'i zorla; sonra enerjiyi kesip ver | Watchdog/NRST sonrası kova kaldığı yerden, güç kesmeden sonra 0 | |
| 77 | **Kalıcı kayıt (`log`)** | Açılış sayacı, deşarj toplamı, arıza halkası kartta yazılmadı (K-29) | Birkaç arıza üret, 5 s bekle, enerjiyi kes-ver; `log` | Açılış sayacı +1, arızalar ve deşarj toplamı korunmuş | |
| 78 | **Dengeleme 2 saat sınırı** | Süre sınırı kartta görülmedi (K-29) | ΔV'si inmeyen bir dengeleme oluştur (ya da sınırı geçici kısalt); `status` `bal_to` | 2 saatte saat durur, `bal 1` / `BAL_AUTO` ile döner | |
| 79 | **`est_reset`** | Komut kartta denenmedi (K-29) | FET açıkken `est_reset` → red; FET'ler kapalıyken `est_reset`, sonra enerjiyi kes-ver; `status`, `log` | Açıkken reddedilir; kapalıyken SoH %100, döngü 0, açılış sayacı ve arızalar korunur, reset sonrası da öyle kalır | |
| 80 | **Açılış kalibrasyonu (ofset kayıtlı değilken 20 s)** | Yalnız PC'de denendi (K-30) | (a) Flash kaydı silinmiş kartı aç: osiloskopta PC7/8/9, UART satırı, `offset_ma`; FET'ler açılınca enerjiyi kes-ver, ayrıca NRST'ye bas ve çıkışın kesik kaldığı süreyi ölç. (b) Sıcak ve soğuk kartta FET'ler kapalıyken `offset_ma`'yı karşılaştır | (a) İlk geçerli ölçümden 20 s ±0,1 s sonra açılır, `offset_ma` akımsız BQ okumasına 10 mA'den yakın; sonraki açılışlarda beklemez, ofset aynı. (b) Kayma büyükse #45 yeniden konuşulur | Yine bekliyorsa kayıt yazılmamıştır; ofset 0 kalıyorsa FET'ler kapalıyken akan akıma bakılır | |
| 81 | **Ofset ve genel sıfırlama (CAN `0x08`/`0x09`, CLI `ofs_reset`/`full_reset`)** | Gerçek yeniden başlatma ve `.noinit` kartta denenmedi (K-31) | FET'ler açıkken `0x08` gönder; sonra `0x04` + `0x08`; ayrı denemede `0x04` + `0x09`. Komutu 1 s'de bir yinelemeyi sürdür. Önce ve sonra `status`, `log` | FET açıkken yok sayılır. `0x04` sonrası kart bir kez yeniden başlar, 20 s sonra FET'ler açılır; yinelenen komut yeniden başlatmaz. `0x08`: SoC/SoH/döngü aynı. `0x09`: varsayılan. İkisinde de arıza geçmişi ve açılış sayacı durur | Yeniden başlamıyorsa flash yazımı başarısızdır ya da FET açıktır | |
