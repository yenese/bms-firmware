# comms — Haberleşme

## CAN mesajları (`can_msg.h/.c`)

Şartname Rev 3.4 §4.2. Sürücü `drivers/bsp/bsp_can`. Comms görevi her turda önce `can_msg_read_command()` ile gelen
komutları alıp StateMachine kuyruğuna gönderir, sonra `can_msg_step()` ile zamanı gelen mesajları yollar.

| Kimlik | Periyot | İçerik ve kaynağı |
|---|---|---|
| `0x100` | 100 ms | Durum (FET pinleri + arıza), `stack_mv`, BQ akımı (10 mA), SoC ve SoH (`MB_EST`), FET/dengeleme bitleri, sayaç 0–15 |
| `0x101` | 100 ms ve arıza bitleri değişince | Arıza bitleri, uyarı bitleri, ADC akımı (16 örnek ortalaması, 100 mA), PACK_N (0,2 V), mandal silme sayısı |
| `0x102`, `0x103` | 200 ms | Hücre 1–4 ve 5–8 (mV) |
| `0x104` | 500 ms | TS1, TS2, TS3, BQ iç sıcaklığı (°C + 40), en yüksek ve en düşük hücre (mV) |
| `0x200` (gelen) | — | Bayt 0 komut, bayt 1 anahtar `0xA5`; anahtar yanlışsa yok sayılır. Donanım filtresi yalnız bu 11 bit kimliği alır |

- Akım içeride şarj +, CAN'de deşarj +.
- **Durum:** FET açıksa FET'lerden (PRECHG, DSG, CHG, BOTH). Hepsi kapalıysa arıza ya da arıza kaynaklı komut beklemesi
  varsa FAULT, ADC ve BQ'dan hiç geçerli veri gelmediyse INIT, yoksa IDLE.
- **Uyarı bitleri** (`0x101` bayt 2, FET kapatmaz): b0 hücre ≥ 3,60 V, b1 hücre ≤ 2,70 V, b2 TS1 ≥ 42 °C, b3 deşarj ≥ 50 A
  ya da şarj ≥ 10 A. Eşikler `LIM_WARN_*`. Bit sırası şartnamede yazmaz, sayılış sırası alındı.
- **0 gönderilen alanlar:** geçersiz turda ölçümler; takılı olmayan NTC2/NTC3; 500 ms yenilenmeyen SoC ve SoH.
- **Komutlar:** `0x01`–`0x04` → `system_send_command()`, `0x06`/`0x07` → `balancing_set_enabled()`. `0x05`
  (`RESET_HW_LATCH`) → `CMD_LATCH_RESET`; koşulları `app/state_machine/README.md`'de. Reddedilirse `Latch_Reset_Count` artmaz.
- **Sıfırlama komutları** (şartname listesinde yok): `0x08` OFFSET_RESET (yalnız kayıttaki "ofset öğrenildi" bilgisi
  silinir), `0x09` FULL_RESET (kestirim kaydı ve toplam deşarj silinir). İkisinde de arıza kayıtları ve açılış sayacı kalır,
  kart yeniden başlar (`app/storage/README.md`). Yalnız bu açılışta `0x04` gelmiş, ardından `0x01`–`0x03` gelmemiş ve üç
  FET kapalıyken kabul edilir; değilse yok sayılır. Yeniden başlayan kart aynı komutu yeni bir `0x04` gelene kadar yok sayar.
- `CAN_WD_TIMEOUT`: bir kez geçerli `0x200` geldikten sonra 3 s gelmezse konur. FET'e dokunmaz.
- Gönderme kuyruğu (3) doluysa kalan mesaj 5 ms sonraki turda güncel veriyle gider. Bus-off'ta 100 ms'de bir
  `bsp_can_recover()` denenir.

PCAN-View, SavvyCAN ve MATLAB için mesaj tanımları: `docs/BMS_8S1P_Avionics.dbc`.

Karar bekleyenler: `docs/SONRA_BAKILACAK_KARARLAR.md` Bölüm 3.

## UART CLI (`cli.h/.c`)

Test için komut satırı. `cli_step(adc, bq, est, faults, log, now_ms)` Comms görevinde 100 ms'de bir çağrılır, StateMachine
komutunu döndürür. Koruma buna bağlanmaz. `system/system.c`'de `COMMS_DEBUG_CLI` 0 yapılırsa komut satırı çalışmaz.

Seri ayar: USART1, 115200 8N1. J302: 2 = TX, 3 = RX, 4 = GND.

Her bayt geri yazılır. Satır CR ya da LF ile biter, backspace son karakteri siler, en çok 31 karakter. Çağrı başına
bir satır işlenir.

| Komut | İşlev |
|---|---|
| `help` | Komut listesi |
| `status` | Zaman, durum (`0x100` ile aynı: INIT/IDLE/PRECHG/DSG/CHG/BOTH/FAULT), SoC (%; CAN `0x100` gibi yalnız tazeliğe bakar, 500 ms yenilenmediyse `yok`), FET'ler, dengeleme saati, `bal_to` (dengeleme 2 saat zaman aşımına uğradı), gerilim ve akımlar (`I_SH` 16 örnek ortalaması), arıza maskesi, PC6, ölçüm geçerliliği |
| `cells` | C1–C8 (mV), dV = en yüksek − en düşük (mV), NTC1–3 (TS1–TS3) ve kart içi sıcaklık (°C); veri yoksa `yok` |
| `log` | Açılış sayacı, toplam deşarj (mAh), döngü (toplam ÷ 2,5 Ah), toplam arıza kaydı ve son 8 arıza (sıra no, açılış no, açılıştan beri ms, maske), en yenisi önce |
| `chg 1` / `chg 0` | CHG aç / kapat komutu (StateMachine kuyruğu) |
| `dsg 1` / `dsg 0` | DSG aç / kapat komutu (StateMachine kuyruğu; açma ön şarjla) |
| `prechg` | `dsg 1` ile aynı (DSG ön şarjsız açılmaz) |
| `bal 1` / `bal 0` | Dengeleme otomatik (zaman aşımını da temizler) / zorla kapalı |
| `tel 1` / `tel 0` | 1 Hz durum satırı açık (açılışta) / kapalı |
| `latch_rst` | Katman 2 mandal silme isteği (`CMD_LATCH_RESET`, CAN `0x05` ile aynı yol ve koşullar) |
| `est_reset` | Pil değişince: yalnız CHG, DSG ve PRECHG kapalıyken (değilse `reddedildi: FET acik`). Kestirim kayıtsız açılıştaki varsayılanlarla baştan başlar, toplam deşarj 0 olur, açılış sayacı ve arıza kayıtları kalır, yeni kayıt hemen flash'a yazılır |
| `ofs_reset` / `full_reset` | CAN `0x08` / `0x09` ile aynı sıfırlama; koşul yalnız CHG, DSG ve PRECHG'in kapalı olması (değilse `reddedildi: FET acik`). `ok` sonrası kart yeniden başlar; flash yazılamazsa başlamaz |
| `can_tx` | `0x100`–`0x104` birer kez hemen gönderilir; periyodik gönderim değişmez |

`ok` komutun alındığını bildirir, FET'in açıldığını değil; koruma ya da arıza varsa StateMachine açmaz. Sonuç
`status` ile görülür.
