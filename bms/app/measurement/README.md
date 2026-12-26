# measurement — Ölçüm

Ham ölçümü birime çevirir, kontrol eder ve iki çıktı yapısını doldurur. FreeRTOS ve HAL çağırmaz; kuyruk
işini `system/` yapar. Karar vermez (koruma), SoC hesaplamaz (kestirim), CAN'e yazmaz, BQ alarmlarını yorumlamaz.

## Arayüz (`measurement.h`)

- `measurement_init()`: fail sayaçlarını ve `bq_ready`'yi sıfırlar; donanıma dokunmaz.
- `measurement_adc_step(meas_adc_t *adc_data)`: her 1 ms, ProtFast.
- `measurement_bq_step(meas_bq_t *bq_data)`: her ~63 ms, Afe.
- `measurement_bq_alarm_step(meas_bq_alarm_t *alarm_data)`: Afe'de 63 ms'de bir ve `PC11 BQ_ALERT` kesmesi gelince anında çağrılır; `ALARM_STATUS` (ve alarm varsa `Safety A/B/C` + `PF A..D`) okur. Aktif arıza yoksa temizler, sürerken kesme fırtınası olmasın diye temizlemez. Parametre NULL ise hiçbiri işlem yapmaz.

## Çıktılar

| Yapı | Kaynak | İçerik |
|---|---|---|
| `meas_adc_t` | ADC (`bsp_adc`) | `current_ma` (ham), `current_avg_ma`, `pack_n_mv`, `seq`, `time_ms`, `valid` |
| `meas_bq_t` | BQ76952 | 8 hücre mV, `stack_mv`, `current_ma` (CC2), `passed_charge_mah`, `passed_time_s`, `temp_dc[MEAS_TEMP_INT]` (0) iç, `temp_dc[MEAS_TEMP_TS1]` (1) TS1, `ntc_dc[]` TS2 ve TS3 (yalnız bilgi, veri yoksa `MEAS_NTC_NONE`), `time_ms`, `valid` |

`pack_n_mv` PA0 bölücüsünün (R26/R27) ölçtüğü PACK_N düğüm gerilimidir, paket gerilimi değildir (FET'ler açıkken ~0 V); paket gerilimi BQ'nun `stack_mv`'sidir.

Her çıktının tek yazanı vardır. `meas_bq_t.time_ms`'i measurement doldurmaz; `system.c` adımdan sonra
`HAL_GetTick()` ile yazar (ADC örneğiyle aynı zaman tabanı); `measured_while_balancing` alanını da `system.c`
`balancing_cells_are_clean()`'den doldurur.

`current_avg_ma`: son `LIM_ADC_AVG_SAMPLES` (16) örneğin kayan ortalaması; ADC 1 ms'de bir örneklediği için pencere
16 ms. Aynı `seq` iki kez sayılmaz, geçersiz turda pencere boşaltılır, ilk 15 örnekte eldekilerin ortalamasıdır.
I²t, şönt farkı, CAN `I_INA240` ve CLI bunu, 100 A anlık kesme ve mandal silme koşulu ham `current_ma`'yı kullanır.

## Birimler ve işaret

Gerilim mV, akım mA, sıcaklık 0,1 °C; hepsi tam sayı. Akım işareti içeride her yerde **şarj +, deşarj −**.
ADC yolu (INA240) yalnızca deşarjı görür; şarjda `current_ma` 0 okunur. CAN'de "+ = deşarj" gerekirse çevirme
Comms'ta yapılır.

ADC hesabı (VDDA, VREFINT'ten): pin gerilimi mV'a bölünüp yuvarlanmaz; pay 4095 ölçeğinde taşınır.
Akım = −(max(ham × VDDA − `ADC_CURRENT_OFFSET_MV` × 4095, 0) × `ADC_CURRENT_MA_PER_PIN_MV`) / 4095;
PACK_N = ham × VDDA × `ADC_PACK_SCALE_NUM` / (4095 × `ADC_PACK_SCALE_DEN`). Ara değerler 64 bit, tek bölme en sonda.

## Geçersiz veri

Son iyi değer yerine konmaz. Geçersiz turda ölçüm alanları 0, `valid = false`. Hızlı yolda `seq`/`time_ms` ADC
okunabildiyse yazılır. Kaç süredir geçersiz olduğunu protection `time_ms` ile kendisi sayar (Yunus, 2026-12-08;
eski `fail_count` kaldırıldı).

- Hızlı: ADC okuma hatası (yok/bayat), VDDA 0, akımın `int32_t`'ye ya da `PACK_N`'in `LIM_MEAS_PACK_N_MAX_MV`'a sığmaması.
- BQ: herhangi bir BQ okumasının `BMS_OK` dönmemesi (ilk hatada tur bırakılır) ya da makullük sınırlarının
  aşılması (hücre `500–4500 mV`, `|∑hücre − stack| <= 1000 mV`, sıcaklık `-40,0…+100,0 °C`).
- Yeniden init: BQ hazır değilken açılışta hemen, sonrasında ~500 ms'de bir (`8` tur) `bq76952_init()` denenir;
  hazırken ardışık `16` iletişim hatasında (~`1 s`) `bq_ready = false` yapılarak yeniden init açılır (makullük
  hatası yeniden init tetiklemez). Başarısız her `bq76952_init()` denemesinden sonra `bq76952_recover()` çağrılır (PC12 ile BQ yeniden başlatma + I2C sıfırlama); deneme aralığı değişmez.

## BQ'dan her turda okunanlar

8 hücre (`BOARD_AFE_CELL_INPUTS`, tek blok okuma), stack gerilimi, CC2 akımı, passed charge ve süresi, iç sıcaklık, TS1, sonra sırayla TS2 ya da TS3 (tur başına biri).

## Yapılmayanlar

BQ verisinde filtre, ADC ↔ BQ akım dışı çapraz kontrol, "kaç turdan sonra arıza" kararı, TS2/TS3, ADC
sıfır noktası kalibrasyonu (`ADC_CURRENT_OFFSET_MV` şimdilik 0; kartta ölçülecek).

## İlgili gereksinimler

REQ-SW-003, REQ-SW-005, REQ-SW-010, REQ-SW-012, REQ-SW-019, REQ-PRT-012 (yalnızca bayat veri kısmı).
