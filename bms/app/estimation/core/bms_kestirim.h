/*
 * bms_kestirim.h  -  Akilli BMS: hucre bazli SoC (EKF) + SoH (kapasite) kestirimi
 *
 * Paket : 8S1P, A123 ANR26650M1-B (LiFePO4, 2,5 Ah)
 * Dil   : C99, islemciden bagimsiz (donanim/HAL cagrisi yok, dinamik bellek yok).
 *
 * KULLANIM (ana dongude, her BMS_TS saniyede bir = 10 Hz):
 *
 *     static BmsKestirim bms;
 *     BmsParam  prm;
 *     BmsGiris  g;
 *     BmsCikis  c;
 *
 *     bms_param_varsayilan(&prm);
 *     bms_baslat(&bms, &prm, kayitli_veri_veya_NULL);
 *     for (;;) {                                   // 100 ms zamanlayici
 *         g.akim         = akim_olc();             // A, + desarj / - sarj
 *         g.v_hucre[0..7]= hucre_gerilimi_olc();   // V
 *         g.sicaklik     = sicaklik_olc();         // degC
 *         g.anahtar_acik = !mosfet_iletimde;       // true: akim yolu ACIK -> gercek akim kesin 0
 *         bms_adim(&bms, &g, &c);
 *         // c.soc, c.soh, c.kalan_Ah ... -> CAN / koruma
 *     }
 *     // Kapanmadan once:  bms_kapanis_hazirla(&bms);  bms_kalici_al(&bms, &kayit);  -> Flash/EEPROM
 *     // (bms_kalici_al tek basina periyodik olarak da cagrilabilir)
 */
#ifndef BMS_KESTIRIM_H
#define BMS_KESTIRIM_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BMS_NS        8      /* seri hucre sayisi                        */
#define BMS_TABLO_N   101    /* OCV / R0 tablo uzunlugu (SoC = 0:0.01:1) */

/* Durum bayraklari (BmsCikis.bayrak) */
#define BMS_B_DINLENMIS     0x01u  /* hucreler dinlenmis: SoC dogrudan OCV'den okunabiliyor       */
#define BMS_B_GERILIM_KULL  0x02u  /* bu adimda en az bir hucrede gerilim duzeltmesi yapildi      */
#define BMS_B_OLCUM_HATASI  0x04u  /* gecersiz olcum (NaN / aralik disi): o adimda sadece sayim   */
#define BMS_B_KAPASITE_OLC  0x08u  /* bu adimda yeni bir kapasite (SoH) olcumu islendi            */
#define BMS_B_OFSET_KAL     0x10u  /* akim sensoru ofseti kalibre ediliyor (anahtar acik)         */

/* ----------------------------------------------------------------------------------------
 * Parametreler. Varsayilanlar bms_param_varsayilan() ile dolar; tablolar bms_tablo.c'de.
 * -------------------------------------------------------------------------------------- */
typedef struct {
    /* Hucre modeli (1RC esdeger devre) */
    const float *ocv;        /* OCV tablosu  [BMS_TABLO_N], V                               */
    const float *r0;         /* R0 tablosu   [BMS_TABLO_N], ohm (25 degC)                   */
    float R1;                /* RC direnci, ohm                                             */
    float tau1;              /* RC zaman sabiti, s                                          */
    float Qnom;              /* anma kapasitesi, Ah                                         */
    float Ts;                /* adim suresi, s                                              */

    /* Baslangic (kayitli veri yoksa) */
    float soc0;              /* ilk SoC tahmini                                             */
    float P0_soc;            /* ilk SoC varyansi                                            */
    float P0_v1;             /* ilk V1 varyansi, V^2                                        */
    float soc_kapali_bel;    /* kayitli SoC'ye acilista eklenen belirsizlik (std, 0..1)     */

    /* EKF */
    float q_v1;              /* V1 surec gurultusu (adim basina), V^2                       */
    float sig_ofset;         /* kalibrasyondan sonra kalan akim ofseti belirsizligi, A      */
    float kazanc_bel;        /* akim sensoru kazanc belirsizligi (0.01 = %1)                */
    float Rn;                /* gerilim olcum gurultusu varyansi, V^2                       */
    float r0_bel;            /* R0 goreli belirsizligi (yuk altinda R'ye eklenir)           */
    float v1_bel;            /* V1 (RC gerilimi) goreli belirsizligi                        */
    float tau_kor;           /* model hatasinin ayni yonde kaldigi sure (korelasyon), s     */
    float esik_yuk;          /* yuk altinda gerilim duzeltmesi icin en az OCV egimi, V/1    */
    float esik_dinlenme;     /* dinlenmede   "            "                                 */
    float kurtarma_orani;    /* duz bolgede OCV okumasi, tahmin bundan kac kat belirsizse kullanilir */
    float sigma_ocv;         /* OCV tablosu belirsizligi, V                                 */
    float I_adim;            /* akim adimi esigi, A (R0 ogrenme + adim sonrasi bekleme)     */

    /* Dinlenme algilama */
    float I_dinlenme;        /* |akim| bunun altindaysa "akim yok" sayilir, A               */
    float t_dinlenme_min;    /* en az dinlenme suresi, s                                    */
    float t_pencere;         /* gerilim kararlilik penceresi, s                             */
    float dV_kararli;        /* pencerede akimla aciklanamayan OCV degisimi bundan azsa kararli, V */
    float tau_vf;            /* dinlenme OCV filtresi zaman sabiti, s                       */

    /* Akim ofseti kalibrasyonu */
    float sigma_i;           /* akim olcum gurultusu (std), A                               */
    float Pb0;               /* ilk ofset varyansi, A^2                                     */
    float q_ofset;           /* ofset kaymasi (adim basina varyans), A^2                    */

    /* SoH (kapasite) */
    float esik_soh;          /* kapasite referans noktasi icin en az OCV egimi              */
    float dS_min;            /* iki referans arasi en az SoC farki                          */
    float PQ0;               /* ilk kapasite varyansi, Ah^2                                 */
    float soh_surec;         /* olcumler arasi kapasite belirsizligi artisi (std), Ah       */
    float hiz0;              /* baslangic yaslanma hizi: Ah kapasite kaybi / Ah kullanim    */
    float hiz_esik;          /* "guclu" kapasite olcumu esigi (std), Ah                     */
    float tau_soh;           /* gosterilen SoH yumusatma zaman sabiti, s                    */
    float T_kap_min;         /* bunun altinda (soguk) kapasite olcumu yapilmaz, degC        */
    float T_kap_max;         /* bunun ustunde (sicak) olcum kaba sayilir, degC              */
    float kap_sicak_bel;     /* sicakken alinan SoC okumasina eklenen belirsizlik (0..1)    */
    float soh_omur_sonu;     /* omur sonu kabul edilen SoH (0.8)                            */

    /* R0 ogrenme */
    float r0_kazanc;         /* her akim adiminda r0_oran guncelleme agirligi               */

    /* Olcum gecerlilik sinirlari */
    float V_min_gecerli;     /* hucre gerilimi bu araligin disindaysa olcum gecersiz, V     */
    float V_max_gecerli;
    float I_max_gecerli;     /* |akim| bundan buyukse olcum gecersiz, A                     */
} BmsParam;

/* ----------------------------------------------------------------------------------------
 * Giris / cikis
 * -------------------------------------------------------------------------------------- */
typedef struct {
    float akim;              /* olculen paket akimi, A (+ desarj, - sarj)                   */
    float v_hucre[BMS_NS];   /* olculen hucre gerilimleri, V                                */
    float sicaklik;          /* hucre sicakligi, degC                                       */
    bool  anahtar_acik;      /* true: BMS anahtari ACIK (iletimde degil) -> gercek akim 0   */
} BmsGiris;

typedef struct {
    float soc;               /* paket SoC = hucre SoC ortalamasi (0..1)                     */
    float soc_min;           /* en bos hucre                                                */
    float soc_max;           /* en dolu hucre                                               */
    float soc_sigma;         /* SoC belirsizligi (1 sigma, 0..1)                            */
    float soc_hucre[BMS_NS];
    float kalan_Ah;          /* ilk hucre bosalana kadar cekilebilecek yuk, Ah              */
    float soh;               /* gosterilen SoH = ort. kapasite / Qnom (yumusatilmis)        */
    float soh_min;           /* en zayif hucrenin SoH'si                                    */
    uint8_t zayif_hucre;     /* en dusuk kapasiteli hucre (0..BMS_NS-1)                     */
    float Q_hucre[BMS_NS];   /* hucre kapasiteleri, Ah                                      */
    float ofset;             /* akim sensoru ofseti tahmini, A                              */
    float r0_oran;           /* olculen R0 / tablo R0  (yaslanma + sicaklik)                */
    float kalan_cevrim;      /* omur sonuna (soh_omur_sonu) kalan esdeger tam cevrim        */
    uint8_t bayrak;          /* BMS_B_*                                                     */
} BmsCikis;

/* ----------------------------------------------------------------------------------------
 * Kalici veri: kapanista Flash/EEPROM'a yazilir, acilista geri yuklenir.
 * -------------------------------------------------------------------------------------- */
#define BMS_KALICI_SURUM  5u
typedef struct {
    uint32_t surum;
    float  soc[BMS_NS];
    float  Q[BMS_NS];
    float  PQ[BMS_NS];
    float  P11[BMS_NS];      /* SoC varyansi                                                */
    float  ofset;
    float  r0_oran;
    float  hiz;
    float  soh_goster;
    double Ah_top;           /* toplam gecen yuk (sarj + desarj), Ah                        */
    uint32_t n_guclu;        /* guclu kapasite olcumu sayisi                                */
    float  Q_guclu;          /* son guclu olcumdeki ortalama kapasite                       */
    double Ah_top_guclu;
    /* yarim kalan kapasite olcumu icin son referans noktalari */
    double Ah;               /* net cekilen yuk, Ah                                         */
    double ref_Ah[BMS_NS];
    float  ref_soc[BMS_NS];
    float  ref_sig[BMS_NS];
    float  ref_yas[BMS_NS];  /* referans alinali gecen calisma suresi, s (akim kaymasi payi icin) */
    uint32_t ref_var;        /* bit k: hucre k icin referans var                            */
    uint32_t crc;            /* CRC-32 (bu alandan onceki tum baytlar)                      */
} BmsKalici;

/* ----------------------------------------------------------------------------------------
 * Ic durum (kullanici dogrudan erismez)
 * -------------------------------------------------------------------------------------- */
typedef struct {
    BmsParam p;
    float  ocv_mono[BMS_TABLO_N];   /* tersine arama icin kesin artan OCV tablosu           */
    float  a;                       /* exp(-Ts/tau1)                                        */
    float  n_kor;                   /* tau_kor / Ts                                         */

    /* hucre basina EKF: x = [SoC; V1],  P = [P11 P12; P12 P22] */
    double soc[BMS_NS];             /* double: 0,1 s'lik kucuk artislar float'ta kaybolur    */
    float  v1[BMS_NS];
    float  P11[BMS_NS], P12[BMS_NS], P22[BMS_NS];

    /* akim */
    float  ofset, Pb;
    float  i_onceki, vort_onceki;
    bool   onceki_var;
    float  t_adim;                  /* son akim adimindan beri gecen sure, s                */
    float  r0_oran;

    /* dinlenme */
    float  t_dinlenme, t_pencere, n_filtre;
    float  ocv_f[BMS_NS], ocv_ref[BMS_NS];
    double Ah_pencere;              /* ocv_ref alindigi andaki net yuk, Ah                  */
    bool   kararli;

    /* kapasite / SoH */
    double Ah;                      /* net cekilen yuk, Ah (+ desarj)                       */
    double Ah_top;                  /* toplam gecen yuk, Ah                                 */
    float  Q[BMS_NS], PQ[BMS_NS];
    float  Q_olc[BMS_NS];           /* son olcumdeki kapasite                               */
    double Ah_top_olc[BMS_NS];      /* ... ve o andaki toplam yuk                           */
    bool   ref_var[BMS_NS], aday_var[BMS_NS];
    float  ref_soc[BMS_NS], ref_sig[BMS_NS];
    double ref_Ah[BMS_NS];
    float  aday_soc[BMS_NS], aday_sig[BMS_NS];
    double aday_Ah[BMS_NS];
    double zaman;                   /* calisma suresi, s                                    */
    double ref_zaman[BMS_NS], aday_zaman[BMS_NS];
    float  hiz;
    uint32_t n_guclu;
    float  Q_guclu;
    double Ah_top_guclu;
    float  soh_goster;
} BmsKestirim;

/* ----------------------------------------------------------------------------------------
 * Fonksiyonlar
 * -------------------------------------------------------------------------------------- */
void bms_param_varsayilan(BmsParam *p);
void bms_baslat(BmsKestirim *b, const BmsParam *p, const BmsKalici *kayit /* NULL olabilir */);
void bms_adim(BmsKestirim *b, const BmsGiris *g, BmsCikis *c);

void bms_kapanis_hazirla(BmsKestirim *b);                 /* kapanmadan once: bekleyen kapasite olcumunu isle */
void bms_kalici_al(const BmsKestirim *b, BmsKalici *kayit);
bool bms_kalici_gecerli(const BmsKalici *kayit);

/* Tablo yardimcilari (testlerde de kullanilir) */
float bms_tablo_oku(const float *tablo, float soc);              /* dogrusal aradeger      */
float bms_ocv_egim(const float *ocv, float soc);                 /* dOCV/dSoC, V/1         */
float bms_ocv_ters(const float *ocv_mono, float v);              /* OCV -> SoC             */

/* Varsayilan tablolar (bms_tablo.c, MATLAB modelinden uretilir) */
extern const float BMS_OCV_TABLO[BMS_TABLO_N];
extern const float BMS_R0_TABLO[BMS_TABLO_N];

#ifdef __cplusplus
}
#endif
#endif /* BMS_KESTIRIM_H */
