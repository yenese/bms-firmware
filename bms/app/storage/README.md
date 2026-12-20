# storage — Kalıcı kayıt

İç flash bank 2 üzerinde "en son kayıt" deposu (`storage.h/.c`). Kaydın içeriğini bilmez. Şu an tek
kaydı kestirim yazar (352 bayt).

## Arayüz

| Fonksiyon | İşlev |
|---|---|
| `storage_init()` | Açılışta (`system_start`) bütün yuvaları tarar, son kaydı bulur. Kayıt yoksa da `BMS_OK` |
| `storage_write(data, len)` | 1–500 bayt yazar, geri okuyup karşılaştırır (uyuşmazsa `BMS_ERR_CRC`) |
| `storage_read(data, len)` | Son kaydı verir; `len` kaydın uzunluğuna eşit olmalı |

`storage_write` yalnız Storage görevinden çağrılır (kilit yok). Kayıtlar yığında değil statik alanda tutulur (2 x 512 bayt).

## Kayıt biçimi

512 bayt: `seq` (u32), `len` (u16), `reserved` (u16, 0), `data` (500 bayt, kalanı 0), `crc` (u32). CRC ilk 508 baytın
CRC-32'sidir (yansımalı 0xEDB88320, init ve xorout 0xFFFFFFFF).

## Sayfa dönüşümü

Bank 2'nin ilk 16 sayfası, sayfa başına 4, toplam 64 yuva. Yazma son kayıttan sonraki yuvaya yapılır. Yuva sayfa
başıysa sayfa silinir; değilse boş olmayan ya da ECC hatalı yuva atlanır. Son kaydın sayfası silinmez.

## Yazma sıklığı

Sıklık çağıranın işidir. 64 kayıtlık bir tur 16 sayfanın her birini bir kez siler; 10 000 silme çevrimi endurance
varsayımıyla yaklaşık 640 000 kayıt eder: bir tam şarj-deşarj en çok ~200 kayıt, boşta günde 144 kayıt. Endurance değeri
doğrulanmadı.
