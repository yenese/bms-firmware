# supervisor — Sistem gözetmeni ve durum LED'leri

Watchdog besleme (`supervisor.h/.c`) ve durum LED'leri (`leds.h/.c`).

## supervisor

- `supervisor_init()`: Supervisor görevi başlarken çağrılır; `hb_count` sıfırlar ve IWDG'yi (`bsp_iwdg_start()`) başlatır.
- `supervisor_step(critical_alive, faults, now_ms)`: Supervisor görevinde 100 ms'de bir çağrılır.
  - `critical_alive` (`ProtFast`, `Afe`, `StateMachine` ve `Estimation` dördü de bit gönderdiyse): IWDG'yi besler ve 5 turda bir (500 ms) `LED_HEARTBEAT` (PB10) toggle eder → **1 Hz**. Görev takılırsa LED donar ve ~500 ms'de IWDG reset gelir.
  - Beslemeden bağımsız her turda `leds_step(faults, now_ms)` çağrılır.

## leds

| LED | Pin | Davranış |
|---|---|---|
| `LED_DSG` | PE2 | DSG FET açıkken sabit |
| `LED_CHG` | PE3 | CHG FET açıkken sabit |
| `LED_BAL` | PE4 | Dengeleme aktifken sabit (ölçüm duraklamasında da) |
| `LED_FAULT` | PB11 | Öncelik sırasıyla: `5 Hz` → `Sabit` → `1 Hz` → `Sönük` (aşağıdaki özet) |

Üstteki koşul önceliklidir. PE2–PE4 şemada henüz bağlı değil (LED + 1 kΩ donanım ekibinden istenecek).

**`LED_FAULT` (Kırmızı, PB11) hızlı okuma özeti:**
- **5 Hz:** Katman 2 donanım mandalı (`PC6 = 1`) basılı.
- **Sabit:** Şu an aktif bir yazılım arızası var (`faults != 0`). Komut beklemeyenlerde (`OV`, `UV`, sıcaklık, `I²t`) sorun bitince kendiliğinden söner; komut bekleyenlerde sorun sürdükçe sabit kalır.
- **1 Hz:** Arıza geçti (`faults == 0`) ama kart az önceki kilitli arıza (`LATCHED_FAULTS`, `PC6`, `PRECHG_TIMEOUT`) yüzünden hâlâ kapalı — şarj veya deşarjı açmak için kullanıcı komutu (`chg 1` / `dsg 1`) bekliyor (`statemachine_fault_waiting()`).
- **Sönük:** Sorun yok (normal çalışıyor ya da kullanıcı elle `chg 0` / `dsg 0` ile kapattı).

İlgili gereksinimler: REQ-SW-016, REQ-SW-023.
