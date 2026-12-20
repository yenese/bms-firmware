/*
 * bms_kestirim.c  -  Akilli BMS: hucre bazli SoC (EKF) + SoH (kapasite) kestirimi
 *
 * FIKIR (her 0,1 s'de bir, bms_adim):
 *
 *   1) OFSET     Anahtar acikken gercek akim kesin 0'dir -> olculen akim = sensor ofseti.
 *   2) R0        Akim aniden degistiginde gerilim sicramasi / akim sicramasi = ic direnc.
 *                Tablodaki R0'a orani (r0_oran) ogrenilir (yaslanma + sicaklik etkisi).
 *   3) DINLENME  Akim yokken ve olculen gerilim artik degismiyorken (30 s'de < 1 mV) hucre
 *                "dinlenmis" sayilir; o zaman olculen gerilim = OCV'dir. Bilinen kucuk akimin
 *                (kart tuketimi) yol actigi degisim bu sinira sayilmaz.
 *   4) EKF       Her hucre icin ayri filtre, durum x = [SoC; V1]:
 *                  tahmin   : akim sayimi (Coulomb) + RC modeli
 *                  duzeltme : gerilim, YALNIZCA OCV egrisinin dik oldugu yerde kullanilir.
 *                LiFePO4'te SoC %15-%90 arasinda OCV neredeyse duzdur; orada birkac mV'luk
 *                tablo hatasi birkac puan SoC hatasi yapar, bu yuzden gerilime guvenilmez.
 *   5) SoH       Iki guclu dinlenme noktasi (ornegin tam dolu <-> neredeyse bos) arasinda
 *                gecen yuk / SoC farki = hucrenin gercek kapasitesi. Her hucre icin ayri.
 *                Olcumler arasinda kapasite, ogrenilen yaslanma hiziyla azaltilir.
 *   6) CIKIS     Paket SoC, en zayif hucre, kalan Ah, SoH, kalan omur.
 *
 * Isaret kurali: akim + ise desarj. V1 desarjda pozitif:  v = OCV(SoC) - V1 - R0*i
 */
#include "bms_kestirim.h"
#include <math.h>
#include <string.h>
#include <stddef.h>

/* ---------------------------------------------------------------------------------------- */
/* Kucuk yardimcilar                                                                        */
/* ---------------------------------------------------------------------------------------- */
static float sinirla(float x, float alt, float ust)
{
    return (x < alt) ? alt : ((x > ust) ? ust : x);
}

/* Tablo: SoC = 0, 0.01, ... 1 (esit aralikli) -> dogrudan indeks, arama yok */
float bms_tablo_oku(const float *tablo, float soc)
{
    float x = sinirla(soc, 0.0f, 1.0f) * (float)(BMS_TABLO_N - 1);
    int   k = (int)x;
    if (k >= BMS_TABLO_N - 1) { k = BMS_TABLO_N - 2; }
    return tablo[k] + (tablo[k + 1] - tablo[k]) * (x - (float)k);
}

/* OCV egrisinin egimi (V / birim SoC): +-0.01 SoC merkezi fark */
float bms_ocv_egim(const float *ocv, float soc)
{
    float sa = (soc + 0.01f > 1.0f) ? 1.0f : soc + 0.01f;
    float sb = (soc - 0.01f < 0.0f) ? 0.0f : soc - 0.01f;
    return (bms_tablo_oku(ocv, sa) - bms_tablo_oku(ocv, sb)) / (sa - sb);
}

/* OCV -> SoC (ters tablo). ocv_mono kesin artan olmali (bms_baslat hazirlar). Ikili arama. */
float bms_ocv_ters(const float *m, float v)
{
    int alt = 0, ust = BMS_TABLO_N - 1;
    if (v <= m[0])   { return 0.0f; }
    if (v >= m[ust]) { return 1.0f; }
    while (ust - alt > 1) {
        int orta = (alt + ust) / 2;
        if (v >= m[orta]) { alt = orta; } else { ust = orta; }
    }
    return ((float)alt + (v - m[alt]) / (m[ust] - m[alt])) / (float)(BMS_TABLO_N - 1);
}

static bool gecerli_sayi(float x)
{
    return (x > -1.0e30f) && (x < 1.0e30f);     /* NaN icin iki karsilastirma da yanlistir */
}

/* ---------------------------------------------------------------------------------------- */
/* Varsayilan parametreler (simulasyonda dogrulanan degerler)                               */
/* ---------------------------------------------------------------------------------------- */
void bms_param_varsayilan(BmsParam *p)
{
    p->ocv  = BMS_OCV_TABLO;
    p->r0   = BMS_R0_TABLO;
    p->R1   = 0.004f;            /* yer tutucu: HPPC testiyle olculmeli */
    p->tau1 = 20.0f;             /* yer tutucu: HPPC testiyle olculmeli */
    p->Qnom = 2.5f;
    p->Ts   = 0.1f;

    p->soc0   = 0.95f;
    p->P0_soc = 0.04f;           /* std 0,2  : acilista SoC'yi bilmiyoruz */
    p->soc_kapali_bel = 0.02f;   /* kapali kalinan surede kendi kendine bosalma vb. */
    p->P0_v1  = 1.0e-4f;         /* std 10 mV */

    p->q_v1          = 1.0e-7f;
    p->sig_ofset     = 0.02f;    /* 20 mA */
    p->kazanc_bel    = 0.01f;    /* %1 */
    p->Rn            = 1.0e-4f;  /* (10 mV)^2 : gurultu + model hatasi */
    p->r0_bel        = 0.10f;    /* %10 */
    p->v1_bel        = 0.30f;    /* %30 (R1 ve tau yer tutucu) */
    p->tau_kor       = 30.0f;    /* model hatasi ~30 s boyunca ayni yonde kalir */
    p->esik_yuk      = 0.5f;
    p->esik_dinlenme = 0.3f;
    p->kurtarma_orani = 2.0f;
    p->sigma_ocv     = 0.005f;   /* 5 mV */
    p->I_adim        = 3.0f;

    p->I_dinlenme     = 0.3f;
    p->t_dinlenme_min = 40.0f;
    p->t_pencere      = 30.0f;
    p->dV_kararli     = 0.001f;  /* 1 mV / 30 s */
    p->tau_vf         = 10.0f;

    p->sigma_i = 0.05f;
    p->Pb0     = 0.01f;          /* (100 mA)^2 */
    p->q_ofset = 1.0e-10f;

    p->esik_soh      = 0.3f;
    p->dS_min        = 0.5f;
    p->PQ0           = 0.0625f;  /* (0,25 Ah)^2 = %10 */
    p->soh_surec     = 0.025f;
    p->hiz0          = 2.95e-5f; /* uretici egrisi: 1000 cevrimde %5,9 */
    p->hiz_esik      = 0.01f;
    p->tau_soh       = 3600.0f;
    p->T_kap_min     = 10.0f;
    p->T_kap_max     = 45.0f;
    p->kap_sicak_bel = 0.02f;    /* T_kap_max ustunde alinan SoC okumasina eklenen belirsizlik */
    p->soh_omur_sonu = 0.80f;

    p->r0_kazanc = 0.1f;

    p->V_min_gecerli = 1.0f;
    p->V_max_gecerli = 4.5f;
    p->I_max_gecerli = 500.0f;
}

/* ---------------------------------------------------------------------------------------- */
/* Baslatma                                                                                 */
/* ---------------------------------------------------------------------------------------- */
void bms_baslat(BmsKestirim *b, const BmsParam *p, const BmsKalici *kayit)
{
    int  k;
    bool yukle = (kayit != NULL) && bms_kalici_gecerli(kayit);

    memset(b, 0, sizeof(*b));
    b->p = *p;
    b->a = expf(-p->Ts / p->tau1);
    b->n_kor = (p->tau_kor > p->Ts) ? p->tau_kor / p->Ts : 1.0f;

    /* Ters arama icin OCV tablosunu kesin artan yap (olcum tablosunda kucuk inisler olabilir) */
    b->ocv_mono[0] = p->ocv[0];
    for (k = 1; k < BMS_TABLO_N; k++) {
        float v = p->ocv[k];
        if (v < b->ocv_mono[k - 1] + 1.0e-6f) { v = b->ocv_mono[k - 1] + 1.0e-6f; }
        b->ocv_mono[k] = v;
    }

    for (k = 0; k < BMS_NS; k++) {
        b->soc[k] = yukle ? (double)kayit->soc[k] : (double)p->soc0;
        b->Q[k]   = yukle ? kayit->Q[k]  : p->Qnom;
        b->PQ[k]  = yukle ? kayit->PQ[k] : p->PQ0;
        if (yukle) {
            /* Kayitli SoC'ye guven, ama kapali kalinan surede olanlar bilinmiyor: belirsizligi artir */
            float sig = sqrtf(kayit->P11[k]) + p->soc_kapali_bel;
            b->P11[k] = (sig > 0.5f) ? 0.25f : sig * sig;
        } else {
            b->P11[k] = p->P0_soc;
        }
        b->P22[k] = p->P0_v1;
        b->Q_olc[k] = b->Q[k];
    }
    b->ofset   = yukle ? kayit->ofset   : 0.0f;
    b->Pb      = p->Pb0;
    b->r0_oran = yukle ? kayit->r0_oran : 1.0f;
    b->hiz     = yukle ? kayit->hiz     : p->hiz0;
    b->soh_goster = yukle ? kayit->soh_goster : 1.0f;
    if (yukle) {
        b->Ah_top       = kayit->Ah_top;
        b->n_guclu      = kayit->n_guclu;
        b->Q_guclu      = kayit->Q_guclu;
        b->Ah_top_guclu = kayit->Ah_top_guclu;
        b->Ah           = kayit->Ah;
        for (k = 0; k < BMS_NS; k++) {
            b->Ah_top_olc[k] = kayit->Ah_top;
            b->ref_var[k]    = ((kayit->ref_var >> k) & 1u) != 0u;     /* kapasite olcumu yarim kalmasin */
            b->ref_soc[k]    = kayit->ref_soc[k];
            b->ref_sig[k]    = kayit->ref_sig[k];
            b->ref_Ah[k]     = kayit->ref_Ah[k];
            b->ref_zaman[k]  = -(double)kayit->ref_yas[k];   /* zaman 0'dan baslar: referans onceki calismadan */
        }
    } else {
        b->Q_guclu = p->Qnom;
    }

    /* Acilis: hucrelerin dinlenmis oldugu VARSAYILMAZ (yuk altinda sifirlanmis olabilir).
       Gerilim bir pencere boyunca (t_pencere) sabit kalirsa dinlenmis sayilir ve SoC OCV'den okunur. */
    b->t_dinlenme = p->t_dinlenme_min;
    b->kararli    = false;
    b->t_adim     = 1.0e4f;
}

/* ---------------------------------------------------------------------------------------- */
/* SoH: dinlenme bittiginde biriken adaylari isle                                           */
/* Kapasite = iki dinlenme noktasi arasinda gecen yuk / SoC farki                            */
/* ---------------------------------------------------------------------------------------- */
static bool kapasite_isle(BmsKestirim *b)
{
    const BmsParam *p = &b->p;
    const float sig_guclu = p->sigma_ocv / p->esik_soh;      /* "guclu" (dik bolge) SoC okumasi siniri */
    int   k, n_guclu_olcum = 0;
    bool  islendi = false;

    for (k = 0; k < BMS_NS; k++) {
        bool aday_guclu;
        if (!b->aday_var[k]) { continue; }
        aday_guclu = (b->aday_sig[k] <= sig_guclu);
        if (b->ref_var[k]) {
            float dS = fabsf(b->aday_soc[k] - b->ref_soc[k]);
            if (dS > p->dS_min) {
                float Qy   = (float)fabs(b->aday_Ah[k] - b->ref_Ah[k]) / dS;
                /* Olcumun varyansi: (1) iki SoC okumasinin belirsizligi,
                                     (2) iki nokta arasinda akim sayiminin kaymasi (ofset x sure) */
                float sAh  = (p->sig_ofset + sqrtf(b->Pb)) * (float)((b->aday_zaman[k] - b->ref_zaman[k]) / 3600.0);
                float RQ   = (Qy * Qy * (b->aday_sig[k] * b->aday_sig[k] + b->ref_sig[k] * b->ref_sig[k]) + sAh * sAh) / (dS * dS);
                float fark = Qy - b->Q[k];
                if (aday_guclu && (b->ref_sig[k] <= sig_guclu)) {
                    /* GUCLU OLCUM (iki nokta da dik bolgede): her zaman kullanilir */
                    float PQ = b->PQ[k] + p->soh_surec * p->soh_surec;   /* arada yaslanmis olabilir */
                    if (fark * fark <= 9.0f * (PQ + RQ)) {                /* 3 sigma aykiri olcum kapisi */
                        float K = PQ / (PQ + RQ);                         /* Kalman agirligi */
                        b->Q[k]  += K * fark;
                        b->PQ[k]  = (1.0f - K) * PQ;
                        b->Q_olc[k]      = b->Q[k];
                        b->Ah_top_olc[k] = b->Ah_top;
                        islendi = true;
                        if (RQ < p->hiz_esik * p->hiz_esik) { n_guclu_olcum++; }
                    } else {
                        b->PQ[k] = PQ;                                    /* reddedildi: belirsizlik artar */
                    }
                } else if (b->PQ[k] > p->kurtarma_orani * p->kurtarma_orani * RQ) {
                    /* KABA OLCUM (bir nokta duz bolgede veya sicakken alinmis): yalnizca kapasiteyi
                       bundan belirgin sekilde daha kotu biliyorsak kullanilir (ornek: BMS yaslanmis bir
                       pakete ilk kez takildi). Sistematik hata tasiyabilecegi icin tekrar tekrar
                       kullanilmaz: belirsizlik olcumunkinin altina indirilmez. */
                    float K = b->PQ[k] / (b->PQ[k] + RQ);
                    b->Q[k]  += K * fark;
                    b->PQ[k]  = (1.0f - K) * b->PQ[k];
                    if (b->PQ[k] < RQ) { b->PQ[k] = RQ; }
                    b->Q_olc[k]      = b->Q[k];
                    b->Ah_top_olc[k] = b->Ah_top;
                    islendi = true;
                }
            }
        }
        /* Referansi yenile: guclu nokta her zaman; zayif nokta ancak eldeki referans daha iyi degilse
           (guclu bir referans, araya giren zayif noktalar yuzunden kaybedilmesin) */
        if (aday_guclu || !b->ref_var[k] || ((b->ref_sig[k] > sig_guclu) && (b->aday_sig[k] <= b->ref_sig[k]))) {
            b->ref_var[k]   = true;
            b->ref_soc[k]   = b->aday_soc[k];
            b->ref_sig[k]   = b->aday_sig[k];
            b->ref_Ah[k]    = b->aday_Ah[k];
            b->ref_zaman[k] = b->aday_zaman[k];
        }
        b->aday_var[k] = false;
    }

    /* Yaslanma hizi: tum hucreler guclu olculduyse, bir onceki guclu olcumle karsilastir */
    if (n_guclu_olcum == BMS_NS) {
        float Qort = 0.0f;
        for (k = 0; k < BMS_NS; k++) { Qort += b->Q[k]; }
        Qort /= (float)BMS_NS;
        if (b->n_guclu >= 1u && b->Ah_top > b->Ah_top_guclu + 1.0) {
            float hiz_yeni = (b->Q_guclu - Qort) / (float)(b->Ah_top - b->Ah_top_guclu);
            if (hiz_yeni < 0.0f) { hiz_yeni = 0.0f; }
            b->hiz = 0.5f * b->hiz + 0.5f * hiz_yeni;       /* olculen hiz ile onceki tahmini harmanla */
        }
        b->n_guclu++;
        b->Q_guclu      = Qort;
        b->Ah_top_guclu = b->Ah_top;
    }
    return islendi;
}

/* Yuk altinda hucre gerilimi modeli (V1 haric):  h(s) = OCV(s) - R0(s)*i */
static float model_h(const BmsKestirim *b, float s, float ig)
{
    return bms_tablo_oku(b->p.ocv, s) - bms_tablo_oku(b->p.r0, s) * b->r0_oran * ig;
}

/* ---------------------------------------------------------------------------------------- */
/* Ana adim                                                                                 */
/* ---------------------------------------------------------------------------------------- */
void bms_adim(BmsKestirim *b, const BmsGiris *g, BmsCikis *c)
{
    const BmsParam *p = &b->p;
    const float Ts = p->Ts;
    float   ig;                  /* ofseti duzeltilmis akim, A */
    float   vort = 0.0f;         /* ortalama hucre gerilimi */
    float   soc_ort_f;
    float   soc_v[BMS_NS], sig_v[BMS_NS];
    bool    v_gecerli = true, i_gecerli, akim_yok, dinlenmis, adim_bekle;
    uint8_t bayrak = 0u;
    int     k;

    b->zaman += (double)Ts;

    /* ---- 0) Olcum gecerliligi --------------------------------------------------------- */
    i_gecerli = gecerli_sayi(g->akim) && (fabsf(g->akim) <= p->I_max_gecerli);
    for (k = 0; k < BMS_NS; k++) {
        if (!gecerli_sayi(g->v_hucre[k]) || g->v_hucre[k] < p->V_min_gecerli || g->v_hucre[k] > p->V_max_gecerli) {
            v_gecerli = false;
        }
        vort += g->v_hucre[k];
    }
    vort /= (float)BMS_NS;
    if (!i_gecerli || !v_gecerli) { bayrak |= BMS_B_OLCUM_HATASI; }

    /* ---- 1) Akim ofseti: anahtar acikken olculen akim = ofset (skaler Kalman) ---------- */
    b->Pb += p->q_ofset;
    if (g->anahtar_acik && i_gecerli) {
        float K = b->Pb / (b->Pb + p->sigma_i * p->sigma_i);
        b->ofset += K * (g->akim - b->ofset);
        b->Pb     = (1.0f - K) * b->Pb;
        bayrak |= BMS_B_OFSET_KAL;
    }
    if (g->anahtar_acik)  { ig = 0.0f; }                 /* akim yolu acik: gercek akim kesin 0 */
    else if (i_gecerli)   { ig = g->akim - b->ofset; }
    else                  { ig = b->i_onceki; }          /* gecersiz olcum: son degeri tut */

    /* ---- 2) R0 ogrenme: akim adiminda  R = -dV/dI ------------------------------------- */
    soc_ort_f = 0.0f;
    for (k = 0; k < BMS_NS; k++) { soc_ort_f += (float)b->soc[k]; }
    soc_ort_f /= (float)BMS_NS;
    if (b->onceki_var && v_gecerli && i_gecerli) {
        float di = ig - b->i_onceki;
        if (fabsf(di) > p->I_adim) {
            float oran = (-(vort - b->vort_onceki) / di) / bms_tablo_oku(p->r0, soc_ort_f);
            if (oran > 0.3f && oran < 5.0f) {
                b->r0_oran += p->r0_kazanc * (oran - b->r0_oran);
            }
            b->t_adim = 0.0f;
        } else if (b->t_adim < 1.0e4f) {
            b->t_adim += Ts;
        }
    }
    /* Akim adimindan hemen sonraki ornekte akim ve gerilim ayni ana ait olmayabilir -> bekle */
    adim_bekle = (b->t_adim < 1.5f * Ts);

    /* ---- 3) Dinlenme algilama --------------------------------------------------------- */
    akim_yok = (fabsf(ig) < p->I_dinlenme);
    if (akim_yok && v_gecerli) {
        bool  yeni = (b->t_dinlenme <= 0.0f) || !b->onceki_var;
        bool  ilk_ref, pencere_doldu;
        float en_buyuk_degisim = 0.0f, alfa;
        if (yeni) {                                      /* dinlenme yeni basladi */
            b->n_filtre  = 0.0f;
            b->t_pencere = -p->tau_vf;                   /* ilk referans, filtre oturduktan sonra alinir */
            b->kararli   = false;
        }
        /* Gurultuyu azaltan filtre: basta duz ortalama (hizli oturur), sonra ustel (tau_vf) */
        b->n_filtre += 1.0f;
        alfa = 1.0f / b->n_filtre;
        if (alfa < Ts / p->tau_vf) { alfa = Ts / p->tau_vf; b->n_filtre -= 1.0f; }
        ilk_ref = (b->t_pencere < 0.0f);
        b->t_pencere += Ts;
        ilk_ref = ilk_ref && (b->t_pencere >= 0.0f);
        pencere_doldu = (b->t_pencere >= p->t_pencere);
        for (k = 0; k < BMS_NS; k++) {
            /* Olculen gerilim (+ kucuk akim varsa R0*i). RC modeli (V1) bilerek KULLANILMAZ:
               "dinlendi mi" karari modele degil, dogrudan olcume dayanmali. */
            float ocv_olc = g->v_hucre[k] + bms_tablo_oku(p->r0, (float)b->soc[k]) * b->r0_oran * ig;
            b->ocv_f[k] += alfa * (ocv_olc - b->ocv_f[k]);
            if (pencere_doldu) {
                /* Bilinen kucuk akim (kart tuketimi) SoC'yi, o da OCV'yi degistirir. Tam dolu hucrede egri
                   cok dik oldugu icin 50 mA bile 30 s'de birkac mV eder; bu, hucrenin dinlenmedigini
                   gostermez. Degisim 0 ile beklenen (bek) arasindaysa akimla aciklanir, yalnizca
                   disinda kalan kisim sayilir. Akim 0 ise bek = 0: olcut |d| < dV_kararli olur. */
                float d   = b->ocv_f[k] - b->ocv_ref[k];
                float s0  = bms_ocv_ters(b->ocv_mono, b->ocv_ref[k]);
                float dS  = (float)(b->Ah - b->Ah_pencere) / b->Q[k];
                float bek = bms_tablo_oku(b->ocv_mono, s0 - dS) - bms_tablo_oku(b->ocv_mono, s0);
                d = fabsf(d - sinirla(d, (bek < 0.0f) ? bek : 0.0f, (bek > 0.0f) ? bek : 0.0f));
                if (d > en_buyuk_degisim) { en_buyuk_degisim = d; }
            }
            if (ilk_ref || pencere_doldu) { b->ocv_ref[k] = b->ocv_f[k]; }
        }
        if (ilk_ref || pencere_doldu) { b->Ah_pencere = b->Ah; }
        if (b->t_dinlenme < 1.0e4f) { b->t_dinlenme += Ts; }
        if (pencere_doldu) {                             /* pencere boyunca gerilim degismediyse: kararli */
            if (en_buyuk_degisim < p->dV_kararli) { b->kararli = true; }
            b->t_pencere = 0.0f;
        }
    } else if (!akim_yok) {
        if (b->t_dinlenme > 0.0f) {                      /* dinlenme bitti: kapasite adaylarini isle */
            if (kapasite_isle(b)) { bayrak |= BMS_B_KAPASITE_OLC; }
        }
        b->t_dinlenme = 0.0f;
        b->kararli    = false;
    } else {
        /* akim yok ama gerilim olcumu gecersiz: bekle */
    }
    dinlenmis = akim_yok && v_gecerli && b->kararli && (b->t_dinlenme >= p->t_dinlenme_min);
    if (dinlenmis) { bayrak |= BMS_B_DINLENMIS; }

    /* ---- 4) Yuk sayaclari ve kapasitenin yaslandirilmasi ------------------------------ */
    b->Ah     += (double)ig * (double)Ts / 3600.0;
    b->Ah_top += fabs((double)ig) * (double)Ts / 3600.0;
    for (k = 0; k < BMS_NS; k++) {
        float Q = b->Q_olc[k] - b->hiz * (float)(b->Ah_top - b->Ah_top_olc[k]);
        b->Q[k] = (Q < 0.3f * p->Qnom) ? 0.3f * p->Qnom : Q;
    }

    /* ---- 5) Hucre basina EKF ---------------------------------------------------------- */
    for (k = 0; k < BMS_NS; k++) {
        float s, r0k, ocv_s, z_ocv, egim, egim_kapi, R, e;
        float adim_basi = Ts / (3600.0f * b->Q[k]);

        /* 5a) Tahmin: Coulomb sayimi + RC */
        b->soc[k] -= (double)adim_basi * (double)ig;
        b->v1[k]   = b->a * b->v1[k] + p->R1 * (1.0f - b->a) * ig;
        b->P12[k]  = b->a * b->P12[k];
        b->P22[k]  = b->a * b->a * b->P22[k] + p->q_v1;
        if (!g->anahtar_acik) {
            /* SoC belirsizligi: akim hatasi (ofset + kazanc) ve kapasite hatasi yonlu hatalardir,
               bu yuzden standart sapma zamanla DOGRUSAL buyur (rastgele gurultu gibi karekok degil). */
            float sig = sqrtf(b->P11[k])
                      + adim_basi * (p->sig_ofset + sqrtf(b->Pb)                 /* ofset (kalibre edilmediyse buyuk) */
                                     + fabsf(ig) * (p->kazanc_bel + sqrtf(b->PQ[k]) / b->Q[k]));
            b->P11[k] = (sig > 0.5f) ? 0.25f : sig * sig;
        }

        s     = sinirla((float)b->soc[k], 0.0f, 1.0f);
        r0k   = bms_tablo_oku(p->r0, s) * b->r0_oran;
        ocv_s = bms_tablo_oku(p->ocv, s);

        if (dinlenmis) {
            /* 5b) DINLENMIS HUCRE: olculen (filtreli) gerilim = OCV -> SoC tablodan dogrudan okunur.
                   Okumanin belirsizligi: OCV +-sigma_ocv oynarsa SoC ne kadar oynar? Dik bolgede
                   binde birkac, duz bolgede birkac puan. */
            float z = b->ocv_f[k];
            sig_v[k] = 0.5f * (bms_ocv_ters(b->ocv_mono, z + p->sigma_ocv) - bms_ocv_ters(b->ocv_mono, z - p->sigma_ocv));
            if (sig_v[k] < 0.001f) { sig_v[k] = 0.001f; }
            soc_v[k] = bms_ocv_ters(b->ocv_mono, z);
            /* Kullan:  (a) okuma gucluyse (dik bolge) her zaman;
                        (b) okuma zayifsa (duz bolge) yalnizca kendi tahminimiz ondan belirgin sekilde
                            daha belirsizse. Ornek: kayitli veri olmadan %50'de acilis. Boylece duz
                            bolgedeki birkac mV'luk tablo hatasi iyi bir tahmini bozamaz. */
            if (v_gecerli && ((sig_v[k] <= p->sigma_ocv / p->esik_dinlenme)
                              || (b->P11[k] > p->kurtarma_orani * p->kurtarma_orani * sig_v[k] * sig_v[k]))) {
                float S, K1, K2;
                R  = sig_v[k] * sig_v[k];
                S  = b->P11[k] + R;
                K1 = b->P11[k] / S;
                K2 = b->P12[k] / S;
                e  = soc_v[k] - s;
                b->soc[k] += (double)(K1 * e);
                b->v1[k]  += K2 * e;
                b->P22[k] -= K2 * b->P12[k];
                b->P12[k] -= K1 * b->P12[k];
                b->P11[k] -= K1 * b->P11[k];
                /* Ayni OCV'yi tekrar tekrar okumak yeni bilgi degildir (tablo hatasi sabittir):
                   belirsizlik, tek bir okumanin belirsizliginin altina inmesin. */
                if (b->P11[k] < R)       { b->P11[k] = R; }
                if (b->P22[k] < 1.0e-9f) { b->P22[k] = 1.0e-9f; }
                bayrak |= BMS_B_GERILIM_KULL;
            }
            /* SoH icin aday referans noktasi (dinlenme bitince islenir: kapasite_isle).
               Soguk hucrede kullanilabilir kapasite belirgin duser -> o okuma kullanilmaz.
               Sicak hucrede okuma kaba sayilir (ek belirsizlik). */
            if (v_gecerli && (g->sicaklik >= p->T_kap_min)) {
                b->aday_var[k]   = true;
                b->aday_soc[k]   = soc_v[k];
                b->aday_sig[k]   = sig_v[k] + ((g->sicaklik > p->T_kap_max) ? p->kap_sicak_bel : 0.0f);
                b->aday_Ah[k]    = b->Ah;
                b->aday_zaman[k] = b->zaman;
            }
        } else {
            /* 5c) YUK ALTINDA: olcumun gosterdigi OCV = v + V1 + R0*i  (EKF, H = [egim, -1]) */
            float e_r0 = p->r0_bel * r0k * ig;
            float e_v1 = p->v1_bel * b->v1[k];
            z_ocv = g->v_hucre[k] + b->v1[k] + r0k * ig;
            /* Model hatasi (R0 ve V1 yanlis biliniyor) rastgele gurultu DEGILDIR: art arda gelen
               orneklerde ayni yondedir. Her ornegi bagimsiz bir olcum saymak, filtrenin ayni hatayi
               yuzlerce kez "dogrulayip" SoC'yi yanlis yere cekmesine yol acar (75 A darbede gorulen).
               Bu yuzden model hatasi varyansi, hatanin ayni kaldigi ornek sayisiyla (n_kor) carpilir:
               n_kor ornek birlikte, tek bir bagimsiz olcum kadar bilgi tasir. */
            R = p->Rn + b->n_kor * (e_r0 * e_r0 + e_v1 * e_v1);
            soc_v[k] = bms_ocv_ters(b->ocv_mono, z_ocv);

            /* Egim = gerilimin SoC'ye duyarliligi, dh/ds, h(s) = OCV(s) - R0(s)*i.
               - R0 da SoC'ye baglidir (bosa yakin hizla artar). Bu terim onemlidir: bos bolgede SARJ
                 olurken OCV yukselir ama R0*|i| azalir; ikisi birbirini goturur ve gerilim SoC
                 hakkinda bilgi tasimaz. Yalnizca OCV egimine bakilirsa filtre %10 dirseginde takilir.
               - Tahmin ile olcumun gosterdigi nokta ARASINDAKI egim (kiris) kullanilir: tahmin duz
                 bolgede kalmis olsa bile hucre dirsege girdiyse egim buyuk cikar. */
            if (fabsf(soc_v[k] - s) > 0.01f) {
                egim = (model_h(b, soc_v[k], ig) - model_h(b, s, ig)) / (soc_v[k] - s);
                egim_kapi = egim;
            } else {
                /* Yerel egim. Egri bir dirsekte kirilir (bir yani dik, bir yani duz); dogrusallastirma
                   ancak tahminin IKI yaninda da egim yeterliyse gecerlidir -> kapi icin kucuk olan. */
                float sa = (s + 0.01f > 1.0f) ? 1.0f : s + 0.01f;
                float sb = (s - 0.01f < 0.0f) ? 0.0f : s - 0.01f;
                float h0 = model_h(b, s, ig), ha = model_h(b, sa, ig), hb = model_h(b, sb, ig);
                float ileri = (sa > s) ? (ha - h0) / (sa - s) : 1.0e9f;
                float geri  = (s > sb) ? (h0 - hb) / (s - sb) : 1.0e9f;
                egim      = (ha - hb) / (sa - sb);
                egim_kapi = (ileri < geri) ? ileri : geri;
            }

            /* Duzeltme: yalnizca egim yeterince dikse (gerilim SoC hakkinda bilgi tasiyorsa) */
            if (v_gecerli && (egim_kapi >= p->esik_yuk) && (egim >= p->esik_yuk) && !adim_bekle) {
                float HP1 = egim * b->P11[k] - b->P12[k];             /* H = [egim, -1] */
                float HP2 = egim * b->P12[k] - b->P22[k];
                float S   = egim * HP1 - HP2 + R;
                float K1  = HP1 / S;
                float K2  = HP2 / S;
                float taban = (p->sigma_ocv / egim) * (p->sigma_ocv / egim);
                e = z_ocv - ocv_s;                                     /* yenilik (olcum - model) */
                b->soc[k] += (double)(K1 * e);
                b->v1[k]  += K2 * e;
                b->P11[k] -= K1 * HP1;
                b->P12[k] -= K1 * HP2;
                b->P22[k] -= K2 * HP2;
                if (b->P11[k] < taban)   { b->P11[k] = taban; }       /* tablo hatasi sabittir (yukari bkz.) */
                if (b->P22[k] < 1.0e-9f) { b->P22[k] = 1.0e-9f; }
                bayrak |= BMS_B_GERILIM_KULL;
            }
        }
        if (b->soc[k] < 0.0) { b->soc[k] = 0.0; }
        if (b->soc[k] > 1.0) { b->soc[k] = 1.0; }
    }

    /* ---- 6) Cikislar ------------------------------------------------------------------ */
    {
        float soc_top = 0.0f, Q_top = 0.0f, P_top = 0.0f, hedef;
        float kalan = 1.0e9f;
        c->soc_min = 1.0f; c->soc_max = 0.0f; c->soh_min = 1.0e9f; c->zayif_hucre = 0u;
        for (k = 0; k < BMS_NS; k++) {
            float s = (float)b->soc[k];
            c->soc_hucre[k] = s;
            c->Q_hucre[k]   = b->Q[k];
            soc_top += s; Q_top += b->Q[k]; P_top += b->P11[k];
            if (s < c->soc_min) { c->soc_min = s; }
            if (s > c->soc_max) { c->soc_max = s; }
            if (s * b->Q[k] < kalan) { kalan = s * b->Q[k]; }
            if (b->Q[k] / p->Qnom < c->soh_min) { c->soh_min = b->Q[k] / p->Qnom; c->zayif_hucre = (uint8_t)k; }
        }
        c->soc       = soc_top / (float)BMS_NS;
        c->soc_sigma = sqrtf(P_top / (float)BMS_NS);
        c->kalan_Ah  = kalan;

        /* Gosterilen SoH: olcume ani atlamaz, yavasca yaklasir; batarya genclesmez (yalnizca azalir) */
        hedef = Q_top / ((float)BMS_NS * p->Qnom);
        if (hedef < b->soh_goster) {
            b->soh_goster += (Ts / p->tau_soh) * (hedef - b->soh_goster);
        }
        c->soh = b->soh_goster;

        /* Kalan omur: bu yaslanma hiziyla SoH omur sonu sinirina kac esdeger tam cevrimde iner */
        if (b->hiz > 1.0e-9f) {
            float kalan_kap = Q_top / (float)BMS_NS - p->soh_omur_sonu * p->Qnom;
            c->kalan_cevrim = (kalan_kap > 0.0f) ? kalan_kap / b->hiz / (2.0f * p->Qnom) : 0.0f;
        } else {
            c->kalan_cevrim = 1.0e6f;
        }
        c->ofset   = b->ofset;
        c->r0_oran = b->r0_oran;
        c->bayrak  = bayrak;
    }

    b->i_onceki    = ig;
    b->vort_onceki = vort;
    b->onceki_var  = true;
}

/* ---------------------------------------------------------------------------------------- */
/* Kalici veri (Flash/EEPROM) + CRC-32                                                      */
/* ---------------------------------------------------------------------------------------- */
static uint32_t crc32_hesapla(const uint8_t *veri, size_t n)
{
    uint32_t crc = 0xFFFFFFFFu;
    size_t i;
    int bit;
    for (i = 0; i < n; i++) {
        crc ^= veri[i];
        for (bit = 0; bit < 8; bit++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

/* Kapanmadan hemen once cagrilir: dinlenme sirasinda biriken kapasite olcumu adaylarini isler
   (normalde dinlenme bitince islenir; BMS dinlenirken kapanirsa olcum kaybolmasin). */
void bms_kapanis_hazirla(BmsKestirim *b)
{
    (void)kapasite_isle(b);
}

void bms_kalici_al(const BmsKestirim *b, BmsKalici *kayit)
{
    int k;
    memset(kayit, 0, sizeof(*kayit));                  /* dolgu baytlari da 0: CRC belirli olsun */
    kayit->surum = BMS_KALICI_SURUM;
    for (k = 0; k < BMS_NS; k++) {
        kayit->soc[k] = (float)b->soc[k];
        kayit->Q[k]   = b->Q[k];
        kayit->PQ[k]  = b->PQ[k];
        kayit->P11[k] = b->P11[k];
    }
    kayit->ofset        = b->ofset;
    kayit->r0_oran      = b->r0_oran;
    kayit->hiz          = b->hiz;
    kayit->soh_goster   = b->soh_goster;
    kayit->Ah_top       = b->Ah_top;
    kayit->n_guclu      = b->n_guclu;
    kayit->Q_guclu      = b->Q_guclu;
    kayit->Ah_top_guclu = b->Ah_top_guclu;
    kayit->Ah           = b->Ah;
    for (k = 0; k < BMS_NS; k++) {
        if (b->ref_var[k]) { kayit->ref_var |= (uint32_t)1u << k; }
        kayit->ref_soc[k] = b->ref_soc[k];
        kayit->ref_sig[k] = b->ref_sig[k];
        kayit->ref_Ah[k]  = b->ref_Ah[k];
        kayit->ref_yas[k] = b->ref_var[k] ? (float)(b->zaman - b->ref_zaman[k]) : 0.0f;
    }
    kayit->crc = crc32_hesapla((const uint8_t *)kayit, offsetof(BmsKalici, crc));
}

bool bms_kalici_gecerli(const BmsKalici *kayit)
{
    int k;
    if (kayit->surum != BMS_KALICI_SURUM) { return false; }
    if (kayit->crc != crc32_hesapla((const uint8_t *)kayit, offsetof(BmsKalici, crc))) { return false; }
    for (k = 0; k < BMS_NS; k++) {                     /* akil disi degerleri reddet */
        if (!(kayit->soc[k] >= 0.0f && kayit->soc[k] <= 1.0f)) { return false; }
        if (!(kayit->Q[k] > 0.1f && kayit->Q[k] < 100.0f))     { return false; }
        if (!(kayit->PQ[k] >= 0.0f && kayit->PQ[k] < 1.0e4f))  { return false; }
        if (!(kayit->P11[k] >= 0.0f && kayit->P11[k] <= 1.0f)) { return false; }
        if (!(kayit->ref_soc[k] >= 0.0f && kayit->ref_soc[k] <= 1.0f)) { return false; }
        if (!(kayit->ref_yas[k] >= 0.0f && kayit->ref_yas[k] < 1.0e10f)) { return false; }
    }
    return true;
}
