# protection — Katman 1 koruma

Ölçümleri eşiklerle karşılaştırır, aktif arızaları bit maskesi (`prot_faults_t`, `uint32_t`) olarak bildirir.
FET'e, StateMachine'e ve FreeRTOS'a dokunmaz, HAL çağırmaz. Maskeleri StateMachine okur ve FET kararını verir
(`app/state_machine/README.md`).
Eşikler `common/bms_limits.h`'de (taslak). NULL parametrede hiçbir şey yapılmaz.

## Fonksiyonlar

- `protection_init(keep_i2t)`: iç durumu sıfırlar; `keep_i2t` ise I²t kovası korunur (aşağıda).
- `protection_bq_step(const meas_bq_t *bq_data, prot_faults_t *faults)` (Afe, ~63 ms): `valid` ise sırayla
  - `check_voltage`: en yüksek hücre `PROT_CELL_OV`, en düşük hücre `PROT_CELL_UV`.
  - `check_temperature`: yalnızca `temp_dc[TS1]` ile `PROT_CHG_UT`, `PROT_CHG_OT`, `PROT_DSG_UT`, `PROT_DSG_OT`
    (dördü akım yönünden bağımsız).
  - `check_charge_current`: BQ akımıyla `PROT_CHG_OC` ve `PROT_CHG_TIMEOUT`.
  Geçersizse `PROT_BQ_FAULT` sayımı (aşağıda).
- `protection_adc_step(const meas_adc_t *adc_data, const meas_bq_t *bq_data, prot_faults_t *faults)` (ProtFast,
  1 ms): ADC `valid` ise `check_discharge_current` ile `PROT_I2T` ve `PROT_OC_INST`; BQ de `valid` ise
  `check_shunt` ile `PROT_SHUNT_OPEN`. ADC geçersizse `PROT_ADC_FAULT` sayımı (aşağıda).
- `bq_protection_step(const meas_bq_alarm_t *alarm_data, prot_faults_t *faults)` (`bq_protection.h/.c`, Afe):
  BQ76952'nin donanım `Safety A/B/C` ve `PF A..D` bayraklarını `PROT_*` / `PROT_BQ_ALARM` maskesine çevirir.

`faults` her çağrıda o tarafın güncel maskesiyle yazılır. Geçersiz turda eşik kontrolleri atlanır, bitler ve
başlangıç anları olduğu gibi kalır; uzun bozukluğu sensör arızası bitleri yakalar ve veri düzelince hemen kalkar.

## Kalıp

Her koruma aynı üç adımdır: değeri struct'tan al, eşikle karşılaştır; eşik aşılınca ilk anı `*_since_ms`'a yaz
(0 = saymıyor) ve `time_ms - *_since_ms` gecikmeye ulaşınca biti koy; eşik aşılmıyorsa `*_since_ms` 0 olur. Değer
toparlanma eşiğine gelince bit hemen kalkar, bitme gecikmesi yoktur. Süre `uint32_t` çıkarmasıyla ölçülür.

- Şarj aşırı akımı: > `LIM_CHG_OC_TRIP_MA` kesintisiz `LIM_CHG_OC_TRIP_DELAY_MS`; < `LIM_CHG_OC_CLEAR_MA`'de kalkar.
- Şarj zaman aşımı: akım > `LIM_CHG_DIRECTION_MA` kesintisiz `LIM_CHG_TIMEOUT_MS`; eşiğin altında start sıfırlanır,
  bit kalkar.
- Anlık aşırı akım: I ≥ `LIM_INST_OC_MA` kesintisiz `LIM_INST_OC_DELAY_MS`; I eşiğin altına inince hemen kalkar.

## Şönt kontrolü

ADC (I_SH1) ve BQ (I_AFE) akımlarının deşarj büyüklükleri (şarj 0 sayılır) karşılaştırılır. Fark >
`LIM_SHUNT_DIFF_MA` (5 A) kesintisiz `LIM_SHUNT_DELAY_MS` (100 ms) sürerse `PROT_SHUNT_OPEN` konur; fark eşiğe
inince hemen kalkar. ADC ya da BQ verisi geçersizse kontrol atlanır, bit ve başlangıç anı kalır. Yalnız deşarj
yönünü görür. BQ akımının ADC'ye göre gecikmesi (yük basamağında sahte tetikleme riski) kartta doğrulanmadı.

## I²t

I = −`current_ma` (negatifse 0), `int64_t`. `dt` = bir önceki örnekle `time_ms` farkı, en çok `LIM_I2T_MAX_DT_MS`
(ilk örnekte 0). `kova += (I² − 50 A²) × dt` (mA²·ms); 0'ın altına inmez, `LIM_I2T_TRIP_MA2_MS`'yi aşmaz. Kova ≥ TRIP
ise `PROT_I2T` konur, < `LIM_I2T_CLEAR_MA2_MS` ise kalkar.

I²t `current_avg_ma`'yı (son 16 ADC örneğinin ortalaması) kullanır; şönt kontrolü de öyle. Anlık aşırı akım ham
`current_ma` ile kalır.

Kova ve `PROT_I2T` durumu `.noinit` RAM bölümündedir (linker betiği), doğrulama değeriyle. Güç açılışı / BOR reset'inde
(`RCC` BORRST bayrağı) sıfırlanır; watchdog, yazılım ve NRST pin reset'inde değer geçerliyse kaldığı yerden devam
eder. Reset süresince soğuma sayılmaz.

## Sensör arızası

Aynı kalıp: veri geçersiz geldiği ilk anın `time_ms`'i `bq_fault_since_ms` / `adc_fault_since_ms`'a yazılır;
`LIM_BQ_FAULT_MS` (1 s) / `LIM_ADC_FAULT_MS` (100 ms) dolunca `*_FAULT` biti konur. Geçerli tur gelince sayaç 0,
bit hemen kalkar (geri açılmayı StateMachine yönetir). Bunun için geçersiz turda da `time_ms` dolu olmalı:
`system.c` BQ'da her tur, ADC'de `time_ms` 0 ise `HAL_GetTick()` yazar.

## İlgili gereksinimler

REQ-PRT-008, REQ-PRT-010, REQ-PRT-012, REQ-SW-019.
