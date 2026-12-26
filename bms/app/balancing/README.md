# balancing — Share Bus aktif dengeleme

Share Bus aktif dengeleme (`balancing.h/.c`). CHG/DSG/PRECHG FET'lerini `app/state_machine` sürer.

`balancing_step(bq, faults, now_ms)`: StateMachine görevinde `statemachine_step`'ten sonra çağrılır.

- Girdi: `meas_bq_t` (hücre gerilimleri, TS1 NTC, `time_ms`, `valid`), koruma arıza maskesi (ADC | BQ), PC6
  (Katman 2 FAULT, `bsp_pin_read`), `now_ms`.
- Çıktı: balans saati (PA8 `BAL_CLK`, `bsp_pwm_on/off`).
- Koşulsuz kapat: BQ verisi geçersiz, `faults != 0`, PC6 = 1, TS1 <= 0,0 °C ya da TS1 >= 50,0 °C. Koşul kalkınca komut beklemeden
  yeniden değerlendirilir.
- Karar yalnız temiz ölçümle (saat kapalıyken ya da duraklamada, duraklama başından en az 30 ms sonraki veri):
  en yüksek hücre < 3300 mV ya da ΔV <= 10 mV → kapat; ΔV >= 20 mV → aç; arada olduğu gibi.
- 10 s çalışır, 100 ms durur.
- Süre sınırı: açma kararından kapatma kararına kadar (ölçüm duraklamaları dahil) `LIM_BAL_MAX_RUN_MS` (2 saat) dolarsa
  kapanır ve `balancing_set_enabled(true)` (`bal 1`, CAN `BAL_AUTO`) ya da reset gelene kadar kapalı kalır. Arıza,
  geçersiz ölçüm ya da `bal 0` oturumu bitirir, süre baştan başlar. `balancing_is_timed_out()` CLI `status`'ta
  `bal_to` olarak görünür; CAN'de biti yok. Süre taslak, ekip onayı bekliyor.
- `balancing_cells_are_clean()`: balans saati en az 30 ms'dir kapalı. Afe her BQ ölçümünden sonra bunu
  `meas_bq_t.measured_while_balancing`'e yazar; kestirim o ölçümün gerilimiyle düzeltme yapmaz.

Sabitler `common/bms_limits.h` (`LIM_BAL_*`).

`balancing_set_enabled(false)` (UART `bal 0`) dengelemeyi zorla kapatır; `true` otomatik kurala döner (açılışta `true`).

## Henüz yok

- 30 ms bekleme süresi doğrulanmadı: BQ76952'nin saat durduktan sonra temiz değer verme süresi kartta ölçülecek.

İlgili gereksinimler: REQ-PRT-008, REQ-HW-007, REQ-HW-008, REQ-HW-013, REQ-HW-015.
