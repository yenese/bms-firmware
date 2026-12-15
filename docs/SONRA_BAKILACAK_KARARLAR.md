# Kalan işler ve bekleyen kararlar

Son temizlik: **2026-12-14** (commit `fc00fdb` sonrası). Yazılımda ne kaldı, kimi bekliyor, ne sonraya bırakıldı —
hepsi burada. Kart üzerinde ölçülecekler ve şartname kabul maddeleri (T1–T8) `KART_TESTLERI.md`'de. Karar verilince
`PROJE_DURUMU.md` K kaydına yazılır ve madde "Kapananlar"a taşınır. Numaralar (#) sabittir, başka belgeler bunlara atıf
yapar.

## Durum

**Yazıldı (PC testi ve derleme; kartta hiçbiri denenmedi):** driver'lar (ADC, BQ76952, GPIO, UART, PWM, flash, IWDG),
measurement, protection, statemachine (ön şarj, PC6, komutlar), dengeleme, durum LED'leri, UART CLI, flash kayıt
katmanı, görevler ve watchdog.

**Yazılmadı:** CAN (ekip arkadaşı), kestirim SoC/SoH (ekip arkadaşı), aşağıdaki maddeler.

## 1. Yazılabilecek kod (kararı verilmiş ya da şartnamede tanımlı)

| # | İş | Kaynak | Not |
|---|---|---|---|
| 9 | **170 MHz saatin kartta doğrulanması** | Şartname §1, T1, T6 | Saat 170 MHz'e geçti (HSE 8 MHz → PLL, TIM1 ARR 849 / Pulse 340, OSSI/OSSR = 1, PA8 Medium, TIM7 PSC 169, I²C Timing `0x40E2192F`); kartta doğrulanmadı. Kalan: FDCAN saat kaynağı CAN işinde seçilecek (HSI yasak). |
| 25 | **PC11 `BQ_ALERT` kesmesi ve PC12 kurtarma darbesi (10 ms)** | T2, K-14 | Pinler CubeMX'te ayarlı, kod yok. PC12 1 s'den uzun HIGH kalırsa AFE kapanır. #6 ve #22 ile birlikte. |
| 26 | **CLI'de eksik komutlar:** `prechg`, `latch_rst`, `can_tx`; `status`'ta State ve SoC, `cells`'te ΔV ve NTC2/3 | Şartname §4.3, T8 | `latch_rst` #3'ü, `can_tx` CAN'i, SoC kestirimi bekler. |
| 28 | **Release derleme ayarında `bms` kaynak klasörü eksik** | `.cproject` | Release link hatası verir. CubeIDE'den eklenecek; kod değil. |
| 29 | **60 satırı aşan fonksiyonlar** | REQ-SW-011 | İmzadan kapanış parantezine, boş satır dahil: `bq76952_init` 107, `check_temperature` 84, `balancing_step` 74, `cli_step` 65, `system_start` 64, `bq76952_subcmd_read` 64, `run_line` 62. |

## 2. Karar bekleyenler

| # | Konu | Şu an | Risk | Kaynak |
|---|---|---|---|---|
| 20 | **Ölçüm makullük aralıkları ve ADC↔BQ çapraz kontrolü** | Yalnız iletişim/CRC hatası ve bayat veri geçersiz sayılıyor. Çapraz kontrol yalnız deşarj akımında (`SHUNT_OPEN`); hücre, sıcaklık, stack gerilimi için aralık yok. | Kopuk tel ya da bozuk sensör "geçerli" görünür (REQ-PRT-012, REQ-SW-025). | K-25 |
| 6 | **BQ yedek alarm eşikleri ve alarmın okunması** | BQ'ya eşik yazılmıyor, alarm durumu okunmuyor. Driver'da okuma fonksiyonları hazır. | Yazılımın "ikinci gözü" yok. Sıra: normal < MCU < BQ < Katman 2. | K-11, K-15 |
| 23 | **I²t kovası reset'te sıfırlanıyor** | Kova RAM'de. | Yüksek akımda reset olursa sıcak hücre "soğuk" sayılır. Seçenek: no-init RAM ya da reset sonrası dolu kova. | K-26 |
| 7 | **Kalıcı arızada sonsuz reset döngüsü** | HAL init hatası, yığın taşması, BQ I²C kilidi (#22) → her ~0,5 s reset. | Her açılışta aynı arıza; N reset sonrası güvenli beklemeye geçmek gerekebilir. | K-24, K-26 |
| 22 | **Bloklayan I²C, hat kilidi kurtarma yok** | Polling I²C (aktarım başına 10 ms), bus recovery yok. | SDA LOW kilitlenirse Supervisor aç kalır → reset döngüsü. Kart ölçümünden sonra (test #37). | K-04, K-25 |
| 24 | **ADC yazılım filtresi** | Filtre yok (2026-12-08 kararı). | Şartname §3.2 PA1'de 16×/64× hareketli ortalama istiyor. Ya uygulanacak ya sapma olarak bildirilecek. Kartta gürültüye bakılır (kart testi 24, 25). | T3 |
| 31 | **Dengeleme süre sınırı** | Yok. | REQ-PRT-008; süre matriste TBD. | K-28 |
| 27 | **Ürün sürümünde CLI** | `COMMS_DEBUG_CLI 1`. | UART'tan FET sürülebiliyor. Ama şartname T8 CLI istiyor: teslimde açık mı kapalı mı? | K-28 |
| 30 | **Flash'a ne yazılacak, ne sıklıkla** | Kayıt katmanı hazır, çağıran yok. | SoC/SoH, döngü, son arızalar (REQ-COM-005/006). Kestirim ile birlikte. Kayıt en çok 52 B. | K-23, K-28 |
| 5 | **Şarj akımını kim sınırlıyor?** | Yazılım yalnız keser (10,5 A). | 28 V baradan doğrudan şarjda CHG FET'i tek araç. | K-15, sistem |
| 21 | **`bq76952_dev_t` sahipliği** | `measurement.c` içinde statik, yalnız Afe görevi kullanıyor. | #6, #25 yazılırken başka yerden erişim gerekirse karar gerekir. | K-03 |
| 10 | **Afe periyodu sabit 63 ms** | `vTaskDelayUntil`. | BQ ölçüm turuyla kayabilir; kart ölçümünden sonra. | K-24 |
| 12 | **CubeMX `defaultTask` ve dinamik bellek** | 3 KB heap açık, kullanılmıyor. | Temizlik (REQ: açılıştan sonra dinamik bellek yok). | K-24 |

## 3. Başkasını bekleyenler

### CAN (ekip arkadaşı) — şartname §4, T7

`0x100`–`0x104` TX, `0x101` acil, `0x200` RX (anahtar 0xA5), bus-off kurtarma, `BMS_8S1P_Avionics.dbc`. Ön koşul #9.
Bizim kodda CAN için **henüz hazır olmayanlar**:
- `0x100 BMS_State` (INIT…FAULT): kodda durum değişkeni yok, FET pinlerinden ve arızalardan türetilecek.
- `0x101` hata bitleri şartname sırasında; bizim `PROT_*` bit numaraları farklı, çevrilecek. `b7 PRECHG_TIMEOUT` şu an
  dışarı verilmiyor (StateMachine içinde), `b10 CAN_WD_TIMEOUT` yeni.
- `0x101 Warning_Bitmask`: uyarı eşikleri (K-15 "Uyarı" sütunu) kodlanmadı.
- Akım işareti: içeride şarj +, CAN'de deşarj + (K-25; çevirme Comms'ta).
- `0x200`: `ENABLE_DSG/CHG/BOTH`, `SAFE_OFF` → `system_send_command()`; `BAL_AUTO/FORCE_OFF` →
  `balancing_set_enabled()`; `RESET_HW_LATCH` → #3.
- 170 MHz ve izole transceiver: BOM ADM3055E, şartname ADM3053 diyor (#32).

### Kestirim SoC/SoH (ekip arkadaşı) — REQ-EST

`estimation_task` boş. Çıktı `pack_cells_write_est_all()`; kalıcı kayıt #30; CAN ve CLI'de SoC bunu bekliyor.

### Donanım ekibi

| # | Sorulacak / bildirilecek |
|---|---|
| 3 | **PC10 latch reset** (AS-10): kod yazılmadı. Şartname §2.1: yalnız CAN komutu ya da kontrollü kurtarma (en çok 3 deneme, ≥3 s), ön koşullu 10 ms darbe. Sürekli HIGH 102 A korumasını kapatır (REQ-SYS-003). |
| 2 | **BQ76952 FET kesemiyor:** FET'leri yalnız MCU sürüyor; MCU kilitlenirse Katman 2 (akım) dışında kesen yok (REQ-SYS-018, REQ-PRT-014). |
| 33 | **Reset anında DSG (PC7) ve PRECHG (PC9) pull-down'u** şemadan doğrulanmadı (test #36). |
| 8 | **Harici watchdog:** TPS3431 BOM'da, şemada yok; yalnız IWDG var. |
| 18 | **NTC sayısı ve yeri** (AS-04): BQ'da TS1–TS3 ayarlı, kod yalnız TS1 okuyor; T2 üç NTC istiyor. Hangisi MOSFET/kart? Hücre giriş listesi `board.h`'de varsayım. |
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
