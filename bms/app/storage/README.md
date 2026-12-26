# storage — Kalıcı kayıt

İç flash bank 2 üzerinde "en son kayıt" deposu (`storage.h/.c`) ve tek kalıcı kaydın biçimi (`storage_image_t`,
468 bayt). `storage_read/write` içeriği bilmez.

## Arayüz

| Fonksiyon | İşlev |
|---|---|
| `storage_init()` | Açılışta (`system_start`) bütün yuvaları tarar, son kaydı bulur. Kayıt yoksa da `BMS_OK` |
| `storage_write(data, len)` | 1–500 bayt yazar, geri okuyup karşılaştırır (uyuşmazsa `BMS_ERR_CRC`) |
| `storage_read(data, len)` | Son kaydı verir; `len` kaydın uzunluğuna eşit olmalı |

| `storage_image_load(image)` | Son kalıcı kaydı okur; eski 352 baytlık kaydı da kabul eder, yoksa `image` sıfırlanır |
| `storage_log_add_fault(log, mask, uptime_ms)` | Arızayı 8'lik halkaya yazar |
| `storage_log_count_discharge(total_mah, rest_ma_ms, current_ma, dt_ms)` | Deşarj akımını toplama ekler |
| `storage_request_reset(reset)` / `storage_take_reset_request()` | Sıfırlama isteğini bırakır (herhangi bir görev) / bir kez alır (Storage görevi) |

`storage_write` yalnız Storage görevinden çağrılır (kilit yok). Kayıtlar yığında değil statik alanda tutulur (2 x 512 bayt).

## Kalıcı kayıt (`storage_image_t`)

| Alan | Bayt | İçerik |
|---|---|---|
| `version` | 4 | `STORAGE_IMAGE_VERSION` = 1 |
| `est_len` | 4 | Kestirim bloğu uzunluğu: 0 (henüz yok) ya da 352 |
| `log.boot_count` | 4 | Açılış sayacı; her açılışta artar ve yazılır |
| `log.discharged_mah` | 4 | Toplam deşarj, BQ akımından (kart tüketimi dahil değil). Döngü = bu / 2500. CLI `est_reset` sıfırlar |
| `log.fault_total` | 4 | Şimdiye kadarki arıza kaydı sayısı; en yenisi `(fault_total - 1) % 8` |
| `log.faults[8]` | 96 | Koruma maskesi, açılış no, açılıştan beri ms |
| `est` | 352 | `estimation_save` çıktısı, opak (kendi sürümü ve CRC'si var) |

Eski biçim (yalnız 352 bayt kestirim) uzunluğundan tanınır: kestirim bloğu alınır, sayaçlar 0 başlar; ilk yazımda yeni
biçime geçilir. Eski firmware'e geri dönülürse yeni kaydı uzunluğundan reddeder ve kestirim kayıtsız başlar.

Yazım (Storage görevi): yeni kestirim kaydı gelince hemen; yalnız günlük değiştiyse (açılış, yeni arıza biti) en çok
`LIM_LOG_WRITE_MIN_MS` (5 s) aralıkla, başarısız yazım aynı aralıkla yinelenir. Henüz yazılmamış arızalar reset'te
kaybolur.

## Sıfırlama (CAN `0x08`/`0x09`, CLI `ofs_reset`/`full_reset`)

Storage görevi uygular (`system.c`, `reset_and_restart`); uygulama anında bir FET açıksa istek düşer. Bekleyen arıza olayları
ve bekleyen kestirim kaydı önce `image`'a alınır, değişiklik `image`'ın kopyasında yapılır:

| İstek | Silinen | Kalan |
|---|---|---|
| Ofset | Kestirim kaydındaki "ofset öğrenildi" bilgisi (`estimation_clear_offset_learned`) | SoC, SoH, kapasite, döngü, arıza kayıtları, açılış sayacı |
| Genel | Kestirim bloğu (`est_len` 0), toplam deşarj | Arıza kayıtları, açılış sayacı |

Kopya flash'a yazılabilirse yazılım reset'i yapılır ve açılışta 20 s ofset kalibrasyonu beklenir; I²t kovası korunur. Yazılamazsa
kart çalışmaya devam eder, istek düşer ve güncel `image` yeniden yazılır.

İlgili gereksinimler: REQ-COM-005, REQ-COM-006, REQ-SYS-024.

## Flash kayıt biçimi

512 bayt: `seq` (u32), `len` (u16), `reserved` (u16, 0), `data` (500 bayt, kalanı 0), `crc` (u32). CRC ilk 508 baytın
CRC-32'sidir (yansımalı 0xEDB88320, init ve xorout 0xFFFFFFFF).

## Sayfa dönüşümü

Bank 2'nin ilk 16 sayfası, sayfa başına 4, toplam 64 yuva. Yazma son kayıttan sonraki yuvaya yapılır. Yuva sayfa
başıysa sayfa silinir; değilse boş olmayan ya da ECC hatalı yuva atlanır. Son kaydın sayfası silinmez.

## Yazma sıklığı

Sıklık çağıranın işidir. 64 kayıtlık bir tur 16 sayfanın her birini bir kez siler; 10 000 silme çevrimi endurance
varsayımıyla yaklaşık 640 000 kayıt eder: bir tam şarj-deşarj en çok ~200 kayıt, boşta günde 144 kayıt. Endurance değeri
doğrulanmadı.
