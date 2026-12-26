/** @file bms_limits.h
 *
 * @brief Katman 1 koruma eşikleri ve gecikmeleri (taslak, ekip onayı bekliyor).
 *
 * Değerler kod birimlerindedir: gerilim mV, akım mA, sıcaklık 0,1 °C, süre ms, I²t kovası mA²·ms.
 * Hücre ve paket deneyleri tamamlanana kadar kesinleşmiş sayılmaz. "TRIP" kesme eşiği, "CLEAR"
 * toparlanma eşiğidir. Gecikmeler yalnızca kesme içindir: eşiğin aşıldığı kesintisiz süre dolunca bit konur;
 * bitme gecikmesi yoktur, ölçüm toparlanma eşiğine gelince bit hemen kalkar.
 */

#ifndef BMS_LIMITS_H
#define BMS_LIMITS_H

#include <stdint.h>

#define LIM_CELL_OV_TRIP_MV            3650       /* hücre üst gerilim kesme: 3,65 V */
#define LIM_CELL_OV_CLEAR_MV           3450       /* üst gerilim toparlanma: 3,45 V */
#define LIM_CELL_UV_TRIP_MV            2500       /* hücre alt gerilim kesme: 2,50 V */
#define LIM_CELL_UV_CLEAR_MV           2900       /* alt gerilim toparlanma: 2,90 V */

#define LIM_CHG_TEMP_LOW_TRIP_DC       0          /* şarjda düşük sıcaklık kesme: 0 °C */
#define LIM_CHG_TEMP_LOW_CLEAR_DC      30         /* toparlanma: +3 °C */
#define LIM_CHG_TEMP_HIGH_TRIP_DC      450        /* şarjda yüksek sıcaklık kesme: +45 °C */
#define LIM_CHG_TEMP_HIGH_CLEAR_DC     400        /* toparlanma: +40 °C */

#define LIM_DSG_TEMP_LOW_TRIP_DC       (-300)     /* deşarjda düşük sıcaklık kesme: −30 °C */
#define LIM_DSG_TEMP_LOW_CLEAR_DC      (-250)     /* toparlanma: −25 °C */
#define LIM_DSG_TEMP_HIGH_TRIP_DC      550        /* deşarjda yüksek sıcaklık kesme: +55 °C */
#define LIM_DSG_TEMP_HIGH_CLEAR_DC     500        /* toparlanma: +50 °C */

#define LIM_VOLT_TEMP_TRIP_DELAY_MS    1000U      /* gerilim ve sıcaklık: eşik 1 s aşılınca bit */

#define LIM_CHG_OC_TRIP_MA             10500      /* şarj aşırı akımı kesme: 10,5 A */
#define LIM_CHG_OC_TRIP_DELAY_MS       1000U      /* şarj aşırı akımı: 1 s aşılınca bit */
#define LIM_CHG_OC_CLEAR_MA            10000      /* şarj aşırı akımı toparlanma: 10 A */

#define LIM_CHG_DIRECTION_MA           100        /* bu akımın üstü "şarj ediliyor" sayılır: 0,1 A */
#define LIM_CHG_TIMEOUT_MS             5400000U   /* şarj zaman aşımı: 90 dk */

#define LIM_I2T_CONTINUOUS_MA          50000      /* hücrenin sürekli kaldırdığı akım: 50 A */
#define LIM_I2T_TRIP_MA2_MS            (INT64_C(75000) * INT64_C(1000000000)) /* I²t kovası kesme: 75 000 A²s */
#define LIM_I2T_CLEAR_MA2_MS           (LIM_I2T_TRIP_MA2_MS / 2) /* I²t toparlanma: kovanın yarısı */
#define LIM_I2T_MAX_DT_MS              10U        /* iki ADC ölçümü arası en çok bu kadar sayılır */

#define LIM_ADC_AVG_SAMPLES            16U        /* yavaş yolun akım ortalaması: son 16 ADC örneği */

#define LIM_INST_OC_MA                 100000     /* anlık aşırı akım: 100 A ve üstü */
#define LIM_INST_OC_DELAY_MS           1U         /* 1 ms = 2 ardışık ADC ölçümü */

#define LIM_SHUNT_DIFF_MA              5000       /* iki akım ölçümü arasında izin verilen fark: 5 A */
#define LIM_SHUNT_DELAY_MS             100U       /* fark bu süre aşılınca bit */

#define LIM_BQ_FAULT_MS                1000U      /* BQ verisi 1 s boyunca geçersizse arıza */
#define LIM_ADC_FAULT_MS               100U       /* ADC verisi 100 ms boyunca geçersizse arıza */

#define LIM_PRECHG_DONE_MV             2000       /* ön şarj bitti: PACK_N 2,0 V altına indi */
#define LIM_PRECHG_TIMEOUT_MS          100U       /* ön şarj bu sürede bitmezse iptal */
#define LIM_PRECHG_OVERLAP_MS          5U         /* DSG ve PRECHG birlikte açık kalma süresi */

#define LIM_BOOT_CAL_MS                20000U     /* açılışta akım ofseti öğrenilirken FET'lerin kapalı kaldığı süre: 20 s */

#define LIM_LATCH_RST_PULSE_MS         10U        /* Katman 2 mandalını silme darbesi (PC10) */
#define LIM_LATCH_RST_SETTLE_MS        5U         /* darbeden sonra PC6'ya bakmadan önce bekleme */
#define LIM_LATCH_RST_WAIT_MS          3000U      /* tetiklenmeden ya da son denemeden sonra en az bekleme */
#define LIM_LATCH_RST_MAX_COUNT        3U         /* açılıştan beri en çok deneme */
#define LIM_LATCH_RST_CURRENT_MA       2000       /* akım bunun altında değilse mandal silinmez: 2 A */

#define LIM_WARN_CELL_OV_MV            3600       /* uyarı (FET kapatmaz): en yüksek hücre 3,60 V ve üstü */
#define LIM_WARN_CELL_UV_MV            2700       /* uyarı: en düşük hücre 2,70 V ve altı */
#define LIM_WARN_TEMP_HIGH_DC          420        /* uyarı: +42 °C ve üstü */
#define LIM_WARN_DSG_OC_MA             50000      /* uyarı: deşarj akımı 50 A ve üstü */
#define LIM_WARN_CHG_OC_MA             10000      /* uyarı: şarj akımı 10 A ve üstü (şartname 17 A, kesme burada 10,5 A) */

#define LIM_BAL_START_DELTA_MV         20         /* dengelemeyi aç: V_max - V_min */
#define LIM_BAL_STOP_DELTA_MV          10         /* dengelemeyi kapat */
#define LIM_BAL_MIN_CELL_MV            3300       /* en yüksek hücre bunun altındaysa dengeleme yok */
#define LIM_BAL_MIN_TEMP_DC            0          /* NTC bu sıcaklıkta ya da altındaysa dengeleme yok, 0,1 °C */
#define LIM_BAL_MAX_TEMP_DC            500        /* NTC bu sıcaklıkta ya da üstündeyse dengeleme yok, 0,1 °C */
#define LIM_BAL_PERIOD_MS              10000U     /* bu kadar çalış, sonra duraklayıp ölç */
#define LIM_BAL_PAUSE_MS               100U       /* ölçüm duraklaması */
#define LIM_BAL_SETTLE_MS              30U        /* duraklama başından sonra temiz sayılan ölçüm için en az bekleme (doğrulanmadı) */
#define LIM_BAL_MAX_RUN_MS             7200000U   /* kesintisiz dengeleme en çok 2 saat */

#define LIM_CELL_CAPACITY_MAH          2500U      /* döngü sayacı: toplam deşarj / bu değer */
#define LIM_LOG_FAULT_COUNT            8U         /* kalıcı kayıttaki son arıza sayısı */
#define LIM_LOG_WRITE_MIN_MS           5000U      /* arıza kaynaklı iki flash yazımı arası en az süre */

#define LIM_MEAS_CELL_MIN_MV           500        /* altında hücre verisi geçersiz (kopuk tel) */
#define LIM_MEAS_CELL_MAX_MV           4500       /* üstünde hücre verisi geçersiz */
#define LIM_MEAS_STACK_DIFF_MAX_MV     1000       /* |toplam hücre - stack| bu değeri aşarsa geçersiz */
#define LIM_MEAS_TEMP_MIN_DC           (-400)     /* -40,0 °C altı sensör arızası (açık devre NTC) */
#define LIM_MEAS_TEMP_MAX_DC           1000       /* +100,0 °C üstü sensör arızası (kısa devre NTC) */
#define LIM_MEAS_PACK_N_MAX_MV         45000U     /* üstünde PACK_N verisi geçersiz */

#endif /* BMS_LIMITS_H */
