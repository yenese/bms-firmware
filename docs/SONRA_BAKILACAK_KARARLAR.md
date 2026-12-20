# Kalan işler ve bekleyen kararlar

Son temizlik: **2026-12-14** (commit `fc00fdb` sonrası). Yazılımda ne kaldı, kimi bekliyor, ne sonraya bırakıldı —
hepsi burada. Kart üzerinde ölçülecekler ve şartname kabul maddeleri (T1–T8) `KART_TESTLERI.md`'de. Karar verilince
`PROJE_DURUMU.md` K kaydına yazılır ve madde "Kapananlar"a taşınır. Numaralar (#) sabittir, başka belgeler bunlara atıf
yapar.

## Durum

**Yazıldı (PC testi ve derleme; kartta hiçbiri denenmedi):** driver'lar (ADC, BQ76952, GPIO, UART, PWM, flash, IWDG),
measurement, protection, statemachine (ön şarj, PC6, komutlar), dengeleme, durum LED'leri, UART CLI, flash kayıt
katmanı, görevler ve watchdog.

**Yazıldı (PC testi ve derleme; kartta denenmedi):** CAN sürücüsü (`bsp_can`) ve mesajları
(`can_msg`), kestirim SoC/SoH (`app/estimation`).

**Yazıldı (2026-12-19, PC testi ve derleme):** kestirimin flash kaydı, Katman 2 mandalını silme (PC10), NTC2/NTC3 okuma,
CAN uyarı bitleri.

**Yazılmadı:** aşağıdaki maddeler.

## 1. Yazılabilecek kod (kararı verilmiş ya da şartnamede tanımlı)

| # | İş | Kaynak | Not |
|---|---|---|---|
| 9 | **170 MHz saatin kartta doğrulanması** | Şartname §1, T1, T6 | Saat 170 MHz'e geçti (HSE 8 MHz → PLL, TIM1 ARR 849 / Pulse 340, OSSI/OSSR = 1, PA8 Medium, TIM7 PSC 169, I²C Timing `0x40E2192F`); kartta doğrulanmadı. FDCAN saati PCLK1 = 170 MHz (HSE → PLL), 500 kbit/s. |
| 26 | **CLI'de eksik komutlar:** `prechg`, `latch_rst`, `can_tx`; `status`'ta State ve SoC, `cells`'te ΔV ve NTC2/3 | Şartname §4.3, T8 | Hepsi artık yazılabilir; `latch_rst` için `CMD_LATCH_RESET` hazır. |
| 28 | **Release derleme ayarında `bms` kaynak klasörü eksik** | `.cproject` | Release link hatası verir. CubeIDE'den eklenecek; kod değil. |
| 29 | **60 satırı aşan fonksiyonlar** | REQ-SW-011 | İmzadan kapanış parantezine, boş satır dahil: `bq76952_init` 107, `check_temperature` 84, `balancing_step` 74, `cli_step` 65, `system_start` 77, `bq76952_subcmd_read` 64, `run_line` 62. |

## 2. Karar bekleyenler

| # | Konu | Şu an | Risk | Kaynak |
|---|---|---|---|---|
| 20 | **Ölçüm makullük aralıkları ve ADC↔BQ çapraz kontrolü** | Yalnız iletişim/CRC hatası ve bayat veri geçersiz sayılıyor. Çapraz kontrol yalnız deşarj akımında (`SHUNT_OPEN`); hücre, sıcaklık, stack gerilimi için aralık yok. | Kopuk tel ya da bozuk sensör "geçerli" görünür (REQ-PRT-012, REQ-SW-025). | K-25 |
| 6 | **BQ yedek alarm eşikleri ve alarmın okunması** | BQ'ya eşik yazılmıyor, alarm durumu okunmuyor. Driver'da okuma fonksiyonları hazır. | Yazılımın "ikinci gözü" yok. Sıra: normal < MCU < BQ < Katman 2. | K-11, K-15 |
| 23 | **I²t kovası reset'te sıfırlanıyor** | Kova RAM'de. | Yüksek akımda reset olursa sıcak hücre "soğuk" sayılır. Seçenek: no-init RAM ya da reset sonrası dolu kova. | K-26 |
| 24 | **ADC yazılım filtresi** | Filtre yok (2026-12-08 kararı). | Şartname §3.2 PA1'de 16×/64× hareketli ortalama istiyor. Ya uygulanacak ya sapma olarak bildirilecek. Kartta gürültüye bakılır (kart testi 24, 25). | T3 |
| 31 | **Dengeleme süre sınırı** | Yok. | REQ-PRT-008; süre matriste TBD. | K-28 |
| 27 | **Ürün sürümünde CLI** | `COMMS_DEBUG_CLI 1`. | UART'tan FET sürülebiliyor. Ama şartname T8 CLI istiyor: teslimde açık mı kapalı mı? | K-28 |
| 30 | **Flash'a başka ne yazılacak** | Kestirim kaydı (352 B) yazılıyor: SoC 1 puan değişince, kapasite ölçülünce ya da 10 dk'da bir. Bir kayıt en çok 500 B. | Döngü ve son arızalar yazılmıyor (REQ-COM-005/006). Yalnız son kayıt okunur: eklenirse aynı kayda konmalı. Pil değişince eski SoH kalır, kaydı silen komut yok. | K-23, K-28 |
| 5 | **Şarj akımını kim sınırlıyor?** | Yazılım yalnız keser (10,5 A). | 28 V baradan doğrudan şarjda CHG FET'i tek araç. | K-15, sistem |
| 21 | **`bq76952_dev_t` sahipliği** | `measurement.c` içinde statik, yalnız Afe görevi kullanıyor. | #6, #25 yazılırken başka yerden erişim gerekirse karar gerekir. | K-03 |
| 10 | **Afe periyodu sabit 63 ms** | `vTaskDelayUntil`. | BQ ölçüm turuyla kayabilir; kart ölçümünden sonra. | K-24 |
| 12 | **CubeMX `defaultTask` ve dinamik bellek** | 3 KB heap açık, kullanılmıyor. | Temizlik (REQ: açılıştan sonra dinamik bellek yok). | K-24 |
| 39 | **CAN bus-off'ta deneme sınırı** | Şartname §4.1'deki gibi 100 ms'de bir `bsp_can_recover()`, sınırsız. | Arızalı düğüm hattı bozmayı sürdürebilir; sınır gerekir mi? | Comms |
| 40 | **CAN kimlik süzme** | Bütün 11 bit çerçeveler alınıyor, 29 bit reddediliyor. | Yoğun hatta her çerçeve kesme üretir. | Comms |
| 41 | **CAN acil `0x101` süresi (< 5 ms)** | Comms önceliği 2; Afe (4) bloklayan I²C okurken Comms bekler. | Arıza okumayla çakışırsa 5 ms aşılabilir. Kartta ölç; aşıyorsa Comms önceliği Afe'nin üstüne alınır. | Comms, kart testi 69 |
| 42 | **Dengeleme kestirime katılmıyor** | Share Bus hücre akımı ölçülmüyor; estimation `balancing_is_active()`'i bilmiyor. | Hücre SoC'leri kayar (0,1 A varsayımıyla saatte 4 puan); saat çalışırken okunan gerilim kirli. Seçenek: dengelemede yalnız duraklama ölçümünü kullanmak ve belirsizliği büyütmek. | Dengeleme akımı kartta ölçülünce |
| 43 | **Hücre modeli parametreleri** | `R1`, `tau1` yer tutucu; OCV/R0 tabloları Simscape A123, yalnız 25 °C. | Düz bölgede 2-3 mV OCV hatası birkaç puan SoC'dir. | Hücre testleri |
| 44 | **Estimation heartbeat yok** | Supervisor'a bit göndermiyor. | Takılırsa SoC donar; okuyan `est_out_t.time_ms`'e bakmalı. | K-24 |

## 3. Başkasını bekleyenler

### CAN (ekip arkadaşı) — şartname §4, T7

Yazıldı: `bsp_can` (500 kbit/s) ve `app/comms/can_msg` (`0x100`–`0x104`, `0x200`, acil `0x101`, bus-off kurtarma),
`docs/BMS_8S1P_Avionics.dbc`. Mesaj alanı değişirse `.dbc` de değişir. Kalan:

- `0x101 Warning_Bitmask`: b0 OV, b1 UV, b2 OT, b3 OC. Bit sırası şartnamede yok, bizim seçimimiz; ana bilgisayar tarafıyla
  onaylanmalı. Şarj akımı uyarısı 10 A: şartnamenin 17 A'i bizim kesme eşiğimizin (10,5 A) üstünde kalıyor.
- `RESET_HW_LATCH` uygulanıyor, donanım onayı #3'te. 3 deneme sınırı reset'e kadar kalıcı (bizim yorumumuz).
- NTC2 ve NTC3 yalnız bilgi olarak gidiyor, korumada kullanılmıyor: #18.
- `PROT_ADC_FAULT`, `PROT_BQ_ALARM`, `PROT_CHG_TIMEOUT` için şartnamede bit yok: FET'ler kapanır, durum FAULT olabilir ama
  `0x101`'de sebep görünmez. b11–b15 boş; şartname sahibiyle kararlaştırılmalı.
- `CAN_WD_TIMEOUT` süresi 3 s (şartname §4.1). Şu an yalnız bit; ana bilgisayar susunca FET'ler kapansın mı?
- Aynı `ENABLE` komutu tekrar tekrar gelirse kilitli arıza her seferinde yeniden açılıyor; önlem kararı bekliyor.
- İzole transceiver: BOM ADM3055E, şartname ADM3053 diyor (#32).

### Kestirim SoC/SoH (ekip arkadaşı) — REQ-EST

Yazıldı (`app/estimation`): hücre değerleri `pack_cells_write_est_all()`, paket değerleri `MB_EST`. Kalıcı kayıt yazıldı (#30). Kalan:
dengeleme #42, CLI'de gösterim.

### Donanım ekibi

| # | Sorulacak / bildirilecek |
|---|---|
| 3 | **PC10 latch reset** (AS-10): kod şartnameye göre yazıldı (`statemachine.c`), **donanım ekibi devreyi (Q1, `~CLR` yönü) onaylamadan kullanılmamalı**. Şartname §2.1: yalnız CAN komutu ya da kontrollü kurtarma (en çok 3 deneme, ≥3 s), ön koşullu 10 ms darbe. Sürekli HIGH 102 A korumasını kapatır (REQ-SYS-003). |
| 2 | **BQ76952 FET kesemiyor:** FET'leri yalnız MCU sürüyor; MCU kilitlenirse Katman 2 (akım) dışında kesen yok (REQ-SYS-018, REQ-PRT-014). |
| 33 | **Reset anında DSG (PC7) ve PRECHG (PC9) pull-down'u** şemadan doğrulanmadı (test #36). |
| 8 | **Harici watchdog:** TPS3431 BOM'da, şemada yok; yalnız IWDG var. |
| 18 | **NTC sayısı ve yeri** (AS-04): BQ'da TS1–TS3 ayarlı; koruma yalnız TS1'e bakıyor, TS2 ve TS3 yalnız CAN'de gösteriliyor. Hangisi MOSFET/kart? Hücre giriş listesi `board.h`'de varsayım. |
| 34 | **LED'ler:** PE2/PE3/PE4'e LED + 1 kΩ eklenmesi. |
| 32 | **BOM ↔ şartname farkları:** akım yükselteci (INA241A2 G=20 ↔ INA240A3 G=100), CAN transceiver (ADM3055E ↔ ADM3053), FM25V10 FRAM (BOM'da var, kullanılmıyor, #19), TPS3431. ADC ölçeği (175 A/V) şartnameye göre. |
| 17 | **I2C1_SCL:** `.ioc` ve şartname PA15; eski `mcu_şematik.pdf` PB6 gösteriyor. |

## 4. Sona bırakılanlar

| # | İş | Not |
|---|---|---|
| 35 | **Testler** (Yunus, 2026-12-14): tüm kod bitince her durum tek tek | PC testleri repoda değil; geçici klasördekiler silinebilir. |
| 36 | **Gereksinim karşılaştırması** | 31 REQ-SW, 14 REQ-PRT kodla tek tek karşılaştırılmadı. Bilinen açık: #11. |
| 11 | **MPU görev izolasyonu** (REQ-SW-021) | İlk sürümden sonra. |
| 37 | **Teslim paketi** (şartname §5) | `.hex/.elf`, `.ioc`'lu proje, `.dbc`, T1–T7 test kanıtları (CAN/UART log, osiloskop). |
| 38 | **Küçük temizlik** | CubeMX etiketi `LED_HEARTHBEAT` yazım hatası (PB10). |

## 5. Şartnameden bilinçli farklar (ekibe ve danışmana söylenecek)

| Konu | Şartname Rev 3.4 | Bizde | Kayıt |
|---|---|---|---|
| Durum LED'leri (#13) | PB10 sabit = aktif, 2 Hz çift flaş = dengeleme, latch'te sönük | PB10 yalnız nabız; PE2/3/4 ayrı LED; PB11'e 1 Hz "komut bekliyor" eklendi | K-24, K-28 |
| Gerilim gecikmesi | OVP/UVP 500 ms | 1 s | K-15 |
| UV toparlanma | ≥ 2,85 V | ≥ 2,90 V | K-15 |
| Deşarj sıcaklığı | −20 / +60 °C | −30 / +55 °C (hücre datasheet'i) | K-15 |
| Şarj aşırı akımı | 20 A | 10,5 A (hücre en çok 10 A) | K-15 |
| Deşarj aşırı akımı | 55 A 2 s / 85 A 5 s | I²t (50 A üstü, 75 000 A²s) + 100 A anlık | K-15, K-26 |
| Ek korumalar | — | Şarj zaman aşımı 90 dk, ADC ve BQ sensör arızası | K-15, K-28 |
| ADC filtresi | 16×/64× ortalama | Yok (#24, karar açık) | K-26 |

## 6. Kapananlar

| # | Konu | Sonuç |
|---|---|---|
| 1 | `system_halt()` FET'leri kapatsın mı? | 2026-12-14: kapatır (CHG, DSG, PRECHG). K-28 |
| 4 | Hızlı aşırı akım: ADC watchdog ve kesme yolu | 2026-12-07/08: analog watchdog yok; ProtFast'ta 100 A, 2 örnek. Doyma ve tolerans kartta (kart testi 38, 39). K-26 |
| 13 | Heartbeat LED, şartnameden sapma | 2026-12-14: ayrı DSG/CHG/BAL LED'leri (K-28); fark Bölüm 5'te, donanım işi #34. |
| 14 | UART telemetri ve test komutları | 2026-12-14: yazıldı; eksikler #26. K-28 |
| 15 | CAN'de akım işareti | 2026-12-07: içeride şarj +, Comms çevirir. K-25 |
| 16 | Kalıcı kayıt kapsamı | 2026-12-14: genel "son kayıt" katmanı yazıldı; içerik #30. K-28 |
| 19 | BOM'da FM25V10 satırı | FRAM kaldırıldı (K-13); donanıma bildirim #32'de. |
| 22 | Bloklayan I²C, hat kilidi kurtarma | 2026-12-20: hat kilitlenirse FET'ler 1 s sonra BQ_FAULT ile kapanır, BQ PC12 ile yeniden başlatılır ve I²C birimi sıfırlanır; gerçek süre kart testi #37'de ölçülecek. K-28 |
| 25 | PC11 `BQ_ALERT` kesmesi ve PC12 kurtarma darbesi (10 ms) | 2026-12-20: PC11 daha önce yazıldı, PC12 şimdi yazıldı (`bsp_bq_reset_pulse`). K-28 |
| 7 | Kalıcı arızada sonsuz reset döngüsü | 2026-12-20: ayrı güvenli mod ya da reset sayacı yok; watchdog reseti sonrası iki yön ON komutu bekler (`statemachine_init(true)`). K-28 |
