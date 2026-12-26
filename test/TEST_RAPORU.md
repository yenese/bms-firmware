# SIL test raporu

Bu dosyayı `test/run_tests.sh` üretir; elle düzenlenmez.

- Tarih: 2026-12-27 00:11
- Commit: 019ce45
- Derleyici: gcc.exe (Rev4, Built by MSYS2 project) 16.2.0
- Derleme denetimi: 30 kaynak dosya -Wall -Wextra -Werror ile derlendi, 0 hatalı (bms/system/system.c kapsam dışı)
- **Sonuç: 1309 testten 1297 geçti, 12 kaldı, 0 süit derlenemedi**

| Süit | Test | Geçti | Kaldı |
|---|---|---|---|
| common | 25 | 25 | 0 |
| bsp_adc | 23 | 23 | 0 |
| bsp_can | 42 | 42 | 0 |
| bsp_flash | 23 | 23 | 0 |
| bsp_gpio | 29 | 29 | 0 |
| bsp_i2c | 14 | 14 | 0 |
| bsp_iwdg | 13 | 13 | 0 |
| bsp_pwm | 9 | 9 | 0 |
| bsp_uart | 16 | 16 | 0 |
| drv_bq | 119 | 119 | 0 |
| drv_bqprot | 39 | 39 | 0 |
| app_bal | 54 | 53 | 1 |
| app_bqprot | 17 | 17 | 0 |
| app_can | 216 | 216 | 0 |
| app_cli | 114 | 113 | 1 |
| app_est | 107 | 103 | 4 |
| app_meas | 59 | 59 | 0 |
| app_prot | 90 | 84 | 6 |
| app_sm | 145 | 145 | 0 |
| app_stor | 80 | 80 | 0 |
| app_sup | 34 | 34 | 0 |
| sys_cells | 27 | 27 | 0 |
| sys_rtos | 14 | 14 | 0 |

## common

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-COM-BYQ-001 | Yeni kuyruk boştur: okuma 0 bayt döner, tampona yazmaz | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-002 | Yazılan baytlar aynı sırayla okunur | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-003 | İstenenden az veri varsa yalnız olan kadarı okunur | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-004 | Kısmi okumadan sonra kalan baytlar kaldığı yerden gelir | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-005 | Kapasite 255 bayttır; fazlası atılır | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-006 | Dolu kuyruğa yazma 0 döner ve eski veriyi bozmaz | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-007 | Dolu kuyruktan bir bayt okununca tam bir bayt yer açılır | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-008 | Halka sonunu aşan yazma ve okuma sırayı korur | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-009 | Binlerce bayt parça parça geçirilince kayıp ya da bozulma olmaz | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-010 | 0 uzunluklu yazma ve okuma hiçbir şeyi değiştirmez | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-011 | queue_init dolu kuyruğu boşaltır | altyapı (UART alma) | GEÇTİ |
| T-COM-BYQ-012 | NULL kuyruk ya da tamponla çağrılar çökmez, 0 döner | REQ-SW (parametre denetimi) | GEÇTİ |
| T-COM-TMR-001 | Başlatılan zamanlayıcı etkin olur ve başlangıç anını saklar | altyapı | GEÇTİ |
| T-COM-TMR-002 | Geçen süre, şimdiki zaman ile başlangıcın farkıdır | altyapı | GEÇTİ |
| T-COM-TMR-003 | Sürenin 1 ms eksiğinde süre dolmuş sayılmaz | K-15 | GEÇTİ |
| T-COM-TMR-004 | Tam süre dolduğu anda süre dolmuş sayılır (eşik dahil) | K-15 | GEÇTİ |
| T-COM-TMR-005 | Süre 1 ms aşılınca süre dolmuş kalır | K-15 | GEÇTİ |
| T-COM-TMR-006 | Süresi 0 olan zamanlayıcı başlatıldığı anda dolar | altyapı | GEÇTİ |
| T-COM-TMR-007 | uint32 taşmasında (0xFFFFFFF0 -> 0x10) geçen süre 32 ms hesaplanır | altyapı | GEÇTİ |
| T-COM-TMR-008 | Taşma üzerinden süre sınırı doğru: 31 ms dolmaz, 32 ms dolar | altyapı | GEÇTİ |
| T-COM-TMR-009 | Taşmadan hemen önce süre dolmamışsa yanlışlıkla dolmuş görünmez | altyapı | GEÇTİ |
| T-COM-TMR-010 | Durdurulan zamanlayıcı etkin değildir, geçen süresi 0'dır | altyapı | GEÇTİ |
| T-COM-TMR-011 | Durdurulan ya da hiç başlatılmayan zamanlayıcının süresi dolmaz | altyapı | GEÇTİ |
| T-COM-TMR-012 | Yeniden başlatma süreyi baştan saydırır | K-15 | GEÇTİ |
| T-COM-TMR-013 | NULL zamanlayıcıyla çağrılar çökmez, süre 0 ve dolmamış döner | REQ-SW (parametre denetimi) | GEÇTİ |

## bsp_adc

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-BSP-ADC-001 | Başlatma: kalibrasyon, 3 kanallı DMA ve TIM7 başlatılır | REQ-SW-019, K-18 | GEÇTİ |
| T-BSP-ADC-002 | İkinci başlatma BMS_ERR_STATE döner ve donanıma yeniden dokunmaz | K-18 | GEÇTİ |
| T-BSP-ADC-003 | Kalibrasyon hatası BMS_ERR_COMM döner; DMA ve zamanlayıcı başlatılmaz | REQ-SW-010, K-18 | GEÇTİ |
| T-BSP-ADC-004 | DMA başlatma BUSY ise BMS_ERR_BUSY döner; zamanlayıcı başlatılmaz | REQ-SW-010, K-18 | GEÇTİ |
| T-BSP-ADC-005 | Zamanlayıcı zaman aşımında BMS_ERR_TIMEOUT döner ve okuma BMS_ERR_STATE kalır | REQ-SW-010, K-18 | GEÇTİ |
| T-BSP-ADC-006 | Başarısız başlatmadan sonra tekrar denemek BMS_ERR_STATE döner | K-18 | GEÇTİ |
| T-BSP-ADC-007 | Başlatılmadan okuma BMS_ERR_STATE döner | REQ-SW-010, K-18 | GEÇTİ |
| T-BSP-ADC-008 | NULL çıkış işaretçisi BMS_ERR_PARAM döner | REQ-SW-010 | GEÇTİ |
| T-BSP-ADC-009 | Henüz örnek yokken okuma BMS_ERR_STATE döner ve çıkışa yazmaz | K-18 | GEÇTİ |
| T-BSP-ADC-010 | Tarama sonrası PACK, akım, VREFINT, sıra ve zaman doğru alanlarda okunur | REQ-SW-019, K-18, Şartname §3.2 | GEÇTİ |
| T-BSP-ADC-011 | Her taramada sıra bir artar ve son örnek okunur | K-18 | GEÇTİ |
| T-BSP-ADC-012 | DMA tamponu değişse de tarama tamamlanmadan okunan değerler değişmez | REQ-SW-014, K-18 | GEÇTİ |
| T-BSP-ADC-013 | 10 ms yaşındaki örnek hâlâ geçerlidir | REQ-SW-025, REQ-PRT-012, K-18 | GEÇTİ |
| T-BSP-ADC-014 | 11 ms yaşındaki örnek BMS_ERR_TIMEOUT döner ve çıkışa yazılmaz | REQ-SW-025, REQ-PRT-012, K-18 | GEÇTİ |
| T-BSP-ADC-015 | Hiç örnek gelmezse başlatmadan 10 ms sonra STATE, 11 ms sonra TIMEOUT döner | K-18 | GEÇTİ |
| T-BSP-ADC-016 | Bayat kalan ADC yeni örnek gelince yeniden okunur | REQ-SW-025, K-18 | GEÇTİ |
| T-BSP-ADC-017 | Tick sayacı taşarken 10 ms geçerli, 11 ms bayat sayılır | REQ-SW-025, K-18 | GEÇTİ |
| T-BSP-ADC-018 | Okuma kesmeleri kapatıp önceki PRIMASK değerini geri yükler | REQ-SW-014, K-18 | GEÇTİ |
| T-BSP-ADC-019 | Kayıtlı bildirim her taramada, yeni veri yazıldıktan sonra çağrılır | REQ-SW-014, K-24 | GEÇTİ |
| T-BSP-ADC-020 | NULL ile kaldırılan bildirim çağrılmaz, örnek yine güncellenir | K-24 | GEÇTİ |
| T-BSP-ADC-021 | Başka bir ADC'nin tamamlanma kesmesi yok sayılır | REQ-SW-025, K-18 | GEÇTİ |
| T-BSP-ADC-022 | VREFINT 0 ise VDDA 0 döner (sıfıra bölme yok) | REQ-SW-025, K-18 | GEÇTİ |
| T-BSP-ADC-023 | VDDA fabrika VREFINT kalibrasyonundan 3000 mV referansla hesaplanır | K-18 | GEÇTİ |

## bsp_can

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-BSP-CAN-001 | Filtre yalnız verilen 11 bit kimliği tam maskeyle RX FIFO0'a alır | K-29, REQ-COM-001, KART_TESTLERI 75 | GEÇTİ |
| T-BSP-CAN-002 | Eşleşmeyen standart/genişletilmiş ve remote çerçeveler donanımda reddedilir | K-29, REQ-COM-008, KART_TESTLERI 75 | GEÇTİ |
| T-BSP-CAN-003 | Alma, kayıp ve bus-off bildirimleri açılır ve FDCAN başlatılır | REQ-COM-001, REQ-COM-007, KART_TESTLERI 58 | GEÇTİ |
| T-BSP-CAN-004 | 11 biti aşan alma kimliği BMS_ERR_PARAM döner ve başlatma hakkı harcanmaz | REQ-SW-010, K-29 | GEÇTİ |
| T-BSP-CAN-005 | İkinci başlatma BMS_ERR_STATE döner ve filtreyi değiştirmez | REQ-SW-010 | GEÇTİ |
| T-BSP-CAN-006 | HAL_FDCAN_Init hatasında BMS_ERR_COMM döner, filtre ve başlatma yapılmaz | REQ-SW-010 | GEÇTİ |
| T-BSP-CAN-007 | Filtre ayarı hatasında başlatma durur ve hata döner | REQ-SW-010 | GEÇTİ |
| T-BSP-CAN-008 | Global filtre hatasında bildirim açılmaz ve FDCAN başlatılmaz | REQ-SW-010, K-29 | GEÇTİ |
| T-BSP-CAN-009 | Bildirim açma hatasında FDCAN başlatılmaz | REQ-SW-010 | GEÇTİ |
| T-BSP-CAN-010 | Başlatma hatasından sonra bütün fonksiyonlar BMS_ERR_STATE / 0 döner | REQ-SW-010, REQ-COM-007 | GEÇTİ |
| T-BSP-CAN-011 | Başlatılmadan gönderme ve kurtarma BMS_ERR_STATE döner | REQ-SW-010 | GEÇTİ |
| T-BSP-CAN-012 | Gönderilen çerçeve 11 bit kimlikli klasik CAN veri çerçevesidir (BRS/FD kapalı) | REQ-COM-001, Şartname §4.1 | GEÇTİ |
| T-BSP-CAN-013 | 0..8 arası her DLC doğru HAL koduyla gönderilir | REQ-COM-001 | GEÇTİ |
| T-BSP-CAN-014 | NULL, 11 biti aşan kimlik ve DLC 9 BMS_ERR_PARAM döner, hiçbir şey gönderilmez | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-BSP-CAN-015 | Gönderme kuyruğu doluysa beklemeden BMS_ERR_BUSY döner | REQ-SW-003, REQ-COM-008, KART_TESTLERI 62 | GEÇTİ |
| T-BSP-CAN-016 | Bus-off'ta gönderme BMS_ERR_COMM döner ve kuyruğa çerçeve konmaz | REQ-COM-007, KART_TESTLERI 61 | GEÇTİ |
| T-BSP-CAN-017 | HAL kuyruğa ekleme hatası BMS_ERR_COMM olarak döner | REQ-SW-010 | GEÇTİ |
| T-BSP-CAN-018 | Alınan çerçeve kimlik, DLC, veri ve alma zamanıyla okunur; kalan baytlar 0 | REQ-COM-001, KART_TESTLERI 58 | GEÇTİ |
| T-BSP-CAN-019 | Kuyruk yuvası yeniden kullanılınca önceki çerçevenin baytları sızmaz | REQ-SW-025 | GEÇTİ |
| T-BSP-CAN-020 | DLC 15 (64 bayt kopyalanan) klasik çerçeve çökmeden 8 bayt olarak okunur | REQ-SW-008, REQ-SW-025, KART_TESTLERI 60 | GEÇTİ |
| T-BSP-CAN-021 | Genişletilmiş kimlikli ve remote çerçeveler yazılımda da kuyruğa alınmaz | REQ-SW-025, K-29 | GEÇTİ |
| T-BSP-CAN-022 | Bir kesmede en çok 3 çerçeve (donanım FIFO derinliği) alınır | REQ-SW-003 | GEÇTİ |
| T-BSP-CAN-023 | FIFO'dan okuma hatasında döngü biter, kuyruğa çöp yazılmaz | REQ-SW-010 | GEÇTİ |
| T-BSP-CAN-024 | Okuma geliş sırasını korur ve istenen sayıdan fazlasını almaz | REQ-COM-001 | GEÇTİ |
| T-BSP-CAN-025 | NULL tampon ve max 0 ile okuma 0 döner, kuyruk bozulmaz | REQ-SW-010 | GEÇTİ |
| T-BSP-CAN-026 | Okuma kesmeleri kapatıp PRIMASK'i eski değerine döndürür | REQ-SW-014 | GEÇTİ |
| T-BSP-CAN-027 | Kuyruk 31 çerçeve tutar; fazlası atılır, eskiler korunur ve rx_dropped sayılır | REQ-COM-008, K-29, KART_TESTLERI 59 | GEÇTİ |
| T-BSP-CAN-028 | rx_dropped 65535'te doyar, sıfıra dönmez | REQ-SW-025 | GEÇTİ |
| T-BSP-CAN-029 | Donanım FIFO kaybı rx_lost sayılır; yalnız kayıp kesmesi bildirimi çağırmaz | REQ-COM-008, KART_TESTLERI 59 | GEÇTİ |
| T-BSP-CAN-030 | Kayıp ve yeni mesaj aynı kesmede gelirse ikisi de işlenir | REQ-COM-008 | GEÇTİ |
| T-BSP-CAN-031 | rx_lost 65535'te doyar | REQ-SW-025 | GEÇTİ |
| T-BSP-CAN-032 | Alma bildirimi kayıtlıyken kesmede çağrılır, NULL ile kaldırılınca çağrılmaz | REQ-SW-014 | GEÇTİ |
| T-BSP-CAN-033 | Başka bir FDCAN tutamacının alma ve hata kesmeleri yok sayılır | REQ-SW-025 | GEÇTİ |
| T-BSP-CAN-034 | Durum: bus-off, error passive, warning ve hata sayaçları HAL'den aktarılır | REQ-COM-002, KART_TESTLERI 62 | GEÇTİ |
| T-BSP-CAN-035 | Durum okumada NULL BMS_ERR_PARAM döner | REQ-SW-010 | GEÇTİ |
| T-BSP-CAN-036 | Bus-off'a girişte sayaç artar, çıkış bildirimi (BO temiz) saymaz | REQ-COM-007, REQ-COM-005 | GEÇTİ |
| T-BSP-CAN-037 | Bus-off biti olmayan hata kesmesi sayacı artırmaz | REQ-COM-007 | GEÇTİ |
| T-BSP-CAN-038 | bus_off_count 65535'te doyar | REQ-SW-025 | GEÇTİ |
| T-BSP-CAN-039 | Hat sağlamken kurtarma çağrısı FDCAN'i durdurmaz | REQ-COM-007, K-29 | GEÇTİ |
| T-BSP-CAN-040 | Bus-off'ta kurtarma Stop ve Start yapar, sonra gönderme yeniden çalışır | REQ-COM-007, K-29, Şartname §4.1, KART_TESTLERI 61 | GEÇTİ |
| T-BSP-CAN-041 | Kurtarmada Stop hatası dönerse Start çağrılmaz ve hata döner | REQ-SW-010 | GEÇTİ |
| T-BSP-CAN-042 | Kurtarmada Start hatası çağırana döner, sınırsız yeniden denenebilir | REQ-SW-010, K-29 | GEÇTİ |

## bsp_flash

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-BSP-FLASH-001 | Başlatılmadan silme, yazma ve okuma BMS_ERR_STATE döner | REQ-SW-010, K-22 | GEÇTİ |
| T-BSP-FLASH-002 | DBANK biti kapalıysa başlatma ve sonraki işlemler BMS_ERR_STATE döner | K-22, REQ-SW-020, KART_TESTLERI 17 | GEÇTİ |
| T-BSP-FLASH-003 | DBANK açıksa başlatma BMS_OK döner, flash'a yazmaz | K-22 | GEÇTİ |
| T-BSP-FLASH-004 | Silme bank 2'de istenen tek sayfayı siler, bayrakları temizler ve kilitler | REQ-COM-005, K-22 | GEÇTİ |
| T-BSP-FLASH-005 | Son sayfa (127) silinir; 128 ve üstü BMS_ERR_PARAM döner | REQ-SW-010, K-22 | GEÇTİ |
| T-BSP-FLASH-006 | Silmede kilit açma hatası: silme çağrılmaz, hata döner | REQ-SW-010, K-22 | GEÇTİ |
| T-BSP-FLASH-007 | Silme zaman aşımı BMS_ERR_TIMEOUT döner ve flash yine kilitlenir | REQ-SW-010, K-22 | GEÇTİ |
| T-BSP-FLASH-008 | Yazılan double word'ler bank 2'de doğru offset'e gider ve geri okunur | REQ-COM-005, K-22 | GEÇTİ |
| T-BSP-FLASH-009 | Hizasız kaynak tamponundan yazma veriyi bozmaz | REQ-SW-002, K-22 | GEÇTİ |
| T-BSP-FLASH-010 | 8'e hizalı olmayan offset ile yazma BMS_ERR_PARAM döner | REQ-SW-010, K-22 | GEÇTİ |
| T-BSP-FLASH-011 | Uzunluk 0 ya da 8'in katı değilse yazma BMS_ERR_PARAM döner | REQ-SW-010, K-22 | GEÇTİ |
| T-BSP-FLASH-012 | Alanın son 8 baytı yazılır; sınırı aşan ya da taşan offset reddedilir | REQ-SW-025, K-22 | GEÇTİ |
| T-BSP-FLASH-013 | Yazmada kilit açma hatası: programlama yapılmaz | REQ-SW-010, K-22 | GEÇTİ |
| T-BSP-FLASH-014 | Yazma ortasında hata: döngü durur, hata döner, flash kilitlenir | REQ-SW-010, REQ-SW-025, K-22 | GEÇTİ |
| T-BSP-FLASH-015 | Silinmemiş alana yazma hata döner, eski veri korunur | K-22 | GEÇTİ |
| T-BSP-FLASH-016 | Okuma hizasız offset ve uzunlukla çalışır | K-22 | GEÇTİ |
| T-BSP-FLASH-017 | Okuma sınırları: son bayt okunur; NULL, uzunluk 0 ve alan dışı reddedilir | REQ-SW-010, K-22 | GEÇTİ |
| T-BSP-FLASH-018 | Okuma sırasında bank 2 ECC çift hatası NMI'da temizlenir ve BMS_ERR_CRC döner | REQ-SW-024, REQ-SW-025, K-22, KART_TESTLERI 22 | GEÇTİ |
| T-BSP-FLASH-019 | ECC hatalı okumadan sonraki temiz okuma BMS_OK döner | K-22 | GEÇTİ |
| T-BSP-FLASH-020 | Bank 1'deki (program kodu) ECC hatası yutulmaz: false döner, bayrağa dokunulmaz | K-22, REQ-SW-021 | GEÇTİ |
| T-BSP-FLASH-021 | System flash ECC hatası yutulmaz: false döner | K-22 | GEÇTİ |
| T-BSP-FLASH-022 | ECC dışı NMI'da (ECCD temiz) false döner | K-22 | GEÇTİ |
| T-BSP-FLASH-023 | Silinen sayfa yeniden yazılabilir (silme-yazma-okuma turu) | REQ-COM-005, K-22 | GEÇTİ |

## bsp_gpio

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-BSP-GPIO-001 | Heartbeat LED'i aç/kapa yalnız PB10'u sürer | K-16, K-24, Şartname §1 | GEÇTİ |
| T-BSP-GPIO-002 | Arıza LED'i aç/kapa yalnız PB11'i sürer | REQ-COM-002, K-24, Şartname §1 | GEÇTİ |
| T-BSP-GPIO-003 | DSG LED'i aç/kapa yalnız PE2'yi sürer | K-16, K-28 | GEÇTİ |
| T-BSP-GPIO-004 | CHG LED'i aç/kapa yalnız PE3'ü sürer | K-16, K-28 | GEÇTİ |
| T-BSP-GPIO-005 | BAL LED'i aç/kapa yalnız PE4'ü sürer | K-16, K-28 | GEÇTİ |
| T-BSP-GPIO-006 | LED toggle her çağrıda pini tersler | K-16, K-24 | GEÇTİ |
| T-BSP-GPIO-007 | Geçersiz LED değeri (LED_COUNT, -1) için hiçbir pine yazılmaz | REQ-SW-010, K-16 | GEÇTİ |
| T-BSP-GPIO-008 | DSG FET'i aç/kapa yalnız PC7'yi sürer, okuma aynı durumu verir | REQ-SYS-018, K-16, Şartname §1 | GEÇTİ |
| T-BSP-GPIO-009 | CHG FET'i aç/kapa yalnız PC8'i sürer, okuma aynı durumu verir | REQ-SYS-018, K-16, Şartname §1 | GEÇTİ |
| T-BSP-GPIO-010 | Ön şarj FET'i aç/kapa yalnız PC9'u sürer, okuma aynı durumu verir | REQ-SYS-018, K-16, Şartname §1 | GEÇTİ |
| T-BSP-GPIO-011 | Hiçbir çağrı yapılmadan bütün FET'ler kapalı okunur | REQ-SYS-018, K-28 | GEÇTİ |
| T-BSP-GPIO-012 | Bir FET kapatılınca diğer açık FET'ler açık kalır | K-16, K-28 | GEÇTİ |
| T-BSP-GPIO-013 | FET okuması pinin gerçek seviyesidir: pin dışarıdan LOW ise kapalı okunur | K-28, REQ-SW-025 | GEÇTİ |
| T-BSP-GPIO-014 | Geçersiz FET değeri için yazılmaz ve okuma false döner | REQ-SW-010, K-16 | GEÇTİ |
| T-BSP-GPIO-015 | Katman 2 pini PC6 ham okunur: HIGH 1, LOW 0 | REQ-HW-011, K-28, Şartname §2.1 | GEÇTİ |
| T-BSP-GPIO-016 | BQ ALERT pini PC11 ham okunur, aktif seviyeye çevrilmez (HIGH 1, LOW 0) | K-28, Şartname §1 | GEÇTİ |
| T-BSP-GPIO-017 | Geçersiz pin değeri için okuma 0 döner | REQ-SW-010, K-28 | GEÇTİ |
| T-BSP-GPIO-018 | Mandal sıfırlama açma yalnız PC10'u HIGH yapar, kapatma LOW yapar | REQ-HW-010, REQ-HW-011, Şartname §2.1, KART_TESTLERI 71 | GEÇTİ |
| T-BSP-GPIO-019 | Bekleme fonksiyonu verilmemişse BQ darbesi HAL_Delay ile 10 ms sürer, PC12 LOW biter | K-28, K-33, Şartname §3, KART_TESTLERI 73 | GEÇTİ |
| T-BSP-GPIO-020 | Verilen bekleme fonksiyonu 10 ms ile bir kez, PC12 HIGH iken çağrılır; HAL_Delay kullanılmaz | K-33, Şartname §3, KART_TESTLERI 73 | GEÇTİ |
| T-BSP-GPIO-021 | Bekleme fonksiyonu NULL ile kaldırılınca yeniden HAL_Delay kullanılır | K-33 | GEÇTİ |
| T-BSP-GPIO-022 | BQ darbesi FET çıkışlarını değiştirmez | K-28, Şartname §3 | GEÇTİ |
| T-BSP-GPIO-023 | PC6 kesmesi yalnız fault geri çağrısını bir kez çalıştırır | REQ-HW-011, K-28, Şartname §2.1, KART_TESTLERI 48 | GEÇTİ |
| T-BSP-GPIO-024 | PC11 kesmesi yalnız alert geri çağrısını bir kez çalıştırır | K-28, Şartname §1 | GEÇTİ |
| T-BSP-GPIO-025 | Tanımsız EXTI pini hiçbir geri çağrıyı çalıştırmaz | REQ-SW-025 | GEÇTİ |
| T-BSP-GPIO-026 | Geri çağrı kaydedilmeden gelen PC6/PC11 kesmesi çökmeden yok sayılır | REQ-SW-010 | GEÇTİ |
| T-BSP-GPIO-027 | NULL ile kaldırılan geri çağrılar artık çağrılmaz | K-28 | GEÇTİ |
| T-BSP-GPIO-028 | Yeniden kayıt eski geri çağrının yerine geçer | altyapı (kesme bildirimi) | GEÇTİ |
| T-BSP-GPIO-029 | PC6 kesmesi BSP içinde FET pinlerine dokunmaz, yalnız bildirir | K-28, REQ-SYS-003 | GEÇTİ |

## bsp_i2c

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-BSP-I2C-001 | Yazma: 7 bit adres sola kaydırılır, veri ve zaman aşımı aynen iletilir | REQ-SW-003, K-10, KART_TESTLERI 54 | GEÇTİ |
| T-BSP-I2C-002 | Okuma: alınan baytlar tampona yazılır | K-10 | GEÇTİ |
| T-BSP-I2C-003 | Yazmaç okuma: yazmaç adresi ve uzunluk doğru iletilir | K-10 | GEÇTİ |
| T-BSP-I2C-004 | Yazmaç yazma: yazmaç adresi ve veri doğru iletilir | K-10 | GEÇTİ |
| T-BSP-I2C-005 | En büyük 7 bit adres (0x7F) 0xFE olarak gönderilir | REQ-SW-012 | GEÇTİ |
| T-BSP-I2C-006 | NULL nesne dört fonksiyonda da BMS_ERR_PARAM döner, hatta işlem olmaz | REQ-SW-010 | GEÇTİ |
| T-BSP-I2C-007 | NULL HAL tutamacı dört fonksiyonda da BMS_ERR_PARAM döner | REQ-SW-010 | GEÇTİ |
| T-BSP-I2C-008 | NULL tampon dört fonksiyonda da BMS_ERR_PARAM döner | REQ-SW-010 | GEÇTİ |
| T-BSP-I2C-009 | Uzunluk 0 dört fonksiyonda da BMS_ERR_PARAM döner | REQ-SW-010 | GEÇTİ |
| T-BSP-I2C-010 | HAL_ERROR (NACK) BMS_ERR_COMM döner, BSP tekrar denemez | REQ-SW-017, REQ-SW-025 | GEÇTİ |
| T-BSP-I2C-011 | HAL_BUSY (takılı hat) BMS_ERR_BUSY döner | REQ-SW-017, REQ-SW-025, KART_TESTLERI 73 | GEÇTİ |
| T-BSP-I2C-012 | HAL_TIMEOUT BMS_ERR_TIMEOUT döner | REQ-SW-003, REQ-SW-017 | GEÇTİ |
| T-BSP-I2C-013 | Sıfırlama PE'yi kapatıp açar, diğer CR1 ayarlarını korur | K-28, REQ-SW-025, KART_TESTLERI 73 | GEÇTİ |
| T-BSP-I2C-014 | NULL nesne ya da NULL tutamaçla sıfırlama hiçbir şey yapmaz | REQ-SW-010 | GEÇTİ |

## bsp_iwdg

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-BSP-IWDG-001 | Başlatma debug'da donmayı açar ve CubeMX başlatmasını bir kez çağırır | REQ-SW-016, K-21, KART_TESTLERI 32 | GEÇTİ |
| T-BSP-IWDG-002 | İkinci başlatma BMS_ERR_STATE döner ve donanımı yeniden kurmaz | REQ-SW-016, K-21 | GEÇTİ |
| T-BSP-IWDG-003 | MX_IWDG_Init içinden (hata yolu) yeniden giriş BMS_ERR_STATE alır, döngü olmaz | REQ-SW-004, K-24, KART_TESTLERI 35 | GEÇTİ |
| T-BSP-IWDG-004 | Başlatılmadan besleme BMS_ERR_STATE döner ve sayaç yenilenmez | REQ-SW-016, K-21 | GEÇTİ |
| T-BSP-IWDG-005 | Başladıktan sonra her besleme çağrısı watchdog'u bir kez yeniler | REQ-SW-016, REQ-SW-023, KART_TESTLERI 30 | GEÇTİ |
| T-BSP-IWDG-006 | Besleme HAL hataları BMS durum koduna çevrilir | REQ-SW-010 | GEÇTİ |
| T-BSP-IWDG-007 | IWDG reset bayrağı yalnız by_watchdog'u true yapar ve bayraklar temizlenir | REQ-SW-016, REQ-COM-005, KART_TESTLERI 74 | GEÇTİ |
| T-BSP-IWDG-008 | BOR (güç açılışı) bayrağı yalnız by_power_loss'u true yapar | REQ-COM-005, K-29 | GEÇTİ |
| T-BSP-IWDG-009 | İki bayrak birlikteyse ikisi de true döner | K-29 | GEÇTİ |
| T-BSP-IWDG-010 | Bayrak yoksa (ör. NRST ya da yazılım reset'i) ikisi de false döner | K-29 | GEÇTİ |
| T-BSP-IWDG-011 | Reset nedeni ikinci okumada görünmez (bayraklar ilk okumada silinir) | K-21 | GEÇTİ |
| T-BSP-IWDG-012 | NULL parametreler atlanır, bayraklar yine temizlenir | REQ-SW-010 | GEÇTİ |
| T-BSP-IWDG-013 | bsp_iwdg_reset_mcu yazılım reset'ini bir kez ister | K-31 | GEÇTİ |

## bsp_pwm

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-BSP-PWM-001 | Açılışta balans saati kapalı okunur ve kendiliğinden başlamaz | REQ-HW-013, K-19 | GEÇTİ |
| T-BSP-PWM-002 | Açma TIM1 kanalını başlatır, debug'da donmayı kurar ve açık okunur | REQ-HW-007, REQ-HW-013, K-19, KART_TESTLERI 26 | GEÇTİ |
| T-BSP-PWM-003 | Açıkken tekrar açma BMS_OK döner, HAL yeniden başlatılmaz | K-19 | GEÇTİ |
| T-BSP-PWM-004 | Kapatma saati durdurur ve kapalı okunur | REQ-HW-013, K-19 | GEÇTİ |
| T-BSP-PWM-005 | Kapalıyken kapatma BMS_OK döner, HAL Stop çağrılmaz | K-19 | GEÇTİ |
| T-BSP-PWM-006 | Kapatıp yeniden açma saati tekrar başlatır (10 s ölçüm duraklaması) | REQ-HW-015, Şartname §3.3 | GEÇTİ |
| T-BSP-PWM-007 | Başlatma HAL hatasında hata döner ve saat kapalı okunur | REQ-SW-010, K-19 | GEÇTİ |
| T-BSP-PWM-008 | Durdurma HAL hatasında hata döner, saat açık okunmaya devam eder | REQ-SW-010, REQ-HW-013 | GEÇTİ |
| T-BSP-PWM-009 | Açık/kapalı bilgisi HAL kanal durumundan okunur, ayrı bayraktan değil | K-19, REQ-SW-025 | GEÇTİ |

## bsp_uart

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-BSP-UART-001 | Başlatma ilk alma kesmesini kurar | K-17 | GEÇTİ |
| T-BSP-UART-002 | Alma kurulamazsa başlatma HAL hatasını döner | REQ-SW-010, K-17 | GEÇTİ |
| T-BSP-UART-003 | Gönderme baytları 100 ms zaman aşımıyla aynen iletir | REQ-SW-003, K-17, KART_TESTLERI 28 | GEÇTİ |
| T-BSP-UART-004 | NULL veri ve uzunluk 0 BMS_ERR_PARAM döner | REQ-SW-010 | GEÇTİ |
| T-BSP-UART-005 | Gönderme HAL hataları BMS durum koduna çevrilir | REQ-SW-010 | GEÇTİ |
| T-BSP-UART-006 | Metin gönderme sonlandırıcı sıfır hariç bütün karakterleri yollar | K-17 | GEÇTİ |
| T-BSP-UART-007 | NULL ve boş metin BMS_ERR_PARAM döner, hatta bir şey çıkmaz | REQ-SW-010 | GEÇTİ |
| T-BSP-UART-008 | 65535 karakter gönderilir; 65536 karakter uzunluk taşmadan reddedilir | REQ-SW-025 | GEÇTİ |
| T-BSP-UART-009 | Alınan baytlar sırayla okunur ve her bayttan sonra alma yeniden kurulur | K-17, KART_TESTLERI 51 | GEÇTİ |
| T-BSP-UART-010 | Kısmi okuma kalan baytları sonraki okumaya bırakır | K-17 | GEÇTİ |
| T-BSP-UART-011 | Veri yokken okuma beklemeden 0 döner; NULL ve 0 uzunluk 0 döner | REQ-SW-010, K-17 | GEÇTİ |
| T-BSP-UART-012 | Kuyruk 255 baytta dolar; fazlası atılır, eskiler korunur, alma sürer | REQ-SW-008, K-17 | GEÇTİ |
| T-BSP-UART-013 | Yeniden başlatma bekleyen baytları siler | K-17 | GEÇTİ |
| T-BSP-UART-014 | Hata kesmesi ORE/FE/NE/PE bayraklarını temizler ve almayı yeniden kurar | REQ-SW-025, K-17 | GEÇTİ |
| T-BSP-UART-015 | Başka bir UART'ın alma ve hata kesmeleri yok sayılır | REQ-SW-025 | GEÇTİ |
| T-BSP-UART-016 | Kesmede yeniden kurma başarısız olsa da alınan bayt kuyrukta kalır | REQ-SW-025 | GEÇTİ |

## drv_bq

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-DRV-BQ-001 | init(NULL) çağrılınca BMS_ERR_PARAM döner ve hatta hiçbir aktarım olmaz | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-002 | Fabrika durumundaki çipte init başarılı olur: CONFIG_UPDATE kapalı, iki tarafta CRC açık | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-003 | init aygıt nesnesini I2C1, 7 bit adres 0x08 ve 10 ms zaman aşımıyla kurar | K-10 | GEÇTİ |
| T-DRV-BQ-004 | İlk aktarım yan etkisiz CRC'li Battery Status okumasıdır; kip belli olmadan yazma yapılmaz | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-005 | CRC'siz çipte CONFIG_UPDATE bitene kadar bütün yazmalar CRC'sizdir ve belgesiz subcommand çalışmaz | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-006 | MCU resetlenip BQ CRC kipinde kalmışsa init CRC ile devam eder ve başarılı olur | REQ-SW-017, K-10, KART_TESTLERI 10 | GEÇTİ |
| T-DRV-BQ-007 | Aynı nesneyle ikinci init de başarılı olur (nesnedeki eski crc_on kullanılmaz) | K-10 | GEÇTİ |
| T-DRV-BQ-008 | Çip CONFIG_UPDATE içinde bulunursa önce EXIT_CFGUPDATE, sonra SET_CFGUPDATE gönderilir | REQ-SW-020, K-10, KART_TESTLERI 11 | GEÇTİ |
| T-DRV-BQ-009 | Takılı CONFIG_UPDATE'ten çıkınca çip CRC'ye geçerse init kipi yeniden tespit edip tamamlar | REQ-SW-017, K-10, KART_TESTLERI 1 | GEÇTİ |
| T-DRV-BQ-010 | Takılı CONFIG_UPDATE'ten çıkılamazsa BMS_ERR_TIMEOUT döner ve SET_CFGUPDATE gönderilmez | REQ-SW-003, K-10 | GEÇTİ |
| T-DRV-BQ-011 | DEVICE_NUMBER 0x7695 değilse BMS_ERR_STATE döner ve çipe hiçbir ayar yazılmaz | REQ-SW-020, K-10, KART_TESTLERI 3 | GEÇTİ |
| T-DRV-BQ-012 | Çip yanıt vermezse (NACK) init BMS_ERR_COMM döner ve tek aktarımdan sonra bırakır | REQ-SW-017, REQ-SW-003 | GEÇTİ |
| T-DRV-BQ-013 | I2C zaman aşımında init BMS_ERR_TIMEOUT döner | REQ-SW-017 | GEÇTİ |
| T-DRV-BQ-014 | I2C meşgulse init BMS_ERR_BUSY döner | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-015 | init'in herhangi bir tek aktarımı hata verirse init başarısız olur; yalnız CRC kipi yoklaması yeniden denenir | REQ-SW-017, REQ-SW-010, K-10 | GEÇTİ |
| T-DRV-BQ-016 | Hat herhangi bir noktadan sonra kalıcı koparsa init hiçbir zaman BMS_OK dönmez | REQ-SW-017, REQ-SW-025 | GEÇTİ |
| T-DRV-BQ-017 | Ayar yazılırken hata olursa çip CONFIG_UPDATE'te kalır; sonraki init temizleyip tamamlar | K-10, KART_TESTLERI 11 | GEÇTİ |
| T-DRV-BQ-018 | CONFIG_UPDATE'e girilemezse 50 yoklamadan sonra BMS_ERR_TIMEOUT döner ve veri belleğine yazılmaz | REQ-SW-003, K-10 | GEÇTİ |
| T-DRV-BQ-019 | CONFIG_UPDATE biti 50. yoklamada gelirse init başarılı olur | REQ-SW-003, K-10 | GEÇTİ |
| T-DRV-BQ-020 | CONFIG_UPDATE biti 51. yoklamada gelecek olursa init zaman aşımına düşer | REQ-SW-003, K-10 | GEÇTİ |
| T-DRV-BQ-021 | CONFIG_UPDATE'ten çıkış olmazsa BMS_ERR_TIMEOUT döner ve alarm temizlenmez | REQ-SW-003, K-10 | GEÇTİ |
| T-DRV-BQ-022 | Çıkış biti 50. yoklamada düşerse init başarılı olur | REQ-SW-003, K-10 | GEÇTİ |
| T-DRV-BQ-023 | Subcommand yankısı 49 okuma gecikse de init başarılı olur | REQ-SW-003, K-10 | GEÇTİ |
| T-DRV-BQ-024 | Subcommand yankısı 50 okumada gelmezse BMS_ERR_TIMEOUT döner | REQ-SW-003, K-10 | GEÇTİ |
| T-DRV-BQ-025 | Çip CRC'ye çıkışta geçmezse 50 CRC yoklamasından sonra bir kez SWAP_COMM_MODE gönderilir | REQ-SW-017, K-10, KART_TESTLERI 1 | GEÇTİ |
| T-DRV-BQ-026 | Çip CRC'ye CONFIG_UPDATE çıkışında geçerse SWAP_COMM_MODE gönderilmez | REQ-SW-017, K-10, KART_TESTLERI 1 | GEÇTİ |
| T-DRV-BQ-027 | CRC 50. yoklamada etkinleşirse SWAP_COMM_MODE gerekmez | REQ-SW-003, K-10 | GEÇTİ |
| T-DRV-BQ-028 | Çip SWAP sonrası da CRC'ye geçmezse BMS_ERR_COMM döner ve crc_on kapalı kalır | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-029 | CRC'ye geçtikten sonraki DEVICE_NUMBER yanlışsa BMS_ERR_COMM döner | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-030 | DA Configuration okumasında subcommand checksum'ı bozuksa init BMS_ERR_CRC döner | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-031 | İlk DEVICE_NUMBER checksum'ı bozuksa init BMS_ERR_CRC döner ve ayar yazılmaz | REQ-SW-017 | GEÇTİ |
| T-DRV-BQ-032 | CRC kipindeki çipte ilk yoklama bir kez bozulursa init başarılı sayılmaz; yeniden denemede tamamlanır | REQ-SW-017, REQ-SW-025 | GEÇTİ |
| T-DRV-BQ-033 | init'te sıra SET_CFGUPDATE, bütün veri belleği yazmaları, EXIT_CFGUPDATE'tir | K-10 | GEÇTİ |
| T-DRV-BQ-034 | init yalnız beklenen 31 veri belleği adresini birer kez yazar (OTP, DFETOFF/CFETOFF ayarı yok) | REQ-SYS-003, REQ-SW-020, K-10, K-28 | GEÇTİ |
| T-DRV-BQ-035 | Comm Type 0x12 (I2C Fast + CRC) olarak tek bayt yazılır | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-036 | DA Configuration varsayılanı 0x05, init sonrası 0x06 olur (akım 10 mA, gerilim 10 mV) | K-10 | GEÇTİ |
| T-DRV-BQ-037 | DA Configuration'ın diğer bitleri (TINT) korunur, yalnız birim bitleri değişir | K-10 | GEÇTİ |
| T-DRV-BQ-038 | DA Configuration 0x00 iken init 0x06 yazar (cV biti kurulur) | K-10 | GEÇTİ |
| T-DRV-BQ-039 | Vcell Mode 0x807F yazılır: yalnız VC1-VC7 ve VC16 hücre sayılır | REQ-PRT-005, K-10 | GEÇTİ |
| T-DRV-BQ-040 | Vcell Mode bitleri board.h hücre giriş listesiyle aynıdır | REQ-PRT-005, K-10 | GEÇTİ |
| T-DRV-BQ-041 | FET Options 0 yazılır: BQ FET süremez | REQ-SYS-003, K-28 | GEÇTİ |
| T-DRV-BQ-042 | Charge pump kapatılır (0x9309 = 0) | REQ-SYS-003, K-28 | GEÇTİ |
| T-DRV-BQ-043 | REG12 Config 0 yazılır (REG1/REG2 kapalı) | K-10 | GEÇTİ |
| T-DRV-BQ-044 | ALERT Pin Config 0x82 yazılır: ALERT işlevi, aktif-low | K-11, KART_TESTLERI 19 | GEÇTİ |
| T-DRV-BQ-045 | TS1, TS2 ve TS3 hücre sıcaklığı termistörü (0x07) olarak ayarlanır | REQ-PRT-007, K-10 | GEÇTİ |
| T-DRV-BQ-046 | CC Gain 0,5 mOhm şönt için 14,9536 float32 olarak yazılır | REQ-PRT-006, K-10, KART_TESTLERI 18 | GEÇTİ |
| T-DRV-BQ-047 | Capacity Gain = CC Gain x 298261,6178 yazılır | REQ-PRT-006, K-10 | GEÇTİ |
| T-DRV-BQ-048 | Default Alarm Mask 0xE000 yazılır (SSBC, SSA, PF) | K-11, K-28 | GEÇTİ |
| T-DRV-BQ-049 | init sonunda Alarm Status'un bütün bitleri temizlenir | K-11 | GEÇTİ |
| T-DRV-BQ-050 | init FET, mandal veya kapatma subcommand'ı göndermez | REQ-SYS-003, REQ-SYS-018 | GEÇTİ |
| T-DRV-BQ-051 | recover(NULL) hiçbir şey yapmaz | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-052 | recover önce PC12 darbesini verir, sonra I2C birimini sıfırlar; hatta aktarım yapmaz | K-28, K-33, KART_TESTLERI 73 | GEÇTİ |
| T-DRV-BQ-053 | recover sonrası sıfırlanan çip init ile yeniden tam ayarlanır | REQ-SW-017, K-28 | GEÇTİ |
| T-DRV-BQ-054 | Takılan hat (PC12 ile açılan) recover ve init ile geri gelir | REQ-SW-017, K-28, KART_TESTLERI 73 | GEÇTİ |
| T-DRV-BQ-055 | Çip çalışırken kendiliğinden resetlenirse CRC'li okuma BMS_ERR_CRC verir (bozuk veri kabul edilmez) | REQ-SW-017, REQ-SW-025 | GEÇTİ |
| T-DRV-BQ-056 | Test CRC-8'i (poli 0x07, başlangıç 0) standart denetim dizisinde 0xF4 verir | K-10 | GEÇTİ |
| T-DRV-BQ-057 | CRC kapalıyken direct command okuması istenen uzunlukta ham bayt okur | K-10 | GEÇTİ |
| T-DRV-BQ-058 | CRC açıkken okuma hattan iki kat bayt alır ve yalnız veri baytlarını döndürür | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-059 | CRC'li okumada herhangi bir veri ya da CRC baytının herhangi bir biti bozulursa BMS_ERR_CRC döner ve tampon değişmez | REQ-SW-017, REQ-SW-025 | GEÇTİ |
| T-DRV-BQ-060 | CRC'li yazmada ilk CRC adres+register+veri, sonrakiler yalnız veri baytı üzerinden hesaplanır | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-061 | 32 baytlık CRC'li okuma 64 bayt aktarır ve veriyi sırasıyla döndürür | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-062 | cmd_read: NULL nesne/tampon, 0 ve 33 uzunluk BMS_ERR_PARAM verir ve hatta aktarım olmaz | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-063 | cmd_write: NULL nesne/veri, 0 ve 33 uzunluk BMS_ERR_PARAM verir ve hatta aktarım olmaz | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-064 | cmd_write 32 baytı (CRC açıkken 64 bayt) tek aktarımda yazar | K-10 | GEÇTİ |
| T-DRV-BQ-065 | subcmd komutu 0x3E'ye küçük uçtan (düşük bayt önce) 2 bayt yazar | K-10 | GEÇTİ |
| T-DRV-BQ-066 | subcmd(NULL) BMS_ERR_PARAM verir | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-067 | subcmd_read sırası: komut yaz, yankı oku, uzunluk, tampon, checksum | K-10 | GEÇTİ |
| T-DRV-BQ-068 | Veri belleğinden 1 bayt istendiğinde checksum 32 baytlık bloğun tamamı üzerinden doğrulanır | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-069 | subcmd_read: NULL nesne/tampon, 0 ve 33 uzunluk BMS_ERR_PARAM verir ve komut yazılmaz | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-070 | Uzunluk kaydı 36'yı aşarsa (37) BMS_ERR_COMM döner ve tampon okunmaz | REQ-SW-025, K-10 | GEÇTİ |
| T-DRV-BQ-071 | Uzunluk kaydı 36 (en büyük blok) kabul edilir | K-10 | GEÇTİ |
| T-DRV-BQ-072 | Yanıt istenenden bir bayt kısa ise BMS_ERR_PARAM döner ve tampon değişmez | REQ-SW-025, K-10 | GEÇTİ |
| T-DRV-BQ-073 | Uzunluk kaydı 0 gelirse hata döner (taşma ya da boş veri kabulü yok) | REQ-SW-025 | GEÇTİ |
| T-DRV-BQ-074 | Checksum uyuşmazsa BMS_ERR_CRC döner ve tampon değişmez | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-075 | Yankının yalnız yüksek baytı tutmazsa yanıt beklenmeye devam edilir | REQ-SW-025, K-10 | GEÇTİ |
| T-DRV-BQ-076 | Yankının yalnız düşük baytı tutmazsa yanıt beklenmeye devam edilir | REQ-SW-025, K-10 | GEÇTİ |
| T-DRV-BQ-077 | Yankı hiç gelmezse 50 okumadan sonra BMS_ERR_TIMEOUT döner (sonsuz döngü yok) | REQ-SW-003, K-10 | GEÇTİ |
| T-DRV-BQ-078 | subcmd_read'in her aktarımındaki I2C hatası aynı kodla geri döner ve tampon değişmez | REQ-SW-010, K-10 | GEÇTİ |
| T-DRV-BQ-079 | subcmd_write komut+veriyi 0x3E'ye, checksum ve uzunluğu 0x60'a yazar | K-10 | GEÇTİ |
| T-DRV-BQ-080 | 32 baytlık veri belleği yazması CRC açıkken eksiksiz kabul edilir | REQ-SW-017, K-10 | GEÇTİ |
| T-DRV-BQ-081 | subcmd_write: NULL nesne/veri, 0 ve 33 uzunluk BMS_ERR_PARAM verir ve aktarım olmaz | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-082 | subcmd_write'ta veri yazımı hata verirse checksum hiç gönderilmez | REQ-SW-010, K-10 | GEÇTİ |
| T-DRV-BQ-083 | subcmd_write'ta checksum yazımının hatası çağırana döner | REQ-SW-010, K-10 | GEÇTİ |
| T-DRV-BQ-084 | read_device_number baytları küçük uçtan birleştirir (0x7695) | K-10, KART_TESTLERI 3 | GEÇTİ |
| T-DRV-BQ-085 | read_device_number: NULL hedef BMS_ERR_PARAM, hatada hedef değişmez | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-086 | read_cell_mv her giriş (1-16) için 0x14 + 2*(n-1) adresinden o hücrenin değerini okur | REQ-PRT-005, K-10 | GEÇTİ |
| T-DRV-BQ-087 | read_cell_mv: giriş 0 ve 17 ile NULL hedef BMS_ERR_PARAM verir, aktarım olmaz | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-DRV-BQ-088 | Hücre 0 mV ve 32767 mV olduğu gibi döner; koruma eşikleri 3650/2500 mV yuvarlanmaz | REQ-PRT-005, K-10 | GEÇTİ |
| T-DRV-BQ-089 | Negatif hücre değeri (-1 mV ve -32768) BMS_ERR_RANGE verir, sıfıra kırpılmaz | REQ-PRT-012, K-10 | GEÇTİ |
| T-DRV-BQ-090 | Blok okuma 16 girişi tek aktarımda alır ve 8 hücreyi board listesi sırasıyla verir (8. hücre VC16) | REQ-PRT-005, K-10 | GEÇTİ |
| T-DRV-BQ-091 | Blok okuma girişleri verilen sırayla döndürür (ters liste) | K-10 | GEÇTİ |
| T-DRV-BQ-092 | Listede olmayan (kısa devre) girişlerdeki negatif değer okumayı bozmaz | REQ-PRT-012, K-10 | GEÇTİ |
| T-DRV-BQ-093 | Listedeki herhangi bir girişte negatif değer blok okumayı BMS_ERR_RANGE ile düşürür | REQ-PRT-012, K-10 | GEÇTİ |
| T-DRV-BQ-094 | Blok okuma: NULL, sayı 0/17 ve listede 0 ya da 17 BMS_ERR_PARAM verir, aktarım olmaz | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-DRV-BQ-095 | Blok okuma 16 girişin tamamını kabul eder | K-10 | GEÇTİ |
| T-DRV-BQ-096 | Stack, PACK ve LD gerilimi kendi adresinden (0x34/0x36/0x38) 10 mV ölçeğiyle mV olarak okunur | K-10 | GEÇTİ |
| T-DRV-BQ-097 | Gerilim ham 6553 (65530 mV) kabul edilir, 6554 (65540 mV) BMS_ERR_RANGE verir | REQ-SW-012, K-10 | GEÇTİ |
| T-DRV-BQ-098 | Gerilim ham 0 kabul edilir, negatif ham değer BMS_ERR_RANGE verir | REQ-PRT-012, K-10 | GEÇTİ |
| T-DRV-BQ-099 | Gerilim okumalarında NULL hedef BMS_ERR_PARAM verir | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-100 | CC2 akımı 10 mA birimden mA'ya işaretiyle çevrilir (şarj +, deşarj -) | REQ-PRT-006, K-10, KART_TESTLERI 8 | GEÇTİ |
| T-DRV-BQ-101 | Akım 0x3A'dan okunur ve ham 500, 5000 mA eder | REQ-PRT-006, K-10 | GEÇTİ |
| T-DRV-BQ-102 | CC3 ortalama akımı DASTATUS5 (0x0075) bayt 20-21'den işaretli okunur | REQ-PRT-006, K-10 | GEÇTİ |
| T-DRV-BQ-103 | Akım okumalarında NULL hedef BMS_ERR_PARAM verir | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-104 | Biriken yük userAh x 10 mAh olarak işaretiyle, süre saniye olarak okunur; kesir kısmı kullanılmaz | REQ-EST-002, K-10 | GEÇTİ |
| T-DRV-BQ-105 | Biriken yük int32 mAh sınırındaki en büyük ve en küçük değer doğru çevrilir | REQ-SW-012, K-10 | GEÇTİ |
| T-DRV-BQ-106 | Biriken yük taşacaksa (sınır+1 ve INT32_MIN) BMS_ERR_RANGE döner, hedefler değişmez | REQ-SW-012, REQ-SW-025 | GEÇTİ |
| T-DRV-BQ-107 | read_passed_charge: hedeflerden biri NULL ise BMS_ERR_PARAM | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-108 | reset_passed_charge RESET_PASSQ (0x0082) gönderir ve biriken yük sıfırlanır | K-10 | GEÇTİ |
| T-DRV-BQ-109 | Sıcaklık sensörleri INT/TS1/TS2/TS3 ayrı adreslerden (0x68/0x70/0x72/0x74) okunur | REQ-PRT-007, K-10 | GEÇTİ |
| T-DRV-BQ-110 | Sıcaklık 0,1 K'den 2731 çıkarılarak 0,1 °C'ye çevrilir (ham 2731 = 0, ham 0 = -273,1 °C) | REQ-PRT-007, K-10 | GEÇTİ |
| T-DRV-BQ-111 | int16 alt sınırına düşen dönüşüm: ham -30037 kabul, -30038 BMS_ERR_RANGE | REQ-SW-012, REQ-SW-025 | GEÇTİ |
| T-DRV-BQ-112 | read_temp: tanımsız sensör ve NULL hedef BMS_ERR_PARAM verir, aktarım olmaz | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-113 | Alarm Status 0x62'den küçük uçtan okunur | K-11, K-28 | GEÇTİ |
| T-DRV-BQ-114 | clear_alarm yalnız verilen bitleri temizler, diğerleri kalır | K-11 | GEÇTİ |
| T-DRV-BQ-115 | Safety Alert/Status A-C 0x02'den tek aktarımda doğru alanlara dağıtılır | K-11, K-28 | GEÇTİ |
| T-DRV-BQ-116 | PF Alert/Status A-D 0x0A'dan tek aktarımda doğru alanlara dağıtılır | K-11 | GEÇTİ |
| T-DRV-BQ-117 | Alarm, safety ve PF okumalarında NULL hedef BMS_ERR_PARAM verir | REQ-SW-010 | GEÇTİ |
| T-DRV-BQ-118 | Bütün okuma/komut fonksiyonları I2C hatasını aynı kodla çağırana iletir | REQ-SW-010, REQ-SW-017 | GEÇTİ |
| T-DRV-BQ-119 | CRC bozuk gelen her okuma fonksiyonu BMS_ERR_CRC döner | REQ-SW-017 | GEÇTİ |

## drv_bqprot

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-DRV-BQPROT-001 | prot_write(NULL) BMS_ERR_PARAM verir ve hatta aktarım olmaz | REQ-SW-010 | GEÇTİ |
| T-DRV-BQPROT-002 | Tam olarak 17 koruma kaydı yazılır, başka adres yazılmaz (OCD/SCD eşiği yok) | K-11, K-28 | GEÇTİ |
| T-DRV-BQPROT-003 | CUV eşiği kodu 47 (0x9275, 1 bayt) | REQ-PRT-004, K-28 | GEÇTİ |
| T-DRV-BQPROT-004 | CUV gecikmesi kodu 605 (0x9276, 2 bayt, küçük uç) | REQ-PRT-004, K-28 | GEÇTİ |
| T-DRV-BQPROT-005 | CUV toparlanma histerezisi 2 adım (0x927B) | K-28 | GEÇTİ |
| T-DRV-BQPROT-006 | COV eşiği kodu 74 (0x9278, 1 bayt) | REQ-PRT-003, K-28 | GEÇTİ |
| T-DRV-BQPROT-007 | COV gecikmesi kodu 605 (0x9279, 2 bayt, küçük uç) | REQ-PRT-003, K-28 | GEÇTİ |
| T-DRV-BQPROT-008 | COV toparlanma histerezisi 2 adım (0x927C) | K-28 | GEÇTİ |
| T-DRV-BQPROT-009 | OCC eşiği kodu 4 = 8 mV = 16 A (0x9280) | REQ-PRT-011, K-28 | GEÇTİ |
| T-DRV-BQPROT-010 | OCC gecikmesi en uzun kod 127 (0x9281) | REQ-PRT-011, K-28 | GEÇTİ |
| T-DRV-BQPROT-011 | OTC eşiği 50 °C (0x929A) | REQ-PRT-009, K-28 | GEÇTİ |
| T-DRV-BQPROT-012 | OTC gecikmesi 3 s (0x929B) | REQ-PRT-009, K-28 | GEÇTİ |
| T-DRV-BQPROT-013 | OTC toparlanma 40 °C (0x929C) | REQ-PRT-009, K-28 | GEÇTİ |
| T-DRV-BQPROT-014 | OTD eşiği 58 °C (0x929D) | REQ-PRT-007, K-28 | GEÇTİ |
| T-DRV-BQPROT-015 | OTD gecikmesi 3 s (0x929E) | REQ-PRT-007, K-28 | GEÇTİ |
| T-DRV-BQPROT-016 | OTD toparlanma 50 °C (0x929F) | REQ-PRT-007, K-28 | GEÇTİ |
| T-DRV-BQPROT-017 | Protections A yalnız OCC, COV, CUV etkin (0x1C); SCD ve OCD kapalı | K-28 | GEÇTİ |
| T-DRV-BQPROT-018 | Protections B yalnız OTD ve OTC etkin (0x30) | REQ-PRT-007, K-28 | GEÇTİ |
| T-DRV-BQPROT-019 | Protections C tümü kapalı (0x00) | K-28 | GEÇTİ |
| T-DRV-BQPROT-020 | Çipte hazır gelen koruma maskeleri (A=0x88, B=0xFF, C=0xF4) üzerine yazılır | K-28 | GEÇTİ |
| T-DRV-BQPROT-021 | BQ COV gerilimi MCU'nun 3650 mV eşiğinin üstünde: en az 3740 mV'a yukarı yuvarlanır, bir adımdan fazla aşmaz | REQ-PRT-003, K-11, K-28 | GEÇTİ |
| T-DRV-BQPROT-022 | BQ CUV gerilimi MCU'nun 2500 mV eşiğinin altında: en çok 2410 mV'a aşağı yuvarlanır, bir adımdan fazla inmez | REQ-PRT-004, K-11, K-28 | GEÇTİ |
| T-DRV-BQPROT-023 | BQ gerilim gecikmeleri MCU'nun 1 s'sine en az 1 s ekler (>= 2000 ms), bir adımdan fazla uzatmaz | REQ-PRT-014, K-28 | GEÇTİ |
| T-DRV-BQPROT-024 | BQ OCC akımı (0,5 mOhm, 2 mV adım) MCU'nun 10,5 A eşiği + 2 A'i karşılayan ilk adımdır (16 A) | REQ-PRT-011, K-11, K-28 | GEÇTİ |
| T-DRV-BQPROT-025 | OCC gecikmesi (kod+2)x3,3 ms = 425,7 ms olup MCU'nun 1 s'sinden kısadır (bilinen sınır) | K-28 | GEÇTİ |
| T-DRV-BQPROT-026 | BQ sıcaklık eşikleri MCU eşiklerinin dışındadır (+5 °C şarj, +3 °C deşarj), toparlanma eşiğin altında | REQ-PRT-009, K-11, K-28 | GEÇTİ |
| T-DRV-BQPROT-027 | BQ sıcaklık gecikmeleri MCU'nun 1 s'sinden uzundur | REQ-PRT-014, K-28 | GEÇTİ |
| T-DRV-BQPROT-028 | Yazılan her kod TRM'nin izin verdiği aralıktadır | K-28 | GEÇTİ |
| T-DRV-BQPROT-029 | Her kayıt yazıldıktan sonra aynı adresten geri okunur | REQ-SW-020, K-28 | GEÇTİ |
| T-DRV-BQPROT-030 | Herhangi bir kayıt geri okumada farklı gelirse BMS_ERR_COMM döner ve sonraki kayıtlar yazılmaz | REQ-SW-020, REQ-SW-025, K-28 | GEÇTİ |
| T-DRV-BQPROT-031 | 2 baytlık gecikme kaydının yalnız yüksek baytı farklı okunursa da BMS_ERR_COMM döner | REQ-SW-020, K-28 | GEÇTİ |
| T-DRV-BQPROT-032 | Çip yazmayı reddederse (checksum tutmaz) geri okuma bunu yakalar | REQ-SW-020, K-28 | GEÇTİ |
| T-DRV-BQPROT-033 | Geri okumada checksum bozuksa BMS_ERR_CRC döner | REQ-SW-017, K-28 | GEÇTİ |
| T-DRV-BQPROT-034 | Herhangi bir I2C aktarımı hata verirse prot_write aynı hata koduyla durur | REQ-SW-010, REQ-SW-017 | GEÇTİ |
| T-DRV-BQPROT-035 | Başarısız yazımdan sonra hat düzelince yeniden çağrı bütün kayıtları doğru yazar | REQ-SW-025 | GEÇTİ |
| T-DRV-BQPROT-036 | prot_write yalnız veri belleği subcommand'ı gönderir (CONFIG_UPDATE, FET ya da mandal komutu yok) | REQ-SYS-003, K-28 | GEÇTİ |
| T-DRV-BQPROT-037 | CRC açık hatta da bütün kayıtlar yazılıp doğrulanır | REQ-SW-017, K-28 | GEÇTİ |
| T-DRV-BQPROT-038 | init eşikleri CONFIG_UPDATE içinde yazar | K-10, K-28 | GEÇTİ |
| T-DRV-BQPROT-039 | init'te eşik doğrulaması tutmazsa init BMS_ERR_COMM döner; çip CONFIG_UPDATE'te kalır, CRC açılmaz | REQ-SW-020, K-10, K-28 | GEÇTİ |

## app_bal

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-APP-BAL-001 | Açılışta dengeleme kapalıdır, zaman aşımı yoktur ve hücre ölçümü temiz sayılır | REQ-HW-013, K-28 | GEÇTİ |
| T-APP-BAL-002 | ΔV = 19 mV iken dengeleme açılmaz | REQ-HW-007, K-28, Şartname §3.3, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-003 | ΔV = 20 mV iken dengeleme açılır ve balans saati çalışır | REQ-HW-007, REQ-HW-008, K-28, Şartname §3.3, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-004 | Açıkken duraklamada ΔV = 11 mV görülürse dengeleme sürer | K-28, Şartname §3.3 | GEÇTİ |
| T-APP-BAL-005 | Açıkken duraklamada ΔV = 10 mV görülürse dengeleme kapanır | K-28, Şartname §3.3, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-006 | Kapalıyken ΔV 11-19 mV aralığında dengeleme kapalı kalır | K-28 | GEÇTİ |
| T-APP-BAL-007 | En yüksek hücre 3299 mV ise ΔV büyük olsa da dengeleme açılmaz | REQ-HW-008, K-28, Şartname §3.3 | GEÇTİ |
| T-APP-BAL-008 | En yüksek hücre 3300 mV ve ΔV = 20 mV ise dengeleme açılır | K-28, Şartname §3.3 | GEÇTİ |
| T-APP-BAL-009 | Açıkken en yüksek hücre 3299 mV'a inince duraklamada dengeleme kapanır | K-28, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-010 | En yüksek hücre sekiz konumun hangisinde olursa olsun ΔV bulunur | REQ-PRT-005, K-28 | GEÇTİ |
| T-APP-BAL-011 | En düşük hücre sekiz konumun hangisinde olursa olsun ΔV bulunur | REQ-PRT-005, K-28 | GEÇTİ |
| T-APP-BAL-012 | TS1 = 0,1 °C iken dengeleme açılır | REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-013 | TS1 = 0,0 °C iken dengeleme açılmaz | REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-014 | TS1 = -10,0 °C iken dengeleme açılmaz | REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-015 | TS1 = 49,9 °C iken dengeleme açılır | REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-016 | TS1 = 50,0 °C iken dengeleme açılmaz | REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-017 | TS1 = 80,0 °C iken dengeleme açılmaz | REQ-HW-013, K-28, Şartname §3.3, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-018 | Kart içi sıcaklık sınır dışı olsa da karar TS1'e göre verilir | K-28 | GEÇTİ |
| T-APP-BAL-019 | Dengeleme sürerken TS1 50,0 °C'ye çıkarsa saat aynı turda durur, düşünce yeniden açılır | REQ-HW-013, K-28 | GEÇTİ |
| T-APP-BAL-020 | Arıza maskesinde herhangi bir bit varken dengeleme açılmaz | REQ-HW-013, K-28, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-021 | Dengeleme sürerken arıza gelince saat aynı turda durur, arıza geçince komutsuz sürer | REQ-HW-013, K-28 | GEÇTİ |
| T-APP-BAL-022 | Katman 2 FAULT pini 1 iken dengeleme durur, pin düşünce yeniden açılır | REQ-HW-013, REQ-HW-011, K-28 | GEÇTİ |
| T-APP-BAL-023 | BQ verisi geçersizken dengeleme durur, veri düzelince yeniden açılır | REQ-HW-013, REQ-SW-025, K-28 | GEÇTİ |
| T-APP-BAL-024 | balancing_step(NULL) hiçbir şey yapmaz | REQ-SW-010 | GEÇTİ |
| T-APP-BAL-025 | bal 0 sonraki turda saati keser ve ΔV büyük olsa da kapalı tutar | REQ-HW-013, K-29, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-026 | bal 1 otomatik kurala döndürür: ΔV yeterliyse yeniden açılır | REQ-HW-013, K-29 | GEÇTİ |
| T-APP-BAL-027 | bal 1 tek başına dengelemeyi zorlamaz: ΔV küçükse kapalı kalır | K-28, K-29 | GEÇTİ |
| T-APP-BAL-028 | 10 s dolmadan (9999 ms) balans saati kesintisiz çalışır | REQ-HW-015, K-28, Şartname §3.3 | GEÇTİ |
| T-APP-BAL-029 | 10000 ms'de ölçüm için saat durur, dengeleme aktif sayılmaya devam eder | REQ-HW-015, K-28, Şartname §3.3, KART_TESTLERI 50 | GEÇTİ |
| T-APP-BAL-030 | Duraklama 99 ms'de sürer, 100 ms'de saat yeniden başlar | REQ-HW-015, K-28, Şartname §3.3 | GEÇTİ |
| T-APP-BAL-031 | Döngü yinelenir: 25 s'de saat iki kez durur ve iki kez yeniden başlar | K-28 | GEÇTİ |
| T-APP-BAL-032 | Saat çalışırken gelen ölçüm ΔV = 0 gösterse de karar değiştirmez | REQ-HW-015, K-28 | GEÇTİ |
| T-APP-BAL-033 | Duraklamanın 29 ms'sinde alınan ölçüm karar için kullanılmaz | REQ-HW-015, K-28, KART_TESTLERI 49 | GEÇTİ |
| T-APP-BAL-034 | Duraklamanın 30 ms'sinde alınan ölçüm karar için kullanılır | REQ-HW-015, K-28, KART_TESTLERI 49 | GEÇTİ |
| T-APP-BAL-035 | Duraklamadan önce alınmış bayat ölçüm, duraklama ilerlemiş olsa da kullanılmaz | REQ-HW-015, K-28 | GEÇTİ |
| T-APP-BAL-036 | Duraklamada kapanan dengeleme sonraki temiz ölçümde ΔV büyürse yeniden açılır | K-28 | GEÇTİ |
| T-APP-BAL-037 | Yeniden açılan dengelemenin 10 s süresi baştan sayılır | K-28 | GEÇTİ |
| T-APP-BAL-038 | Saat durunca ölçüm 29 ms sonra henüz temiz değil, 30 ms sonra temiz sayılır | REQ-HW-015, REQ-PRT-013, K-29, KART_TESTLERI 49 | GEÇTİ |
| T-APP-BAL-039 | Temiz ölçüm bilgisi duraklamanın 30 ms'sinde kurulur, saat yeniden başlayınca düşer | REQ-HW-015, K-29 | GEÇTİ |
| T-APP-BAL-040 | Temizlenme süresi dolmadan saat yeniden açılıp kapanırsa 30 ms baştan sayılır | REQ-HW-015, K-29 | GEÇTİ |
| T-APP-BAL-041 | Kesintisiz dengeleme 2 saatten 1 ms önce sürer | REQ-PRT-008, K-29, KART_TESTLERI 78 | GEÇTİ |
| T-APP-BAL-042 | Kesintisiz dengeleme tam 2 saatte kapanır ve zaman aşımı bayrağı kurulur | REQ-PRT-008, K-29, KART_TESTLERI 78 | GEÇTİ |
| T-APP-BAL-043 | 2 saatlik süre ölçüm duraklamalarını da içerir (10 ms adımlı gerçek döngü) | REQ-PRT-008, K-29 | GEÇTİ |
| T-APP-BAL-044 | Zaman aşımından sonra ΔV büyük olsa da saat bir daha açılmaz | REQ-PRT-008, K-29 | GEÇTİ |
| T-APP-BAL-045 | Arıza, geçersiz veri ya da bal 0 zaman aşımını silmez | REQ-PRT-008, K-29 | GEÇTİ |
| T-APP-BAL-046 | bal 1 zaman aşımını siler, dengeleme yeni bir 2 saatlik süreyle döner | REQ-PRT-008, K-29, KART_TESTLERI 78 | GEÇTİ |
| T-APP-BAL-047 | Arıza oturumu bitirir: 2 saat yeniden açılıştan sayılır | REQ-PRT-008, K-29 | GEÇTİ |
| T-APP-BAL-048 | Geçersiz ölçüm oturumu bitirir: 2 saat yeniden açılıştan sayılır | REQ-PRT-008, K-29 | GEÇTİ |
| T-APP-BAL-049 | bal 0 oturumu bitirir: 2 saat yeniden açılıştan sayılır | REQ-PRT-008, K-29 | GEÇTİ |
| T-APP-BAL-050 | Gerilim kararıyla kapanma da oturumu bitirir, süre yeni açılıştan sayılır | REQ-PRT-008, K-29 | GEÇTİ |
| T-APP-BAL-051 | Zaman sayacı taşarken 10 s çalışma, 100 ms duraklama ve 30 ms temizlenme doğru ölçülür | REQ-SW-025, K-28 | GEÇTİ |
| T-APP-BAL-052 | PWM açma hatasında saat çalışmaz ve sonraki turlarda yeniden denenir | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-BAL-053 | PWM durdurma hatasında durdurma sonraki turlarda yeniden denenir | REQ-SW-010, REQ-HW-013 | GEÇTİ |
| T-APP-BAL-054 | PWM durdurulamıyorsa saat hâlâ çalıştığı için hücre ölçümü temiz sayılmaz | REQ-SW-010, REQ-HW-015 | KALDI |

## app_bqprot

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-APP-BQALM-001 | Bayrak yokken arıza maskesi 0'dır | K-10 | GEÇTİ |
| T-APP-BQALM-002 | Safety A: COV CELL_OV, CUV CELL_UV, OCC CHG_OC olur | REQ-PRT-003, REQ-PRT-004, REQ-PRT-011 | GEÇTİ |
| T-APP-BQALM-003 | Safety A: OCD1, OCD2 ve SCD OC_INST olur | REQ-PRT-006 | GEÇTİ |
| T-APP-BQALM-004 | Safety A'nın eşlenmemiş bitleri BQ_ALARM olur | REQ-SW-025, K-28 | GEÇTİ |
| T-APP-BQALM-005 | Safety B: UTC, OTC, UTD, OTD kendi sıcaklık bitlerine eşlenir | REQ-PRT-007, REQ-PRT-009 | GEÇTİ |
| T-APP-BQALM-006 | Safety B: UTINT, OTINT, OTF ve ayrılmış bit BQ_ALARM olur | REQ-PRT-007, K-28 | GEÇTİ |
| T-APP-BQALM-007 | Safety C: OCD3, SCDL, OCDL OC_INST olur | REQ-PRT-006 | GEÇTİ |
| T-APP-BQALM-008 | Safety C: COVL, PTO, HWDF ve eşlenmemiş bitler BQ_ALARM olur | REQ-PRT-008, K-28 | GEÇTİ |
| T-APP-BQALM-009 | Dört PF baytının her biri BQ_ALARM üretir | REQ-PRT-012, K-28 | GEÇTİ |
| T-APP-BQALM-010 | Aynı anda gelen bayraklar birleşik maske verir | K-10 | GEÇTİ |
| T-APP-BQALM-011 | Geçerli turda bayrak kalkınca bit hemen silinir | K-26, K-28 | GEÇTİ |
| T-APP-BQALM-012 | Geçersiz turda son bilinen maske korunur, yapıdaki değerler yok sayılır | REQ-PRT-012, REQ-SW-025 | GEÇTİ |
| T-APP-BQALM-013 | bq_protection_init saklanan maskeyi siler | REQ-SW (başlangıç durumu) | GEÇTİ |
| T-APP-BQALM-014 | NULL parametrede çıktıya yazılmaz ve saklanan maske değişmez | REQ-SW-010 | GEÇTİ |
| T-APP-BQALM-015 | PC11 düşük ve BQ'da COV varken zincir CELL_OV üretir, arıza bitince siler | REQ-PRT-003, K-28 | GEÇTİ |
| T-APP-BQALM-016 | Yalnız Safety Alert (henüz Status değil) arıza biti üretmez | K-28 | GEÇTİ |
| T-APP-BQALM-017 | BQ haberleşmesi kesilince zincir son BQ arıza maskesini korur | REQ-PRT-012, K-28 | GEÇTİ |

## app_can

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-APP-CAN-001 | İlk adımda beş telemetri mesajı birer kez, 0x101, 0x100, 0x102, 0x103, 0x104 sırasıyla gider | REQ-COM-001, REQ-COM-004, Şartname §4.2, REQ-COM-008 | GEÇTİ |
| T-APP-CAN-002 | Aynı anda ikinci adım atılınca hiçbir mesaj yinelenmez | REQ-COM-001, REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-003 | 0x100 100 ms dolmadan 1 ms önce gitmez, 100. ms'de gider | REQ-COM-001, REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-004 | 0x101 100 ms dolmadan 1 ms önce gitmez, 100. ms'de gider | REQ-COM-001, REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-005 | 0x102 200 ms dolmadan 1 ms önce gitmez, 200. ms'de gider | REQ-COM-001, REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-006 | 0x103 200 ms dolmadan 1 ms önce gitmez, 200. ms'de gider | REQ-COM-001, REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-007 | 0x104 500 ms dolmadan 1 ms önce gitmez, 500. ms'de gider | REQ-COM-001, REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-008 | 5 ms'lik görev turuyla 1 s'de 0x100 ve 0x101 11, 0x102 ve 0x103 6, 0x104 3 kez gider | REQ-COM-001, REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-009 | Tur bir periyottan az gecikirse sonraki gönderim eski zamana göre yapılır (kayma birikmez) | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-010 | 199 ms geç kalınan tur (iki periyottan 1 ms az) eski ızgarayı korur | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-011 | İki periyot ve üstü geç kalınırsa kaçan mesajlar yığılmaz, periyot şimdiden başlar | REQ-COM-008, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-012 | ms sayacı uint32 taşarken periyot bozulmaz | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-013 | Arıza biti kurulunca 0x101 periyodu beklemeden hemen gider | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-014 | Arıza biti kalkınca da 0x101 hemen gider | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-015 | Arıza bitleri değişmediği sürece 0x101 yalnız periyodunda gider | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-016 | Aynı CAN bitine düşen ikinci koruma biti eklenince 0x101 yeniden gönderilmez | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-017 | Yalnız uyarı biti değişince 0x101 hemen gönderilmez, periyodunda gider | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-018 | Acil 0x101 gönderimi periyodik zamanlamayı kaydırmaz | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-019 | Arıza değişimi periyotla aynı tura denk gelirse tek 0x101 gider | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-020 | Gönderme kuyruğu doluyken mesaj bekler, sonraki turda o anki güncel veriyle bir kez gider | REQ-COM-008, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-021 | Kuyruk birkaç periyot dolu kalsa da boşalınca her mesajdan yalnız bir tane gider | REQ-COM-008 | GEÇTİ |
| T-APP-CAN-022 | Kuyrukta 3 boş yer varsa 0x101, 0x100, 0x102 gider; 0x103 ve 0x104 sonraki turda gider | REQ-COM-008 | GEÇTİ |
| T-APP-CAN-023 | Kuyrukta tek yer varsa arıza mesajı 0x101 önceliklidir | REQ-COM-008, REQ-COM-002 | GEÇTİ |
| T-APP-CAN-024 | Acil 0x101 kuyruk doluyken gönderilemezse sonraki turda arıza bitiyle gider | REQ-COM-002, REQ-COM-008 | GEÇTİ |
| T-APP-CAN-025 | Gönderme başka bir hata döndürünce de mesaj kaybolmaz, sonra gider | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-026 | Canlılık sayacı 0'dan başlar, her 0x100'de 1 artar ve 15'ten sonra 0 olur | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-027 | 0x100 gönderilemeyen turlarda canlılık sayacı artmaz | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-028 | Yalnız 0x101 gidip 0x100 kuyrukta kalırsa canlılık sayacı artmaz | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-029 | can_msg_send_all beş mesajı sonraki adımda periyodu beklemeden birer kez gönderir | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CAN-030 | can_msg_send_all periyodik zamanlamayı değiştirmez | K-29 | GEÇTİ |
| T-APP-CAN-031 | adc işaretçisi NULL ise hiçbir mesaj gönderilmez, bus-off denemesi de yapılmaz | REQ-SW-010 | GEÇTİ |
| T-APP-CAN-032 | bq işaretçisi NULL ise hiçbir mesaj gönderilmez, bus-off denemesi de yapılmaz | REQ-SW-010 | GEÇTİ |
| T-APP-CAN-033 | est işaretçisi NULL ise hiçbir mesaj gönderilmez, bus-off denemesi de yapılmaz | REQ-SW-010 | GEÇTİ |
| T-APP-CAN-034 | Bus-off'ta ilk kurtarma denemesi 99 ms'de yapılmaz, 100 ms'de yapılır | K-29, Şartname §5 T7 | GEÇTİ |
| T-APP-CAN-035 | Bus-off sürdükçe kurtarma 100 ms'de bir sınırsız yinelenir | K-29, Şartname §5 T7 | GEÇTİ |
| T-APP-CAN-036 | Kurtarma çağrısı hata dönse de 100 ms sonra yeniden denenir | K-29, Şartname §5 T7, REQ-SW-010 | GEÇTİ |
| T-APP-CAN-037 | Bus-off kendiliğinden geçip yeniden olursa 100 ms süresi baştan sayılır | K-29, Şartname §5 T7 | GEÇTİ |
| T-APP-CAN-038 | Hat durumu okunamazsa kurtarma denenmez ve süre sıfırlanır | K-29, Şartname §5 T7, REQ-SW-010 | GEÇTİ |
| T-APP-CAN-039 | Hat sağlamken kurtarma hiç çağrılmaz | K-29, Şartname §5 T7 | GEÇTİ |
| T-APP-CAN-040 | Bus-off'ta biriken mesajlar kurtarma sonrası güncel veriyle gider | K-29, Şartname §5 T7, REQ-COM-008 | GEÇTİ |
| T-APP-CAN-041 | 0x100'ün sekiz baytı DBC yerleşimiyle birebir üretilir (BOTH, 26,4 V, 12,34 A deşarj, %76, %98) | REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-042 | 0x100 paket akımı: 9 mA deşarj 10 mA çözünürlüğün altında kalır, 0 gönderilir | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-043 | 0x100 paket akımı: 10 mA deşarj +1 gönderilir | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-044 | 0x100 paket akımı: 10 mA şarj -1 gönderilir | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-045 | 0x100 paket akımı: 15 mA şarj sıfıra doğru kesilerek -1 gönderilir | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-046 | 0x100 paket akımı: 50 A şarj CAN'de -5000 (eksi) gönderilir | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-047 | 0x100 paket akımı: 50 A deşarj CAN'de +5000 (artı) gönderilir | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-048 | 0x100 paket akımı: 327,67 A deşarj int16 üst sınırına tam sığar | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-049 | 0x100 paket akımı: 327,68 A deşarj 32767'de doyar, işaret değiştirmez | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-050 | 0x100 paket akımı: 1000 A deşarj 32767'de doyar | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-051 | 0x100 paket akımı: 327,68 A şarj int16 alt sınırına tam sığar | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-052 | 0x100 paket akımı: 327,69 A şarj -32768'de doyar | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-053 | 0x100 paket akımı: En küçük int32 akımda taşma olmaz, 32767'de doyar | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-054 | 0x100 paket akımı: En büyük int32 akımda taşma olmaz, -32768'de doyar | K-25, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-055 | 0x101 INA akımı (ortalama): 99 mA deşarj 0 gönderilir | K-25, K-29, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-056 | 0x101 INA akımı (ortalama): 100 mA deşarj +1 gönderilir | K-25, K-29, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-057 | 0x101 INA akımı (ortalama): 84,3 A deşarj +843 gönderilir | K-25, K-29, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-058 | 0x101 INA akımı (ortalama): 100 mA şarj yönlü değer -1 gönderilir | K-25, K-29, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-059 | 0x101 INA akımı (ortalama): 3276,7 A tam üst sınır | K-25, K-29, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-060 | 0x101 INA akımı (ortalama): Üst sınır aşılınca 32767'de doyar | K-25, K-29, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-061 | 0x101 INA akımı (ortalama): Alt sınır aşılınca -32768'de doyar | K-25, K-29, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-062 | 0x101 akım alanı ham örnekten değil 16 örneklik ortalamadan alınır | K-29 | GEÇTİ |
| T-APP-CAN-063 | 0x101 PACK_N 0 mV, 200 mV/LSB ile 0 gönderilir | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-064 | 0x101 PACK_N 199 mV, 200 mV/LSB ile 0 gönderilir | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-065 | 0x101 PACK_N 200 mV, 200 mV/LSB ile 1 gönderilir | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-066 | 0x101 PACK_N 399 mV, 200 mV/LSB ile 1 gönderilir | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-067 | 0x101 PACK_N 26400 mV, 200 mV/LSB ile 132 gönderilir | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-068 | 0x101 PACK_N 51000 mV, 200 mV/LSB ile 255 gönderilir | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-069 | 0x101 PACK_N 51199 mV, 200 mV/LSB ile 255 gönderilir | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-070 | 0x101 PACK_N 51200 mV, 200 mV/LSB ile 255 gönderilir | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-071 | 0x101 PACK_N 65535 mV, 200 mV/LSB ile 255 gönderilir | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-072 | 0x101 bayt 7 mandal silme deneme sayısını (0) taşır | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-073 | 0x101 bayt 7 mandal silme deneme sayısını (3) taşır | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-074 | 0x101 bayt 7 mandal silme deneme sayısını (255) taşır | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-075 | 0x101'in sekiz baytı DBC yerleşimiyle birebir üretilir | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-076 | 0x102 hücre 1-4'ü, 0x103 hücre 5-8'i little-endian mV olarak taşır | REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-077 | 0x104'ün sekiz baytı DBC yerleşimiyle üretilir (NTC1, NTC2, NTC3, iç sıcaklık, Vmax, Vmin) | REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-078 | 0x104 sıcaklık +40 ofsetiyle kodlanır: 0 °C | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-079 | 0x104 sıcaklık +40 ofsetiyle kodlanır: +25 °C | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-080 | 0x104 sıcaklık +40 ofsetiyle kodlanır: +25,4 °C aşağı yuvarlanır | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-081 | 0x104 sıcaklık +40 ofsetiyle kodlanır: +25,5 °C yukarı yuvarlanır | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-082 | 0x104 sıcaklık +40 ofsetiyle kodlanır: -0,5 °C | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-083 | 0x104 sıcaklık +40 ofsetiyle kodlanır: -0,6 °C | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-084 | 0x104 sıcaklık +40 ofsetiyle kodlanır: -30 °C | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-085 | 0x104 sıcaklık +40 ofsetiyle kodlanır: -40 °C alt uç | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-086 | 0x104 sıcaklık +40 ofsetiyle kodlanır: -50 °C 0'da doyar | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-087 | 0x104 sıcaklık +40 ofsetiyle kodlanır: +100 °C | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-088 | 0x104 sıcaklık +40 ofsetiyle kodlanır: +215 °C üst uç | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-089 | 0x104 sıcaklık +40 ofsetiyle kodlanır: +215,5 °C 255'te doyar | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-090 | 0x104 sıcaklık +40 ofsetiyle kodlanır: en büyük int16 255'te doyar | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-091 | Takılı olmayan NTC2 ve NTC3 0 (-40 °C) gönderilir, NTC1 ve iç sıcaklık etkilenmez | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-092 | BQ ölçümü geçersizken 0x104'ün dört sıcaklığı 0 gönderilir | REQ-PRT-012, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-093 | Ölçüm modülünün geçersiz turda verdiği sıfır yapıyla 0x100-0x104'ün ölçüm alanları 0 gider | REQ-SW-025, K-25 | GEÇTİ |
| T-APP-CAN-094 | SoC ve SoH oranı 0 iken 0 gönderilir | REQ-SW-013, REQ-EST-001 | GEÇTİ |
| T-APP-CAN-095 | SoC ve SoH oranı 1,0 iken 100 gönderilir | REQ-SW-013, REQ-EST-001 | GEÇTİ |
| T-APP-CAN-096 | SoC ve SoH oranı 1'den büyük (100'de doyar) iken 100 gönderilir | REQ-SW-013, REQ-EST-001 | GEÇTİ |
| T-APP-CAN-097 | SoC ve SoH oranı negatif iken 0 gönderilir | REQ-SW-013, REQ-EST-001 | GEÇTİ |
| T-APP-CAN-098 | SoC ve SoH oranı 0,004 aşağı yuvarlanır iken 0 gönderilir | REQ-SW-013, REQ-EST-001 | GEÇTİ |
| T-APP-CAN-099 | SoC ve SoH oranı 0,006 yukarı yuvarlanır iken 1 gönderilir | REQ-SW-013, REQ-EST-001 | GEÇTİ |
| T-APP-CAN-100 | SoC ve SoH oranı 0,994 iken 99 gönderilir | REQ-SW-013, REQ-EST-001 | GEÇTİ |
| T-APP-CAN-101 | SoC ve SoH oranı 0,996 iken 100 gönderilir | REQ-SW-013, REQ-EST-001 | GEÇTİ |
| T-APP-CAN-102 | SoC ve SoH oranı NaN iken 0 gönderilir | REQ-SW-013, REQ-EST-001 | GEÇTİ |
| T-APP-CAN-103 | SoC ve SoH oranı +sonsuz iken 100 gönderilir | REQ-SW-013, REQ-EST-001 | GEÇTİ |
| T-APP-CAN-104 | Kestirim 500 ms eskiyse SoC ve SoH gönderilir | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-105 | Kestirim 501 ms eskiyse SoC ve SoH 0 gönderilir | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-106 | Kestirim hiç üretilmediyse (time_ms 0) SoC ve SoH 0 gönderilir | K-29 | GEÇTİ |
| T-APP-CAN-107 | Kestirim geçersiz ölçümle ama güncel yayımlanıyorsa SoC yine gönderilir (yalnız tazelik) | K-29 | GEÇTİ |
| T-APP-CAN-108 | Kestirim tazeliği uint32 taşmasında da doğru hesaplanır | K-29 | GEÇTİ |
| T-APP-CAN-109 | can_msg_est_fresh NULL kestirim için false döner | REQ-SW-010 | GEÇTİ |
| T-APP-CAN-110 | 0x100 bayt 7: DSG açık → bit 0 (DSG_ON), diğer bitler 0 | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-111 | 0x100 bayt 7: CHG açık → bit 1 (CHG_ON), diğer bitler 0 | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-112 | 0x100 bayt 7: PRECHG açık → bit 2 (PRECHG_ON), diğer bitler 0 | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-113 | 0x100 bayt 7: dengeleme çalışıyor → bit 3 (BAL_ON), diğer bitler 0 | Şartname §4.2 | GEÇTİ |
| T-APP-CAN-114 | En yüksek ve en düşük hücre ilk ve son sıradaki hücrede de doğru bulunur | REQ-COM-004, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-115 | 0x101 b0 HW_LATCH_102A (PC6 HIGH): yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-116 | 0x101 b1 CELL_OVP: yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-117 | 0x101 b2 CELL_UVP: yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-118 | 0x101 b3 SW_OCP_DSG (I²t): yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-119 | 0x101 b3 SW_OCP_DSG (100 A anlık): yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-120 | 0x101 b4 SW_OCP_CHG: yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-121 | 0x101 b5 OTP (şarj yönü): yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-122 | 0x101 b5 OTP (deşarj yönü): yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-123 | 0x101 b6 UTP_CHG (şarj yönü): yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-124 | 0x101 b6 UTP_CHG (deşarj yönü düşük sıcaklık): yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-125 | 0x101 b7 PRECHG_TIMEOUT: yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-126 | 0x101 b8 SHUNT_OPEN_DIFF: yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-127 | 0x101 b9 AFE_I2C_LOST: yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-128 | 0x101 b10 CAN_WD_TIMEOUT: geçerli 0x200 sonrası 3 s sessizlikte kurulan tek bit budur | REQ-COM-002, Şartname §4.2, K-32 | GEÇTİ |
| T-APP-CAN-129 | 0x101 b11 ADC_FAULT: yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2, K-32 | GEÇTİ |
| T-APP-CAN-130 | 0x101 b12 BQ_ALARM: yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2, K-32 | GEÇTİ |
| T-APP-CAN-131 | 0x101 b13 CHG_TIMEOUT: yalnız ilgili kaynak varken kurulan tek bit budur | REQ-COM-002, Şartname §4.2, K-32 | GEÇTİ |
| T-APP-CAN-132 | Bütün arıza kaynakları birlikteyken b0-b13 kurulur, b14 ve b15 boş kalır | REQ-COM-002, Şartname §4.2, K-32 | GEÇTİ |
| T-APP-CAN-133 | Tanımsız koruma maskesi bitleri CAN arıza sözcüğüne sızmaz | REQ-COM-002, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-134 | En yüksek hücre 3599 mV iken OV uyarısı yok | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-135 | En yüksek hücre 3600 mV olunca b0 OV uyarısı | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-136 | İlk hücre 3601 mV olunca b0 OV uyarısı | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-137 | En düşük hücre 2701 mV iken UV uyarısı yok | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-138 | En düşük hücre 2700 mV olunca b1 UV uyarısı | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-139 | NTC1 41,9 °C iken OT uyarısı yok | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-140 | NTC1 42,0 °C olunca b2 OT uyarısı | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-141 | İç sıcaklık, NTC2 ve NTC3 OT uyarısı üretmez | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-142 | 9,999 A şarjda OC uyarısı yok | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-143 | 10 A şarjda b3 OC uyarısı | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-144 | 10 A deşarjda OC uyarısı yok (eşik yöne göre farklı) | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-145 | 49,999 A deşarjda OC uyarısı yok | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-146 | 50 A deşarjda b3 OC uyarısı | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-147 | Dört uyarı birlikte b0-b3 kurulur | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-148 | BQ ölçümü geçersizken hiçbir uyarı kurulmaz | REQ-COM-002, K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-149 | Uyarı FET çıkışlarına dokunmaz | K-32, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-150 | Geçerli veri var, arıza yok, FET kapalı → IDLE (1) | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-151 | ADC ve BQ verisi henüz geçerli olmadı → INIT (0) | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-152 | Yalnız ADC geçerli, BQ henüz gelmedi → INIT | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-153 | Yalnız BQ geçerli, ADC henüz gelmedi → INIT | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-154 | Yalnız DSG açık → DSG (3) | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-155 | Yalnız CHG açık → CHG (4) | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-156 | CHG ve DSG açık → BOTH (5) | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-157 | Yalnız PRECHG açık → PRECHG (2) | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-158 | Devirde PRECHG ve DSG birlikte açık → PRECHG | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-159 | PRECHG, DSG ve CHG birlikte açık → PRECHG | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-160 | Tek yönü kapatan arıza varken öbür FET açıksa durum FET'ten gelir (DSG) | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-161 | FET'ler kapalı ve koruma biti var → FAULT (6) | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-162 | FET'ler kapalı ve PC6 HIGH → FAULT | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-163 | FET'ler kapalı ve arıza sonrası komut bekleniyor → FAULT | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-164 | Arıza varken veri hiç gelmemişse FAULT, INIT'ten önceliklidir | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-165 | Veri bir kez geçerli olduktan sonra geçersizleşirse (arıza biti yokken) INIT'e dönülmez | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-166 | ADC ve BQ farklı turlarda geçerli olursa ikisi aynı turda görülene kadar INIT kalır | REQ-SW-026, K-28, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-167 | 0x200 komut 0x01 ENABLE_DSG → true ve CMD_DSG_ON; FET pinlerine doğrudan dokunmaz | Şartname §4.2, K-28 | GEÇTİ |
| T-APP-CAN-168 | 0x200 komut 0x02 ENABLE_CHG → true ve CMD_CHG_ON; FET pinlerine doğrudan dokunmaz | Şartname §4.2, K-28 | GEÇTİ |
| T-APP-CAN-169 | 0x200 komut 0x03 ENABLE_BOTH → true ve CMD_ALL_ON; FET pinlerine doğrudan dokunmaz | Şartname §4.2, K-28 | GEÇTİ |
| T-APP-CAN-170 | 0x200 komut 0x04 SAFE_OFF → true ve CMD_ALL_OFF; FET pinlerine doğrudan dokunmaz | Şartname §4.2, K-28 | GEÇTİ |
| T-APP-CAN-171 | 0x200 komut 0x05 RESET_HW_LATCH → true ve CMD_LATCH_RESET; FET pinlerine doğrudan dokunmaz | Şartname §4.2, K-28 | GEÇTİ |
| T-APP-CAN-172 | 0x200 komut 0x06 BAL_AUTO dengelemeyi açar, StateMachine komutu üretmez | Şartname §4.2, K-29 | GEÇTİ |
| T-APP-CAN-173 | 0x200 komut 0x07 BAL_FORCE_OFF dengelemeyi kapatır, StateMachine komutu üretmez | Şartname §4.2, K-29 | GEÇTİ |
| T-APP-CAN-174 | Anahtar 0x00 ise ENABLE yok sayılır ve heartbeat sayılmaz | Şartname §4.2, REQ-SYS-024, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-175 | Anahtar 0xA4 (bir eksik) ise komut yok sayılır | Şartname §4.2, REQ-SYS-024, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-176 | Anahtar 0x5A (yarım bayt takası) ise komut yok sayılır | Şartname §4.2, REQ-SYS-024, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-177 | Anahtar ile komut baytı yer değiştirmişse yok sayılır | Şartname §4.2, REQ-SYS-024, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-178 | DLC 1 ise tamponda 0xA5 dursa da komut yok sayılır | Şartname §4.2, REQ-SYS-024, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-179 | DLC 0 ise komut yok sayılır | Şartname §4.2, REQ-SYS-024, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-180 | Kimlik 0x201 ise komut yok sayılır | Şartname §4.2, REQ-SYS-024, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-181 | Kimlik 0x100 (kendi telemetrisi) ise komut yok sayılır | Şartname §4.2, REQ-SYS-024, REQ-SW-025 | GEÇTİ |
| T-APP-CAN-182 | DLC 8 ve dolgu baytlı komut kabul edilir | Şartname §4.2, K-28 | GEÇTİ |
| T-APP-CAN-183 | Komut 0x00 hiçbir iş yapmaz ama geçerli anahtarla heartbeat süresini başlatır | K-32 | GEÇTİ |
| T-APP-CAN-184 | Komut 0x0A hiçbir iş yapmaz ama geçerli anahtarla heartbeat süresini başlatır | K-32 | GEÇTİ |
| T-APP-CAN-185 | Komut 0xFF hiçbir iş yapmaz ama geçerli anahtarla heartbeat süresini başlatır | K-32 | GEÇTİ |
| T-APP-CAN-186 | Kuyrukta çerçeve yokken false ve CMD_NONE döner | Şartname §4.2, K-28 | GEÇTİ |
| T-APP-CAN-187 | Komutlar geliş sırasıyla, çağrı başına bir tane verilir | Şartname §4.2, K-28 | GEÇTİ |
| T-APP-CAN-188 | Komut üretmeyen ve geçersiz çerçeveler aynı çağrıda atlanıp arkadaki komut bulunur | Şartname §4.2, K-28 | GEÇTİ |
| T-APP-CAN-189 | command NULL ise false döner ve çerçeve kuyrukta kalır | REQ-SW-010 | GEÇTİ |
| T-APP-CAN-190 | Hiç 0x200 gelmediyse CAN_WD_TIMEOUT uzun süre sonra da kurulmaz | K-32, REQ-COM-007 | GEÇTİ |
| T-APP-CAN-191 | Son geçerli 0x200'den 2999 ms sonra CAN_WD_TIMEOUT kurulmaz, 3000 ms'de kurulur ve 0x101 hemen gider | K-32, REQ-COM-007, Şartname §4.2 | GEÇTİ |
| T-APP-CAN-192 | 1 Hz 'buradayım' mesajı sürdükçe CAN_WD_TIMEOUT hiç kurulmaz | K-32, REQ-COM-007 | GEÇTİ |
| T-APP-CAN-193 | Zaman aşımından sonra geçerli 0x200 gelince bit kalkar ve 0x101 hemen gider | K-32, REQ-COM-007 | GEÇTİ |
| T-APP-CAN-194 | CAN_WD_TIMEOUT FET'lere dokunmaz, komut üretmez ve durumu değiştirmez | K-32, REQ-COM-007 | GEÇTİ |
| T-APP-CAN-195 | Açılıştan beri SAFE_OFF gelmediyse FET'ler kapalı olsa da OFFSET_RESET yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-196 | Açılıştan beri SAFE_OFF gelmediyse FULL_RESET yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-197 | SAFE_OFF sonrası FET'ler kapalıyken OFFSET_RESET isteği bırakılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-198 | SAFE_OFF sonrası FET'ler kapalıyken FULL_RESET isteği bırakılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-199 | SAFE_OFF gelmiş ama DSG hâlâ açıksa OFFSET_RESET yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-200 | SAFE_OFF gelmiş ama DSG hâlâ açıksa FULL_RESET yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-201 | SAFE_OFF gelmiş ama CHG hâlâ açıksa OFFSET_RESET yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-202 | SAFE_OFF gelmiş ama CHG hâlâ açıksa FULL_RESET yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-203 | SAFE_OFF gelmiş ama PRECHG hâlâ açıksa OFFSET_RESET yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-204 | SAFE_OFF gelmiş ama PRECHG hâlâ açıksa FULL_RESET yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-205 | SAFE_OFF ardından ENABLE_DSG gelirse FET'ler kapalı kalsa da sıfırlama yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-206 | SAFE_OFF ardından ENABLE_CHG gelirse FET'ler kapalı kalsa da sıfırlama yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-207 | SAFE_OFF ardından ENABLE_BOTH gelirse FET'ler kapalı kalsa da sıfırlama yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-208 | ENABLE sonrası yeni bir SAFE_OFF sıfırlama iznini geri verir | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-209 | Heartbeat, mandal silme ve dengeleme komutları SAFE_OFF iznini bozmaz | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-210 | Anahtarı yanlış SAFE_OFF sıfırlama izni vermez | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-211 | Anahtarı yanlış ENABLE verilmiş izni bozmaz | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-212 | FET açık diye reddedilen sıfırlama, FET kapandıktan sonra yinelenince kabul edilir | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-213 | Anahtarı yanlış sıfırlama komutu SAFE_OFF sonrası da yok sayılır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CAN-214 | Katman 2 mandalı atıkken de SAFE_OFF sonrası sıfırlama kabul edilir | K-31 | GEÇTİ |
| T-APP-CAN-215 | PC6 yükselince (Katman 2) b0'lı 0x101 periyodu beklemeden sonraki adımda gider | Şartname §4.2, REQ-COM-002 | GEÇTİ |
| T-APP-CAN-216 | CAN sürücüsü başlatılmamışsa gönderim olmaz ve komut okunmaz; başlatılınca bekleyen mesajlar gider | REQ-SW-010, REQ-COM-007 | GEÇTİ |

## app_cli

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-APP-CLI-001 | Yazılan her bayt geri yankılanır, satır bitmeden komut çalışmaz | altyapı | GEÇTİ |
| T-APP-CLI-002 | CR ile biten satır işlenir: yankı, yeni satır ve 'ok' yazılır | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-003 | Yalnız LF ile biten satır da işlenir | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-004 | CRLF ile biten komut bir kez çalışır, kalan LF boş satır sayılır | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-005 | Boş satır yanıt üretmez | altyapı | GEÇTİ |
| T-APP-CLI-006 | Harfler birkaç çağrıda parça parça gelse de komut birleşir | altyapı | GEÇTİ |
| T-APP-CLI-007 | Bir çağrıda en fazla bir satır işlenir, ikinci satır sonraki çağrıda çalışır | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-008 | Backspace son karakteri siler | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-009 | DEL (0x7F) son karakteri siler | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-010 | Boş satırda backspace taşma yapmaz, sonraki komut çalışır | REQ-SW-025 | GEÇTİ |
| T-APP-CLI-011 | 31 karakterlik satır sığar ve (tanınmadığı için) bilinmeyen komut yanıtı alır | REQ-SW-025 | GEÇTİ |
| T-APP-CLI-012 | 32 karakterlik satır bütünüyle atılır ve 'satir cok uzun' yazılır | REQ-SW-025 | GEÇTİ |
| T-APP-CLI-013 | Başı geçerli komut olan uzun satır komutu çalıştırmaz | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-014 | Uzun satırdan sonraki komut normal çalışır | REQ-SW-025 | GEÇTİ |
| T-APP-CLI-015 | Taşan satırda backspace kullanılsa da satır atılır | REQ-SW-025 | GEÇTİ |
| T-APP-CLI-016 | Taşan satır tümüyle backspace ile silinip Enter'a basılırsa sonraki geçerli komut çalışır | REQ-SW-025, K-29 | KALDI |
| T-APP-CLI-017 | Bir çağrı en çok 256 bayt okur, kalanı sonraki çağrıda okunur | REQ-SW-025 | GEÇTİ |
| T-APP-CLI-018 | adc işaretçisi NULL ise CMD_NONE döner, bayt tüketilmez ve çıktı yazılmaz | REQ-SW-010 | GEÇTİ |
| T-APP-CLI-019 | bq işaretçisi NULL ise CMD_NONE döner, bayt tüketilmez ve çıktı yazılmaz | REQ-SW-010 | GEÇTİ |
| T-APP-CLI-020 | est işaretçisi NULL ise CMD_NONE döner, bayt tüketilmez ve çıktı yazılmaz | REQ-SW-010 | GEÇTİ |
| T-APP-CLI-021 | log işaretçisi NULL ise CMD_NONE döner, bayt tüketilmez ve çıktı yazılmaz | REQ-SW-010 | GEÇTİ |
| T-APP-CLI-022 | UART yazımı hata verse de komut yine döner | REQ-SW-010 | GEÇTİ |
| T-APP-CLI-023 | 'chg 1' → CHG açma komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-024 | 'chg 0' → CHG kapatma komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-025 | 'dsg 1' → DSG açma komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-026 | 'dsg 0' → DSG kapatma komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-027 | 'prechg' → dsg 1 ile aynı DSG açma komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-028 | 'latch_rst' → mandal silme komutu döner, 'ok' yazılır, FET ve PC10 pinine doğrudan dokunulmaz | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-029 | 'bal 1' dengelemeyi açar ve StateMachine komutu üretmez | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-030 | 'bal 0' dengelemeyi kapatır ve StateMachine komutu üretmez | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-031 | 'xyz' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-032 | 'CHG 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-033 | 'Status' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-034 | 'chg' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-035 | 'chg 2' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-036 | 'chg 11' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-037 | 'chg  1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-038 | ' chg 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-039 | 'chg 1 ' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-040 | 'dsg' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-041 | 'dsg on' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-042 | 'prechg 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-043 | 'bal' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-044 | 'bal 2' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-045 | 'tel' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-046 | 'tel 2' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-047 | 'log 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-048 | 'status now' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-049 | 'est_reset 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-050 | 'full_reset now' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-051 | 'full' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-052 | 'latch_rst 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-053 | 'can_tx 1' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-054 | '?' tanınmaz: komut üretmez, hiçbir işlem yapmaz, 'bilinmeyen komut (help)' yazılır | REQ-SW-025, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-055 | 'help' bütün komutları listeler | Şartname §4.3 | GEÇTİ |
| T-APP-CLI-056 | 'est_reset' üç FET kapalıyken SAFE_OFF gerekmeden kabul edilir | K-29, K-31 | GEÇTİ |
| T-APP-CLI-057 | 'est_reset' CHG açıkken 'reddedildi: FET acik' ile reddedilir | K-29, K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-058 | 'est_reset' DSG açıkken 'reddedildi: FET acik' ile reddedilir | K-29, K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-059 | 'est_reset' PRECHG açıkken 'reddedildi: FET acik' ile reddedilir | K-29, K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-060 | 'ofs_reset' üç FET kapalıyken SAFE_OFF gerekmeden kabul edilir | K-29, K-31 | GEÇTİ |
| T-APP-CLI-061 | 'ofs_reset' CHG açıkken 'reddedildi: FET acik' ile reddedilir | K-29, K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-062 | 'ofs_reset' DSG açıkken 'reddedildi: FET acik' ile reddedilir | K-29, K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-063 | 'ofs_reset' PRECHG açıkken 'reddedildi: FET acik' ile reddedilir | K-29, K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-064 | 'full_reset' üç FET kapalıyken SAFE_OFF gerekmeden kabul edilir | K-29, K-31 | GEÇTİ |
| T-APP-CLI-065 | 'full_reset' CHG açıkken 'reddedildi: FET acik' ile reddedilir | K-29, K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-066 | 'full_reset' DSG açıkken 'reddedildi: FET acik' ile reddedilir | K-29, K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-067 | 'full_reset' PRECHG açıkken 'reddedildi: FET acik' ile reddedilir | K-29, K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-CLI-068 | 'can_tx' sonrası can_msg_step beş mesajı periyot dolmadan yeniden gönderir | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-069 | 'status' bütün alanları tek satırda, 'ok' eklemeden yazar | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-070 | 'status' en geniş değerlerle satır kesilmeden sonlanır | REQ-SW-025 | GEÇTİ |
| T-APP-CLI-071 | status: ölçüm verisi henüz işlenmemişken durum INIT | REQ-SW-026, K-29 | GEÇTİ |
| T-APP-CLI-072 | status: veri geldikten sonra arızasız ve FET kapalıyken IDLE | REQ-SW-026, K-29 | GEÇTİ |
| T-APP-CLI-073 | status: DSG FET durumu adıyla yazılır | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-074 | status: BOTH FET durumu adıyla yazılır | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-075 | status: PRECHG FET durumu adıyla yazılır | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-076 | status: arıza varken FET kapalıysa FAULT | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-077 | status: kestirim 500 ms eskiyken SoC yazılır | K-29 | GEÇTİ |
| T-APP-CLI-078 | status: kestirim 501 ms eskiyken SoC 'yok' yazılır | K-29 | GEÇTİ |
| T-APP-CLI-079 | status: kestirim hiç gelmemişse SoC 'yok' | K-29 | GEÇTİ |
| T-APP-CLI-080 | status: dengeleme saati açıksa bal=1 | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-081 | status: dengeleme zaman aşımı bal_to=1 ile görünür | K-29, REQ-PRT-008 | GEÇTİ |
| T-APP-CLI-082 | status: PC6 HIGH iken L2=1 | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-083 | status: geçersiz ADC ve BQ ölçümü adc=0 bq=0 ile görünür | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-084 | status: şarj akımı artı işaretsiz, iç işaretle yazılır (şarj +) | K-25 | GEÇTİ |
| T-APP-CLI-085 | 'cells' sekiz hücreyi, dV'yi ve dört sıcaklığı tek satırda yazar | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-086 | 'cells' takılı olmayan NTC2/NTC3 için 'yok' yazar | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-087 | 'cells' BQ geçersizken dV ve bütün sıcaklıkları 'yok' yazar | REQ-PRT-012, REQ-SW-025 | GEÇTİ |
| T-APP-CLI-088 | 'cells' 0 deci-derece sıcaklığı 0.0 olarak yazar | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-089 | 'cells' 5 deci-derece sıcaklığı 0.5 olarak yazar | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-090 | 'cells' -5 deci-derece sıcaklığı -0.5 olarak yazar | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-091 | 'cells' -10 deci-derece sıcaklığı -1.0 olarak yazar | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-092 | 'cells' -105 deci-derece sıcaklığı -10.5 olarak yazar | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-093 | 'cells' -400 deci-derece sıcaklığı -40.0 olarak yazar | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-094 | 'cells' 1000 deci-derece sıcaklığı 100.0 olarak yazar | K-29, Şartname §4.3 | GEÇTİ |
| T-APP-CLI-095 | 'log' boş kayıtta yalnız sayaç satırını yazar | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-096 | 'log' toplam deşarj 24 mAh için döngü 0.00 (2,5 Ah'ye bölüm) | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-097 | 'log' toplam deşarj 25 mAh için döngü 0.01 (2,5 Ah'ye bölüm) | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-098 | 'log' toplam deşarj 2499 mAh için döngü 0.99 (2,5 Ah'ye bölüm) | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-099 | 'log' toplam deşarj 2500 mAh için döngü 1.00 (2,5 Ah'ye bölüm) | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-100 | 'log' toplam deşarj 2750 mAh için döngü 1.10 (2,5 Ah'ye bölüm) | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-101 | 'log' toplam deşarj 4294967295 mAh için döngü 1717986.91 (2,5 Ah'ye bölüm) | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-102 | 'log' arızaları en yeniden eskiye sıra, açılış no, zaman ve maskeyle yazar | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-103 | 'log' toplam 8 arızada yalnız son 8'ini halkadan doğru sırayla yazar (#8..#1) | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-104 | 'log' toplam 9 arızada yalnız son 8'ini halkadan doğru sırayla yazar (#9..#2) | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-105 | 'log' toplam 11 arızada yalnız son 8'ini halkadan doğru sırayla yazar (#11..#4) | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-106 | 'log' toplam 17 arızada yalnız son 8'ini halkadan doğru sırayla yazar (#17..#10) | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-CLI-107 | Telemetri açılışta açıktır: ilk çağrıda bir durum satırı yazılır | Şartname §4.3, K-29 | GEÇTİ |
| T-APP-CLI-108 | Durum satırı 999 ms'de yinelenmez, 1000 ms'de yinelenir | Şartname §4.3, K-29 | GEÇTİ |
| T-APP-CLI-109 | 100 ms'lik çağrılarla 10 s boyunca saniyede bir, toplam 11 satır yazılır | Şartname §4.3, K-29 | GEÇTİ |
| T-APP-CLI-110 | Telemetri aralığı uint32 taşmasında korunur | Şartname §4.3, K-29 | GEÇTİ |
| T-APP-CLI-111 | 'tel 0' durum satırını kapatır (aynı çağrıda bile yazılmaz) | Şartname §4.3, K-29 | GEÇTİ |
| T-APP-CLI-112 | 'tel 1' bir saniyeden uzun aradan sonra hemen bir durum satırı yazar | Şartname §4.3, K-29 | GEÇTİ |
| T-APP-CLI-113 | 'tel 1' telemetri zaten açıkken 1 s dolmadan fazladan satır üretmez | Şartname §4.3, K-29 | GEÇTİ |
| T-APP-CLI-114 | Telemetri açıkken komut yanıtı ve durum satırı aynı çağrıda ikisi de yazılır | Şartname §4.3, K-29 | GEÇTİ |

## app_est

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-APP-EST-001 | Adım süresi 100 ms ve kalıcı kayıt 352 bayttır | K-29, K-30 | GEÇTİ |
| T-APP-EST-002 | Deşarj akımı (mA, eksi) çekirdeğe artı amper olarak verilir | K-30, REQ-SW-012 | GEÇTİ |
| T-APP-EST-003 | Şarj akımı (mA, artı) çekirdeğe eksi amper olarak verilir | K-30, REQ-SW-012 | GEÇTİ |
| T-APP-EST-004 | Sekiz hücre gerilimi mV'den V'a sırayla çevrilir | K-30, REQ-SW-012 | GEÇTİ |
| T-APP-EST-005 | Sıcaklık hücre NTC'sinden (TS1) 0,1 °C'den °C'ye çevrilir, kart içi sıcaklık kullanılmaz | K-30, REQ-SW-012 | GEÇTİ |
| T-APP-EST-006 | Üç FET kapalıyken mosfet_kapali 1, biri açıkken 0 verilir ve her adımda güncellenir | K-23, K-30 | GEÇTİ |
| T-APP-EST-007 | Henüz BQ örneği yokken (bq NULL) akım, gerilim ve sıcaklık NaN verilir, adım geçersiz sayılır | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-EST-008 | valid = false örnekte bütün ölçümler NaN verilir ve adım geçersiz sayılır | REQ-SW-025, REQ-PRT-012 | GEÇTİ |
| T-APP-EST-009 | 201 ms yaşındaki örnek bayat sayılır ve NaN verilir | REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-010 | Aynı anda alınmış örnek kullanılır | REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-011 | 199 ms yaşındaki örnek kullanılır | REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-012 | Tam 200 ms yaşındaki örnek kullanılır | REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-013 | Zaman sayacı taşarken (örnek taşmadan önce, adım sonra) yaş doğru hesaplanır | REQ-SW-025, altyapı | GEÇTİ |
| T-APP-EST-014 | Hücre gerilimi fiziksel sınır dışındaysa (0,9 V) adım geçersiz sayılır | REQ-PRT-012, REQ-SW-025 | GEÇTİ |
| T-APP-EST-015 | Akım fiziksel sınır dışındaysa (600 A) adım geçersiz sayılır | REQ-PRT-012, REQ-SW-025 | GEÇTİ |
| T-APP-EST-016 | Art arda geçersiz adımlar sayılır, tek geçerli adım sayacı sıfırlar | REQ-SW-025, REQ-SW-017 | GEÇTİ |
| T-APP-EST-017 | Geçersiz adım sayacı 65535'te doyar, başa sarmaz | REQ-SW-025 | GEÇTİ |
| T-APP-EST-018 | init çağrılmadan adım: çıkış sıfır, valid false, yalnız zaman damgası yazılır | REQ-SW-010, REQ-SW-026 | GEÇTİ |
| T-APP-EST-019 | out NULL ise adım hiçbir şey yapmaz (çekirdek ilerlemez, giriş değişmez) | REQ-SW-010 | GEÇTİ |
| T-APP-EST-020 | Çıkış yapısı çağıranın verdiği adım zamanını taşır | REQ-SW-019, altyapı | GEÇTİ |
| T-APP-EST-021 | Kayıtsız açılışta SoH 1, kapasite 2,5 Ah, ofset 0, R0 oranı 1, SoC %95 varsayılanıdır | REQ-EST-001, K-29 | GEÇTİ |
| T-APP-EST-022 | Çıkış alanları çekirdeğin çıkış vektöründen doğru sırayla kopyalanır | REQ-EST-001, K-30 | GEÇTİ |
| T-APP-EST-023 | Hücre SoC'leri farklıyken soc_min, soc_max ve ortalama SoC doğru bulunur | REQ-EST-001, REQ-EST-002 | GEÇTİ |
| T-APP-EST-024 | En düşük kapasiteli ilk hücre (indeks 0) weakest_cell ve soh_min olarak bildirilir | REQ-EST-003 | GEÇTİ |
| T-APP-EST-025 | En düşük kapasiteli ortadaki hücre (indeks 5) weakest_cell ve soh_min olarak bildirilir | REQ-EST-003 | GEÇTİ |
| T-APP-EST-026 | En düşük kapasiteli son hücre (indeks 7) weakest_cell ve soh_min olarak bildirilir | REQ-EST-003 | GEÇTİ |
| T-APP-EST-027 | İki hücre eşit derecede zayıfsa küçük indeksli olan bildirilir | REQ-EST-003, altyapı | GEÇTİ |
| T-APP-EST-028 | Çekirdek ofseti +200 mA (deşarj yönünde 0,2 A) ise offset_ma -200 olarak verilir (işaret şarj +) | REQ-SW-013, REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-029 | Çekirdek ofseti -200 mA (şarj yönünde 0,2 A) ise offset_ma 200 olarak verilir (işaret şarj +) | REQ-SW-013, REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-030 | Çekirdek ofseti sınır içinde 999 A ise offset_ma 999000 olarak verilir (işaret şarj +) | REQ-SW-013, REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-031 | Çekirdek ofseti 1000 A sınırında ise offset_ma 0 olarak verilir (işaret şarj +) | REQ-SW-013, REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-032 | Çekirdek ofseti -1000 A sınırında ise offset_ma 0 olarak verilir (işaret şarj +) | REQ-SW-013, REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-033 | Çekirdek ofseti NaN ise offset_ma 0 olarak verilir (işaret şarj +) | REQ-SW-013, REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-034 | Çekirdek ofseti sonsuz ise offset_ma 0 olarak verilir (işaret şarj +) | REQ-SW-013, REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-035 | 360 s 2,5 A deşarjda (kart tüketimi 50 mA dahil) SoC yaklaşık 10,2 puan azalır | REQ-EST-002, K-30 | GEÇTİ |
| T-APP-EST-036 | 360 s 2,5 A şarjda SoC yaklaşık 9,8 puan artar | REQ-EST-002, K-30 | GEÇTİ |
| T-APP-EST-037 | FET'ler açık ve ölçülen akım 0 iken yalnız 50 mA kart tüketimi sayılır | K-30, REQ-EST-002 | GEÇTİ |
| T-APP-EST-038 | Ölçüm bayatlayınca son geçerli akımla saymaya devam edilir | REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-039 | Dengelemede ölçülen örnekte hücre gerilimlerinin hepsi NaN, akım ve sıcaklık gerçek verilir | REQ-EST-001, K-29, K-30 | GEÇTİ |
| T-APP-EST-040 | Dengelemede ölçülen örnek geçerli sayılır: MEAS_INVALID ve gerilim düzeltmesi bayrağı kurulmaz | REQ-EST-001, K-29, K-30 | GEÇTİ |
| T-APP-EST-041 | Dengeleme duraklamasındaki temiz örnekte hücre gerilimleri yeniden verilir | REQ-EST-001, K-29, K-30 | GEÇTİ |
| T-APP-EST-042 | Dengeleme bayrağı geçersiz örneği geçerli yapmaz | REQ-SW-025, K-29 | GEÇTİ |
| T-APP-EST-043 | FET'ler kapalıyken ofset kalibrasyonu 400 ms'de başlamaz, 500 ms'de başlar | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-044 | FET açıkken ofset kalibrasyonu yapılmaz | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-045 | Kalibrasyon sırasında FET açılırsa bekleme süresi baştan sayılır | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-046 | FET'ler kapalı ve akım 500 mA iken ofset kalibrasyonu yapılır | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-047 | FET'ler kapalı ve akım -500 mA iken ofset kalibrasyonu yapılır | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-048 | FET'ler kapalı ve akım 510 mA iken ofset kalibrasyonu yapılmaz | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-049 | FET'ler kapalı ve akım -510 mA iken ofset kalibrasyonu yapılmaz | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-050 | 15 s ölçümden bir adım önce ofset öğrenilmiş sayılmaz, 150. ölçümde sayılır ve kayıt istenir | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-051 | FET'ler kapalıyken 30 mA okunan akım 30 mA ofset olarak öğrenilir (işaret şarj +) | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-052 | FET'ler kapalıyken -30 mA okunan akım -30 mA ofset olarak öğrenilir (işaret şarj +) | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-053 | Ofset kalibrasyonu 60 s sonunda biter: 604. adımda sürer, 605. adımda kalkar | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-054 | Öğrenilmiş ofsetli kayıttan açılışta offset_learned daha ilk adımdan önce true'dur | K-30, REQ-SYS-016 | GEÇTİ |
| T-APP-EST-055 | Kayıttaki 'ofset öğrenildi' sözcüğü 0 ise offset_learned false'tur | K-30, REQ-SW-025 | GEÇTİ |
| T-APP-EST-056 | Kayıttaki 'ofset öğrenildi' sözcüğü 2 ise offset_learned false'tur | K-30, REQ-SW-025 | GEÇTİ |
| T-APP-EST-057 | Ofset öğrenilmemiş kayıtta save sonrası offset_learned false kalır | K-30 | GEÇTİ |
| T-APP-EST-058 | Ofset öğrenildikten sonra alınan kayıtla yeniden açılışta öğrenilmiş bilgisi ve ofset değeri korunur | K-30, REQ-EST-001 | GEÇTİ |
| T-APP-EST-059 | Kayıt NULL ise kayıtsız başlar ve BMS_OK döner (len ne olursa olsun) | REQ-SW-010, REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-060 | Kayıt uzunluğu 0 ise BMS_ERR_PARAM döner ve modül kayıtsız başlar | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-EST-061 | Kayıt uzunluğu 351 ise BMS_ERR_PARAM döner ve modül kayıtsız başlar | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-EST-062 | Kayıt uzunluğu 353 ise BMS_ERR_PARAM döner ve modül kayıtsız başlar | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-EST-063 | CRC'si bozuk kayıt BMS_ERR_CRC ile reddedilir, SoC varsayılandan başlar | REQ-SW-025, REQ-COM-005, K-30 | GEÇTİ |
| T-APP-EST-064 | CRC sözcüğü bozuk kayıt reddedilir | REQ-SW-025, REQ-COM-005, K-30 | GEÇTİ |
| T-APP-EST-065 | Sürümü 4 olan (CRC'si doğru) kayıt reddedilir | REQ-SW-025, REQ-COM-005, K-30 | GEÇTİ |
| T-APP-EST-066 | Sürümü 6 olan (CRC'si doğru) kayıt reddedilir | REQ-SW-025, REQ-COM-005, K-30 | GEÇTİ |
| T-APP-EST-067 | Tamamı sıfır kayıt reddedilir | REQ-SW-025, REQ-COM-005, K-30 | GEÇTİ |
| T-APP-EST-068 | Silinmiş flash deseni (tamamı 0xFF) kayıt reddedilir | REQ-SW-025, REQ-COM-005, K-30 | GEÇTİ |
| T-APP-EST-069 | CRC'si doğru ama SoC 1'den büyük olan kayıt, arayüz sözleşmesine göre BMS_ERR_CRC döner ve modül kayıtsız başlar | REQ-SW-025, REQ-SW-010, K-30 | KALDI |
| T-APP-EST-070 | CRC'si doğru ama SoC NaN olan kayıt, arayüz sözleşmesine göre BMS_ERR_CRC döner ve modül kayıtsız başlar | REQ-SW-025, REQ-SW-010, K-30 | KALDI |
| T-APP-EST-071 | CRC'si doğru ama hücre kapasitesi 0 olan kayıt, arayüz sözleşmesine göre BMS_ERR_CRC döner ve modül kayıtsız başlar | REQ-SW-025, REQ-SW-010, K-30 | KALDI |
| T-APP-EST-072 | CRC'si doğru ama SoC varyansı negatif olan kayıt, arayüz sözleşmesine göre BMS_ERR_CRC döner ve modül kayıtsız başlar | REQ-SW-025, REQ-SW-010, K-30 | KALDI |
| T-APP-EST-073 | Aralık dışı değerli kaydı çekirdek yüklemez: SoC varsayılandan başlar | REQ-SW-025 | GEÇTİ |
| T-APP-EST-074 | Geçerli kayıttan açılışta SoC, kapasite ve SoH kayıttan devam eder | REQ-COM-005, K-29, K-30 | GEÇTİ |
| T-APP-EST-075 | estimation_init kendisine verilen tamponu kopyalar: sonradan değişmesi yüklemeyi etkilemez | altyapı, K-30 | GEÇTİ |
| T-APP-EST-076 | init çağrılmadan save BMS_ERR_STATE döner | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-EST-077 | Henüz kayıt istenmeden save BMS_ERR_STATE döner ve tampon değişmez | REQ-SW-010, REQ-SW-025, K-30 | GEÇTİ |
| T-APP-EST-078 | save NULL tampon ya da 351 bayt ile BMS_ERR_PARAM döner | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-EST-079 | save büyük ve hizasız tampona tam 352 bayt yazar, taşmaz | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-EST-080 | Üretilen kayıt sürüm 5 ve bağımsız hesaplanan CRC-32 ile mühürlüdür | K-30, REQ-SW-025 | GEÇTİ |
| T-APP-EST-081 | İlk adımda kayıt istenmez | K-30 | GEÇTİ |
| T-APP-EST-082 | Kayıt isteği yalnız bir kez bildirilir; kayıt sonra yine alınabilir | K-30 | GEÇTİ |
| T-APP-EST-083 | Kayıt isteği sorulmazsa sonraki adımlarda da saklanır | K-30, altyapı | GEÇTİ |
| T-APP-EST-084 | save_due NULL ile false döner ve bekleyen isteği tüketmez | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-EST-085 | init çağrılmadan save_due false döner | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-EST-086 | 10 dakika (6000 adım) dolmadan kayıt istenmez, dolunca istenir | REQ-COM-005, K-29, K-30 | GEÇTİ |
| T-APP-EST-087 | SoC kayıtlı değerden 1 puan uzaklaşınca kayıt istenir, daha önce istenmez | REQ-COM-005, K-29, K-30 | GEÇTİ |
| T-APP-EST-088 | prepare_shutdown sonrası bir sonraki adım kayıt ister ve kapanış girişi tek adımlıktır | K-30 | GEÇTİ |
| T-APP-EST-089 | init çağrılmadan prepare_shutdown etkisizdir | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-EST-090 | Ofset bilgisi silinince yalnız 38. sözcük 0 olur ve CRC yenilenir; diğer 86 sözcük aynı kalır | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-EST-091 | Ofset bilgisi silinmiş kayıtla açılışta kalibrasyon istenir ama SoC ve ofset değeri korunur | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-EST-092 | Ofset bilgisi zaten 0 olan kayıtta silme BMS_OK döner ve kayıt değişmez | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-EST-093 | Ofset silme çalışan modülün durumuna ve bekleyen kayda dokunmaz | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-EST-094 | Ofset silmede NULL ya da 352'den farklı uzunluk BMS_ERR_PARAM döner, kayıt değişmez | REQ-SW-010, REQ-SW-025, K-31 | GEÇTİ |
| T-APP-EST-095 | Ofset silmede CRC'si bozuk kayıt BMS_ERR_CRC döner ve tampon değişmez | REQ-SW-010, REQ-SW-025, K-31 | GEÇTİ |
| T-APP-EST-096 | Ofset silmede sürümü yanlış kayıt BMS_ERR_CRC döner ve tampon değişmez | REQ-SW-010, REQ-SW-025, K-31 | GEÇTİ |
| T-APP-EST-097 | İstek yokken apply_reset false döner | K-29, REQ-SW-026 | GEÇTİ |
| T-APP-EST-098 | init çağrılmadan istek uygulanmaz | REQ-SW-010, K-29 | GEÇTİ |
| T-APP-EST-099 | init, öncesinde bırakılmış sıfırlama isteğini siler | REQ-SW-026, K-29 | GEÇTİ |
| T-APP-EST-100 | FET'ler kapalıyken istek bir kez uygulanır | K-29, REQ-SYS-024 | GEÇTİ |
| T-APP-EST-101 | FET açıkken gelen istek düşer, sonradan FET'ler kapanınca uygulanmaz | K-29, REQ-SYS-024 | GEÇTİ |
| T-APP-EST-102 | Sıfırlama SoC, SoH, kapasite ve ofseti varsayılanlara döndürür | K-29 | GEÇTİ |
| T-APP-EST-103 | Sıfırlamadan sonraki ilk adımda yeni (varsayılan) kayıt istenir ve flash'takinin yerine geçebilir | K-29, REQ-COM-005 | GEÇTİ |
| T-APP-EST-104 | Sıfırlama geçersiz adım sayacını da sıfırlar | K-29, altyapı | GEÇTİ |
| T-APP-EST-105 | Kestirim kaydı kalıcı kayda konup flash'tan geri okununca SoC kaldığı yerden sürer | K-29, K-31, REQ-COM-005 | GEÇTİ |
| T-APP-EST-106 | Ofset sıfırlama akışı: saklanan blokta bilgi silinip yazılınca açılışta ofset öğrenilmemiş, SoC ve sayaçlar aynı | K-29, K-31, REQ-COM-005 | GEÇTİ |
| T-APP-EST-107 | Genel sıfırlama akışı: kestirim bloğu boş kayıttan açılışta her şey varsayılan, ofset öğrenilmemiş | K-31, REQ-COM-005 | GEÇTİ |

## app_meas

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-APP-MEAS-001 | Sıfır ham değerde akım 0 mA, PACK_N 0 mV, ölçüm geçerli, seq ve zaman örneğinkidir | REQ-PRT-006, K-25 | GEÇTİ |
| T-APP-MEAS-002 | Akım ölçeği 175 A/V'tur ve deşarj eksi işaretlidir: tam skalada -577,5 A | REQ-PRT-006, K-25 | GEÇTİ |
| T-APP-MEAS-003 | Ara yuvarlama yapılmaz: 1 adım 141 mA, 710 adım 100 128 mA verir | K-25 | GEÇTİ |
| T-APP-MEAS-004 | Akım VDDA ile oranlanır: VDDA 3000 mV'ta tam skala -525 A | K-25 | GEÇTİ |
| T-APP-MEAS-005 | PACK_N bölücü 22,95 ile ölçeklenir: ham 1000, VDDA 3300 için 18 494 mV | K-25 | GEÇTİ |
| T-APP-MEAS-006 | PACK_N tam 45 000 mV geçerli, 45 001 mV geçersizdir | REQ-PRT-012, REQ-SW-025, K-25 | GEÇTİ |
| T-APP-MEAS-007 | PACK_N aralık dışıysa akım da verilmez ama seq ve zaman yazılır | REQ-PRT-012, K-25 | GEÇTİ |
| T-APP-MEAS-008 | VDDA hesaplanamazsa (0) tur geçersizdir, seq ve zaman yazılır | REQ-PRT-012, K-25 | GEÇTİ |
| T-APP-MEAS-009 | Akım int32 sınırını aşarsa tur geçersizdir | REQ-SW-025, K-25 | GEÇTİ |
| T-APP-MEAS-010 | Bayat ADC (zaman aşımı) tur geçersiz, bütün alanlar 0 (seq ve zaman dahil) | REQ-PRT-012, K-25 | GEÇTİ |
| T-APP-MEAS-011 | Henüz örnek yokken ölçüm geçersizdir | REQ-SW-020, K-25 | GEÇTİ |
| T-APP-MEAS-012 | measurement_adc_step NULL ile çağrılınca ADC'yi okumaz | REQ-SW-010 | GEÇTİ |
| T-APP-MEAS-013 | İlk örneklerde ortalama eldeki örneklerin ortalamasıdır | K-29 | GEÇTİ |
| T-APP-MEAS-014 | Ortalama penceresi 16 örnektir: tek darbe 16. örneğe kadar sayılır, 17.'de düşer | K-29 | GEÇTİ |
| T-APP-MEAS-015 | Ham değer anlık kalır, ortalama basamağı 16 örnekte yakalar | K-29, REQ-SW-019 | GEÇTİ |
| T-APP-MEAS-016 | Aynı seq'li örnek iki kez okunursa ortalamaya bir kez girer | K-29 | GEÇTİ |
| T-APP-MEAS-017 | Geçersiz tur ortalama penceresini boşaltır | K-29 | GEÇTİ |
| T-APP-MEAS-018 | measurement_init ortalama penceresini boşaltır | K-29 | GEÇTİ |
| T-APP-MEAS-019 | İlk BQ adımı AFE'yi init eder ve aynı turda geçerli ölçüm verir | REQ-SW-020, REQ-PRT-005, K-25 | GEÇTİ |
| T-APP-MEAS-020 | Hazır BQ sonraki turlarda yeniden init edilmez | K-25 | GEÇTİ |
| T-APP-MEAS-021 | 8 hücre kart eşlemesine göre (VC1-VC7, VC16) sırayla mV olarak gelir | REQ-PRT-005, K-25 | GEÇTİ |
| T-APP-MEAS-022 | BQ akımı işaretiyle mA gelir (şarj +, deşarj -) | REQ-PRT-006, K-25 | GEÇTİ |
| T-APP-MEAS-023 | Geçen yük mAh ve süre saniye olarak gelir | K-25 | GEÇTİ |
| T-APP-MEAS-024 | İç sıcaklık ve TS1 0,1 °C olarak kendi indekslerine yazılır | REQ-PRT-007, K-26 | GEÇTİ |
| T-APP-MEAS-025 | measurement zaman damgasını ve dengeleme bayrağını doldurmaz (0 yazar) | K-25, K-29 | GEÇTİ |
| T-APP-MEAS-026 | Tur başına TS2 ya da TS3'ten yalnız biri okunur: ilk turda TS2, ikinci turda TS3 | K-25 | GEÇTİ |
| T-APP-MEAS-027 | TS2 -40,0 ve 100,0 °C'de değer verir, bir adım dışında NONE olur ve tur geçerli kalır | REQ-PRT-012, K-25 | GEÇTİ |
| T-APP-MEAS-028 | Bir turda 11 I2C işlemi yapılır (hücreler tek blok, TS2/TS3'ten biri) | REQ-SW-019, K-25 | GEÇTİ |
| T-APP-MEAS-029 | Her okuma adımında (hücre, stack, akım, yük, sıcaklıklar, NTC) hata olursa tur geçersiz ve sıfırdır | REQ-PRT-012, REQ-SW-010, K-25 | GEÇTİ |
| T-APP-MEAS-030 | İlk başarısız okumada tur bırakılır (hücre hatasından sonra başka okuma yok) | K-25 | GEÇTİ |
| T-APP-MEAS-031 | Okunan veride CRC hatası turu geçersiz yapar | REQ-PRT-012, REQ-SW-025, K-25 | GEÇTİ |
| T-APP-MEAS-032 | Negatif hücre ya da stack okuması turu geçersiz yapar | REQ-PRT-012, K-25 | GEÇTİ |
| T-APP-MEAS-033 | Her hücre için 500 mV geçerli, 499 mV geçersizdir | REQ-PRT-012, K-25 | GEÇTİ |
| T-APP-MEAS-034 | Her hücre için 4500 mV geçerli, 4501 mV geçersizdir | REQ-PRT-012, K-25 | GEÇTİ |
| T-APP-MEAS-035 | Hücre toplamı ile stack farkı +1000 mV geçerli, +1001 mV geçersizdir | REQ-PRT-012, K-25 | GEÇTİ |
| T-APP-MEAS-036 | Hücre toplamı ile stack farkı -1000 mV geçerli, -1001 mV geçersizdir | REQ-PRT-012, K-25 | GEÇTİ |
| T-APP-MEAS-037 | İç sıcaklık ve TS1 -40,0 ile 100,0 °C'de geçerli, bir adım dışında tur geçersizdir | REQ-PRT-007, REQ-PRT-012, K-25 | GEÇTİ |
| T-APP-MEAS-038 | Makul olmayan veri 40 tur sürse de BQ yeniden init edilmez | K-25, K-28 | GEÇTİ |
| T-APP-MEAS-039 | Açılışta BQ yanıt vermezse tur geçersiz olur ve PC12 darbesi ile I2C sıfırlaması yapılır | REQ-SW-020, REQ-SW-025, K-28 | GEÇTİ |
| T-APP-MEAS-040 | Başarısız init sonrası 7 tur I2C'ye dokunulmaz, 8. turda (~0,5 s) yeniden denenir | K-28 | GEÇTİ |
| T-APP-MEAS-041 | Deneme sınırı yoktur: BQ uzun süre yoksa her 8 turda bir kurtarma sürer | K-28 | GEÇTİ |
| T-APP-MEAS-042 | BQ sonradan yanıt verince bir sonraki deneme turunda init olur ve ölçüm geçerli olur | K-28 | GEÇTİ |
| T-APP-MEAS-043 | 15 ardışık iletişim hatasında init yenilenmez, 16.'dan sonraki turda (~1 s) yenilenir | K-28 | GEÇTİ |
| T-APP-MEAS-044 | 15 hatadan sonra gelen tek başarılı tur sayacı sıfırlar | K-28 | GEÇTİ |
| T-APP-MEAS-045 | 16 hatadan sonra hat düzelmişse sonraki turda yeniden init ve geçerli ölçüm, PC12 darbesi yok | K-28 | GEÇTİ |
| T-APP-MEAS-046 | Takılı hat PC12 darbesiyle açılırsa BQ yeniden init edilip ölçüm geri gelir | K-28, REQ-SW-025 | GEÇTİ |
| T-APP-MEAS-047 | Yeniden init sonrası eski TS2/TS3 değerleri silinir | K-25 | GEÇTİ |
| T-APP-MEAS-048 | measurement_bq_step NULL ile çağrılınca BQ'ya erişmez | REQ-SW-010 | GEÇTİ |
| T-APP-MEAS-049 | BQ hazır değilken alarm adımı I2C'ye dokunmaz, çıktı sıfır ve geçersizdir | REQ-PRT-012, K-28 | GEÇTİ |
| T-APP-MEAS-050 | Alarm yok ve PC11 yüksekken yalnız ALARM_STATUS okunur, sonuç geçerlidir | K-28 | GEÇTİ |
| T-APP-MEAS-051 | SSA, SSBC ve PF alarm bitlerinin her biri Safety ve PF okumasını tetikler | REQ-PRT-012, K-28 | GEÇTİ |
| T-APP-MEAS-052 | Alarm bitleri dışındaki durum bitleri okumayı tetiklemez ve temizlenmez | K-28 | GEÇTİ |
| T-APP-MEAS-053 | PC11 düşükse alarm biti olmasa da Safety okunur, temizlenecek bit yoksa yazılmaz | K-28 | GEÇTİ |
| T-APP-MEAS-054 | Arıza sürerken alarm temizlenmez, arıza bitince yalnız okunan bitler temizlenir | K-28 | GEÇTİ |
| T-APP-MEAS-055 | Yalnız PF bayrağı bile olsa alarm temizlenmez | K-28 | GEÇTİ |
| T-APP-MEAS-056 | ALARM_STATUS, Safety ya da PF okuması başarısızsa alarm sonucu geçersizdir | REQ-PRT-012, REQ-SW-010, K-28 | GEÇTİ |
| T-APP-MEAS-057 | Alarm adımındaki hatalar yeniden init sayacına eklenmez | K-28 | GEÇTİ |
| T-APP-MEAS-058 | measurement_bq_alarm_step NULL ile çağrılınca BQ'ya erişmez | REQ-SW-010 | GEÇTİ |
| T-APP-MEAS-059 | measurement_init sonrası BQ yeniden init edilir | K-25 | GEÇTİ |

## app_prot

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-APP-PROT-001 | Nominal hücre, sıcaklık ve akımda uzun süre çalışınca hiçbir BQ arıza biti kurulmaz | K-15 | GEÇTİ |
| T-APP-PROT-002 | Arıza bit numaraları CAN ve kayıtta kullanılan sabit konumlardadır | altyapı | GEÇTİ |
| T-APP-PROT-003 | Tek hücre 3,65 V'ta (tam eşik) süresiz kalınca CELL_OV kurulmaz | REQ-PRT-003, K-15, K-26 | GEÇTİ |
| T-APP-PROT-004 | Hücre 3,651 V'ta 999 ms'de CELL_OV yoktur, 1000 ms'de yalnız CELL_OV kurulur | REQ-PRT-003, K-15 | GEÇTİ |
| T-APP-PROT-005 | OV süresi dolmadan hücre 3,65 V'a dönerse sayaç sıfırlanır, yeniden aşınca tam 1 s gerekir | REQ-PRT-003, K-26 | GEÇTİ |
| T-APP-PROT-006 | Kurulan CELL_OV 3,451 V'ta kalır, 3,450 V'ta hemen kalkar | REQ-PRT-003, K-15, K-26 | GEÇTİ |
| T-APP-PROT-007 | 8 hücrenin hangisi 3,66 V olursa olsun CELL_OV kurulur | REQ-PRT-003, REQ-PRT-005, K-26 | GEÇTİ |
| T-APP-PROT-008 | Hücre 2,50 V'ta (tam eşik) süresiz kalınca CELL_UV kurulmaz | REQ-PRT-004, K-15 | GEÇTİ |
| T-APP-PROT-009 | Hücre 2,499 V'ta 999 ms'de CELL_UV yoktur, 1000 ms'de yalnız CELL_UV kurulur | REQ-PRT-004, K-15 | GEÇTİ |
| T-APP-PROT-010 | Kurulan CELL_UV 2,899 V'ta kalır, 2,900 V'ta hemen kalkar | REQ-PRT-004, K-15 | GEÇTİ |
| T-APP-PROT-011 | 8 hücrenin hangisi 2,4 V olursa olsun CELL_UV kurulur | REQ-PRT-004, REQ-PRT-005, K-26 | GEÇTİ |
| T-APP-PROT-012 | Bir hücre aşırı yüksek, bir hücre aşırı düşükken CELL_OV ve CELL_UV birlikte kurulur | REQ-PRT-003, REQ-PRT-004 | GEÇTİ |
| T-APP-PROT-013 | TS1 0,0 °C iken CHG_UT kurulmaz; -0,1 °C'de 999 ms'de yok, 1 s'de yalnız CHG_UT | REQ-PRT-009, K-15 | GEÇTİ |
| T-APP-PROT-014 | CHG_UT +2,9 °C'de kalır, +3,0 °C'de hemen kalkar | REQ-PRT-009, K-15 | GEÇTİ |
| T-APP-PROT-015 | TS1 45,0 °C'de CHG_OT yok; 45,1 °C'de 999 ms'de yok, 1 s'de yalnız CHG_OT | REQ-PRT-009, K-15 | GEÇTİ |
| T-APP-PROT-016 | CHG_OT 40,1 °C'de kalır, 40,0 °C'de hemen kalkar | REQ-PRT-009, K-15 | GEÇTİ |
| T-APP-PROT-017 | TS1 -30,0 °C'de DSG_UT yok; -30,1 °C'de 1 s sonra DSG_UT (CHG_UT ile birlikte) | REQ-PRT-007, K-15, K-26 | GEÇTİ |
| T-APP-PROT-018 | DSG_UT -25,1 °C'de kalır, -25,0 °C'de kalkar, CHG_UT sürer | REQ-PRT-007, K-15 | GEÇTİ |
| T-APP-PROT-019 | TS1 55,0 °C'de DSG_OT yok; 55,1 °C'de 1 s sonra DSG_OT (CHG_OT ile birlikte) | REQ-PRT-007, K-15, K-26 | GEÇTİ |
| T-APP-PROT-020 | DSG_OT 50,1 °C'de kalır, 50,0 °C'de kalkar, CHG_OT sürer | REQ-PRT-007, K-15 | GEÇTİ |
| T-APP-PROT-021 | Sıcaklık korumaları akım yönünden bağımsızdır: deşarjda da şarj sıcaklık bitleri kurulur | REQ-PRT-009, K-26 | GEÇTİ |
| T-APP-PROT-022 | BQ iç sıcaklığı ve TS2/TS3 aşırı değerdeyken sıcaklık biti kurulmaz | REQ-PRT-007, K-26 | GEÇTİ |
| T-APP-PROT-023 | Şarj akımı tam 10,5 A'de süresiz kalınca CHG_OC kurulmaz | REQ-PRT-011, K-15 | GEÇTİ |
| T-APP-PROT-024 | Şarj akımı 10,501 A'de 999 ms'de CHG_OC yok, 1 s'de kurulur | REQ-PRT-011, K-15 | GEÇTİ |
| T-APP-PROT-025 | CHG_OC tam 10,0 A'de kalır, 9,999 A'de hemen kalkar | REQ-PRT-011, K-15, K-26 | GEÇTİ |
| T-APP-PROT-026 | Deşarj yönünde -20 A şarj aşırı akımı sayılmaz | REQ-PRT-011, K-25 | GEÇTİ |
| T-APP-PROT-027 | Akım tam 0,1 A'de 90 dk kalınca şarj zaman aşımı başlamaz | REQ-PRT-008, K-26 | GEÇTİ |
| T-APP-PROT-028 | Akım 0,101 A'de 5 399 999 ms'de CHG_TIMEOUT yok, tam 90 dk'da kurulur | REQ-PRT-008, K-15 | GEÇTİ |
| T-APP-PROT-029 | Şarj akımı kesilince CHG_TIMEOUT hemen kalkar ve yeni şarj 90 dk'yı baştan sayar | REQ-PRT-008, K-26 | GEÇTİ |
| T-APP-PROT-030 | Geçersiz BQ verisi 999 ms'de BQ_FAULT vermez, 1 s'de verir | REQ-PRT-012, K-15, K-26 | GEÇTİ |
| T-APP-PROT-031 | Tek geçerli tur BQ_FAULT bitini hemen kaldırır ve 1 s sayacını baştan başlatır | REQ-PRT-012, K-26 | GEÇTİ |
| T-APP-PROT-032 | Geçersiz turdaki sıfır alanlar yeni arıza üretmez (0 mV UV sayılmaz) | REQ-PRT-012, REQ-SW-025, K-26 | GEÇTİ |
| T-APP-PROT-033 | Kurulmuş OV, OT ve CHG_OC bitleri geçersiz turlarda korunur | REQ-PRT-012, K-26 | GEÇTİ |
| T-APP-PROT-034 | OV sürerken tek geçersiz BQ turu süreyi sıfırlamaz: ilk aşmadan 1 s sonra CELL_OV kurulur | REQ-PRT-003, REQ-SW-025, K-26 | KALDI |
| T-APP-PROT-035 | Her 500 ms'de bir geçersiz tur gelirken süren aşırı gerilim 10 s içinde CELL_OV üretir | REQ-PRT-003, REQ-PRT-014, K-26 | KALDI |
| T-APP-PROT-036 | Aşırı sıcaklık sürerken araya giren geçersiz tur süreyi sıfırlamaz | REQ-PRT-007, K-26 | KALDI |
| T-APP-PROT-037 | Şarjın 45. dakikasındaki tek geçersiz BQ turu 90 dk şarj zaman aşımını sıfırlamaz | REQ-PRT-008, K-26 | KALDI |
| T-APP-PROT-038 | uint32 zaman taşmasında 1 s gecikme doğru sayılır | K-26, altyapı | GEÇTİ |
| T-APP-PROT-039 | protection_bq_step NULL parametrede çıktıya yazmaz ve süre başlatmaz | REQ-SW-010 | GEÇTİ |
| T-APP-PROT-040 | protection_init bütün BQ bitlerini ve bekleyen süreleri siler | REQ-SW (başlangıç durumu), K-26 | GEÇTİ |
| T-APP-PROT-041 | I2t eşikleri karardaki sayılardır: 50 A sürekli, 75 000 A2s kesme, yarısında silme, dt en çok 10 ms | REQ-PRT-010, K-15, K-26 | GEÇTİ |
| T-APP-PROT-042 | İlk ADC örneği süre saymaz, kovaya bir şey eklemez | K-26 | GEÇTİ |
| T-APP-PROT-043 | 100 A'de kova 9999 ms'de dolmaz, 10 000 ms'de I2T kurulur | REQ-PRT-010, K-15 | GEÇTİ |
| T-APP-PROT-044 | 84 A yaklaşık 16,5 s'de (16 462 ms) keser | REQ-PRT-010, K-15 | GEÇTİ |
| T-APP-PROT-045 | 75 A x 15 s darbe kesmez, kova 46 875 A2s olur | REQ-PRT-010, K-15 | GEÇTİ |
| T-APP-PROT-046 | 60, 70, 80 ve 90 A kesme süreleri karar tablosundaki değerlerdir (68, 31, 19, 13 s) | REQ-PRT-010, K-15 | GEÇTİ |
| T-APP-PROT-047 | 51-99 A arasında her akımda kesme, hücre sınırından (119 000 A2s) önce gelir | REQ-PRT-010, REQ-PRT-014, K-15 | GEÇTİ |
| T-APP-PROT-048 | Tam 50 A'de kova ne artar ne azalır, 49,999 A'de azalır | REQ-PRT-010, K-26 | GEÇTİ |
| T-APP-PROT-049 | Kova 0'ın altına inmez: uzun soğumadan sonra 100 A yine tam 10 s'de keser | REQ-PRT-010, K-26 | GEÇTİ |
| T-APP-PROT-050 | Kova kesme değerinde tavanlanır: 30 s 100 A sonrası 75 000 A2s'de kalır | REQ-PRT-010, K-26 | GEÇTİ |
| T-APP-PROT-051 | 0 A'de kova tam yarıdayken I2T sürer (15 000 ms), 1 ms sonra kalkar | REQ-PRT-010, K-26 | GEÇTİ |
| T-APP-PROT-052 | I2T kalktıktan sonra kova kesmenin altındayken yeniden kurulmaz, dolunca kurulur | REQ-PRT-010, K-26 | GEÇTİ |
| T-APP-PROT-053 | Şarj yönündeki (+) akım kovayı doldurmaz, soğuma gibi sayılır | REQ-PRT-010, K-25 | GEÇTİ |
| T-APP-PROT-054 | I2t ortalama akımı kullanır: ham 0 A, ortalama 100 A ise kova dolar | REQ-PRT-010, K-29 | GEÇTİ |
| T-APP-PROT-055 | I2t ham akıma bakmaz: ham 90 A, ortalama 0 A ise kova boş kalır | REQ-PRT-010, K-29 | GEÇTİ |
| T-APP-PROT-056 | Örnekler arası 1000 ms olsa da en çok 10 ms sayılır: 100 A'de 1000 örnekte keser | REQ-PRT-010, K-26 | GEÇTİ |
| T-APP-PROT-057 | 10 ms aralıklı örnekler eksiksiz sayılır, 11 ms aralık 10 ms sayılır | K-26 | GEÇTİ |
| T-APP-PROT-058 | Aynı zaman damgalı ikinci örnek kovaya ekleme yapmaz | K-26 | GEÇTİ |
| T-APP-PROT-059 | Zaman uint32 taşarken fark doğru sayılır | K-26, altyapı | GEÇTİ |
| T-APP-PROT-060 | Geçersiz ADC turlarında kova ve kurulu I2T değişmez | REQ-PRT-010, REQ-PRT-012, K-26 | GEÇTİ |
| T-APP-PROT-061 | Aşırı büyük akım değeri (INT32_MIN) taşma yapmadan kovayı tavana getirir | REQ-SW-025, K-25 | GEÇTİ |
| T-APP-PROT-062 | Sıcak reset (keep_i2t) kovayı korur: 5 s + 5 s 100 A sonunda keser | REQ-PRT-010, REQ-SW-024, K-29 | GEÇTİ |
| T-APP-PROT-063 | Güç açılışı (keep_i2t false) kovayı ve kurulu I2T'yi siler | REQ-SW (başlangıç durumu), K-29 | GEÇTİ |
| T-APP-PROT-064 | Sıcak reset'te kurulu I2T ilk adımda (ADC geçersiz olsa da) geri bildirilir | REQ-PRT-010, K-29 | GEÇTİ |
| T-APP-PROT-065 | Sıcak reset'ten sonra geri yüklenen I2T yine kovanın yarısının altında kalkar | REQ-PRT-010, K-29 | GEÇTİ |
| T-APP-PROT-066 | Yarı ile kesme arasındaki kova, I2T kurulu değilken reset sonrası bit üretmez | K-29 | GEÇTİ |
| T-APP-PROT-067 | Kovada tek bit bozulursa (doğrulama değeri tutmaz) kova sıfırdan başlar | REQ-SW-024, K-29 | GEÇTİ |
| T-APP-PROT-068 | Doğrulama alanı ya da tripped bozulursa kova sıfırdan başlar | REQ-SW-024, K-29 | GEÇTİ |
| T-APP-PROT-069 | Doğrulama değeri tutsa da aralık dışı kova ya da tripped değeri reddedilir | REQ-SW-024, REQ-SW-025, K-29 | GEÇTİ |
| T-APP-PROT-070 | Sınır değerler (kova tam 75 000 A2s, tripped 1) sıcak reset'te kabul edilir | K-29 | GEÇTİ |
| T-APP-PROT-071 | Anlık aşırı akım: ham 100 A tek örnekte kurulmaz, 1 ms sonraki ikinci örnekte kurulur | REQ-PRT-006, K-15, K-26 | GEÇTİ |
| T-APP-PROT-072 | Ham 99,999 A sürekli aksa da OC_INST kurulmaz | REQ-PRT-006, K-15 | GEÇTİ |
| T-APP-PROT-073 | OC_INST akım 99,999 A'e inince hemen kalkar | REQ-PRT-006, K-26 | GEÇTİ |
| T-APP-PROT-074 | Arada 100 A altı örnek varsa (ardışık değil) OC_INST kurulmaz | K-26 | GEÇTİ |
| T-APP-PROT-075 | Anlık kesme ham akıma bakar: ortalama 200 A olsa da ham 0 A ise OC_INST yok | K-29 | GEÇTİ |
| T-APP-PROT-076 | Şarj yönünde +150 A anlık aşırı akım sayılmaz | K-25, K-26 | GEÇTİ |
| T-APP-PROT-077 | Gerçekçi 120 A basamağında I2t dolmadan önce 1 ms içinde OC_INST kurulur | REQ-PRT-006, REQ-SW-019, K-26 | GEÇTİ |
| T-APP-PROT-078 | 1 ms'de bir geçersiz örnek karışan 120 A akımda OC_INST yine kurulur | REQ-PRT-006, REQ-SW-025, K-26 | KALDI |
| T-APP-PROT-079 | ADC verisi 99 ms geçersizken ADC_FAULT yok, 100 ms'de kurulur | REQ-PRT-012, K-15, K-26 | GEÇTİ |
| T-APP-PROT-080 | Tek geçerli örnek ADC_FAULT'u hemen kaldırır ve 100 ms sayacını sıfırlar | REQ-PRT-012, K-26 | GEÇTİ |
| T-APP-PROT-081 | Kurulu OC_INST geçersiz ADC turlarında korunur, ADC_FAULT eklenir | REQ-PRT-012, K-26 | GEÇTİ |
| T-APP-PROT-082 | Şönt farkı tam 5 A süresiz sürse de SHUNT_OPEN kurulmaz | REQ-PRT-012, K-28 | GEÇTİ |
| T-APP-PROT-083 | Fark 5,001 A: 99 ms'de yok, 100 ms'de SHUNT_OPEN (iki yönde de) | REQ-PRT-012, K-28 | GEÇTİ |
| T-APP-PROT-084 | Fark 5 A'e inince SHUNT_OPEN hemen kalkar ve süre baştan sayılır | K-28 | GEÇTİ |
| T-APP-PROT-085 | Şarjda (BQ +10 A, ADC 0) şönt farkı sayılmaz | K-18, K-25 | GEÇTİ |
| T-APP-PROT-086 | Şönt farkı ham değil ortalama akımla hesaplanır | K-29 | GEÇTİ |
| T-APP-PROT-087 | BQ verisi geçersizken şönt kontrolü yeni SHUNT_OPEN üretmez, kurulu biti de silmez | K-28 | GEÇTİ |
| T-APP-PROT-088 | Fark sürerken tek geçersiz BQ verisi 100 ms şönt süresini sıfırlamaz | REQ-PRT-012, K-26, K-28 | KALDI |
| T-APP-PROT-089 | ADC adımı yalnız ADC bitlerini, BQ adımı yalnız BQ bitlerini yazar | K-26 | GEÇTİ |
| T-APP-PROT-090 | protection_adc_step herhangi bir NULL parametrede hiçbir şey yapmaz | REQ-SW-010 | GEÇTİ |

## app_sm

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-APP-SM-001 | Yalnız init çağrılınca hiçbir FET'e dokunulmaz, hepsi kapalı kalır | REQ-SYS-018, REQ-SW-026, K-28, KART_TESTLERI 45 | GEÇTİ |
| T-APP-SM-002 | Normal açılışta ilk geçerli veride CHG açılır ve DSG ön şarjla açılmaya başlar | REQ-SW-026, K-28, KART_TESTLERI 45 | GEÇTİ |
| T-APP-SM-003 | Ölçüm hiç geçerli olmazsa 60 s sonunda da hiçbir FET açılmaz | REQ-SW-025, REQ-SW-026, K-28, KART_TESTLERI 45 | GEÇTİ |
| T-APP-SM-004 | Yalnız ADC verisi geçersizken hiçbir FET açılmaz, geçerli olunca açılır | REQ-SW-025, K-28 | GEÇTİ |
| T-APP-SM-005 | Yalnız BQ verisi geçersizken hiçbir FET açılmaz, geçerli olunca açılır | REQ-SW-025, REQ-SW-017, K-28 | GEÇTİ |
| T-APP-SM-006 | Watchdog resetinden sonra geçerli veride de iki yön kapalı kalır, ON bekler | REQ-SYS-018, REQ-SW-016, K-28, KART_TESTLERI 74 | GEÇTİ |
| T-APP-SM-007 | Watchdog resetinden sonra CHG ON yalnız şarjı açar, deşarj komut beklemeye devam eder | K-28, KART_TESTLERI 74 | GEÇTİ |
| T-APP-SM-008 | Watchdog resetinden sonra DSG ON deşarjı ön şarjla açar, şarj komut bekler | K-28, KART_TESTLERI 74 | GEÇTİ |
| T-APP-SM-009 | Watchdog resetinden sonra ALL ON iki yönü açar ve bekleme bayrağı silinir | K-28, KART_TESTLERI 74 | GEÇTİ |
| T-APP-SM-010 | Watchdog resetinden sonra veri geçersizken gelen ON reddedilir ve hatırlanmaz | REQ-SW-025, K-28 | GEÇTİ |
| T-APP-SM-011 | statemachine_step(NULL) hiçbir pini okumaz ve hiçbir FET'e dokunmaz | REQ-SW-010, K-28 | GEÇTİ |
| T-APP-SM-012 | Açılışta engelli yön açılmaz, diğer yön açılır | REQ-SW-026, K-28 | GEÇTİ |
| T-APP-SM-013 | Açılışta Katman 2 tetikliyse hiçbir FET açılmaz ve PC6 düşse de komut beklenir | REQ-HW-010, REQ-HW-011, K-28 | GEÇTİ |
| T-APP-SM-014 | CHG OFF yalnız şarj FET'ini hemen kapatır, deşarj açık kalır | K-28, KART_TESTLERI 70 | GEÇTİ |
| T-APP-SM-015 | CHG OFF kalıcıdır: arıza olmasa da kendiliğinden açılmaz ve arıza beklemesi sayılmaz | K-28 | GEÇTİ |
| T-APP-SM-016 | CHG OFF sonrası CHG ON şarjı yeniden açar | K-28 | GEÇTİ |
| T-APP-SM-017 | DSG OFF deşarj FET'ini hemen kapatır, şarj açık kalır | K-28, KART_TESTLERI 70 | GEÇTİ |
| T-APP-SM-018 | DSG OFF sonrası DSG ON yine ön şarjdan geçer, DSG doğrudan açılmaz | K-28, Şartname §2.2 | GEÇTİ |
| T-APP-SM-019 | ALL OFF üç FET'i de kapatır ve iki yön de kapalı kalır | REQ-SYS-009, K-28, KART_TESTLERI 70 | GEÇTİ |
| T-APP-SM-020 | ALL OFF sonrası CHG ON yalnız şarjı açar | K-28 | GEÇTİ |
| T-APP-SM-021 | ALL OFF sonrası DSG ON yalnız deşarjı açar | K-28 | GEÇTİ |
| T-APP-SM-022 | ALL OFF sonrası ALL ON iki yönü de açar | K-28 | GEÇTİ |
| T-APP-SM-023 | Şarj engelliyken gelen CHG ON reddedilir: arıza geçince komut bekleyen yön açılmaz | REQ-SYS-024, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-024 | Deşarj engelliyken gelen DSG ON reddedilir ve arıza geçince hatırlanmaz | REQ-SYS-024, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-025 | ADC verisi geçersizken gelen ON reddedilir | REQ-SW-025, K-28 | GEÇTİ |
| T-APP-SM-026 | BQ verisi geçersizken gelen ON reddedilir | REQ-SW-025, K-28 | GEÇTİ |
| T-APP-SM-027 | Katman 2 tetikliyken gelen ALL ON reddedilir ve PC6 düşünce hatırlanmaz | REQ-HW-010, REQ-HW-011, K-28 | GEÇTİ |
| T-APP-SM-028 | ALL ON şarj engelliyken yalnız deşarjı açar | K-28 | GEÇTİ |
| T-APP-SM-029 | ALL ON deşarj engelliyken yalnız şarjı açar | K-28 | GEÇTİ |
| T-APP-SM-030 | OFF komutu veri geçersizken de uygulanır | REQ-SYS-009, K-28 | GEÇTİ |
| T-APP-SM-031 | Açık FET'ler yalnız veri geçersizleşince kapanmaz; kapatmayı arıza biti yapar | K-28 | GEÇTİ |
| T-APP-SM-032 | Tanımsız komut değeri ve CMD_NONE açık FET'leri değiştirmez | REQ-SW-025, K-28 | GEÇTİ |
| T-APP-SM-033 | Katman 2 tetikli değilken LATCH_RESET yok sayılır: PC10 darbesi verilmez | REQ-HW-010, K-28, KART_TESTLERI 71 | GEÇTİ |
| T-APP-SM-034 | CELL_OV biti CHG'yi kapatır, DSG açık kalır | REQ-PRT-003, REQ-PRT-002, K-15, K-28 | GEÇTİ |
| T-APP-SM-035 | CELL_OV geçince kapanan yön komutsuz yeniden açılır | REQ-PRT-003, REQ-PRT-002, K-15, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-036 | CELL_UV biti DSG'yi kapatır, CHG açık kalır | REQ-PRT-004, K-15, K-28 | GEÇTİ |
| T-APP-SM-037 | CELL_UV geçince kapanan yön komutsuz yeniden açılır | REQ-PRT-004, K-15, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-038 | CHG_UT biti CHG'yi kapatır, DSG açık kalır | REQ-PRT-009, K-15, K-28 | GEÇTİ |
| T-APP-SM-039 | CHG_UT geçince kapanan yön komutsuz yeniden açılır | REQ-PRT-009, K-15, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-040 | CHG_OT biti CHG'yi kapatır, DSG açık kalır | REQ-PRT-009, REQ-PRT-002, K-15, K-28 | GEÇTİ |
| T-APP-SM-041 | CHG_OT geçince kapanan yön komutsuz yeniden açılır | REQ-PRT-009, REQ-PRT-002, K-15, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-042 | DSG_UT biti iki yönü de kapatır | REQ-PRT-007, K-28 | GEÇTİ |
| T-APP-SM-043 | DSG_UT geçince kapanan yön komutsuz yeniden açılır | REQ-PRT-007, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-044 | DSG_OT biti iki yönü de kapatır | REQ-PRT-007, REQ-PRT-002, K-28 | GEÇTİ |
| T-APP-SM-045 | DSG_OT geçince kapanan yön komutsuz yeniden açılır | REQ-PRT-007, REQ-PRT-002, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-046 | I2T biti DSG'yi kapatır, CHG açık kalır | REQ-PRT-010, K-28 | GEÇTİ |
| T-APP-SM-047 | I2T geçince kapanan yön komutsuz yeniden açılır | REQ-PRT-010, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-048 | OC_INST biti DSG'yi kapatır, CHG açık kalır | REQ-PRT-006, K-28 | GEÇTİ |
| T-APP-SM-049 | OC_INST geçince kapanan yön kendiliğinden açılmaz, komut bekler | REQ-PRT-006, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-050 | ADC_FAULT biti DSG'yi kapatır, CHG açık kalır | REQ-PRT-012, K-28 | GEÇTİ |
| T-APP-SM-051 | ADC_FAULT geçince kapanan yön kendiliğinden açılmaz, komut bekler | REQ-PRT-012, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-052 | SHUNT_OPEN biti iki yönü de kapatır | REQ-PRT-012, K-28 | GEÇTİ |
| T-APP-SM-053 | SHUNT_OPEN geçince kapanan yön kendiliğinden açılmaz, komut bekler | REQ-PRT-012, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-054 | CHG_OC biti CHG'yi kapatır, DSG açık kalır | REQ-PRT-011, K-28 | GEÇTİ |
| T-APP-SM-055 | CHG_OC geçince kapanan yön kendiliğinden açılmaz, komut bekler | REQ-PRT-011, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-056 | CHG_TIMEOUT biti CHG'yi kapatır, DSG açık kalır | REQ-PRT-008, K-28 | GEÇTİ |
| T-APP-SM-057 | CHG_TIMEOUT geçince kapanan yön kendiliğinden açılmaz, komut bekler | REQ-PRT-008, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-058 | BQ_FAULT biti iki yönü de kapatır | REQ-SW-017, REQ-PRT-012, K-28 | GEÇTİ |
| T-APP-SM-059 | BQ_FAULT geçince kapanan yön kendiliğinden açılmaz, komut bekler | REQ-SW-017, REQ-PRT-012, K-28, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-060 | BQ_ALARM biti iki yönü de kapatır | REQ-PRT-012, K-28, K-32 | GEÇTİ |
| T-APP-SM-061 | BQ_ALARM geçince kapanan yön kendiliğinden açılmaz, komut bekler | REQ-PRT-012, K-28, K-32, KART_TESTLERI 47 | GEÇTİ |
| T-APP-SM-062 | Bit sürdükçe FET kapalı kalır: 10 s boyunca hiç yeniden açılmaz | REQ-PRT-002, K-28 | GEÇTİ |
| T-APP-SM-063 | Koruma maskesinde tanımsız bitler hiçbir FET'i kapatmaz | altyapı | GEÇTİ |
| T-APP-SM-064 | CELL_OV ve CELL_UV birlikteyken biri geçince yalnız o yön geri açılır | REQ-PRT-003, REQ-PRT-004, K-28 | GEÇTİ |
| T-APP-SM-065 | Komut bekleyen arıza geçici arızadan önce geçse de o yön komutsuz açılmaz | K-28 | GEÇTİ |
| T-APP-SM-066 | Bir çağrılık kısa OC_INST darbesi de mandallanır | REQ-PRT-006, K-28 | GEÇTİ |
| T-APP-SM-067 | Arıza sürerken gelen ON reddedilir; arıza geçince ikinci ON gerekir | REQ-SYS-024, K-28 | GEÇTİ |
| T-APP-SM-068 | Arıza ile ON aynı çağrıda gelirse FET açılmaz | REQ-SYS-024, K-28 | GEÇTİ |
| T-APP-SM-069 | Şarj tarafı komut beklemesi CHG ON ile silinir, DSG ON ile silinmez | K-28 | GEÇTİ |
| T-APP-SM-070 | Deşarj tarafı komut beklemesi DSG ON ile silinir, CHG ON ile silinmez | K-28 | GEÇTİ |
| T-APP-SM-071 | Arıza beklemesi sırasında gelen OFF bekleme göstergesini silmez | K-28 | GEÇTİ |
| T-APP-SM-072 | PACK_N 2000 mV iken ön şarj bitmiş sayılmaz | K-28, Şartname §2.2, KART_TESTLERI 46 | GEÇTİ |
| T-APP-SM-073 | PACK_N 1999 mV olunca DSG açılır ve PRECHG ile birlikte açık kalır | K-28, Şartname §2.2, KART_TESTLERI 46 | GEÇTİ |
| T-APP-SM-074 | DSG açıldıktan 4 ms sonra PRECHG hâlâ açıktır | K-28, Şartname §2.2 | GEÇTİ |
| T-APP-SM-075 | DSG açıldıktan 5 ms sonra PRECHG kapanır, DSG açık kalır | K-28, Şartname §2.2 | GEÇTİ |
| T-APP-SM-076 | FET sırası PRECHG açık, DSG açık, PRECHG kapalıdır | K-28, Şartname §2.2 | GEÇTİ |
| T-APP-SM-077 | Yük yokken (PACK_N baştan 0) DSG aynı çağrıda açılır, PRECHG 5 ms sonra kapanır | K-28, KART_TESTLERI 46 | GEÇTİ |
| T-APP-SM-078 | Ön şarj 99 ms'de henüz zaman aşımına uğramaz | K-28, Şartname §2.2, KART_TESTLERI 46 | GEÇTİ |
| T-APP-SM-079 | Ön şarj 100 ms'de bitmezse PRECHG kapanır, DSG açılmaz, bayraklar kurulur | REQ-SYS-009, K-28, Şartname §2.2, KART_TESTLERI 46 | GEÇTİ |
| T-APP-SM-080 | PACK_N tam 100 ms anında eşiğin altına inerse zaman aşımı yerine DSG açılır | K-28 | GEÇTİ |
| T-APP-SM-081 | Zaman aşımından sonra PACK_N düşse de otomatik tekrar deneme yapılmaz | K-28, KART_TESTLERI 46 | GEÇTİ |
| T-APP-SM-082 | Zaman aşımından sonra DSG ON ön şarjı yeniden başlatır ve bayrakları siler | K-28, KART_TESTLERI 46 | GEÇTİ |
| T-APP-SM-083 | Zaman aşımından sonra ALL ON da zaman aşımı bayrağını siler | K-28 | GEÇTİ |
| T-APP-SM-084 | CHG ON, DSG OFF ve ALL OFF zaman aşımı bayrağını silmez | K-28 | GEÇTİ |
| T-APP-SM-085 | Reddedilen DSG ON zaman aşımı bayrağını silmez | K-28 | GEÇTİ |
| T-APP-SM-086 | Yeniden denenen ön şarj yine 100 ms sonra zaman aşımına uğrar | K-28 | GEÇTİ |
| T-APP-SM-087 | ADC verisi geçersizken PACK_N düşük okunsa da DSG açılmaz ve zaman aşımı olur | REQ-SW-025, K-28 | GEÇTİ |
| T-APP-SM-088 | Başlamış ön şarjda devir kararı yalnız ADC geçerliliğine bakar | K-28 | GEÇTİ |
| T-APP-SM-089 | Ön şarj sürerken deşarj arızası gelirse PRECHG hemen kapanır, DSG açılmaz | REQ-SYS-009, K-28 | GEÇTİ |
| T-APP-SM-090 | Deşarjı kapatan her bit süren ön şarjı iptal eder | REQ-SYS-009, K-28 | GEÇTİ |
| T-APP-SM-091 | Şarjı kapatan arıza süren ön şarjı bozmaz | K-28 | GEÇTİ |
| T-APP-SM-092 | İptal edilen ön şarjın süresi yeni denemeye taşınmaz | K-28 | GEÇTİ |
| T-APP-SM-093 | Devir sırasında deşarj arızası gelirse DSG ve PRECHG birlikte kapanır | REQ-SYS-009, K-28 | GEÇTİ |
| T-APP-SM-094 | Ön şarj sırasında DSG OFF ön şarjı iptal eder ve sonradan DSG açılmaz | K-28 | GEÇTİ |
| T-APP-SM-095 | Ön şarj sırasında ALL OFF üç FET'i kapatır ve zaman aşımı oluşmaz | K-28 | GEÇTİ |
| T-APP-SM-096 | Ön şarj sırasında Katman 2 tetiklenirse üç FET kapanır, zaman aşımı oluşmaz | REQ-HW-011, K-28, KART_TESTLERI 48 | GEÇTİ |
| T-APP-SM-097 | Ön şarj sürerken gelen DSG ON süreyi yeniden başlatmaz | K-28 | GEÇTİ |
| T-APP-SM-098 | DSG açıkken gelen DSG ON ön şarjı yeniden başlatmaz | K-28 | GEÇTİ |
| T-APP-SM-099 | DSG açıkken PACK_N yükselse de FET'ler değişmez | K-28 | GEÇTİ |
| T-APP-SM-100 | Zaman sayacı taşarken 100 ms zaman aşımı ve 5 ms devir doğru ölçülür | REQ-SW-025, K-28 | GEÇTİ |
| T-APP-SM-101 | PC6 = 1 olduğu çağrıda üç FET kapanır ve iki yön komut bekler | REQ-SYS-003, REQ-HW-011, K-28, KART_TESTLERI 48 | GEÇTİ |
| T-APP-SM-102 | PC6 düşse de hiçbir FET kendiliğinden açılmaz | REQ-HW-010, K-28, KART_TESTLERI 48 | GEÇTİ |
| T-APP-SM-103 | PC6 düştükten sonra ALL ON iki yönü ön şarjla açar | REQ-HW-010, K-28 | GEÇTİ |
| T-APP-SM-104 | Tetiklenmeden 2999 ms sonra LATCH_RESET reddedilir | REQ-HW-010, REQ-SYS-024, K-28, KART_TESTLERI 71 | GEÇTİ |
| T-APP-SM-105 | Tetiklenmeden 3000 ms sonra LATCH_RESET kabul edilir ve PC10 yükselir | REQ-HW-010, REQ-HW-011, K-28, KART_TESTLERI 71 | GEÇTİ |
| T-APP-SM-106 | PC10 darbesi 9 ms'de sürer, 10 ms'de biter | REQ-HW-010, K-28, KART_TESTLERI 71 | GEÇTİ |
| T-APP-SM-107 | Darbeden sonra 4 ms'de sıra sürer, 5 ms'de biter | REQ-HW-010, K-28 | GEÇTİ |
| T-APP-SM-108 | Mandal darbe sırasında silinince sıra bitmeden gelen ON reddedilir, FET açılmaz | REQ-HW-011, REQ-SYS-024, K-28, KART_TESTLERI 71 | GEÇTİ |
| T-APP-SM-109 | Silinen mandal FET açmaz; iki yön ON komutu bekler | REQ-HW-010, K-28, KART_TESTLERI 71 | GEÇTİ |
| T-APP-SM-110 | Sıranın bittiği çağrıda gelen ON kabul edilir | K-28 | GEÇTİ |
| T-APP-SM-111 | Başarısız denemeden sonra 2999 ms'de yeni deneme reddedilir, 3000 ms'de kabul edilir | REQ-HW-010, K-28, KART_TESTLERI 71 | GEÇTİ |
| T-APP-SM-112 | Üç denemeden sonra dördüncü LATCH_RESET reddedilir | REQ-HW-010, REQ-SYS-024, K-28, KART_TESTLERI 71 | GEÇTİ |
| T-APP-SM-113 | Deneme sayacı mandal silinip yeniden tetiklense de sıfırlanmaz | REQ-HW-010, K-28 | GEÇTİ |
| T-APP-SM-114 | Yeni tetiklenme 3 s beklemeyi baştan başlatır | REQ-HW-010, K-28 | GEÇTİ |
| T-APP-SM-115 | Açılışta zaten tetikli mandal için 3 s ilk çağrıdan sayılır | REQ-HW-010, K-28 | GEÇTİ |
| T-APP-SM-116 | Akım +1999 mA iken LATCH_RESET kabul edilir | REQ-HW-011, K-28 | GEÇTİ |
| T-APP-SM-117 | Akım +2000 mA iken LATCH_RESET reddedilir | REQ-HW-011, K-28 | GEÇTİ |
| T-APP-SM-118 | Akım -1999 mA iken LATCH_RESET kabul edilir | REQ-HW-011, K-28 | GEÇTİ |
| T-APP-SM-119 | Akım -2000 mA iken LATCH_RESET reddedilir | REQ-HW-011, K-28 | GEÇTİ |
| T-APP-SM-120 | Koruma maskesinde herhangi bir bit varken LATCH_RESET reddedilir | REQ-HW-011, REQ-SYS-024, K-28 | GEÇTİ |
| T-APP-SM-121 | ADC ölçümü geçersizken LATCH_RESET reddedilir | REQ-HW-011, REQ-SW-025, K-28 | GEÇTİ |
| T-APP-SM-122 | BQ ölçümü geçersizken LATCH_RESET reddedilir | REQ-HW-011, REQ-SW-025, K-28 | GEÇTİ |
| T-APP-SM-123 | Reddedilen deneme sayaçtan düşmez ve sonradan hatırlanmaz | K-28 | GEÇTİ |
| T-APP-SM-124 | Sıra sürerken yinelenen LATCH_RESET yeni darbe başlatmaz ve sayacı artırmaz | REQ-HW-010, K-28 | GEÇTİ |
| T-APP-SM-125 | Darbe sürerken arıza gelse de PC10 süresinde LOW'a döner | REQ-HW-011, K-28 | GEÇTİ |
| T-APP-SM-126 | Katman 2 işlenirken mandal silme darbesi kendiliğinden hiç verilmez | REQ-HW-010, REQ-HW-011, K-28 | GEÇTİ |
| T-APP-SM-127 | Kalibrasyonda 19999 ms'de hiçbir FET açık değildir | REQ-EST-001, K-30, KART_TESTLERI 80 | GEÇTİ |
| T-APP-SM-128 | Kalibrasyon 20000 ms'de biter ve iki yön ön şarjla açılır | REQ-EST-001, K-30, KART_TESTLERI 80 | GEÇTİ |
| T-APP-SM-129 | Kalibrasyon süresi ilk geçerli ölçümden sayılır, açılıştan değil | K-30 | GEÇTİ |
| T-APP-SM-130 | Yalnız BQ geçersizken kalibrasyon süresi başlamaz | K-30 | GEÇTİ |
| T-APP-SM-131 | Kalibrasyon bir kez yapılır: sonraki arıza temizlenince bekleme yoktur | K-30 | GEÇTİ |
| T-APP-SM-132 | Süre içinde gelen ON kabul edilir ama FET süre dolunca açılır | K-30 | GEÇTİ |
| T-APP-SM-133 | Süre içinde gelen OFF süre dolunca da geçerli kalır | K-30 | GEÇTİ |
| T-APP-SM-134 | Süre içinde mandallanan arıza süre dolunca o yönü açtırmaz | K-30, K-28 | GEÇTİ |
| T-APP-SM-135 | Süre dolarken aktif olan arıza o yönü kapalı tutar | K-30, K-28 | GEÇTİ |
| T-APP-SM-136 | Süre içinde geçici arıza gelip geçerse FET yine süre dolunca açılır | K-30 | GEÇTİ |
| T-APP-SM-137 | Ölçüm süre ortasında geçersizleşip düzelirse süre baştan başlamaz | K-30 | GEÇTİ |
| T-APP-SM-138 | Süre ölçüm geçersizken dolarsa FET açılmaz, ölçüm düzelince beklemeden açılır | K-30, REQ-SW-025 | GEÇTİ |
| T-APP-SM-139 | Açılışta Katman 2 tetikliyken kalibrasyon süresi başlamaz | K-30, K-28 | GEÇTİ |
| T-APP-SM-140 | Watchdog resetinde kalibrasyon yapılmaz: ON komutu FET'i hemen açar | K-30, K-28, KART_TESTLERI 80 | GEÇTİ |
| T-APP-SM-141 | Ofset kayıtlıyken (calibrate false) bekleme yapılmaz | K-30, KART_TESTLERI 80 | GEÇTİ |
| T-APP-SM-142 | Zaman sayacı taşarken de kalibrasyon tam 20 s sürer | K-30, REQ-SW-025 | GEÇTİ |
| T-APP-SM-143 | Bozulmuş ön şarj adımı DSG ve PRECHG'yi kapatıp baştan başlatılır | REQ-SW-025, REQ-SW-024, K-28 | GEÇTİ |
| T-APP-SM-144 | Bozulmuş mandal silme adımı PC10'u LOW yapıp boşa döner | REQ-SW-025, REQ-HW-011, K-28 | GEÇTİ |
| T-APP-SM-145 | Mandal silme koşulu herhangi bir FET açıkken sağlanmaz | REQ-HW-011, K-28 | GEÇTİ |

## app_stor

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-APP-STOR-001 | Bağımsız CRC-32 yardımcısı standart denetim değerini verir (123456789 -> CBF43926) | altyapı | GEÇTİ |
| T-APP-STOR-002 | Flash sürücüsü hazır değilken storage_init BMS_ERR_STATE döner ve yazma reddedilir | REQ-SW-010, K-29 | GEÇTİ |
| T-APP-STOR-003 | Açılışta flash okuması parametre hatası verirse storage_init aynı hatayı döndürür | REQ-SW-010, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-004 | Boş flash'ta storage_init BMS_OK döner, okuma BMS_ERR_STATE verir, hiçbir sayfa silinmez | K-29, REQ-COM-005 | GEÇTİ |
| T-APP-STOR-005 | storage_init çağrılmadan okuma ve yazma BMS_ERR_STATE döner | REQ-SW-010 | GEÇTİ |
| T-APP-STOR-006 | Yazmada NULL veri, 0 ya da 501 bayt BMS_ERR_PARAM döner ve flash'a dokunulmaz | REQ-SW-010, K-29 | GEÇTİ |
| T-APP-STOR-007 | Okumada NULL tampon, 0 ya da 501 bayt BMS_ERR_PARAM döner | REQ-SW-010 | GEÇTİ |
| T-APP-STOR-008 | 500 baytlık (en büyük) kayıt yazılır ve aynen okunur | K-29 | GEÇTİ |
| T-APP-STOR-009 | Yazılan yuva biçimi: seq 1, uzunluk, ayrılmış 0, veri, kalanı 0, ilk 508 baytın CRC-32'si | K-29, altyapı | GEÇTİ |
| T-APP-STOR-010 | Okuma uzunluğu kayıttakinden bir eksik ya da bir fazlaysa BMS_ERR_PARAM döner, tampon değişmez | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-011 | Yazılan son kayıt yeniden açılışta bulunur | K-29, REQ-COM-005 | GEÇTİ |
| T-APP-STOR-012 | Ardışık yazımlar sıradaki yuvalara artan sıra numarasıyla gider | K-29 | GEÇTİ |
| T-APP-STOR-013 | Yeniden açılıştan sonra yazım kaldığı yuvadan ve sıra numarasından sürer | K-29 | GEÇTİ |
| T-APP-STOR-014 | 64 yuva dolunca 65. kayıt ilk yuvaya döner ve yalnız ilk sayfa ikinci kez silinir | K-29 | GEÇTİ |
| T-APP-STOR-015 | Üç tam turda 16 sayfa eşit sayıda silinir, ayrılan alanın dışına yazılmaz | K-29, altyapı | GEÇTİ |
| T-APP-STOR-016 | Her yazımdan sonra yeniden açılsa da iki turdan uzun dizide hep en son kayıt okunur | K-29, REQ-COM-005 | GEÇTİ |
| T-APP-STOR-017 | Sıra numarası en büyük kayıt yuva konumundan bağımsız seçilir | K-29 | GEÇTİ |
| T-APP-STOR-018 | Uzunluğu 0 olan kayıt CRC'si doğru olsa da kayıt sayılmaz | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-019 | Uzunluğu 501 olan kayıt CRC'si doğru olsa da kayıt sayılmaz, 500 olan sayılır | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-020 | Son kaydın sıra numarasında tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-021 | Son kaydın uzunluk alanında tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-022 | Son kaydın ayrılmış alanda tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-023 | Son kaydın verinin ilk baytında tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-024 | Son kaydın verinin son dolgu baytında tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-025 | Son kaydın CRC alanında tek bit bozulursa kayıt reddedilir ve bir önceki kayıt okunur | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-026 | Açılıştan sonra son kayıt bozulursa okuma BMS_ERR_CRC döner, tampon değişmez | REQ-SW-025, K-29 | GEÇTİ |
| T-APP-STOR-027 | Açılışta son kaydın yuvası ECC hatası verirse bir önceki kayıt seçilir | REQ-SW-025, K-29 | GEÇTİ |
| T-APP-STOR-028 | Sıradaki yuva ECC hatalıysa atlanır, kayıt bir sonraki yuvaya yazılır | REQ-SW-025, K-29 | GEÇTİ |
| T-APP-STOR-029 | Sıradaki yuva boş değilse atlanır ve üzerine yazılmaz | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-030 | Sayfanın kalan bütün yuvaları doluysa sonraki sayfa silinip ilk yuvasına yazılır, son kaydın sayfası silinmez | K-29 | GEÇTİ |
| T-APP-STOR-031 | Kayıt yokken ilk sayfada eski çöp varsa sayfa silinip ilk yuvaya yazılır | K-29 | GEÇTİ |
| T-APP-STOR-032 | Sayfa silme hatasında hata kodu döner, flash'a yazılmaz; hata geçince yazım başarılı olur | REQ-SW-025, K-29 | GEÇTİ |
| T-APP-STOR-033 | Sayfa sınırında silme başarısızsa önceki kayıt okunmaya devam eder | REQ-SW-025, K-29 | GEÇTİ |
| T-APP-STOR-034 | Yazma hatasında hata kodu döner ve son kayıt değişmez; sonraki yazım başarılı olur | REQ-SW-025, K-29 | GEÇTİ |
| T-APP-STOR-035 | Yazımdan sonraki geri okuma tutmazsa BMS_ERR_CRC döner ve yazılan yuva son kayıt sayılmaz | REQ-SW-025, K-29 | GEÇTİ |
| T-APP-STOR-036 | Yazımın 8 baytlık her adımında güç kesilirse yeniden açılışta eski kayıt okunur | REQ-SYS-017, REQ-SW-025, K-29 | GEÇTİ |
| T-APP-STOR-037 | Yarım kalmış yuva sonraki açılışta atlanır ve yeni kayıt temiz yuvaya yazılır | REQ-SYS-017, K-29 | GEÇTİ |
| T-APP-STOR-038 | Yeni sayfa silindikten hemen sonra güç kesilirse önceki sayfadaki son kayıt korunur | REQ-SYS-017, K-29 | GEÇTİ |
| T-APP-STOR-039 | Kalıcı kayıt 468 bayt, kestirim bloğu 352 bayt ve halka 8 elemanlıdır | K-29 | GEÇTİ |
| T-APP-STOR-040 | image_load NULL ile BMS_ERR_PARAM döner | REQ-SW-010 | GEÇTİ |
| T-APP-STOR-041 | Kayıt yokken image_load hata döner, image sıfırlanır ve sürüm 1 olur | K-29, REQ-COM-005 | GEÇTİ |
| T-APP-STOR-042 | Depo hazır değilken image_load BMS_ERR_STATE döner ve image yine sıfırlanır | REQ-SW-025 | GEÇTİ |
| T-APP-STOR-043 | Yazılan kalıcı kayıt yeniden açılışta bayt bayt aynı yüklenir | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-044 | Sürümü 0 olan 468 baytlık kayıt reddedilir (BMS_ERR_CRC) ve image sıfırlanır | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-045 | Sürümü 2 olan 468 baytlık kayıt reddedilir (BMS_ERR_CRC) ve image sıfırlanır | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-046 | Kestirim uzunluğu 353 olan kayıt reddedilir ve image sıfırlanır | REQ-SW-025, K-29 | GEÇTİ |
| T-APP-STOR-047 | Kestirim bloğu olmayan (est_len 0) kayıt kabul edilir, sayaçlar korunur | K-29, K-31 | GEÇTİ |
| T-APP-STOR-048 | Eski 352 baytlık kayıt tanınır: kestirim bloğu alınır, sayaçlar ve arıza halkası 0 başlar | K-29, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-049 | Uzunluğu 1 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-050 | Uzunluğu 100 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-051 | Uzunluğu 351 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-052 | Uzunluğu 353 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-053 | Uzunluğu 467 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-054 | Uzunluğu 469 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-055 | Uzunluğu 500 bayt olan tanınmayan kayıt reddedilir (BMS_ERR_PARAM) ve image sıfırlanır | K-29, REQ-SW-025 | GEÇTİ |
| T-APP-STOR-056 | Eski kayıttan yüklenip ilk yazımda yeni biçime geçilir ve kestirim bloğu korunur | K-29 | GEÇTİ |
| T-APP-STOR-057 | Yeni 468 baytlık kayıt eski firmware'in 352 baytlık okumasında uzunluktan reddedilir | K-29 | GEÇTİ |
| T-APP-STOR-058 | Son kalıcı kayıt bozulursa açılışta bir önceki kayıt yüklenir | REQ-SW-025, REQ-COM-005 | GEÇTİ |
| T-APP-STOR-059 | Açılış sayacı her açılışta yükle-artır-yaz akışıyla birer artar | K-29, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-060 | Arıza kaydında NULL log verilirse hiçbir şey olmaz | REQ-SW-010 | GEÇTİ |
| T-APP-STOR-061 | İlk arıza 0. konuma maske, açılış numarası ve süreyle yazılır | K-29, REQ-COM-005 | GEÇTİ |
| T-APP-STOR-062 | Sekiz arıza halkayı sırayla doldurur | K-29, REQ-COM-005 | GEÇTİ |
| T-APP-STOR-063 | Dokuzuncu arıza en eskisinin (0. konum) üzerine yazar, diğerleri kalır | K-29, REQ-COM-005 | GEÇTİ |
| T-APP-STOR-064 | Halka defalarca dönse de en yeni kayıt (fault_total - 1) mod 8 konumundadır | K-29, REQ-COM-005 | GEÇTİ |
| T-APP-STOR-065 | Arıza halkası kaydedilip yeniden yüklenince aynen okunur | K-29, REQ-COM-005, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-066 | Şarj akımı (artı) toplam deşarja eklenmez ve birikmiş kesri silmez | K-29, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-067 | Sıfır akım toplamı değiştirmez | K-29, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-068 | 1 mAh'ın 1 mA·ms eksiğinde toplam artmaz, kesir saklanır | K-29, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-069 | Tam 3 600 000 mA·ms 1 mAh sayılır ve kesir 0 olur | K-29, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-070 | Önceki kesir yeni örnekle 1 mAh'ı 1 mA·ms aşınca 1 eklenir, kesir 1 kalır | K-29, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-071 | 100 ms'lik 144 adım 2,5 A deşarj tam 10 mAh eder (kesir kaybolmaz) | K-29, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-072 | Bir saat 2,5 A deşarj 2500 mAh (bir eşdeğer döngü) ekler | K-29, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-073 | Süre 0 ise toplam ve kesir değişmez | K-29, REQ-COM-006 | GEÇTİ |
| T-APP-STOR-074 | En negatif akım ve en uzun süre ara işlemde taşmaz | REQ-SW-025, K-29 | GEÇTİ |
| T-APP-STOR-075 | Toplam ya da kesir işaretçisi NULL ise hiçbir değer değişmez | REQ-SW-010 | GEÇTİ |
| T-APP-STOR-076 | Açılışta bekleyen sıfırlama isteği yoktur | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-STOR-077 | OFFSET sıfırlama isteği bir kez verilir, ikinci alışta NONE döner | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-STOR-078 | FULL sıfırlama isteği bir kez verilir, ikinci alışta NONE döner | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-STOR-079 | Alınmadan ikinci istek gelirse son istek geçerlidir | K-31, REQ-SYS-024 | GEÇTİ |
| T-APP-STOR-080 | İstek bırakmak tek başına flash'ı silmez ya da yazmaz | K-31, altyapı | GEÇTİ |

## app_sup

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-APP-LED-001 | Sorun yokken arıza, DSG, CHG ve BAL LED'leri sönüktür | REQ-COM-002, K-28, KART_TESTLERI 53 | GEÇTİ |
| T-APP-LED-002 | DSG FET açıkken yalnız DSG LED'i sabit yanar, kapanınca söner | K-28, KART_TESTLERI 53 | GEÇTİ |
| T-APP-LED-003 | CHG FET açıkken yalnız CHG LED'i sabit yanar, kapanınca söner | K-28, KART_TESTLERI 53 | GEÇTİ |
| T-APP-LED-004 | Yalnız PRECHG açıkken DSG ve CHG LED'leri sönüktür | K-28 | GEÇTİ |
| T-APP-LED-005 | Dengeleme aktifken BAL LED'i ölçüm duraklamasında da yanık kalır | REQ-HW-007, K-28, KART_TESTLERI 53 | GEÇTİ |
| T-APP-LED-006 | Herhangi bir arıza biti varken arıza LED'i sabit yanar | REQ-COM-002, K-28, KART_TESTLERI 53 | GEÇTİ |
| T-APP-LED-007 | Geçici arıza geçince komut beklemesi yoksa arıza LED'i söner | K-28 | GEÇTİ |
| T-APP-LED-008 | PC6 = 1 iken arıza LED'i 100 ms yanık 100 ms sönük (5 Hz) yanıp söner | REQ-HW-011, REQ-COM-002, K-28, KART_TESTLERI 53 | GEÇTİ |
| T-APP-LED-009 | 100 ms'lik Supervisor turunda 5 Hz deseni her turda değişir | K-28, KART_TESTLERI 53 | GEÇTİ |
| T-APP-LED-010 | PC6 = 1 aktif arıza bitinden önceliklidir: 5 Hz sürer | K-28 | GEÇTİ |
| T-APP-LED-011 | PC6 = 1 komut beklemesinden önceliklidir: 5 Hz sürer | K-28 | GEÇTİ |
| T-APP-LED-012 | Aktif arıza komut beklemesinden önceliklidir: sabit yanar | K-28 | GEÇTİ |
| T-APP-LED-013 | Mandallı arıza geçip komut beklerken arıza LED'i 1 Hz yanıp söner | REQ-COM-002, K-28, KART_TESTLERI 53 | GEÇTİ |
| T-APP-LED-014 | Beklenen ON komutu kabul edilince 1 Hz biter ve LED söner | K-28 | GEÇTİ |
| T-APP-LED-015 | PC6 düştükten sonra komut beklendiği için 1 Hz yanıp söner | REQ-HW-011, K-28, KART_TESTLERI 53 | GEÇTİ |
| T-APP-LED-016 | Ön şarj zaman aşımından sonra arıza LED'i 1 Hz yanıp söner | K-28 | GEÇTİ |
| T-APP-LED-017 | Watchdog resetinden sonra ON beklenirken arıza LED'i 1 Hz yanıp söner | REQ-COM-002, K-28 | GEÇTİ |
| T-APP-LED-018 | Elle CHG/DSG OFF arıza sayılmaz: arıza LED'i sönük kalır | K-28, KART_TESTLERI 53 | GEÇTİ |
| T-APP-LED-019 | Açılış kalibrasyonu sürerken arıza LED'i sönüktür | K-30 | GEÇTİ |
| T-APP-LED-020 | leds_step nabız LED'ine, FET'lere ve PC10'a dokunmaz | REQ-SYS-003, K-24 | GEÇTİ |
| T-APP-SUP-001 | supervisor_init IWDG'yi bir kez başlatır ve beslemez | REQ-SW-016, K-24 | GEÇTİ |
| T-APP-SUP-002 | IWDG başlatılamazsa hata kodu çağırana döner | REQ-SW-010, REQ-SW-016 | GEÇTİ |
| T-APP-SUP-003 | Kritik görevler canlıyken her turda IWDG bir kez beslenir | REQ-SW-016, REQ-SW-023, K-24 | GEÇTİ |
| T-APP-SUP-004 | Kritik görev biti eksikken IWDG hiç beslenmez | REQ-SW-016, REQ-SYS-018, K-24, KART_TESTLERI 30 | GEÇTİ |
| T-APP-SUP-005 | Görevler canlı değilken nabız LED'i durur | K-24, KART_TESTLERI 30 | GEÇTİ |
| T-APP-SUP-006 | Nabız LED'i 4 turda değişmez, 5. turda bir kez değişir | K-24, KART_TESTLERI 29 | GEÇTİ |
| T-APP-SUP-007 | 100 ms turla 10 s'de LED 20 kez değişir (1 Hz) | K-24, KART_TESTLERI 29 | GEÇTİ |
| T-APP-SUP-008 | Eksik heartbeat turu nabız sayacını ilerletmez, sıfırlamaz da | K-24 | GEÇTİ |
| T-APP-SUP-009 | Heartbeat geri gelince besleme yeniden başlar | REQ-SW-016, K-24 | GEÇTİ |
| T-APP-SUP-010 | Aktif koruma arızaları IWDG beslemesini durdurmaz | REQ-SW-016, K-24 | GEÇTİ |
| T-APP-SUP-011 | supervisor_init yeniden çağrılınca nabız sayacı sıfırlanır | altyapı | GEÇTİ |
| T-APP-SUP-012 | Besleme hatası LED güncellemesini durdurmaz | REQ-SW-010, REQ-SW-016 | GEÇTİ |
| T-APP-SUP-013 | Görevler canlı değilken de durum LED'leri güncellenir | REQ-COM-002, K-28 | GEÇTİ |
| T-APP-SUP-014 | supervisor_step hiçbir FET'e ve PC10'a dokunmaz | REQ-SYS-003, K-28 | GEÇTİ |

## sys_cells

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-SYS-CELLS-001 | Açılışta init mutex'i statik olarak bir kez oluşturur ve BMS_OK döner | REQ-SW-005, REQ-SW-006 | GEÇTİ |
| T-SYS-CELLS-002 | İkinci init BMS_ERR_STATE döner ve tabloyu sıfırlamaz | REQ-SW-010, altyapı | GEÇTİ |
| T-SYS-CELLS-003 | Mutex oluşturulamazsa init BMS_ERR_STATE döner, sonraki başarılı init çalışır | REQ-SW-025, REQ-SW-010 | GEÇTİ |
| T-SYS-CELLS-004 | init öncesi bütün erişimler BMS_ERR_STATE döner ve mutex alınmaz | REQ-SW-010, REQ-SW-026 | GEÇTİ |
| T-SYS-CELLS-005 | init sonrası sekiz hücre 0xC1-0xC8 kimlikli, VC1-VC7 ve VC16 girişli, geçersiz ve sıfır değerlidir | REQ-SYS-001, REQ-PRT-005 | GEÇTİ |
| T-SYS-CELLS-006 | read_all NULL işaretçiyle BMS_ERR_PARAM döner ve mutex alınmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-CELLS-007 | read_by_id NULL işaretçiyle BMS_ERR_PARAM döner ve mutex alınmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-CELLS-008 | write_voltages_all NULL işaretçiyle BMS_ERR_PARAM döner ve mutex alınmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-CELLS-009 | write_est_all (soc NULL) NULL işaretçiyle BMS_ERR_PARAM döner ve mutex alınmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-CELLS-010 | write_est_all (soh NULL) NULL işaretçiyle BMS_ERR_PARAM döner ve mutex alınmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-CELLS-011 | Toplu gerilim yazımı sekiz hücreye sırayla değer, zaman ve geçerlilik yazar; SoC/SoH değişmez | REQ-PRT-005, REQ-SW-006 | GEÇTİ |
| T-SYS-CELLS-012 | Geçersiz ölçüm yazımında geçerlilik bayrağı düşer, son iyi gerilim saklanmaz | REQ-SW-025, REQ-PRT-012 | GEÇTİ |
| T-SYS-CELLS-013 | Toplu kestirim yazımı sekiz hücreye SoC ve SoH yazar; gerilim alanları değişmez | REQ-EST-001, REQ-SW-006 | GEÇTİ |
| T-SYS-CELLS-014 | Kimlikle gerilim yazımı yalnız o hücreyi değiştirir (ilk ve son hücre) | REQ-PRT-005 | GEÇTİ |
| T-SYS-CELLS-015 | Kimlikle kestirim yazımı yalnız o hücrenin SoC/SoH değerini değiştirir | REQ-EST-001 | GEÇTİ |
| T-SYS-CELLS-016 | Tabloda olmayan kimlik (0x00) okuma ve yazmada BMS_ERR_PARAM döner, tablo değişmez, mutex geri verilir | REQ-SW-010, REQ-SW-007 | GEÇTİ |
| T-SYS-CELLS-017 | Tabloda olmayan kimlik (0xC0) okuma ve yazmada BMS_ERR_PARAM döner, tablo değişmez, mutex geri verilir | REQ-SW-010, REQ-SW-007 | GEÇTİ |
| T-SYS-CELLS-018 | Tabloda olmayan kimlik (0xC9) okuma ve yazmada BMS_ERR_PARAM döner, tablo değişmez, mutex geri verilir | REQ-SW-010, REQ-SW-007 | GEÇTİ |
| T-SYS-CELLS-019 | Tabloda olmayan kimlik (0xFF) okuma ve yazmada BMS_ERR_PARAM döner, tablo değişmez, mutex geri verilir | REQ-SW-010, REQ-SW-007 | GEÇTİ |
| T-SYS-CELLS-020 | read_all: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez | REQ-SW-006, REQ-SW-007, REQ-SW-025 | GEÇTİ |
| T-SYS-CELLS-021 | read_by_id: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez | REQ-SW-006, REQ-SW-007, REQ-SW-025 | GEÇTİ |
| T-SYS-CELLS-022 | write_voltages_all: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez | REQ-SW-006, REQ-SW-007, REQ-SW-025 | GEÇTİ |
| T-SYS-CELLS-023 | write_voltage_by_id: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez | REQ-SW-006, REQ-SW-007, REQ-SW-025 | GEÇTİ |
| T-SYS-CELLS-024 | write_est_all: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez | REQ-SW-006, REQ-SW-007, REQ-SW-025 | GEÇTİ |
| T-SYS-CELLS-025 | write_est_by_id: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez | REQ-SW-006, REQ-SW-007, REQ-SW-025 | GEÇTİ |
| T-SYS-CELLS-026 | Başarılı her erişim mutex'i bir kez alır ve bir kez verir | REQ-SW-007 | GEÇTİ |
| T-SYS-CELLS-027 | Okunan değer bir kopyadır: çağıranın değiştirmesi tabloyu etkilemez | REQ-SW-006, altyapı | GEÇTİ |

## sys_rtos

| ID | Açıklama | Gereksinim / karar | Sonuç |
|---|---|---|---|
| T-SYS-RTOS-001 | Geçerli görev statik olarak oluşturulur, ad, yığın ve öncelik FreeRTOS'a aynen geçer | REQ-SW-005, REQ-SW-001 | GEÇTİ |
| T-SYS-RTOS-002 | Görev oluşturmada self NULL BMS_ERR_PARAM döner ve FreeRTOS çağrılmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-RTOS-003 | Görev oluşturmada name NULL BMS_ERR_PARAM döner ve FreeRTOS çağrılmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-RTOS-004 | Görev oluşturmada fn NULL BMS_ERR_PARAM döner ve FreeRTOS çağrılmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-RTOS-005 | Görev oluşturmada stack NULL BMS_ERR_PARAM döner ve FreeRTOS çağrılmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-RTOS-006 | Görev oluşturmada stack_words 0 BMS_ERR_PARAM döner ve FreeRTOS çağrılmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-RTOS-007 | Aynı görev ikinci kez oluşturulursa BMS_ERR_STATE döner, FreeRTOS yeniden çağrılmaz | REQ-SW-010, altyapı | GEÇTİ |
| T-SYS-RTOS-008 | FreeRTOS görevi oluşturamazsa BMS_ERR_STATE döner ve yeniden denenebilir | REQ-SW-025, REQ-SW-010 | GEÇTİ |
| T-SYS-RTOS-009 | Geçerli veri kutusu tek elemanlı ve istenen boyutta statik kuyruk olarak oluşturulur | REQ-SW-005, REQ-SW-006 | GEÇTİ |
| T-SYS-RTOS-010 | Veri kutusunda self NULL BMS_ERR_PARAM döner ve kuyruk oluşturulmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-RTOS-011 | Veri kutusunda storage NULL BMS_ERR_PARAM döner ve kuyruk oluşturulmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-RTOS-012 | Veri kutusunda item_size 0 BMS_ERR_PARAM döner ve kuyruk oluşturulmaz | REQ-SW-010 | GEÇTİ |
| T-SYS-RTOS-013 | Aynı veri kutusu ikinci kez kurulursa BMS_ERR_STATE döner | REQ-SW-010, altyapı | GEÇTİ |
| T-SYS-RTOS-014 | Kuyruk oluşturulamazsa BMS_ERR_STATE döner ve yeniden denenebilir | REQ-SW-025, REQ-SW-010 | GEÇTİ |
