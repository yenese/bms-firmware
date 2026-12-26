# estimation — Kestirim

Hücre bazlı SoC (EKF) ve SoH (kapasite) kestirimi; düşük SoC uyarısı için girdi üretir, anahtar kararı vermez.
FreeRTOS ve HAL çağırmaz; kuyruk ve zamanlama `system/`'in işidir (measurement ile aynı kalıp).

## Yapı

| Dosya | İçerik | Değiştirilir mi |
|---|---|---|
| `estimation.h/.c` | Bağlantı: `meas_bq_t` → üretilen kodun girişi, kodun çıkışı → `est_out_t`; bayat örnek, kaydın yüklenmesi ve alınması | Evet (firmware kodu, elle yazıldı) |
| `core/` (14 dosya) | Algoritma ve tablolar: EKF, ofset, R0, dinlenme, kapasite, kart tüketimi, kayıt içeriği | **Hayır** (Simulink modelinden üretilir) |

`core/` Simulink modelindeki `bms_karta_giden.slx`'ten Simulink Coder ve Embedded Coder (R2026b) ile üretildi
(26.12.2026). Elle değiştirilmez: değişiklik modelde yapılır, simülasyonla sınanır, kod yeniden üretilip 14 dosya birlikte
kopyalanır. Giriş noktası `bms_karta_giden_step()`; girişler `bms_karta_giden_U`, çıkışlar `bms_karta_giden_Y`. Dosya
başlarındaki "Academic License" notu kodun akademik MATLAB lisansıyla üretildiğini belirtir (ticari kullanım için değildir).

Önceki elle yazılmış çekirdeğin (`bms_kestirim.c/.h`, `bms_tablo.c`) yerini alır; adı aynı olan dosyalar yüzünden ikisi birlikte
duramaz. Sonuçlar ve kayıt biçimi aynıdır (sürüm 5, 352 B): flash'taki eski kayıt okunmaya devam eder.

## Arayüz (`estimation.h`)

- `estimation_init(saved, len)`: üretilen kodun durumunu sıfırlar; kod eski kaydı ilk adımda yükler. `saved` NULL ise kayıtsız başlar (`BMS_OK`). Kayıt verildiyse `len != EST_SAVE_BYTES` → `BMS_ERR_PARAM`,
  geçersiz kayıt (sürüm, CRC-32, aralık) → `BMS_ERR_CRC`; iki hatada da modül kayıtsız başlatılmıştır.
  `system_start()` içinde, FreeRTOS öncesi.
- `estimation_step(bq, fets_off, now_ms, out)`: her 100 ms, Estimation görevi. `bq` NULL olabilir (henüz örnek yok).
  `out` NULL ise hiçbir şey yapmaz; init yoksa `out` sıfır, `valid = false`.
- `estimation_prepare_shutdown()`: yalnızca gerçek kapanıştan hemen önce. Bir sonraki `estimation_step` biriken kapasite
  ölçümünü işler ve kayıt ister. Şu an çağıran yok.
- `estimation_save_due(out)`: üretilen kod kayıt istediyse bir kez `true`: SoC 1 puan değişti, yeni kapasite ölçüldü, 10 dk geçti
  ya da kapanış istendi.
- `estimation_clear_offset_learned(record, len)`: saklanan bir kayıtta yalnız "ofset öğrenildi" sözcüğünü (38.) 0 yapar ve
  CRC'yi yeniler; çalışan durum değişmez. Ofset sıfırlamada Storage görevi kullanır. **Firmware tarafında eklendi:**
  `estimation_simulink` paketinden `estimation.h/.c` yenilenirse korunmalıdır. Kayıttaki ofset değeri kalır, kalibrasyon
  ondan başlayarak yeniden yapılır.
- `estimation_save(buf, len)`: üretilen kodun son hazırladığı kaydı (352 B, CRC-32'li) `buf`'a kopyalar; `buf` NULL ya da kısa
  `BMS_ERR_PARAM`, init yok ya da henüz kayıt istenmedi `BMS_ERR_STATE`. Hizası önemli değil.

### Kalıcı kayıt

Estimation görevi kaydı `est_record`'a kopyalar, Storage görevi flash'a yazar; açılışta `system_start()` son kaydı
`estimation_init()`'e verir. Güç kesilirse en çok son 1 puanlık SoC değişimi kaybolur. Pil değiştirilirse eski kaydın SoH'si
kalır (gösterilen SoH yalnız azalır); bunun için CLI `est_reset` kullanılır.

`est_reset`: Comms görevi `estimation_request_reset()` ile istek bırakır, Estimation görevi bir sonraki adımından önce
`estimation_apply_reset()` ile uygular: üretilen kod kayıtsız açılıştaki gibi baştan başlar ve aynı adımda yeni kaydı hazırlar
(flash'taki eskisinin yerine geçer). Arada FET açılırsa istek düşer.

## Giriş eşlemesi

| Üretilen kodun girişi | Kaynak | Dönüşüm |
|---|---|---|
| `akim` (A, **deşarj +**) | `meas_bq_t.current_ma` (BQ CC2, mA, **şarj +**, 10 mA adım) | `-current_ma / 1000` |
| `hucre_gerilimi[k]` (V) | `meas_bq_t.cell_mv[k]` (mV) | `/ 1000` |
| `sicaklik` (°C) | `meas_bq_t.temp_dc[MEAS_TEMP_TS1]` (TS1, 0,1 °C) | `/ 10` |
| `mosfet_kapali` | `fets_off` (DSG, CHG, PRECHG pinleri kapalı) | 1 / 0 |
| `eski_kayit` | `estimation_init`'e verilen kayıt | aynen; yoksa 0 |
| `kapanis` | `estimation_prepare_shutdown`, `estimation_apply_reset` | bir adım 1 |

- Akım kaynağı BQ CC2'dir: iki yönü görür. ADC/INA240 yolu şarjda 0 okuduğu için kestirimde kullanılmaz.
- Örnek geçersizse (`valid = false`), yoksa ya da `now_ms - time_ms > 200 ms` ise akım, gerilim ve sıcaklık NaN verilir: kod son
  geçerli akımla saymayı sürdürür, gerilimi kullanmaz, `EST_F_MEAS_INVALID` ayarlanır.

### Üretilen kodun içinde olanlar (`estimation.c`'ye tekrar eklenmez)

- **Kart tüketimi, 50 mA:** kartın kendi akımı BQ'nun ölçtüğü `R_SH2`'den geçmez, sabit olarak eklenir. Eski
  `EST_STANDBY_MA` ayarı kalktı: **kartta ölçülünce (KART_TESTLERI #65) değer modelde değiştirilip kod yeniden üretilir.**
- **Ofset kalibrasyonu:** üç FET art arda en az 500 ms kapalı ve |akım| ≤ 500 mA (ya da ölçüm geçersiz) iken ilk 60 s boyunca
  ofset öğrenilir (`EST_F_OFFSET_CAL`), sonra yalnızca kart tüketimi sayılır. 15 s ölçümden sonra ofset öğrenilmiş sayılır ve hemen
  kayıt hazırlanır (kaydın 38. sözcüğü 1). `estimation_offset_learned()` bunu bildirir; resetten sonra kayıttaki ofset kullanılır.

### Dengeleme

Balans saati çalışırken alınan örnekte (`meas_bq_t.measured_while_balancing`) yalnız hücre gerilimleri NaN verilir; üretilen kod
bunu tanır: ölçülen akımı sayar, gerilim düzeltmesi yapmaz, `EST_F_MEAS_INVALID` kurmaz, kayıt zamanlaması sürer. Temiz
örnekte (saat en az 30 ms kapalı) normal davranış sürer. Share Bus'ın hücreler arası akımı sayılmıyor.

Sonuç: dengeleme sürerken 10 s'de yalnız ~100 ms temiz aralık vardır ve kod dinlenme süresini yalnız temiz adımlarda saydığı
için dinlenme (OCV) düzeltmesi pratikte çalışmaz; dengeleme kapanınca (ΔV eşiği, 2 saat sınırı) normale döner.

## Çıkış (`est_out_t`)

`soc`, `soc_min`, `soc_max`, `soc_sigma` (1σ), `cell_soc[8]`, `soh` (yumuşatılmış, yalnızca azalır), `soh_min`,
`cell_soh[8]`, `weakest_cell`, `remaining_ah` (ilk hücre boşalana kadar), `remaining_cycles`, `offset_ma`
(şarj +), `r0_ratio`, `flags` (`EST_F_*` = çekirdeğin `BMS_B_*`'ı), `valid`, `fail_count` (art arda geçersiz adım,
`UINT16_MAX`'ta doyar), `time_ms`. SoC/SoH `float`, 0–1 (`bms_soc_t`/`bms_soh_t`, K-05).

## Bellek ve süre

- Debug (-O0), bütün firmware, önceki çekirdeğe göre: +4,3 kB kod, +2,5 kB ilk değer verisi, +4,1 kB RAM. Tablolar RAM'dedir
  (modelde ayarlanabilir parametre).
- -Os: üretilen kod 9,1 kB + 2,5 kB tablo ve parametre, 6,2 kB RAM.
- Yığın (`.su`, -O0): görev 192 + üretilen kodun en derin zinciri ~650-700 B; toplam ~1 kB / 2 kB (kütüphane hariç). Kartta ölçülmedi.
- Adım süresi kartta ölçülmedi (KART_TESTLERI #63). Yazılımla yapılan `double` işlemleri vardır.

## Doğrulama (PC, 26.12.2026)

- `f38b8ab` sürümündeki `estimation.c` + elle yazılmış çekirdek ile aynı BQ örnekleri verildi: 8 simülasyon kaydı ve dengeleme,
  `est_reset`, bozuk/bayat ölçüm, rastgele kapanma, bozuk kayıt eklenmiş 24 deneme. Kayıt geri yüklenmediği sürece `est_out_t` bayt bayt aynı; kayıttan
  açılınca bilerek farklı (öğrenilmiş ofsete güvenilir).
- Gerçek `storage.c` ve sahte flash ile kayıt testi 5019, kart tüketimi testi 17, uç durumlar 72 kontrol: hepsi geçti.
- STM32CubeIDE 1.19 Debug ve Release derlemesi (`f38b8ab` üzerinde): 0 hata, 0 uyarı.
- **Kartta ve gerçek hücrede denenmedi.**

## Henüz yok

- Dengeleme akımının sayılması, düşük SoC uyarısı.
- Sıcaklığa göre OCV/R0 (tablolar 25 °C), gerçek hücre parametreleri (#43).

## İlgili gereksinimler

REQ-SW-012 (birimler), REQ-SW-010 (NULL/parametre), REQ-SW-019 (periyodik görev); kestirim gereksinimleri
matrise henüz eşlenmedi.
