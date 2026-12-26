# estimation — Kestirim

Hücre bazlı SoC (EKF) ve SoH (kapasite) kestirimi; düşük SoC uyarısı için girdi üretir, anahtar kararı vermez.
FreeRTOS ve HAL çağırmaz; kuyruk ve zamanlama `system/`'in işidir (measurement ile aynı kalıp).

## Yapı

| Dosya | İçerik | Değiştirilir mi |
|---|---|---|
| `estimation.h/.c` | Adaptör: `meas_bq_t` → çekirdek girişi, çekirdek çıkışı → `est_out_t`; FET/ofset, bayat örnek, kalıcı kayıt | Evet (firmware kodu) |
| `core/bms_kestirim.h/.c` | Algoritma (EKF + ofset + R0 + dinlenme + kapasite) | **Hayır** |
| `core/bms_tablo.c` | OCV ve R0 tabloları (MATLAB `bms_c_veri_uret()` üretir) | **Hayır** (MATLAB'de yeniden üretilir) |

`core/` Simulink modelinde ("EKF SoC" bloğu `coder.ceval` ile) ve PC'de (SIL) doğrulanan C kodunun birebir
kopyasıdır (19.12.2026 sürümü). Elle değiştirilmez; değişiklik önce simülasyonda yapılıp
doğrulanır, sonra üç dosya buraya kopyalanır. Kopyalamadan sonra SHA-256 karşılaştırılır:

| Dosya | SHA-256 (ilk 16) |
|---|---|
| `bms_kestirim.h` | `1088ddc338f9176f` |
| `bms_kestirim.c` | `8511691773886705` |
| `bms_tablo.c` | `a425aaf2798db1b8` |

**17.11.2026 sürümünden fark:** dinlenme algılama. Eskiden
gerilim 30 s'de 1 mV'den çok değişirse hücre dinlenmemiş sayılıyordu. Tam dolu hücrede kart tüketimi (50 mA) tek başına
birkaç mV değiştirdiği için dinlenme bulunamıyor, kapasite (SoH) ölçülemiyordu. Artık bilinen akımın yol açtığı değişim bu
sınıra sayılmıyor. Akım sıfırken davranış aynıdır. Simulink'te 4 senaryo yeniden koşuldu: SoC farkı en çok 0,02 puan,
SoH aynı (simülasyonda kart tüketimi yoktur).

**16.12.2026 sürümünden fark:** kapasite referansının yaşı kayda eklendi (`ref_yas`,
kayıt sürümü 5, 352 B). Eskiden kart kapanıp açılınca iki nokta arasındaki süre sıfırdan sayılıyor, ölçüme fazla
güveniliyordu: yeni pil, 20 mA kayık sensör, 30 saat ve bir kapanmada SoH %75 çıkıyordu, şimdi %99,9.

SHA-256 LF satır sonlu dosya içindir; git CRLF'ye çevirdiyse önce LF'ye çevirin. Çekirdeğin yazım stili (Türkçe adlar,
parantez düzeni) bu yüzden repodan farklıdır; repo stiline uyan arayüz `estimation.h`'dir.

## Arayüz (`estimation.h`)

- `estimation_init(saved, len)`: varsayılan parametreler (`bms_param_varsayilan`), `Ts = EST_PERIOD_MS`.
  `saved` NULL ise kayıtsız başlar (`BMS_OK`). Kayıt verildiyse `len != EST_SAVE_BYTES` → `BMS_ERR_PARAM`,
  geçersiz kayıt (sürüm, CRC-32, aralık) → `BMS_ERR_CRC`; iki hatada da modül kayıtsız başlatılmıştır.
  `system_start()` içinde, FreeRTOS öncesi.
- `estimation_step(bq, fets_off, now_ms, out)`: her 100 ms, Estimation görevi. `bq` NULL olabilir (henüz örnek yok).
  `out` NULL ise hiçbir şey yapmaz; init yoksa `out` sıfır, `valid = false`.
- `estimation_prepare_shutdown()`: yalnızca gerçek kapanıştan hemen önce (dinlenmede biriken kapasite ölçümünü işler).
- `estimation_save_due(out)`: kaydetme zamanı geldi mi: SoC 1 puan değişti, yeni kapasite ölçüldü ya da 10 dk geçti.
- `estimation_save(buf, len)`: kalıcı kaydı (352 B, CRC-32'li) `buf`'a kopyalar; `buf` NULL ya da kısa
  `BMS_ERR_PARAM`, init yok `BMS_ERR_STATE`. Hizası önemli değil.

### Kalıcı kayıt

Estimation görevi kaydı `est_record`'a kopyalar, Storage görevi flash'a yazar; açılışta `system_start()` son kaydı
`estimation_init()`'e verir. Güç kesilirse en çok son 1 puanlık SoC değişimi kaybolur. Pil değiştirilirse eski kaydın SoH'si
kalır (gösterilen SoH yalnız azalır); bunun için CLI `est_reset` kullanılır.

`est_reset`: Comms görevi `estimation_request_reset()` ile istek bırakır, Estimation görevi bir sonraki adımında
`estimation_apply_reset()` ile uygular (`bms_baslat(..., NULL)`). FET durumu CLI'de ve uygulama anında ayrıca kontrol
edilir; arada FET açılırsa istek düşer. Ofset kalibrasyonu açılıştaki gibi yeniden başlar.

## Giriş eşlemesi (adaptör)

| Çekirdek girişi | Kaynak | Dönüşüm |
|---|---|---|
| `akim` (A, **deşarj +**) | `meas_bq_t.current_ma` (BQ CC2, mA, **şarj +**, 10 mA adım) + `EST_STANDBY_MA` | `-current_ma / 1000 + EST_STANDBY_MA / 1000` |
| `v_hucre[k]` (V) | `meas_bq_t.cell_mv[k]` (mV) | `/ 1000` |
| `sicaklik` (°C) | `meas_bq_t.temp_dc[MEAS_TEMP_TS1]` (TS1, 0,1 °C) | `/ 10` |
| `anahtar_acik` | `fets_off` (DSG, CHG, PRECHG pinleri kapalı) | aşağıya bakınız |

- Akım kaynağı BQ CC2'dir: iki yönü görür. ADC/INA240 yolu şarjda 0 okuduğu için kestirimde kullanılmaz.
- Örnek geçersizse (`valid = false`), yoksa ya da `now_ms - time_ms > 200 ms` ise çekirdeğe akım, gerilim ve
  sıcaklık NaN verilir: çekirdek son geçerli akımla saymayı sürdürür, gerilimi kullanmaz, `EST_F_MEAS_INVALID`
  ayarlanır. Geçersiz `meas_bq_t`'nin alanları 0'dır; 0 mA "geçerli sıfır akım" sanılmasın diye NaN'a çevrilir.
- `anahtar_acik = true` (çekirdek gerçek akımı 0 sayar ve ölçülen akımı sensör ofseti olarak öğrenir) yalnızca:
  üç FET de art arda en az `EST_OPEN_SETTLE_MS` (500 ms) kapalı **ve** (ölçüm geçersiz **ya da** |akım| ≤ 500 mA).
  Bekleme: FET kapandığı anda BQ örneği 63 ms'ye kadar eski olabilir, eski yük akımı ofset sanılmasın.
  Akım sınırı: FET kısa devre arızasında ya da Katman 2 dışı bir yoldan akım akarken ofset bozulmasın.

### Kart tüketimi (`EST_STANDBY_MA`)

Kartın kendi akımı BQ'nun ölçtüğü `R_SH2`'den geçmez (GND, NT1 yıldız noktasından doğrudan `BAT_N_PWR`'a bağlı). Bu
akım ölçülmez, sabit olarak eklenir: 50 mA (donanım rehberi: 35-60 mA; **kartta ölçülecek**, KART_TESTLERI #65).
Eklenmezse 50 mA'de SoC her saat 2 puan yüksek kalır ve `soc_sigma` bunu göstermez.

- FET'ler açıkken: ölçülen akıma eklenir.
- FET'ler kapalıyken: ilk 60 s (`EST_CAL_MS`) çekirdek ofset kalibre eder (`EST_F_OFFSET_CAL`), sonra yalnızca kart
  tüketimi sayılır. Bu ekleme adaptördedir.
- 0 yapılırsa ekleme kapanır ve adaptör simülasyonda doğrulanan davranışa döner.

### Dengeleme

Balans saati çalışırken alınan örnekte (`meas_bq_t.measured_while_balancing`) yalnız hücre gerilimleri NaN verilir:
çekirdek gerilim düzeltmesi yapmaz, Coulomb sayımıyla ilerler. Akım ve sıcaklık verilir, `valid` true kalır,
`EST_F_MEAS_INVALID` silinir. Temiz örnekte (saat en az 30 ms kapalı) normal davranış sürer. Share Bus'ın hücreler
arası akımı sayılmıyor.

Sonuç: dengeleme sürerken 10 s'de yalnız ~100 ms temiz aralık vardır ve çekirdek dinlenme süresini yalnız geçerli
adımlarda saydığı için dinlenme (OCV) düzeltmesi pratikte çalışmaz; PC testinde her duraklamada bir temiz örnekle ilk
düzeltme ~100 dakikada geldi. Dengeleme kapanınca (ΔV eşiği, 2 saat sınırı) düzeltme normale döner.

## Çıkış (`est_out_t`)

`soc`, `soc_min`, `soc_max`, `soc_sigma` (1σ), `cell_soc[8]`, `soh` (yumuşatılmış, yalnızca azalır), `soh_min`,
`cell_soh[8]`, `weakest_cell`, `remaining_ah` (ilk hücre boşalana kadar), `remaining_cycles`, `offset_ma`
(şarj +), `r0_ratio`, `flags` (`EST_F_*` = çekirdeğin `BMS_B_*`'ı), `valid`, `fail_count` (art arda geçersiz adım,
`UINT16_MAX`'ta doyar), `time_ms`. SoC/SoH `float`, 0–1 (`bms_soc_t`/`bms_soh_t`, K-05).

## Bellek ve süre

| | Debug (-O0) | -Os |
|---|---|---|
| Kod: çekirdek + tablo + adaptör | 13,2 + 0,8 + 1,3 kB | 5,3 + 0,8 + 0,7 kB |
| Kütüphane (map'ten): yazılım `double` (libgcc `__aeabi_d*`) + libm `expf`/`sqrtf` | 3,0 + 0,6 kB | |
| RAM (statik: çekirdek 1,5 kB + kayıt 352 B + parametre) | 2,0 kB | 2,0 kB |
| Yığın, en derin zincir (`.su`): görev 192 + step 184 + `bms_adim` 352 + `kapasite_isle` 96 B | ~0,85 kB / 2 kB | |

SoC birikimi çekirdekte `double` tutulur (0,1 s'lik artışlar `float` çözünürlüğünün altında); M4F'nin FPU'su tek
duyarlıklı olduğu için bu birkaç işlem yazılımla yapılır. Kartta süre ölçülmedi (KART_TESTLERI #63); PC'de adım
başına ~1–2 µs. FreeRTOS ARM_CM4F portu FPU bağlamını görev değişiminde saklar (`configENABLE_FPU` yalnızca
ARMv8-M portlarında kullanılır).

## Doğrulama (PC, 16.12.2026)

- Simülasyon kayıtları (4 senaryo, 70 saat) firmware birimleriyle `estimation_step`'ten geçirildi, `EST_STANDBY_MA` 0:
  önceki sürümle aynı sonuç (ana senaryoda SoC hatası en çok 1,13, ortalama 0,08 puan), 22 uç durum kontrolü geçiyor.
  Simülasyonda kart tüketimi yoktur, bu yüzden 0 ile karşılaştırılır.
- Kart tüketimi, ideal hücre modeliyle 24 saat FET'ler kapalı (parametre 50 mA): gerçek tüketim 35 / 50 / 60 mA iken
  SoC hatası 1 puanın altında. FET'ler açık ve yüksüz 10 saatte en büyük hata 1,3 puan, hep 3 sigma içinde.
- Kapasite ölçümü, kart tüketimi 35-60 mA, pil %10 yaşlı: tam dolu pil 5 dk-1 saat bekletilip boşaltılınca SoH gerçeğe
  3 puan yakın (FET'ler kapalı beklerse 1 puan). Önceki sürümde ölçülemiyordu.
- Hâlâ ölçülemeyen: FET'ler açık ve yüksüz 4 saatten uzun bekleme (akım ofseti kalibre edilmediği için uzun sayıma
  güvenilmez) ve FET'ler kapalı kabaca 16 saatten uzun bekleme (pil düz bölgeye iner).
- Kalıcı kayıt, sahte flash ile: %48'de güç kesilince açılışta %48 (kayıtsız %95), öğrenilen SoH korunuyor; yazma
  yarıda kesilirse önceki kayıt okunuyor.
- Gerçek kartta ve gerçek hücrede denenmedi.

## Henüz yok

- Dengeleme akımının sayılması, düşük SoC uyarısı.
- Sıcaklığa göre OCV/R0 (tablolar 25 °C), gerçek hücre parametreleri (#43).

## İlgili gereksinimler

REQ-SW-012 (birimler), REQ-SW-010 (NULL/parametre), REQ-SW-019 (periyodik görev); kestirim gereksinimleri
matrise henüz eşlenmedi.
