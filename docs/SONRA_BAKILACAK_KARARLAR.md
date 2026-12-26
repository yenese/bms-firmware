# Kalan işler ve bekleyen kararlar

Son temizlik: **2026-12-26** (K-29). Yazılımda ne kaldı, kimi bekliyor, ne sonraya bırakıldı —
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

**Yazıldı (2026-12-26, PC testi ve derleme):** K-29 — CLI eksikleri, dengeleme 2 saat sınırı, kalıcı kayıtta açılış/döngü/arıza halkası, I²t `.noinit`, ADC 16 örnek ortalama, dengelemede kestirim, Estimation heartbeat, CAN `0x200` filtresi, Release ayarı.

**Yazılmadı:** aşağıdaki maddeler.

## 1. Yazılabilecek kod (kararı verilmiş ya da şartnamede tanımlı)

| # | İş | Kaynak | Not |
|---|---|---|---|
| 9 | **170 MHz saatin kartta doğrulanması** | Şartname §1, T1, T6 | Saat 170 MHz'e geçti (HSE 8 MHz → PLL, TIM1 ARR 849 / Pulse 340, OSSI/OSSR = 1, PA8 Medium, TIM7 PSC 169, I²C Timing `0x40E2192F`); kartta doğrulanmadı. FDCAN saati PCLK1 = 170 MHz (HSE → PLL), 500 kbit/s. |

## 2. Karar bekleyenler

| # | Konu | Şu an | Risk | Kaynak |
|---|---|---|---|---|
| 10 | **Afe periyodu sabit 63 ms** | `vTaskDelayUntil`. | BQ ölçüm turuyla kayabilir; kart ölçümünden sonra. | K-24 |
| 41 | **CAN acil `0x101` süresi (< 5 ms)** | Comms önceliği 2; Afe (4) bloklayan I²C okurken Comms bekler. | Arıza okumayla çakışırsa 5 ms aşılabilir. Kartta ölç; aşıyorsa Comms önceliği Afe'nin üstüne alınır. | Comms, kart testi 69 |
| 43 | **Hücre modeli parametreleri** | `R1`, `tau1` yer tutucu; OCV/R0 tabloları Simscape A123, yalnız 25 °C. | Düz bölgede 2-3 mV OCV hatası birkaç puan SoC'dir. | Hücre testleri |
| 45 | **Akım ofsetinin sıcaklıkla kayması** | Ofset, kayıtta öğrenilmiş ofset yokken açılışta 20 s'de ve çalışırken üç FET her kapandığında öğrenilir; kayıtla saklanır (K-30). BQ76952 çipinin payı 0,5 mΩ şöntte en çok ±15 mA, kayması ±0,45 mA/°C (SLUSE13B §7.15, s. 15); kartın payı bilinmiyor. BQ'nun Board Offset ayarı kullanılmıyor. | FET'ler hiç kapanmazsa kayıttaki ofset eskir. Yenilemek için OFF, 60 s, ON. Kayma büyükse her açılışa kısa bekleme eklenir. | Kart testi 80 |
| 46 | **Çalışırken resette çıkışın kesilmesi** | İşlemci sıfırlanırken FET'ler kapanır, ilk geçerli ölçüme kadar çıkış yoktur; watchdog resetinden sonra ON gelene kadar kapalıdır (K-28). | Yük bu kesintiyi kaldıramıyorsa donanımla açık tutma, yedek besleme ya da watchdog sonrası komut beklememe konuşulmalı (Oğuzhan). | Sistem, kart testi 80 |
| 47 | **Testte bulunan: geçersiz turda koruma süreleri sıfırlanıyor** | `protection.c` geçersiz BQ/ADC turunda süre sayaçlarını durduruyor; K-26 "süre işlemeye devam eder" diyor. | Seyrek ama düzenli I²C/CRC hatasında OV/UV/sıcaklık hiç kesmeyebilir; tek CRC hatası 90 dk şarj süresini baştan başlatır. T-APP-PROT-034…037, 078, 088 kalıyor. | K-26, K-35 |
| 48 | **Testte bulunan: kestirim kaydında aralık denetimi yok** | `estimation.c` `record_ok()` yalnız sürüm+CRC'ye bakıyor; başlık "aralık" da diyor. | CRC'si doğru ama değeri saçma kayıtta 20 s ofset kalibrasyonu atlanır. Olasılık düşük. T-APP-EST-069…072 kalıyor. | K-30, K-35 |
| 49 | **Testte bulunan: PWM durmazsa ölçüm "temiz" sayılıyor** | `balancing.c` `bsp_pwm_off()` dönüşünü yok sayıyor. | Saat çalışırken kestirim gerilim düzeltmesi yapabilir. Pratikte HAL hata vermez. T-APP-BAL-054 kalıyor. | K-29, K-35 |
| 50 | **Testte bulunan: CLI taşan satır bayrağı** | Taşan satır tümüyle silinip Enter'a basılırsa sonraki geçerli komut da reddediliyor. | Yalnız test konsolu. T-APP-CLI-016 kalıyor. | K-29, K-35 |
| 51 | **Testlerden küçük notlar** | BQ init yalnız koruma eşiklerini geri okuyor (diğer ayarlar doğrulanmıyor, REQ-SW-020); `bq76952_prot.c` CUV `_Static_assert` üst sınırı 90, TRM 80; K-28 tablosunda COV/CUV gecikme kodu 604, kod 605 (605 doğru); CLI `dsg 1` CAN SAFE_OFF iznini iptal etmiyor; `can_msg_read_command` döngüsünde sabit tur sınırı yok; `bsp_adc` örnek sayacı 49,7 günde 0'a dönünce tek tur geçersiz; dengeleme kesintisinden sonraki ilk karar 30 ms beklemeden; READMEler: koruma `*_since_ms`, durum makinesi `BQ_ALARM`, ölçüm "makullük hatası init tetiklemez". | Hepsi düşük. | K-35 |

## 3. Başkasını bekleyenler

### CAN (ekip arkadaşı) — şartname §4, T7

Yazıldı: `bsp_can` (500 kbit/s) ve `app/comms/can_msg` (`0x100`–`0x104`, `0x200`, acil `0x101`, bus-off kurtarma),
`docs/BMS_8S1P_Avionics.dbc`. Mesaj alanı değişirse `.dbc` de değişir. Kalan:

- `RESET_HW_LATCH` uygulanıyor, donanım onayı #3'te. 3 deneme sınırı reset'e kadar kalıcı (bizim yorumumuz).
- NTC2 ve NTC3 yalnız bilgi olarak gidiyor, korumada kullanılmıyor: #18.
- İzole transceiver: BOM ADM3055E, şartname ADM3053 diyor (#32).

### Kestirim SoC/SoH (ekip arkadaşı) — REQ-EST

Yazıldı (`app/estimation`): hücre değerleri `pack_cells_write_est_all()`, paket değerleri `MB_EST`. Kalıcı kayıt yazıldı (#30). Dengeleme (#42) ve CLI gösterimi de yapıldı; kalan iş yok, yeni paketler K-30/K-31 kurallarıyla alınır.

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
| 5 | **Şarj akımı sınırı:** yazılım akımı sınırlamaz, yalnız 10,5 A'de keser (K-34). Akımı şarj cihazı ya da 28 V bara tarafı sınırlamalı; sistem tanımına yazılmalı. |

## 4. Sona bırakılanlar

| # | İş | Not |
|---|---|---|
| 35 | **Testler** (Yunus, 2026-12-14): tüm kod bitince her durum tek tek | PC testleri repoda değil; geçici klasördekiler silinebilir. |
| 36 | **Gereksinim karşılaştırması** | 31 REQ-SW, 14 REQ-PRT kodla tek tek karşılaştırılmadı. Bilinen açık: #11. |
| 11 | **MPU görev izolasyonu** (REQ-SW-021) | İlk sürümden sonra. |
| 37 | **Teslim paketi** (şartname §5) | `.hex/.elf`, `.ioc`'lu proje, `.dbc`, T1–T7 test kanıtları (CAN/UART log, osiloskop). |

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
| ADC filtresi | 16×/64× ortalama | 16 örnek, yalnız yavaş yol; anlık kesme ham (#24) | K-29 |
| `0x101` arıza bitleri | b0–b10 | b11 `ADC_FAULT`, b12 `BQ_ALARM`, b13 `CHG_TIMEOUT` eklendi | K-32 |
| `0x101` şarj akımı uyarısı | 17 A | 10 A (17 A, 10,5 A kesmenin üstünde kalırdı) | K-34 |

## 6. Kapananlar

| # | Konu | Sonuç |
|---|---|---|
| 5 | **Şarj akımını kim sınırlıyor?** | 2026-12-26: yazılım yalnız keser (10,5 A); akımı şarj cihazı ya da bara tarafı sınırlar, donanım ekibine bildirilecek. K-34 |
| 21 | **`bq76952_dev_t` sahipliği** | 2026-12-26: `measurement.c` içinde statik kalır, yalnız Afe görevi kullanır. K-34 |
| 26 | **CLI'de eksik komutlar:** | 2026-12-26: `prechg` (= `dsg 1`), `latch_rst`, `can_tx`, `log`; `status`ta State, SoC, `bal_to`; `cells`te ΔV ve NTC1–3. K-29 |
| 28 | **Release derleme ayarında `bms` kaynak klasörü eksik** | 2026-12-26: Release yapılandırmasına `bms` kaynak klasörü ve include yolları eklendi; CubeIDE'de Release derlemesi kartla birlikte denenecek. K-29 |
| 29 | **60 satırı aşan fonksiyonlar** | 2026-12-26: Yunus kararıyla uygulanmıyor (REQ-SW-011 bilinçli sapma). K-29 |
| 20 | **Ölçüm makullük aralıkları ve ADC↔BQ çapraz kontrolü** | 2026-12-14 sonrası yazıldı: hücre, sıcaklık, stack ve PACK_N makullük aralıkları `measurement.c`de (`LIM_MEAS_*`). K-25 |
| 6 | **BQ yedek alarm eşikleri ve alarmın okunması** | Yazıldı (commit `4364fc4`): BQ yedek eşikleri ve PC11 alarm okuma (`bq_protection.c`). K-28 |
| 23 | **I²t kovası reset'te sıfırlanıyor** | 2026-12-26: kova ve I²t trip biti `.noinit` RAM'de, doğrulama değeriyle; güç açılışı/BOR'da sıfır, watchdog/yazılım/NRST reset'inde devam. K-29 |
| 24 | **ADC yazılım filtresi** | 2026-12-26: son 16 ADC örneğinin ortalaması (1 ms örnek, 16 ms) yavaş yolda (I²t, şönt farkı, CAN `I_INA240`, CLI); 100 A anlık kesme ve mandal silme koşulu ham. Kartta gürültüye bakılacak (kart testi 24, 25). K-29 |
| 31 | **Dengeleme süre sınırı** | 2026-12-26: 2 saat kesintisiz dengeleme sonrası kapanır, `bal 1`/`BAL_AUTO` ile döner (`LIM_BAL_MAX_RUN_MS`, taslak, ekip onayı). K-29 |
| 27 | **Ürün sürümünde CLI** | 2026-12-26: teslimde açık kalır (şartname T8). K-29 |
| 30 | **Flash'a başka ne yazılacak** | 2026-12-26: kayda açılış sayacı, toplam deşarj (döngü = ÷ 2,5 Ah) ve son 8 arıza halkası eklendi (352 → 468 B); eski kayıt uzunluğundan tanınır. CLI `log`. Kartın kendi tüketimi deşarja sayılmıyor. K-29 |
| 12 | **CubeMX `defaultTask` ve dinamik bellek** | 2026-12-26: `defaultTask` kalır (CubeMX en az bir görev istiyor; statik, açılışta kendini siler), heap kullanılmıyor. K-29 |
| 39 | **CAN bus-off'ta deneme sınırı** | 2026-12-26: şartnamedeki gibi sınırsız deneme kalır. K-29 |
| 40 | **CAN kimlik süzme** | 2026-12-26: donanım filtresi yalnız 11 bit `0x200`. K-29 |
| 42 | **Dengeleme kestirime katılmıyor** | 2026-12-26: balans saati çalışırken ölçülen örnekte çekirdeğe hücre gerilimi NaN verilir (yalnız Coulomb). Sınır: çekirdek dinlenmeyi yalnız geçerli adımlarda saydığı için dengeleme sürerken gerilim düzeltmesi pratikte gelmiyor (PC testinde ~101 dk); dengeleme akımı sayılmıyor, kartta ölçülünce yeniden ele alınır. Derleyiciye `-ffast-math` verilmemeli (NaN kontrolü). K-29 |
| 44 | **Estimation heartbeat yok** | 2026-12-26: Estimation heartbeat biti `HB_ALL`'da. K-29 |
| 38 | **Küçük temizlik** | 2026-12-26: PB10 etiketi `LED_HEARTBEAT` oldu. K-29 |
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
| — | CAN ana bilgisayar kararları (`0x101` eksik arıza bitleri, `CAN_WD_TIMEOUT` davranışı, `Warning_Bitmask` bit sırası, tekrarlanan `ENABLE`) | 2026-12-26: `0x101` b11–b13 eklendi; `CAN_WD_TIMEOUT` yalnız bit, FET'e dokunmaz; bit sırası b0 OV, b1 UV, b2 OT, b3 OC kesinleşti. K-32; tekrarlanan `ENABLE`: kartta önlem yok, ana bilgisayar ENABLE'ı yalnız butonla bir kez gönderir (`docs/ANA_BILGISAYAR_NOTLARI.md`) |
| — | BQ yeniden başlatma darbesinde bekleme (PC12, 10 ms) | 2026-12-26: meşgul bekleme yerine `vTaskDelay`; Afe beklerken Estimation, Comms ve Storage çalışır. Bekleme fonksiyonunu `system/` BSP'ye verir. K-33 |
