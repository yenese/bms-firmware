# storage — Kalıcı kayıt

İç flash bank 2 üzerinde "en son kayıt" deposu (`storage.h/.c`). Kaydın içeriğini bilmez; ne kaydedileceği henüz
belli değil.

## Arayüz

| Fonksiyon | İşlev |
|---|---|
| `storage_init()` | Açılışta (`system_start`) bütün yuvaları tarar, son kaydı bulur. Kayıt yoksa da `BMS_OK` |
| `storage_write(data, len)` | 1–52 bayt yazar, geri okuyup karşılaştırır (uyuşmazsa `BMS_ERR_CRC`) |
| `storage_read(data, len)` | Son kaydı verir; `len` kaydın uzunluğuna eşit olmalı |

`storage_write` yalnız Storage görevinden çağrılır (kilit yok). Henüz çağıran yok.

## Kayıt biçimi

64 bayt: `seq` (u32), `len` (u16), `reserved` (u16, 0), `data` (52 bayt, kalanı 0), `crc` (u32). CRC ilk 60 baytın
CRC-32'sidir (yansımalı 0xEDB88320, init ve xorout 0xFFFFFFFF).

## Sayfa dönüşümü

Bank 2'nin ilk 16 sayfası, sayfa başına 32, toplam 512 yuva. Yazma son kayıttan sonraki yuvaya yapılır. Yuva sayfa
başıysa sayfa silinir; değilse boş olmayan ya da ECC hatalı yuva atlanır. Son kaydın sayfası silinmez.

## Yazma sıklığı

Sıklık çağıranın işidir. 512 kayıtlık bir tur 16 sayfanın her birini bir kez siler; 10 000 silme çevrimi endurance
varsayımıyla yaklaşık 5 milyon kayıt eder. Endurance değeri doğrulanmadı.
