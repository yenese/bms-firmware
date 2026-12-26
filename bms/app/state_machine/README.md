# state_machine — FET kararı

Koruma bitlerine, Katman 2 mandalına (PC6) ve komutlara göre CHG, DSG ve PRECHG FET'lerini sürer. FET'lere
yalnızca bu modül dokunur (`bsp_fet_on` / `bsp_fet_off`). Durum makinesi yok: CHG ve DSG iki bağımsız yön; yalnızca
DSG'nin ön şarj sırası için küçük bir adım değişkeni (`dsg_step`) tutulur. Kararlar PROJE_DURUMU K-28.

## Arayüz

- `statemachine_step(const sm_data_t *data)`: StateMachine görevi her uyanışta bir kez çağırır. NULL'da hiçbir
  şey yapmaz. PC6 yükselen kenarı EXTI kesmesiyle görevi hemen uyandırır; FET'leri yine yalnız bu fonksiyon kapatır,
  2 ms'lik yoklama yedektir.
- `bool statemachine_fault_waiting(void)`: bir yön arıza (`LATCHED_FAULTS`), PC6 ya da ön şarj zaman aşımı yüzünden
  komut bekliyorsa `true` (arıza LED'i `LED_FAULT`, kırmızı, için). Elle OFF sayılmaz; o yönün ON komutu kabul
  edilince silinir.
- `statemachine_init(bool wait_command, bool calibrate)`: açılışta bir kez, görev başlamadan çağrılır. `wait_command` `true` ise
  (watchdog reseti) iki yön ON komutu bekler. `calibrate` `true` ise (kayıtta öğrenilmiş akım ofseti yok) ve `wait_command` `false`
  ise açılış kalibrasyonu yapılır. FET'lere dokunmaz.
- `statemachine_latch_reset_count()`: açılıştan beri mandal silme denemesi (CAN `0x101` bayt 7).
  `statemachine_latch_reset_busy()`: darbe sürüyor; StateMachine görevi o sırada 1 ms'de bir çalışır.
- `sm_data_t`: `now_ms` (`HAL_GetTick`), `faults` (ADC | BQ koruma maskesi), `adc_valid`, `bq_valid`,
  `pack_n_mv` ve `adc_current_ma` (ADC ölçümü), `command`.
- `sm_command_t`: `CMD_NONE`, `CMD_CHG_ON`, `CMD_CHG_OFF`, `CMD_DSG_ON`, `CMD_DSG_OFF`, `CMD_ALL_ON`, `CMD_ALL_OFF`,
  `CMD_LATCH_RESET`.
  Komutlar `system_send_command()` ile kuyruğa yazılır (çağıran: UART CLI ve CAN).

## Arıza şablonları

| Şablon | Bitler | Anlamı |
|---|---|---|
| `CHG_BLOCKING` | CELL_OV, CHG_UT, CHG_OT, CHG_OC, CHG_TIMEOUT, DSG_UT, DSG_OT, SHUNT_OPEN, BQ_FAULT | CHG kapanır |
| `DSG_BLOCKING` | CELL_UV, I2T, OC_INST, ADC_FAULT, DSG_UT, DSG_OT, SHUNT_OPEN, BQ_FAULT | DSG ve PRECHG kapanır |
| `LATCHED_FAULTS` | OC_INST, CHG_OC, CHG_TIMEOUT, ADC_FAULT, SHUNT_OPEN, BQ_FAULT | Arıza geçince komut bekler |

`LATCHED_FAULTS`'ta olmayanlar (OV, UV, sıcaklıklar, I²t) geçince yön kendiliğinden açılır. Bitlerden gelmeyen iki
komut bekleyen durum: PC6 = 1 (iki yön) ve ön şarj zaman aşımı (DSG).

Protection bitleri koşul geçince kendini sildiği için "komut bekliyor" bilgisi burada tutulur: `chg_wait_cmd`,
`dsg_wait_cmd` (başlangıç `false`). FET'in açık olup olmadığı kaydedilmez; gerekirse pinden okunur.

## Her çalışmada

`safe_to_open` = PC6 = 0, mandal silme sırası çalışmıyor, ADC ve BQ verisi geçerli. Veri yokken koruma bitleri 0 görünür; bu yüzden geçerli veri
gelmeden hiçbir şey açılmaz.

1. **Kapat** (koşulsuz)
   - PC6 = 1: üç FET kapalı, iki bayrak `true`, ön şarj iptal.
   - Şarj engelli: CHG kapalı; engelleyen bit komut bekleyense `chg_wait_cmd = true`.
   - Deşarj engelli: DSG ve PRECHG kapalı, ön şarj iptal; komut bekleyense `dsg_wait_cmd = true`.
2. **Komut** (`handle_command`)
   - OFF: ilgili FET(ler) hemen kapanır (DSG'de PRECHG de, ön şarj iptal), bayrak `true`. Hiçbir şeye bakmaz.
   - ON: bayrağı yalnızca `safe_to_open` ve o yön engelli değilse siler; değilse komut reddedilir, bayrak kalır.
     Arıza sürerken gelen ON hatırlanmaz; arıza geçince yeniden gönderilir.
3. **Aç**
   - CHG: `safe_to_open`, açılış kalibrasyonu bitmiş, şarj engelli değil ve `chg_wait_cmd` yoksa açılır.
   - DSG: aynı koşullar ve `dsg_step == DSG_OFF` ise doğrudan açılmaz, ön şarj başlar.
4. **Ön şarj** (`update_dsg_step`)

Normal açılışta bayraklar `false` olduğu için ilk geçerli veride iki yön açılır (DSG ön şarjla); kayıtta öğrenilmiş akım ofseti yoksa 20 s sonra (açılış kalibrasyonu). Watchdog resetinden sonra `wait_command` ile iki yön ON komutu bekler. Açılış, arıza sonrası
kendiliğinden açılma ve komutla açma aynı 3. adımdan geçer; DSG hiçbir yoldan ön şarjsız açılamaz. Bitler hiçbir
zaman FET açmaz; kullanıcının OFF'u arıza olmasa da kalıcıdır.

## Açılış kalibrasyonu

Akım yolu kesikken ölçülen akım, akım sensörünün ofsetidir. FET'ler beklemede de açık kaldığı için estimation bunu ancak
FET'ler kapalı tutulursa öğrenebilir. Bu yüzden kayıtta öğrenilmiş ofset yoksa (`estimation_offset_learned()` false) ilk
`safe_to_open` anından sonra `LIM_BOOT_CAL_MS` (20 s) hiçbir FET açılmaz (`update_boot_cal`). Estimation 15 s ölçümden sonra
ofseti öğrenilmiş sayar ve hemen kaydeder; burada yalnız beklenir.

| Açılış | Davranış |
|---|---|
| Kayıt yok, bozuk ya da ofset öğrenilmemiş (ilk kurulum) | 20 s kapalı, sonra kendiliğinden açılır |
| Enerji kesilmesi, BOR, NRST; ofset kayıtlı | Beklenmez, ilk geçerli ölçümde ön şarjla açılır |
| Watchdog reseti | Kalibrasyon yapılmaz, ON komutu beklenir |
| Kalibrasyon sürerken reset | Kayıt henüz yoksa 20 s baştan başlar |

- **Bu 20 s boyunca paket çıkış vermez ve şarj olmaz**; ilk kurulum araç üzerinde değil, yerde yapılır. CAN durumu `IDLE`,
  arıza LED'i sönük kalır.
- "Öğrenildi" bilgisi olmayan eski kayıtla açılışta da bir kez beklenir.
- `est_reset` ofseti de siler. Ardından FET'ler en az 20 s kapalı tutulmalı ki yeniden öğrenilsin; yoksa bir sonraki açılış bekler.
- Ofseti yenilemek için: OFF komutu, en az 60 s bekle, ON.
- Süre ofsetin öğrenilip öğrenilmediğine bakmaz, dolunca FET'ler açılır. Öğrenilemediyse (ölçüm geçersiz ya da FET'ler
  kapalıyken 500 mA'den fazla akım) sonraki açılış yine 20 s bekler.
- Kapatma ve arızalar her zamanki gibi işlenir. Süre dolmadan gelen ON kabul edilir ama FET süre dolunca açılır; OFF gelirse
  süre dolunca da kapalı kalır.

20 s simülasyonla seçildi (rastgele sensör hatalarıyla 200'er koşu): paket SoC'sinde en kötü hata kalibrasyonsuz 2,46, 5 s
ile 1,74, 20 s ile 1,33 puan; tek hücrede 4,27, 3,10 ve 1,85 puan.

## Ön şarj

Yük tarafındaki kondansatörlere ani akımı önlemek için DSG her açılışta önce dirençli PRECHG yolundan geçer
(şartname Rev 3.4 §2.2). Sabitler `bms_limits.h`'de.

| `dsg_step` | Açık FET | Beklenen | Sonra |
|---|---|---|---|
| `DSG_OFF` | — | 3. adım açsın | PRECHG açılır → `DSG_PRECHG` |
| `DSG_PRECHG` | PRECHG | `precharge_ok`: ADC geçerli ve PACK_N < `LIM_PRECHG_DONE_MV` (2000 mV) | DSG açılır → `DSG_HANDOVER` |
| | | `LIM_PRECHG_TIMEOUT_MS` (100 ms) doldu | PRECHG kapanır, `dsg_wait_cmd = true` → `DSG_OFF` |
| `DSG_HANDOVER` | DSG + PRECHG | `LIM_PRECHG_OVERLAP_MS` (5 ms) | PRECHG kapanır → `DSG_ON` |
| `DSG_ON` | DSG | — | — |

Bozuk bir `dsg_step` değerinde DSG ve PRECHG kapanır, `DSG_OFF`. Ön şarj başladığı turda bitebilir (kondansatör
zaten doluysa). StateMachine en geç 2 ms'de bir çalıştığı için devir gerçekte 5–6 ms, zaman aşımı 100–102 ms sürer.

## Katman 2 mandalını silme

`CMD_LATCH_RESET` (şartname §2.1). PC10 10 ms HIGH, sonra LOW, 5 ms bekle. **PC10 HIGH iken 102 A donanım koruması
çalışmaz**; bu yüzden sıra bitene kadar `safe_to_open` false'tur ve hiçbir FET açılmaz. `system_halt()` de PC10'u LOW yapar.

Komut yalnız şu koşulların hepsinde kabul edilir, yoksa yok sayılır: PC6 = 1; üç FET kapalı; ADC ve BQ verisi geçerli;
arıza maskesi 0; ADC akımı ±2 A içinde; tetiklenmeden ve son denemeden beri 3 s geçti; açılıştan beri 3'ten az deneme.

Mandal silinince FET açılmaz, iki yön ON komutu bekler. Deneme sayısı yalnız reset'te sıfırlanır.

## Bilinen sınırlar

- Reddedilen komutun ayrı bildirimi yok.
- Kartta denenmedi; ön şarjın gerçek süresi direnç ve yük kondansatörüne bağlı, ölçülecek.
- PC10 → `~CLR` devresi donanım ekibince onaylanmadı (AS-10, KART_TESTLERI #71).
