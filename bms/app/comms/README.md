# comms — Haberleşme

## CAN (henüz yok)

Telemetri gönderecek (durum, ölçüm, SoC/SoH, arızalar) ve gelen komutları durum makinesine iletecek; ekip arkadaşı
yazacak. Çerçeveler: şartname Rev 3.4 §4.2. Kodda hazır olmayanlar: `docs/SONRA_BAKILACAK_KARARLAR.md` Bölüm 3.

## UART CLI (`cli.h/.c`)

Test için komut satırı. `cli_step(adc, bq, faults, now_ms)` Comms görevinde 100 ms'de bir çağrılır, StateMachine
komutunu döndürür. Koruma buna bağlanmaz. `system/system.c`'de `COMMS_DEBUG_CLI` 0 yapılırsa komut satırı çalışmaz.

Seri ayar: USART1, 115200 8N1. J302: 2 = TX, 3 = RX, 4 = GND.

Her bayt geri yazılır. Satır CR ya da LF ile biter, backspace son karakteri siler, en çok 31 karakter. Çağrı başına
bir satır işlenir.

| Komut | İşlev |
|---|---|
| `help` | Komut listesi |
| `status` | Zaman, FET'ler, dengeleme saati, gerilim ve akımlar, arıza maskesi, PC6, ölçüm geçerliliği |
| `cells` | C1–C8 (mV), TS1 ve kart içi sıcaklık (°C) |
| `chg 1` / `chg 0` | CHG aç / kapat komutu (StateMachine kuyruğu) |
| `dsg 1` / `dsg 0` | DSG aç / kapat komutu (StateMachine kuyruğu; açma ön şarjla) |
| `bal 1` / `bal 0` | Dengeleme otomatik / zorla kapalı |
| `tel 1` / `tel 0` | 1 Hz durum satırı açık (açılışta) / kapalı |

`ok` komutun alındığını bildirir, FET'in açıldığını değil; koruma ya da arıza varsa StateMachine açmaz. Sonuç
`status` ile görülür.
