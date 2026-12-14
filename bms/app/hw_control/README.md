# hw_control — Donanım-kontrol

Şimdilik yalnız Share Bus aktif dengeleme (`balancing.h/.c`). CHG/DSG/PRECHG FET'lerini `app/state_machine` sürer;
`hw_control` FET sürmez.

## balancing

`balancing_step(bq, faults, now_ms)`: StateMachine görevinde `statemachine_step`'ten sonra çağrılır.

- Girdi: `meas_bq_t` (hücre gerilimleri, TS1 NTC, `time_ms`, `valid`), koruma arıza maskesi (ADC | BQ), PC6
  (Katman 2 FAULT, `bsp_pin_read`), `now_ms`.
- Çıktı: balans saati (PA8 `BAL_CLK`, `bsp_pwm_on/off`).
- Koşulsuz kapat: BQ verisi geçersiz, `faults != 0`, PC6 = 1, TS1 >= 50,0 °C. Koşul kalkınca komut beklemeden
  yeniden değerlendirilir.
- Karar yalnız temiz ölçümle (saat kapalıyken ya da duraklamada, duraklama başından en az 30 ms sonraki veri):
  en yüksek hücre < 3300 mV ya da ΔV <= 10 mV → kapat; ΔV >= 20 mV → aç; arada olduğu gibi.
- 10 s çalışır, 100 ms durur.

Sabitler `common/bms_limits.h` (`LIM_BAL_*`).

## Henüz yok

- Katman 2 denetimi ve BIT.
- Azami dengeleme süresi zaman aşımı (REQ-PRT-008, süre TBD).
- CAN `BAL_AUTO` / `BAL_FORCE_OFF` bayrağı.
- 30 ms bekleme süresi doğrulanmadı: BQ76952'nin saat durduktan sonra temiz değer verme süresi kartta ölçülecek.

İlgili gereksinimler: REQ-HW-007, REQ-HW-008, REQ-HW-013, REQ-HW-015.

`balancing_set_enabled(false)` (UART `bal 0`) dengelemeyi zorla kapatır; `true` otomatik kurala döner (açılışta `true`).
