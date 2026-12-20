# bms/ — BMS uygulama kodu

CubeMX'in ürettiği `Core/` ve `Drivers/` dışında kalan, projeye ait bütün kod burada (K-01).

| Klasör | İçerik |
|---|---|
| `app/measurement/` | Ölçüm: ADC ve AFE'den oku, geçerlilik (iletişim, CRC, bayat veri); makullük aralıkları henüz yok |
| `app/protection/` | Katman 1 koruma: eşikler, I²t, sıcaklık → şarj/deşarj izni |
| `app/estimation/` | Kestirim: EKF ile SoC, kapasite ile SoH (`estimation`; algoritma `core/`) |
| `app/state_machine/` | Durum makinesi: mod ve anahtar kararı (durumu yalnızca bu modül değiştirir) |
| `app/balancing/` | Share Bus aktif dengeleme (`balancing`) |
| `app/supervisor/` | Sistem gözetmeni (`supervisor`: watchdog, nabız LED'i) ve durum LED'leri (`leds`) |
| `app/comms/` | CAN mesajları: telemetri, komut alma (`can_msg`); UART test komut satırı (`cli`) |
| `app/storage/` | İç flash (bank 2) üzerinde "en son kayıt" deposu |
| `drivers/` | Çiplere özel kod: BQ76952, ADC, GPIO, UART, PWM, flash, CAN, watchdog |
| `common/` | Ortak tipler, birimler, hata kodları, eşikler |
| `system/` | Açılış, görevlerin oluşturulması, kesmeler (RTOS köprüsü) |

Kural: `app/` içindeki modüller donanıma doğrudan dokunmaz, her zaman `drivers/` üzerinden konuşur.
Ayrıntılı kararlar: `Bitirme1/PROJE_DURUMU.md` Bölüm 0. Kalan işler: `../docs/SONRA_BAKILACAK_KARARLAR.md`.
