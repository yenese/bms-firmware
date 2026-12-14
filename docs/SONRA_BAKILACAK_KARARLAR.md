# Sonra bakılacak kritik kararlar

Şimdilik bir yöne karar verilip ertelenen ya da donanım/gereksinim cevabı beklenen konular. Yazılımın ilk
sürümü bitince bu sayfa baştan sona gözden geçirilecek; bir karar değişirse PROJE_DURUMU.md'deki ilgili K kaydı
güncellenir ve buradaki satıra sonuç yazılır.

- **Şu an:** kodda bugün ne var.
- **Risk:** böyle kalırsa ne olabilir.
- **Ne zaman:** hangi iş sırasında ya da hangi cevap gelince karar verilecek.
- **Sonuç:** karar verilince tarih + ne seçildi.

Kart üzerinde ölçülerek cevaplanacak şeyler burada değil, `KART_TESTLERI.md`'de.

## Koruma ve güvenlik

| # | Konu | Şu an | Risk | Ne zaman | Kaynak | Sonuç |
|---|---|---|---|---|---|---|
| 1 | **`system_halt()` FET'leri kapatsın mı?** | Halt FET pinlerine dokunmuyor; reset gelene kadar (~500 ms) DSG/CHG/PRECHG son durumunda kalır. | Bu sürede yazılım koruması yok, BQ da kesemiyor (#2). Karşı görüş: yazılım çöktü diye 28 V bara gücünü kesmek uçakta ayrı tehlike. Ayrıca DSG (PC7) ve PRECHG (PC9) yolunda reset anı pull-down'u şemadan doğrulanmadı (CHG'de R17B var). | Koruma grubu yazılırken | K-24 | 2026-12-14 (K-28): kapatır (CHG, DSG, PRECHG). DSG/PRECHG reset anı pull-down'u şemadan hâlâ doğrulanmadı. |
| 2 | **BQ76952 FET kesemiyor** | Rev 3.4'te FET'leri MCU sürüyor; BQ yalnızca ölçer ve ALERT verir. K-11'deki "Katman 1 = MCU + otonom BQ" yapısı fiilen "MCU + BQ alarmı". | MCU kilitlenirse Katman 2 dışında kesen kalmıyor (REQ-SYS-018, REQ-PRT-014). | Koruma grubu öncesi, donanım ekibiyle | K-11 notu | |
| 3 | **MCU, Katman 2 mandalını sıfırlayabiliyor (PC10)** | PC10 için kod yazılmıyor, CubeMX'te LOW. Şartnamede DC kuplajlı; sürekli HIGH 102 A korumasını kapatır. | REQ-SYS-003 bağımsızlığına aykırı; yanlış bir yazılım satırı Katman 2'yi devre dışı bırakabilir. | Donanım cevabı (AS-10) | K-11, K-12, K-16 | |
| 4 | **Hızlı aşırı akım: ADC analog watchdog ve FET kesme yolu** | Analog watchdog ayarlı değil; ProtFast 1 ms'de bakacak. | Eşik ve kesme yolu (GPIO doğrudan mı, ISR'de mi) belli değil; ProtFast ile Katman 2 arasındaki boşluk. | Koruma grubu; eşik AS-01 ve kart ölçümüyle | K-01, K-03, K-18, K-26 | 2026-12-07 (K-26): analog watchdog yok; Katman 2 yedeği olarak ProtFast'ta anlık aşırı akım (2 ardışık örnek), FET'i StateMachine kapatır. 2026-12-08: eşik 100 A (Katman 2'nin altında, K-11 sırası). **Açık:** INA240 yolunun doyma noktası ve 100 A / 102,4 A tolerans çakışması kartta ölçülmeli (KART_TESTLERI #38, #39). |
| 5 | **Şarj akımını kim sınırlıyor?** | Yazılımda şarj akımı sınırı yok, yalnızca kesme. | 28 V baradan doğrudan şarjda arada cihaz yoksa CHG FET'i tek araç. | Koruma grubu, sistem ekibiyle | K-15 | |
| 6 | **BQ yedek alarm eşikleri** | Yazılmadı. K-11 sırası: normal < MCU < BQ < Katman 2. | Eşik yoksa BQ alarmı hiç gelmez ya da MCU'dan önce gelir. | AS-01 eşikleri kesinleşince | K-11, K-15 | |
| 7 | **Kalıcı arızada sonsuz reset döngüsü** | `Error_Handler` ve halt → IWDG reset; arıza kalıcıysa (bozuk çevre birimi) kart her ~0,5 s'de yeniden açılır. | Her açılışta FET'ler kısa süre ne durumda? Döngü uçakta görünür bir arıza durumuna dönüşmeli mi (N reset sonra güvenli bekleme + CAN raporu)? | StateMachine / koruma grubu | K-24 | Kısmen, 2026-12-07 (K-26): ADC durması artık reset değil sensör arızası. HAL init hatası, yığın taşması ve BQ I²C kilidi (#22) için döngü hâlâ açık. |
| 8 | **Tek watchdog: IWDG** | TPS3431 BOM'da var, şemada yok. K-03 hâlâ TPS3431'den bahsediyor. | Harici watchdog yoksa MCU saat/LSI arızası yakalanmaz. K-03 metni yanlış kalıyor. | Donanım cevabı; K-03 güncellenecek | K-03, K-21 | |
| 20 | **Ölçüm makullük aralıkları ve ADC↔BQ çapraz kontrolü** | Measurement yalnızca iletişim/CRC hatası ve bayat veriyi geçersiz sayıyor; aralık ve tolerans yok. | Sensör kopması ya da bozuk ADC "geçerli" görünür (REQ-PRT-012). ADC yalnızca deşarjı gördüğü için çapraz kontrol yalnızca deşarjda. | Koruma grubu, AS-01 eşikleriyle | K-25 | |
| 21 | **`bq76952_dev_t` sahipliği** | `measurement.c` içinde statik, yalnızca Afe kullanıyor. | Koruma (alarm okuma) ve dengeleme BQ'ya erişmek isteyince sahiplik/komut kuyruğu kararı gerekir (K-03 Afe komut kuyruğu). | Koruma grubu | K-03, K-25 | |
| 22 | **Bloklayan I²C, Afe'de uzun tur → Supervisor aç kalır** | BQ init ve okumalar polling I²C (her aktarım 10 ms zaman aşımı, bekleme döngüleri 50 deneme). Init başarısızsa her Afe turunda yeniden deneniyor. I²C hata kurtarma (bus recovery) yok. | Hat kilitlenirse (SDA LOW) bir init denemesi yüzlerce ms CPU'yu meşgul edebilir; öncelik 1'deki Supervisor besleyemez → IWDG reset → açılışta yine aynı → reset döngüsü (#7). | Kart ölçümü (KART_TESTLERI #37) sonrası, koruma grubu | K-04, K-25 | |
| 23 | **I²t kovası reset'te sıfırlanıyor** | Kova RAM'de; IWDG/halt reset'inden sonra 0'dan başlar. | Yüksek akımda reset olursa sıcak hücre "soğuk" sayılır, DSG açılınca hücre sınırın üstünde zorlanabilir. Reset sonrası FET'ler kapalı açıldığı ve açma StateMachine'de olduğu için ilk sürümde kabul edildi. | Storage / StateMachine yazılırken (no-init RAM ya da reset sonrası kova = eşik gibi seçenekler) | K-26 | |

## Sistem ve RTOS

| # | Konu | Şu an | Risk | Ne zaman | Kaynak | Sonuç |
|---|---|---|---|---|---|---|
| 9 | **Saat 16 MHz** | HSI 16 MHz. 170 MHz/HSE CAN ile birlikte yapılacak. | ProtFast 1 ms'de işlemci yetmeyebilir; saat değişince I²C Timing, TIM7 PSC, PWM ARR yeniden hesaplanır. | CAN ile, ya da kart ölçümü yetmezlik gösterirse | K-18, K-19, K-24 | |
| 10 | **Afe periyodu sabit 63 ms** | `vTaskDelayUntil` ile zamanlayıcıdan. | BQ'nun kendi ölçüm turuyla (ADSCAN) kayabilir; aynı veriyi iki kez ya da bayat okuma. ALERT/ADSCAN ile senkron seçeneği var. | app/measurement | K-03, K-24 | |
| 11 | **MPU ile görev izolasyonu** | Yok. | REQ-SW-021 (bellek koruması) karşılanmıyor. | İlk sürümden sonra | K-03 | |
| 12 | **CubeMX `defaultTask` ve dinamik bellek** | `defaultTask` statik, ilk satırda kendini siliyor; dinamik bellek açık (3 KB heap), kullanılmıyor. | Düşük; ama "açılıştan sonra dinamik bellek yok" kuralının kanıtı için heap'in kapatılması daha temiz. | CubeMX sürümü değişince ya da son temizlikte | K-24 | |

## Gösterim, haberleşme, kayıt

| # | Konu | Şu an | Risk | Ne zaman | Kaynak | Sonuç |
|---|---|---|---|---|---|---|
| 13 | **Heartbeat LED, şartnameden sapma** | PB10 (şartnamede LED_OK) Supervisor heartbeat'i, 1 Hz. | Şartname §4.3 durum kodları (aktif sabit, dengeleme 2 Hz çift flaş) gösterilmiyor; kabulde soru çıkabilir. Donanım ekibine bildirilmedi. | Donanım ekibiyle; StateMachine yazılırken | K-24 | |
| 14 | **UART 1 Hz telemetri ve test komutları** | Yapılmıyor; UART yalnızca açılış/hata mesajı. | Şartname Rev 3.4 §4.3 "zorunludur" diyor (status, cells, prechg/dsg/chg/bal, latch_rst, can_tx); kabul testinde istenebilir. `latch_rst` komutu #3 ile çelişir. | Kart testleri öncesi | K-17 | |
| 15 | **CAN'de akım işareti** | Şartname CAN'de "+ = deşarj" diyor; BQ ve measurement önerisi "+ = şarj". | İki yerde ters işaret karışıklığı. | app/measurement ve CAN tasarımı | K-12 | 2026-12-07 (K-25): içeride şarj +, Comms CAN'e yazarken çevirir. |
| 16 | **Kalıcı kayıt kapsamı minimal** | Yalnızca SoC, SoH, döngü sayısı, CRC (+ isteğe bağlı son arızalar). | REQ-COM-005/006 "Öneri"; kesinleşir ya da danışman tam kayıt isterse kapsam büyür. | Matris `_v4` / danışman görüşü | K-23 | |

## Donanım cevabı bekleyenler (yazılımı etkileyen)

| # | Konu | Şu an | Ne zaman | Kaynak | Sonuç |
|---|---|---|---|---|---|
| 17 | **I2C1_SCL PA15 mi, PB6 mı?** | `.ioc` PA15 (şartname Rev 3.4 Final); `mcu_şematik.pdf` hâlâ PB6 (pin 93), PB6'da I²C yok. | Şema güncellenince | K-12 | |
| 18 | **BQ hücre giriş listesi ve NTC sayısı** | Varsayım `board.h`'de; TS2/TS3 kapalı. | Donanım cevabı (AS-04) | K-10, K-14 | |
| 19 | **BOM'da FM25V10 satırı** | FRAM kaldırıldı (K-13), BOM'da duruyor. | Donanım ekibine bildirilecek | K-23 | |
