# Ana bilgisayar (host) yazılımı için notlar

Ana bilgisayar, CAN hattının öbür ucundaki izleme ve komut aracıdır (USB-CAN adaptörlü PC). BMS onsuz da tam
çalışır; korumalar kartın içindedir. Mesaj alanlarının tamamı `BMS_8S1P_Avionics.dbc` dosyasında. Kararlar: K-31, K-32.

CAN: 500 kbit/s, 11 bit ID, klasik CAN.

## Komut gönderme (`0x200`)

Veri: `[Cmd, 0xA5]`, en az 2 bayt. İkinci bayt `0xA5` değilse kart mesajı yok sayar.

| Cmd | Ad | Ne yapar |
|---|---|---|
| `0x00` | (yok) | Hiçbir şey. **"Buradayım" mesajı olarak bunu gönder.** |
| `0x01` | ENABLE_DSG | Deşarj yönünü açar (ön şarjla) |
| `0x02` | ENABLE_CHG | Şarj yönünü açar |
| `0x03` | ENABLE_BOTH | İki yönü açar |
| `0x04` | SAFE_OFF | Üç FET'i kapatır |
| `0x05` | RESET_HW_LATCH | Katman 2 mandalını siler. FET açmaz, ardından `0x03` gerekir |
| `0x06` | BAL_AUTO | Dengelemeyi otomatiğe alır (2 saat sınırı dolduysa yeniden açar) |
| `0x07` | BAL_FORCE_OFF | Dengelemeyi kapatır |
| `0x08` | OFFSET_RESET | Akım ofsetini unutur, kart yeniden başlar, 20 s ölçer |
| `0x09` | FULL_RESET | SoC, SoH, kapasite, ofset ve döngü sayısı sıfırlanır, kart yeniden başlar |

### Kurallar

- **ENABLE (`0x01`–`0x03`) yalnız kullanıcı butona basınca, bir kez gönderilir. Asla periyodik gönderilmez.**
  Komut bekleyen arızalarda (100 A kesme, şarj aşırı akımı, şönt kopuk, BQ arızası…) FET'i yeniden açan şey bu
  komuttur. Periyodik gönderilirse kart arıza devam ederken her seferinde yeniden açar.
- **"Buradayım" mesajı:** saniyede bir `[0x00, 0xA5]`. 3 s hiç geçerli `0x200` gelmezse kart `0x101` b10
  `CAN_WD_TIMEOUT` biti kurar; FET'lere dokunmaz.
- **Sıfırlama (`0x08`, `0x09`):** önce `0x04` gönder, FET'ler kapansın, sonra `0x08` ya da `0x09`. Arada ENABLE
  gönderilirse sıfırlama yok sayılır. Kart yeniden başlar; durum mesajları bir an kesilir.
- **Katman 2 sonrası:** `0x101` b0 = 1 ise en az 3 s bekle, akım 2 A'in altında ve başka arıza yokken `0x05`, sonra
  `0x03`. Açılıştan beri en çok 3 deneme (`Latch_Reset_Count`). Kısa devre giderilmeden gönderme.
- Kart komutu reddettiğinde cevap göndermez. Sonucu `0x100` (durum, FET bitleri) ve `0x101`'den oku.

## Telemetri okuma

| ID | Periyot | İçerik |
|---|---|---|
| `0x100` | 100 ms | Durum, paket gerilimi, akım, SoC, SoH, FET ve dengeleme bitleri, canlılık sayacı |
| `0x101` | 100 ms, arıza değişince hemen | Arıza bitleri, uyarı bitleri, INA akımı, PACK−, mandal deneme sayısı |
| `0x102` | 200 ms | Hücre 1–4, mV |
| `0x103` | 200 ms | Hücre 5–8, mV |
| `0x104` | 500 ms | NTC1–3, BQ iç sıcaklığı, en yüksek ve en düşük hücre |

- **Durum (`BMS_State`):** 0 INIT, 1 IDLE, 2 PRECHG, 3 DSG, 4 CHG, 5 BOTH, 6 FAULT.
- **Akım işareti:** CAN'de **deşarj artı**, şarj eksi.
- **0 her zaman gerçek değer değildir:** ölçüm geçersizse alan 0 gönderilir. Sıcaklıkta ham 0 = −40 °C. SoC ve SoH,
  kestirim 500 ms yenilenmezse 0.
- **Canlılık sayacı** (`0x100` bayt 7, üst 4 bit) her `0x100`'de bir artar (0–15). Artmıyorsa kart takılmıştır.
- **Kart yeniden başladı mı:** durum INIT'e döner. İlk açılışta ya da ofset sıfırlandıysa FET'ler 20 s kapalı kalır.

### `0x101` arıza bitleri

| Bit | Ad | Anlamı |
|---|---|---|
| b0 | HW_LATCH_102A | Katman 2 mandalı atık |
| b1 | CELL_OVP | Hücre aşırı gerilim |
| b2 | CELL_UVP | Hücre düşük gerilim |
| b3 | SW_OCP_DSG | Deşarj aşırı akım (I²t ya da 100 A anlık) |
| b4 | SW_OCP_CHG | Şarj aşırı akım |
| b5 | OTP | Aşırı sıcaklık |
| b6 | UTP_CHG | Düşük sıcaklık |
| b7 | PRECHG_TIMEOUT | Ön şarj 100 ms'de bitmedi |
| b8 | SHUNT_OPEN_DIFF | İki akım ölçümü uyuşmuyor |
| b9 | AFE_I2C_LOST | BQ76952 ile haberleşme yok |
| b10 | CAN_WD_TIMEOUT | 3 s geçerli `0x200` gelmedi (yalnız bilgi) |
| b11 | ADC_FAULT | ADC verisi 100 ms geçersiz |
| b12 | BQ_ALARM | BQ76952'nin kendi koruması ya da kalıcı arızası |
| b13 | CHG_TIMEOUT | Şarj 90 dakikayı aştı |
| b14–b15 | — | Boş |

Uyarı bitleri (FET kapatmaz): b16 OV, b17 UV, b18 OT, b19 OC (sinyal adları `WARN_*`).
