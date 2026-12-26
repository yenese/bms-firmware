/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * File: bms_kestirim.c
 *
 * Code generated for Simulink model 'bms_karta_giden'.
 *
 * Model version                  : 1.7
 * Simulink Coder version         : 26.2 (R2026b) 22-May-2026
 * C/C++ source code generated on : Sat Dec 26 18:50:17 2026
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM Cortex-M
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#include <stdint.h>
#include "bms_karta_giden_types.h"
#include <stdbool.h>
#include "bms_kestirim.h"
#include "rt_nonfinite.h"
#include "bms_karta_giden_private.h"
#include <math.h>
#include <string.h>
#include "bms_karta_giden.h"
#include <stddef.h>

/* Forward declaration for local functions */
static uint32_t bms_karta_giden_bms_crc32(const uint32_t w[88]);
static void bms_karta_giden_bms_kayit_yukle(sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T *b,
  float p_soc_kapali_bel, float p_Pb_kayit, uint32_t p_n_kal, const uint32_t w
  [88]);
static float bms_karta_giden_tablo_oku(const float tablo[101], float soc);
static bool bms_karta_gid_bms_kapasite_isle(sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T *b,
  float p_sig_ofset, float p_kurtarma_orani, float p_sigma_ocv, float p_esik_soh,
  float p_dS_min, float p_soh_surec, float p_hiz_esik);
static float bms_karta_giden_ocv_ters(const float m[101], float v);
static void bms_karta_giden_egim_bul(float b_r0_oran, const float p_ocv[101],
  const float p_r0[101], float s, float soc_v, float ig, float *egim, float
  *egim_kapi);
static void bms_karta_gid_bms_kestirim_adim(sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T *b,
  const swBRova9JWG6lJUb0Sm9vQ_bms_ka_T *p, const float giris[11], float cikis
  [24]);
static void bms_karta_g_bms_kapasite_isle_n(sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T *b,
  float p_sig_ofset, float p_kurtarma_orani, float p_sigma_ocv, float p_esik_soh,
  float p_dS_min, float p_soh_surec, float p_hiz_esik);

/*
 * Function for MATLAB Function: '<S1>/Kestirim'
 * function crc = bms_crc32(w)
 */
static uint32_t bms_karta_giden_bms_crc32(const uint32_t w[88])
{
  int32_t k;
  int32_t n;
  uint32_t crc;

  /* 'bms_crc32:3' crc = intmax('uint32'); */
  crc = UINT32_MAX;

  /* 'bms_crc32:4' for k = 1:87 */
  for (k = 0; k < 87; k++) {
    /* 'bms_crc32:5' crc = bitxor(crc, w(k)); */
    crc ^= w[k];

    /* 'bms_crc32:6' for n = 1:32 */
    for (n = 0; n < 32; n++) {
      uint32_t son;

      /* 'bms_crc32:7' son = bitand(crc, uint32(1)); */
      son = crc & 1U;

      /* 'bms_crc32:8' crc = bitshift(crc, -1); */
      crc >>= 1;

      /* 'bms_crc32:9' if son ~= 0 */
      if (son != 0U) {
        /* 'bms_crc32:9' , */
        /* 'bms_crc32:9' crc = bitxor(crc, uint32(3988292384)); */
        crc ^= 3988292384U;
      }
    }
  }

  /* 'bms_crc32:12' crc = bitcmp(crc); */
  return ~crc;
}

/*
 * Function for MATLAB Function: '<S1>/Kestirim'
 * function [b, gecerli] = bms_kayit_yukle(b, p, w)
 */
static void bms_karta_giden_bms_kayit_yukle(sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T *b,
  float p_soc_kapali_bel, float p_Pb_kayit, uint32_t p_n_kal, const uint32_t w
  [88])
{
  double y;
  float P11[8];
  float PQ[8];
  float Q[8];
  float ref_soc[8];
  float soc[8];
  float yas[8];
  float d[4];
  float sig;
  int32_t d_k;
  uint32_t a;
  bool x[8];
  bool b_gecerli;

  /* 'bms_kayit_yukle:3' soc = typecast(w(2:9), 'single'); */
  memcpy((void *)&soc[0], (void *)&w[1], (size_t)8 * sizeof(float));

  /* 'bms_kayit_yukle:3' Q  = typecast(w(10:17), 'single'); */
  memcpy((void *)&Q[0], (void *)&w[9], (size_t)8 * sizeof(float));

  /* 'bms_kayit_yukle:4' PQ  = typecast(w(18:25), 'single'); */
  memcpy((void *)&PQ[0], (void *)&w[17], (size_t)8 * sizeof(float));

  /* 'bms_kayit_yukle:4' P11 = typecast(w(26:33), 'single'); */
  memcpy((void *)&P11[0], (void *)&w[25], (size_t)8 * sizeof(float));

  /* 'bms_kayit_yukle:5' ref_soc = typecast(w(63:70), 'single'); */
  memcpy((void *)&ref_soc[0], (void *)&w[62], (size_t)8 * sizeof(float));

  /* 'bms_kayit_yukle:5' yas = typecast(w(79:86), 'single'); */
  memcpy((void *)&yas[0], (void *)&w[78], (size_t)8 * sizeof(float));

  /* 'bms_kayit_yukle:6' gecerli = w(1) == uint32(5) && w(88) == bms_crc32(w); */
  if (w[0] == 5U) {
    b_gecerli = (w[87] == bms_karta_giden_bms_crc32(w));
  } else {
    b_gecerli = false;
  }

  /* 'bms_kayit_yukle:7' if gecerli */
  if (b_gecerli) {
    /* 'bms_kayit_yukle:8' gecerli = all(soc >= 0 & soc <= 1) && all(Q > single(0.1) & Q < single(100)) && all(PQ >= 0 & PQ < single(1e4)) ... */
    /* 'bms_kayit_yukle:9'         && all(P11 >= 0 & P11 <= 1) && all(ref_soc >= 0 & ref_soc <= 1) && all(yas >= 0 & yas < single(1e10)); */
    for (d_k = 0; d_k < 8; d_k++) {
      sig = soc[d_k];
      x[d_k] = ((sig >= 0.0F) && (sig <= 1.0F));
    }

    b_gecerli = true;
    d_k = 0;
    while (d_k < 8) {
      if (!x[d_k]) {
        b_gecerli = false;
        break;
      } else {
        d_k++;
      }
    }

    if (b_gecerli) {
      b_gecerli = true;
      d_k = 0;
      while (d_k < 8) {
        if (!(Q[d_k] > 0.1F) || !(Q[d_k] < 100.0F)) {
          b_gecerli = false;
          break;
        } else {
          d_k++;
        }
      }

      if (b_gecerli) {
        for (d_k = 0; d_k < 8; d_k++) {
          sig = PQ[d_k];
          x[d_k] = ((sig >= 0.0F) && (sig < 10000.0F));
        }

        b_gecerli = true;
        d_k = 0;
        while (d_k < 8) {
          if (!x[d_k]) {
            b_gecerli = false;
            break;
          } else {
            d_k++;
          }
        }

        if (b_gecerli) {
          for (d_k = 0; d_k < 8; d_k++) {
            sig = P11[d_k];
            x[d_k] = ((sig >= 0.0F) && (sig <= 1.0F));
          }

          b_gecerli = true;
          d_k = 0;
          while (d_k < 8) {
            if (!x[d_k]) {
              b_gecerli = false;
              break;
            } else {
              d_k++;
            }
          }

          if (b_gecerli) {
            for (d_k = 0; d_k < 8; d_k++) {
              sig = ref_soc[d_k];
              x[d_k] = ((sig >= 0.0F) && (sig <= 1.0F));
            }

            b_gecerli = true;
            d_k = 0;
            while (d_k < 8) {
              if (!x[d_k]) {
                b_gecerli = false;
                break;
              } else {
                d_k++;
              }
            }

            if (b_gecerli) {
              for (d_k = 0; d_k < 8; d_k++) {
                sig = yas[d_k];
                x[d_k] = ((sig >= 0.0F) && (sig < 1.0E+10F));
              }

              b_gecerli = true;
              d_k = 0;
              while (d_k < 8) {
                if (!x[d_k]) {
                  b_gecerli = false;
                  break;
                } else {
                  d_k++;
                }
              }
            } else {
              b_gecerli = false;
            }
          } else {
            b_gecerli = false;
          }
        } else {
          b_gecerli = false;
        }
      } else {
        b_gecerli = false;
      }
    } else {
      b_gecerli = false;
    }
  }

  /* 'bms_kayit_yukle:11' if ~gecerli */
  if (b_gecerli) {
    /* 'bms_kayit_yukle:13' b.soc = double(soc); */
    /* 'bms_kayit_yukle:13' b.Q = Q; */
    /* 'bms_kayit_yukle:13' b.PQ = PQ; */
    /* 'bms_kayit_yukle:13' b.Q_olc = Q; */
    /* 'bms_kayit_yukle:14' for k = 1:8 */
    for (d_k = 0; d_k < 8; d_k++) {
      b->soc[d_k] = soc[d_k];
      sig = Q[d_k];
      b->Q[d_k] = sig;
      b->PQ[d_k] = PQ[d_k];
      b->Q_olc[d_k] = sig;

      /* 'bms_kayit_yukle:15' sig = sqrt(P11(k)) + p.soc_kapali_bel; */
      sig = sqrtf(P11[d_k]) + p_soc_kapali_bel;

      /* 'bms_kayit_yukle:16' if sig > single(0.5) */
      if (sig > 0.5F) {
        /* 'bms_kayit_yukle:16' , */
        /* 'bms_kayit_yukle:16' b.P11(k) = single(0.25); */
        b->P11[d_k] = 0.25F;
      } else {
        /* 'bms_kayit_yukle:16' else */
        /* 'bms_kayit_yukle:16' , */
        /* 'bms_kayit_yukle:16' b.P11(k) = sig * sig; */
        b->P11[d_k] = sig * sig;
      }
    }

    /* 'bms_kayit_yukle:18' d = typecast(w(34:37), 'single'); */
    memcpy((void *)&d[0], (void *)&w[33], (size_t)4 * sizeof(float));

    /* 'bms_kayit_yukle:19' b.ofset = d(1); */
    b->ofset = d[0];

    /* 'bms_kayit_yukle:19' b.r0_oran = d(2); */
    b->r0_oran = d[1];

    /* 'bms_kayit_yukle:19' b.hiz = d(3); */
    b->hiz = d[2];

    /* 'bms_kayit_yukle:19' b.soh_goster = d(4); */
    b->soh_goster = d[3];

    /* 'bms_kayit_yukle:20' if w(38) == uint32(1) */
    if (w[37] == 1U) {
      /* 'bms_kayit_yukle:20' , */
      /* 'bms_kayit_yukle:20' b.kal_n = p.n_kal; */
      b->kal_n = p_n_kal;

      /* 'bms_kayit_yukle:20' b.Pb = p.Pb_kayit; */
      b->Pb = p_Pb_kayit;
    }

    /* 'bms_kayit_yukle:21' b.Ah_top  = cift(w(39:40)); */
    /* 'bms_kayit_yukle:36' x = typecast(w, 'double'); */
    memcpy((void *)&b->Ah_top, (void *)&w[38], (size_t)1 * sizeof(double));

    /* 'bms_kayit_yukle:36' y = x(1); */
    /* 'bms_kayit_yukle:22' b.n_guclu = w(41); */
    b->n_guclu = w[40];

    /* 'bms_kayit_yukle:23' b.Q_guclu = typecast(w(42), 'single'); */
    memcpy((void *)&b->Q_guclu, (void *)&w[41], (size_t)1 * sizeof(float));

    /* 'bms_kayit_yukle:24' b.Ah_top_guclu = cift(w(43:44)); */
    /* 'bms_kayit_yukle:36' x = typecast(w, 'double'); */
    memcpy((void *)&b->Ah_top_guclu, (void *)&w[42], (size_t)1 * sizeof(double));

    /* 'bms_kayit_yukle:36' y = x(1); */
    /* 'bms_kayit_yukle:25' b.Ah      = cift(w(45:46)); */
    /* 'bms_kayit_yukle:36' x = typecast(w, 'double'); */
    memcpy((void *)&b->Ah, (void *)&w[44], (size_t)1 * sizeof(double));

    /* 'bms_kayit_yukle:36' y = x(1); */
    /* 'bms_kayit_yukle:26' b.Ah_top_olc = b.Ah_top * ones(1, 8); */
    for (d_k = 0; d_k < 8; d_k++) {
      b->Ah_top_olc[d_k] = b->Ah_top;
    }

    /* 'bms_kayit_yukle:27' for k = 1:8 */
    for (d_k = 0; d_k < 8; d_k++) {
      /* 'bms_kayit_yukle:27' , */
      /* 'bms_kayit_yukle:27' b.ref_Ah(k) = cift(w(45 + 2*k : 46 + 2*k)); */
      /* 'bms_kayit_yukle:36' x = typecast(w, 'double'); */
      memcpy((void *)&y, (void *)&w[((d_k + 1) << 1) + 44], (size_t)1 * sizeof
             (double));

      /* 'bms_kayit_yukle:36' y = x(1); */
      b->ref_Ah[d_k] = y;
    }

    /* 'bms_kayit_yukle:28' b.ref_soc = ref_soc; */
    for (d_k = 0; d_k < 8; d_k++) {
      b->ref_soc[d_k] = ref_soc[d_k];
    }

    /* 'bms_kayit_yukle:29' b.ref_sig = typecast(w(71:78), 'single'); */
    memcpy((void *)&b->ref_sig[0], (void *)&w[70], (size_t)8 * sizeof(float));

    /* 'bms_kayit_yukle:30' for k = 1:8 */
    /* 'bms_kayit_yukle:31' b.ref_zaman = -double(yas); */
    for (d_k = 0; d_k < 8; d_k++) {
      /* 'bms_kayit_yukle:30' , */
      /* 'bms_kayit_yukle:30' b.ref_var(k) = bitand(bitshift(w(87), 1 - k), uint32(1)) ~= 0; */
      if (-d_k >= 0) {
        a = w[86] << (uint8_t)-d_k;
      } else {
        a = w[86] >> d_k;
      }

      b->ref_var[d_k] = ((a & 1U) != 0U);
      b->ref_zaman[d_k] = -(double)yas[d_k];
    }
  } else {
    /* 'bms_kayit_yukle:11' , */
  }
}

double rt_roundd_snf(double u)
{
  double y;
  if (fabs(u) < 4.503599627370496E+15) {
    if (u >= 0.5) {
      y = floor(u + 0.5);
    } else if (u > -0.5) {
      y = u * 0.0;
    } else {
      y = ceil(u - 0.5);
    }
  } else {
    y = u;
  }

  return y;
}

/*
 * Function for MATLAB Function: '<S1>/Kestirim'
 * function y = tablo_oku(tablo, soc)
 */
static float bms_karta_giden_tablo_oku(const float tablo[101], float soc)
{
  float x;
  int32_t k;

  /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
  /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
  x = fminf(fmaxf(soc, 0.0F), 1.0F) * 100.0F;

  /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
  k = (int32_t)floorf(x);
  if (k > 99) {
    k = 99;
  }

  /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
  return (tablo[k + 1] - tablo[k]) * (x - (float)k) + tablo[k];
}

/*
 * Function for MATLAB Function: '<S1>/Kestirim'
 * function [b, islendi] = bms_kapasite_isle(b, p)
 */
static bool bms_karta_gid_bms_kapasite_isle(sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T *b,
  float p_sig_ofset, float p_kurtarma_orani, float p_sigma_ocv, float p_esik_soh,
  float p_dS_min, float p_soh_surec, float p_hiz_esik)
{
  double n_guclu_olcum;
  float sig_guclu;
  int32_t k;
  bool islendi;

  /* 'bms_kapasite_isle:4' NS = 8; */
  /* 'bms_kapasite_isle:5' sig_guclu = p.sigma_ocv / p.esik_soh; */
  sig_guclu = p_sigma_ocv / p_esik_soh;

  /* 'bms_kapasite_isle:6' islendi = false; */
  islendi = false;

  /* 'bms_kapasite_isle:6' n_guclu_olcum = 0; */
  n_guclu_olcum = 0.0;

  /* 'bms_kapasite_isle:7' for k = 1:NS */
  for (k = 0; k < 8; k++) {
    /* 'bms_kapasite_isle:8' if ~b.aday_var(k) */
    if (b->aday_var[k]) {
      float K;
      float RQ;
      float dS;
      bool aday_guclu;
      bool guard1;

      /* 'bms_kapasite_isle:9' aday_guclu = b.aday_sig(k) <= sig_guclu; */
      RQ = b->aday_sig[k];
      aday_guclu = (RQ <= sig_guclu);

      /* 'bms_kapasite_isle:10' dS = abs(b.aday_soc(k) - b.ref_soc(k)); */
      dS = fabsf(b->aday_soc[k] - b->ref_soc[k]);

      /* 'bms_kapasite_isle:11' if b.ref_var(k) && dS > p.dS_min */
      if (b->ref_var[k] && (dS > p_dS_min)) {
        float Qy;
        float sAh;

        /* 'bms_kapasite_isle:12' Qy  = single(abs(b.aday_Ah(k) - b.ref_Ah(k))) / dS; */
        Qy = (float)fabs(b->aday_Ah[k] - b->ref_Ah[k]) / dS;

        /* 'bms_kapasite_isle:13' sAh = (p.sig_ofset + sqrt(b.Pb)) * single((b.aday_zaman(k) - b.ref_zaman(k)) / 3600); */
        sAh = (float)((b->aday_zaman[k] - b->ref_zaman[k]) / 3600.0) *
          (p_sig_ofset + sqrtf(b->Pb));

        /* 'bms_kapasite_isle:14' RQ  = (Qy * Qy * (b.aday_sig(k) * b.aday_sig(k) + b.ref_sig(k) * b.ref_sig(k)) + sAh * sAh) / (dS * dS); */
        K = b->ref_sig[k];
        RQ = ((RQ * RQ + K * K) * (Qy * Qy) + sAh * sAh) / (dS * dS);

        /* 'bms_kapasite_isle:15' fark = Qy - b.Q(k); */
        dS = b->Q[k];
        Qy -= dS;

        /* 'bms_kapasite_isle:16' if aday_guclu && b.ref_sig(k) <= sig_guclu */
        if (aday_guclu && (K <= sig_guclu)) {
          /* 'bms_kapasite_isle:17' PQ = b.PQ(k) + p.soh_surec * p.soh_surec; */
          sAh = p_soh_surec * p_soh_surec + b->PQ[k];

          /* 'bms_kapasite_isle:18' if fark * fark <= single(9) * (PQ + RQ) */
          K = sAh + RQ;
          if (Qy * Qy <= K * 9.0F) {
            /* 'bms_kapasite_isle:19' K = PQ / (PQ + RQ); */
            K = sAh / K;

            /* 'bms_kapasite_isle:20' b.Q(k)  = b.Q(k) + K * fark; */
            dS += K * Qy;
            b->Q[k] = dS;

            /* 'bms_kapasite_isle:21' b.PQ(k) = (single(1) - K) * PQ; */
            b->PQ[k] = (1.0F - K) * sAh;

            /* 'bms_kapasite_isle:22' b.Q_olc(k) = b.Q(k); */
            b->Q_olc[k] = dS;

            /* 'bms_kapasite_isle:22' b.Ah_top_olc(k) = b.Ah_top; */
            b->Ah_top_olc[k] = b->Ah_top;

            /* 'bms_kapasite_isle:23' islendi = true; */
            islendi = true;

            /* 'bms_kapasite_isle:24' if RQ < p.hiz_esik * p.hiz_esik */
            if (RQ < p_hiz_esik * p_hiz_esik) {
              /* 'bms_kapasite_isle:24' , */
              /* 'bms_kapasite_isle:24' n_guclu_olcum = n_guclu_olcum + 1; */
              n_guclu_olcum++;
            }
          } else {
            /* 'bms_kapasite_isle:25' else */
            /* 'bms_kapasite_isle:26' b.PQ(k) = PQ; */
            b->PQ[k] = sAh;
          }
        } else {
          sAh = b->PQ[k];
          if (sAh > p_kurtarma_orani * p_kurtarma_orani * RQ) {
            /* 'bms_kapasite_isle:28' elseif b.PQ(k) > p.kurtarma_orani * p.kurtarma_orani * RQ */
            /* 'bms_kapasite_isle:29' K = b.PQ(k) / (b.PQ(k) + RQ); */
            K = sAh / (sAh + RQ);

            /* 'bms_kapasite_isle:30' b.Q(k)  = b.Q(k) + K * fark; */
            dS += K * Qy;
            b->Q[k] = dS;

            /* 'bms_kapasite_isle:31' b.PQ(k) = max((single(1) - K) * b.PQ(k), RQ); */
            b->PQ[k] = fmaxf((1.0F - K) * sAh, RQ);

            /* 'bms_kapasite_isle:32' b.Q_olc(k) = b.Q(k); */
            b->Q_olc[k] = dS;

            /* 'bms_kapasite_isle:32' b.Ah_top_olc(k) = b.Ah_top; */
            b->Ah_top_olc[k] = b->Ah_top;

            /* 'bms_kapasite_isle:33' islendi = true; */
            islendi = true;
          }
        }
      }

      /* 'bms_kapasite_isle:37' if aday_guclu || ~b.ref_var(k) || (b.ref_sig(k) > sig_guclu && b.aday_sig(k) <= b.ref_sig(k)) */
      guard1 = false;
      if (aday_guclu || !b->ref_var[k]) {
        guard1 = true;
      } else {
        K = b->ref_sig[k];
        if ((K > sig_guclu) && (b->aday_sig[k] <= K)) {
          guard1 = true;
        }
      }

      if (guard1) {
        /* 'bms_kapasite_isle:38' b.ref_var(k) = true; */
        b->ref_var[k] = true;

        /* 'bms_kapasite_isle:38' b.ref_soc(k)   = b.aday_soc(k); */
        b->ref_soc[k] = b->aday_soc[k];

        /* 'bms_kapasite_isle:38' b.ref_sig(k) = b.aday_sig(k); */
        b->ref_sig[k] = b->aday_sig[k];

        /* 'bms_kapasite_isle:39' b.ref_Ah(k)  = b.aday_Ah(k); */
        b->ref_Ah[k] = b->aday_Ah[k];

        /* 'bms_kapasite_isle:39' b.ref_zaman(k) = b.aday_zaman(k); */
        b->ref_zaman[k] = b->aday_zaman[k];
      }

      /* 'bms_kapasite_isle:41' b.aday_var(k) = false; */
      b->aday_var[k] = false;
    } else {
      /* 'bms_kapasite_isle:8' , */
    }
  }

  /* 'bms_kapasite_isle:43' if n_guclu_olcum == NS */
  if (n_guclu_olcum == 8.0) {
    uint32_t qY;

    /* 'bms_kapasite_isle:44' Qort = single(0); */
    sig_guclu = 0.0F;

    /* 'bms_kapasite_isle:45' for k = 1:NS */
    for (k = 0; k < 8; k++) {
      /* 'bms_kapasite_isle:45' , */
      /* 'bms_kapasite_isle:45' Qort = Qort + b.Q(k); */
      sig_guclu += b->Q[k];
    }

    /* 'bms_kapasite_isle:46' Qort = Qort / single(NS); */
    sig_guclu /= 8.0F;

    /* 'bms_kapasite_isle:47' if b.n_guclu >= 1 && b.Ah_top > b.Ah_top_guclu + 1 */
    if ((b->n_guclu >= 1U) && (b->Ah_top > b->Ah_top_guclu + 1.0)) {
      /* 'bms_kapasite_isle:48' hiz_yeni = max((b.Q_guclu - Qort) / single(b.Ah_top - b.Ah_top_guclu), single(0)); */
      /* 'bms_kapasite_isle:49' b.hiz = single(0.5) * b.hiz + single(0.5) * hiz_yeni; */
      b->hiz = fmaxf((b->Q_guclu - sig_guclu) / (float)(b->Ah_top -
        b->Ah_top_guclu), 0.0F) * 0.5F + 0.5F * b->hiz;
    }

    /* 'bms_kapasite_isle:51' b.n_guclu = b.n_guclu + uint32(1); */
    qY = b->n_guclu + /*MW:OvSatOk*/ 1U;
    if (b->n_guclu + 1U < b->n_guclu) {
      qY = UINT32_MAX;
    }

    b->n_guclu = qY;

    /* 'bms_kapasite_isle:52' b.Q_guclu = Qort; */
    b->Q_guclu = sig_guclu;

    /* 'bms_kapasite_isle:52' b.Ah_top_guclu = b.Ah_top; */
    b->Ah_top_guclu = b->Ah_top;
  }

  return islendi;
}

/*
 * Function for MATLAB Function: '<S1>/Kestirim'
 * function s = ocv_ters(m, v)
 */
static float bms_karta_giden_ocv_ters(const float m[101], float v)
{
  float s;

  /* 'bms_kestirim_adim:250' if v <= m(1) */
  if (v <= m[0]) {
    /* 'bms_kestirim_adim:250' , */
    /* 'bms_kestirim_adim:250' s = single(0); */
    s = 0.0F;

    /* 'bms_kestirim_adim:251' if v >= m(101) */
  } else if (v >= m[100]) {
    /* 'bms_kestirim_adim:251' , */
    /* 'bms_kestirim_adim:251' s = single(1); */
    s = 1.0F;
  } else {
    int32_t alt;
    int32_t ust;

    /* 'bms_kestirim_adim:252' alt = int32(1); */
    alt = 1;

    /* 'bms_kestirim_adim:252' ust = int32(101); */
    ust = 101;

    /* 'bms_kestirim_adim:253' while ust - alt > 1 */
    while (ust - alt > 1) {
      int32_t orta;

      /* 'bms_kestirim_adim:254' orta = idivide(alt + ust, int32(2), 'floor'); */
      orta = (alt + ust) >> 1;

      /* 'bms_kestirim_adim:255' if v >= m(orta) */
      if (v >= m[orta - 1]) {
        /* 'bms_kestirim_adim:255' , */
        /* 'bms_kestirim_adim:255' alt = orta; */
        alt = orta;
      } else {
        /* 'bms_kestirim_adim:255' else */
        /* 'bms_kestirim_adim:255' , */
        /* 'bms_kestirim_adim:255' ust = orta; */
        ust = orta;
      }
    }

    float s_tmp;

    /* 'bms_kestirim_adim:257' s = (single(alt - 1) + (v - m(alt)) / (m(ust) - m(alt))) / single(100); */
    s_tmp = m[alt - 1];
    s = ((v - s_tmp) / (m[ust - 1] - s_tmp) + (float)(alt - 1)) / 100.0F;
  }

  return s;
}

/*
 * Function for MATLAB Function: '<S1>/Kestirim'
 * function [egim, egim_kapi] = egim_bul(b, p, s, soc_v, ig)
 */
static void bms_karta_giden_egim_bul(float b_r0_oran, const float p_ocv[101],
  const float p_r0[101], float s, float soc_v, float ig, float *egim, float
  *egim_kapi)
{
  float sa;

  /* 'bms_kestirim_adim:223' if abs(soc_v - s) > single(0.01) */
  sa = soc_v - s;
  if (fabsf(sa) > 0.01F) {
    float e_x;
    float sb;
    int32_t c_k;
    int32_t e_k;

    /* 'bms_kestirim_adim:224' egim = (model_h(b, p, soc_v, ig) - model_h(b, p, s, ig)) / (soc_v - s); */
    /* 'bms_kestirim_adim:238' h = tablo_oku(p.ocv, s) - tablo_oku(p.r0, s) * b.r0_oran * ig; */
    /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    e_x = fminf(fmaxf(soc_v, 0.0F), 1.0F) * 100.0F;

    /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
    e_k = (int32_t)floorf(e_x);
    if (e_k > 99) {
      e_k = 99;
    }

    /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
    /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
    /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
    /* 'bms_kestirim_adim:238' h = tablo_oku(p.ocv, s) - tablo_oku(p.r0, s) * b.r0_oran * ig; */
    /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    sb = fminf(fmaxf(s, 0.0F), 1.0F) * 100.0F;

    /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
    c_k = (int32_t)floorf(sb);
    if (c_k > 99) {
      c_k = 99;
    }

    /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
    /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
    /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
    e_x -= (float)e_k;
    sb -= (float)c_k;
    *egim = ((((p_ocv[e_k + 1] - p_ocv[e_k]) * e_x + p_ocv[e_k]) - ((p_r0[e_k +
                1] - p_r0[e_k]) * e_x + p_r0[e_k]) * b_r0_oran * ig) -
             (((p_ocv[c_k + 1] - p_ocv[c_k]) * sb + p_ocv[c_k]) - ((p_r0[c_k + 1]
                - p_r0[c_k]) * sb + p_r0[c_k]) * b_r0_oran * ig)) / sa;

    /* 'bms_kestirim_adim:225' egim_kapi = egim; */
    *egim_kapi = *egim;
  } else {
    float e_x;
    float g_x;
    float hb;
    float i_x;
    float sb;
    int32_t e_k;

    /* 'bms_kestirim_adim:226' else */
    /* 'bms_kestirim_adim:227' sa = min(s + single(0.01), single(1)); */
    sa = fminf(s + 0.01F, 1.0F);

    /* 'bms_kestirim_adim:228' sb = max(s - single(0.01), single(0)); */
    sb = fmaxf(s - 0.01F, 0.0F);

    /* 'bms_kestirim_adim:229' h0 = model_h(b, p, s, ig); */
    /* 'bms_kestirim_adim:238' h = tablo_oku(p.ocv, s) - tablo_oku(p.r0, s) * b.r0_oran * ig; */
    /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    e_x = fminf(fmaxf(s, 0.0F), 1.0F) * 100.0F;

    /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
    e_k = (int32_t)floorf(e_x);
    if (e_k > 99) {
      e_k = 99;
    }

    /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
    /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
    /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
    e_x -= (float)e_k;
    e_x = ((p_ocv[e_k + 1] - p_ocv[e_k]) * e_x + p_ocv[e_k]) - ((p_r0[e_k + 1] -
      p_r0[e_k]) * e_x + p_r0[e_k]) * b_r0_oran * ig;

    /* 'bms_kestirim_adim:229' ha = model_h(b, p, sa, ig); */
    /* 'bms_kestirim_adim:238' h = tablo_oku(p.ocv, s) - tablo_oku(p.r0, s) * b.r0_oran * ig; */
    /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    g_x = fmaxf(sa, 0.0F) * 100.0F;

    /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
    e_k = (int32_t)floorf(g_x);
    if (e_k > 99) {
      e_k = 99;
    }

    /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
    /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
    /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
    g_x -= (float)e_k;
    g_x = ((p_ocv[e_k + 1] - p_ocv[e_k]) * g_x + p_ocv[e_k]) - ((p_r0[e_k + 1] -
      p_r0[e_k]) * g_x + p_r0[e_k]) * b_r0_oran * ig;

    /* 'bms_kestirim_adim:229' hb = model_h(b, p, sb, ig); */
    /* 'bms_kestirim_adim:238' h = tablo_oku(p.ocv, s) - tablo_oku(p.r0, s) * b.r0_oran * ig; */
    /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    i_x = fminf(sb, 1.0F) * 100.0F;

    /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
    e_k = (int32_t)floorf(i_x);
    if (e_k > 99) {
      e_k = 99;
    }

    /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
    /* 'bms_kestirim_adim:243' x = sinirla(soc, single(0), single(1)) * single(100); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    /* 'bms_kestirim_adim:244' k = min(int32(floor(x)), int32(99)); */
    /* 'bms_kestirim_adim:245' y = tablo(k + 1) + (tablo(k + 2) - tablo(k + 1)) * (x - single(k)); */
    i_x -= (float)e_k;
    hb = ((p_ocv[e_k + 1] - p_ocv[e_k]) * i_x + p_ocv[e_k]) - ((p_r0[e_k + 1] -
      p_r0[e_k]) * i_x + p_r0[e_k]) * b_r0_oran * ig;

    /* 'bms_kestirim_adim:230' if sa > s */
    if (sa > s) {
      /* 'bms_kestirim_adim:230' , */
      /* 'bms_kestirim_adim:230' ileri = (ha - h0) / (sa - s); */
      i_x = (g_x - e_x) / (sa - s);
    } else {
      /* 'bms_kestirim_adim:230' else */
      /* 'bms_kestirim_adim:230' , */
      /* 'bms_kestirim_adim:230' ileri = single(1e9); */
      i_x = 1.0E+9F;
    }

    /* 'bms_kestirim_adim:231' if s > sb */
    if (s > sb) {
      /* 'bms_kestirim_adim:231' , */
      /* 'bms_kestirim_adim:231' geri  = (h0 - hb) / (s - sb); */
      e_x = (e_x - hb) / (s - sb);
    } else {
      /* 'bms_kestirim_adim:231' else */
      /* 'bms_kestirim_adim:231' , */
      /* 'bms_kestirim_adim:231' geri  = single(1e9); */
      e_x = 1.0E+9F;
    }

    /* 'bms_kestirim_adim:232' egim = (ha - hb) / (sa - sb); */
    *egim = (g_x - hb) / (sa - sb);

    /* 'bms_kestirim_adim:233' egim_kapi = min(ileri, geri); */
    *egim_kapi = fminf(i_x, e_x);
  }
}

/*
 * Function for MATLAB Function: '<S1>/Kestirim'
 * function [b, cikis] = bms_kestirim_adim(b, p, giris)
 */
static void bms_karta_gid_bms_kestirim_adim(sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T *b,
  const swBRova9JWG6lJUb0Sm9vQ_bms_ka_T *p, const float giris[11], float cikis
  [24])
{
  double b_soc;
  float HP1;
  float HP2;
  float K;
  float R;
  float alfa;
  float d;
  float di;
  float e_v1;
  float s0;
  float sicaklik;
  float sig_v;
  float soc_ort;
  float vort;
  float z;
  int32_t k;
  uint32_t qY;
  uint8_t bayrak;
  bool akim_yok;
  bool i_gecerli;
  bool pencere_doldu;
  bool v_gecerli;
  bool v_verilmedi;
  bool yol_acik;

  /* 'bms_kestirim_adim:7' NS = 8; */
  /* 'bms_kestirim_adim:8' akim = giris(1); */
  /* 'bms_kestirim_adim:8' v_hucre = giris(2:9); */
  /* 'bms_kestirim_adim:8' sicaklik = giris(10); */
  sicaklik = giris[9];

  /* 'bms_kestirim_adim:8' yol_acik = giris(11) > 0.5; */
  yol_acik = (giris[10] > 0.5F);

  /* 'bms_kestirim_adim:9' Ts = p.Ts; */
  /* 'bms_kestirim_adim:10' DINLENMIS = uint8(1); */
  /* 'bms_kestirim_adim:10' GERILIM_KULL = uint8(2); */
  /* 'bms_kestirim_adim:10' OLCUM_HATASI = uint8(4); */
  /* 'bms_kestirim_adim:10' KAPASITE_OLC = uint8(8); */
  /* 'bms_kestirim_adim:10' OFSET_KAL = uint8(16); */
  /* 'bms_kestirim_adim:11' bayrak = uint8(0); */
  bayrak = 0U;

  /* 'bms_kestirim_adim:12' b.zaman = b.zaman + double(Ts); */
  b->zaman += p->Ts;

  /* 'bms_kestirim_adim:15' i_gecerli = abs(akim) <= p.I_max_gecerli; */
  i_gecerli = (fabsf(giris[0]) <= p->I_max_gecerli);

  /* 'bms_kestirim_adim:16' v_gecerli = true; */
  v_gecerli = true;

  /* 'bms_kestirim_adim:16' v_verilmedi = isfinite(sicaklik); */
  v_verilmedi = (!rtIsInfF(giris[9]) && !rtIsNaNF(giris[9]));

  /* 'bms_kestirim_adim:16' vort = single(0); */
  vort = 0.0F;

  /* 'bms_kestirim_adim:17' for k = 1:NS */
  for (k = 0; k < 8; k++) {
    /* 'bms_kestirim_adim:18' if ~(v_hucre(k) >= p.V_min_gecerli && v_hucre(k) <= p.V_max_gecerli) */
    K = giris[k + 1];
    if (!(K >= p->V_min_gecerli) || !(K <= p->V_max_gecerli)) {
      /* 'bms_kestirim_adim:18' , */
      /* 'bms_kestirim_adim:18' v_gecerli = false; */
      v_gecerli = false;
    }

    /* 'bms_kestirim_adim:19' if ~isnan(v_hucre(k)) */
    if (!rtIsNaNF(K)) {
      /* 'bms_kestirim_adim:19' , */
      /* 'bms_kestirim_adim:19' v_verilmedi = false; */
      v_verilmedi = false;
    }

    /* 'bms_kestirim_adim:20' vort = vort + v_hucre(k); */
    vort += K;
  }

  /* 'bms_kestirim_adim:22' vort = vort / single(NS); */
  vort /= 8.0F;

  /* 'bms_kestirim_adim:24' if ~i_gecerli || (~v_gecerli && ~v_verilmedi) */
  if (!i_gecerli || (!v_gecerli && !v_verilmedi)) {
    /* 'bms_kestirim_adim:24' , */
    /* 'bms_kestirim_adim:24' bayrak = bitor(bayrak, OLCUM_HATASI); */
    bayrak = 4U;
  }

  /* 'bms_kestirim_adim:27' b.Pb = b.Pb + p.q_ofset; */
  b->Pb += p->q_ofset;

  /* 'bms_kestirim_adim:28' if yol_acik && i_gecerli */
  if (yol_acik && i_gecerli) {
    /* 'bms_kestirim_adim:29' K = b.Pb / (b.Pb + p.sigma_i * p.sigma_i); */
    K = b->Pb / (p->sigma_i * p->sigma_i + b->Pb);

    /* 'bms_kestirim_adim:30' b.ofset = b.ofset + K * (akim - b.ofset); */
    b->ofset += (giris[0] - b->ofset) * K;

    /* 'bms_kestirim_adim:31' b.Pb = (single(1) - K) * b.Pb; */
    b->Pb *= 1.0F - K;

    /* 'bms_kestirim_adim:32' bayrak = bitor(bayrak, OFSET_KAL); */
    bayrak = (uint8_t)(bayrak | 16);

    /* 'bms_kestirim_adim:33' if b.kal_n < p.n_kal */
    if (b->kal_n < p->n_kal) {
      /* 'bms_kestirim_adim:33' , */
      /* 'bms_kestirim_adim:33' b.kal_n = b.kal_n + uint32(1); */
      qY = b->kal_n + /*MW:OvSatOk*/ 1U;
      if (b->kal_n + 1U < b->kal_n) {
        qY = UINT32_MAX;
      }

      b->kal_n = qY;
    }
  }

  /* 'bms_kestirim_adim:35' if yol_acik */
  if (yol_acik) {
    /* 'bms_kestirim_adim:36' ig = single(0); */
    K = 0.0F;
  } else if (i_gecerli) {
    /* 'bms_kestirim_adim:37' elseif i_gecerli */
    /* 'bms_kestirim_adim:38' ig = akim - b.ofset; */
    K = giris[0] - b->ofset;
  } else {
    /* 'bms_kestirim_adim:39' else */
    /* 'bms_kestirim_adim:40' ig = b.i_onceki; */
    K = b->i_onceki;
  }

  /* 'bms_kestirim_adim:44' soc_ort = single(0); */
  soc_ort = 0.0F;

  /* 'bms_kestirim_adim:45' for k = 1:NS */
  for (k = 0; k < 8; k++) {
    /* 'bms_kestirim_adim:45' , */
    /* 'bms_kestirim_adim:45' soc_ort = soc_ort + single(b.soc(k)); */
    soc_ort += (float)b->soc[k];
  }

  /* 'bms_kestirim_adim:46' soc_ort = soc_ort / single(NS); */
  /* 'bms_kestirim_adim:47' if b.onceki_var && v_gecerli && i_gecerli */
  if (b->onceki_var && v_gecerli && i_gecerli) {
    /* 'bms_kestirim_adim:48' di = ig - b.i_onceki; */
    di = K - b->i_onceki;

    /* 'bms_kestirim_adim:49' if abs(di) > p.I_adim */
    if (fabsf(di) > p->I_adim) {
      /* 'bms_kestirim_adim:50' oran = (-(vort - b.vort_onceki) / di) / tablo_oku(p.r0, soc_ort); */
      soc_ort = -(vort - b->vort_onceki) / di / bms_karta_giden_tablo_oku(p->r0,
        soc_ort / 8.0F);

      /* 'bms_kestirim_adim:51' if oran > single(0.3) && oran < single(5) */
      if ((soc_ort > 0.3F) && (soc_ort < 5.0F)) {
        /* 'bms_kestirim_adim:52' b.r0_oran = b.r0_oran + p.r0_kazanc * (oran - b.r0_oran); */
        b->r0_oran += (soc_ort - b->r0_oran) * p->r0_kazanc;
      }

      /* 'bms_kestirim_adim:54' b.t_adim = single(0); */
      b->t_adim = 0.0F;
    } else if (b->t_adim < 10000.0F) {
      /* 'bms_kestirim_adim:55' elseif b.t_adim < single(1e4) */
      /* 'bms_kestirim_adim:56' b.t_adim = b.t_adim + Ts; */
      b->t_adim += p->Ts;
    }
  }

  /* 'bms_kestirim_adim:59' adim_bekle = b.t_adim < single(1.5) * Ts; */
  i_gecerli = (b->t_adim < 1.5F * p->Ts);

  /* 'bms_kestirim_adim:62' akim_yok = abs(ig) < p.I_dinlenme; */
  soc_ort = fabsf(K);
  akim_yok = (soc_ort < p->I_dinlenme);

  /* 'bms_kestirim_adim:63' if akim_yok && v_gecerli */
  v_verilmedi = (akim_yok && v_gecerli);
  if (v_verilmedi) {
    /* 'bms_kestirim_adim:64' if b.t_dinlenme <= 0 || ~b.onceki_var */
    if ((b->t_dinlenme <= 0.0F) || !b->onceki_var) {
      /* 'bms_kestirim_adim:65' b.n_filtre  = single(0); */
      b->n_filtre = 0.0F;

      /* 'bms_kestirim_adim:66' b.t_pencere = -p.tau_vf; */
      b->t_pencere = -p->tau_vf;

      /* 'bms_kestirim_adim:67' b.kararli   = false; */
      b->kararli = false;
    }

    /* 'bms_kestirim_adim:69' b.n_filtre = b.n_filtre + single(1); */
    b->n_filtre++;

    /* 'bms_kestirim_adim:70' alfa = single(1) / b.n_filtre; */
    alfa = 1.0F / b->n_filtre;

    /* 'bms_kestirim_adim:71' if alfa < Ts / p.tau_vf */
    di = p->Ts / p->tau_vf;
    if (alfa < di) {
      /* 'bms_kestirim_adim:72' alfa = Ts / p.tau_vf; */
      alfa = di;

      /* 'bms_kestirim_adim:73' b.n_filtre = b.n_filtre - single(1); */
      b->n_filtre--;
    }

    /* 'bms_kestirim_adim:75' once_negatif = b.t_pencere < 0; */
    akim_yok = (b->t_pencere < 0.0F);

    /* 'bms_kestirim_adim:76' b.t_pencere = b.t_pencere + Ts; */
    b->t_pencere += p->Ts;

    /* 'bms_kestirim_adim:77' ilk_ref = once_negatif && b.t_pencere >= 0; */
    akim_yok = (akim_yok && (b->t_pencere >= 0.0F));

    /* 'bms_kestirim_adim:78' pencere_doldu = b.t_pencere >= p.t_pencere; */
    pencere_doldu = (b->t_pencere >= p->t_pencere);

    /* 'bms_kestirim_adim:79' en_buyuk = single(0); */
    di = 0.0F;

    /* 'bms_kestirim_adim:80' for k = 1:NS */
    for (k = 0; k < 8; k++) {
      /* 'bms_kestirim_adim:81' ocv_olc = v_hucre(k) + tablo_oku(p.r0, single(b.soc(k))) * b.r0_oran * ig; */
      /* 'bms_kestirim_adim:82' b.ocv_f(k) = b.ocv_f(k) + alfa * (ocv_olc - b.ocv_f(k)); */
      d = b->ocv_f[k];
      d += ((bms_karta_giden_tablo_oku(p->r0, (float)b->soc[k]) * b->r0_oran * K
             + giris[k + 1]) - d) * alfa;
      b->ocv_f[k] = d;

      /* 'bms_kestirim_adim:83' if pencere_doldu */
      if (pencere_doldu) {
        /* 'bms_kestirim_adim:85' d   = b.ocv_f(k) - b.ocv_ref(k); */
        s0 = b->ocv_ref[k];
        d -= s0;

        /* 'bms_kestirim_adim:86' s0  = ocv_ters(b.ocv_mono, b.ocv_ref(k)); */
        s0 = bms_karta_giden_ocv_ters(b->ocv_mono, s0);

        /* 'bms_kestirim_adim:87' dS  = single(b.Ah - b.Ah_pencere) / b.Q(k); */
        /* 'bms_kestirim_adim:88' bek = tablo_oku(b.ocv_mono, s0 - dS) - tablo_oku(b.ocv_mono, s0); */
        s0 = bms_karta_giden_tablo_oku(b->ocv_mono, s0 - (float)(b->Ah -
          b->Ah_pencere) / b->Q[k]) - bms_karta_giden_tablo_oku(b->ocv_mono, s0);

        /* 'bms_kestirim_adim:89' d   = abs(d - sinirla(d, min(bek, single(0)), max(bek, single(0)))); */
        /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
        d = fabsf(d - fminf(fmaxf(d, fminf(s0, 0.0F)), fmaxf(s0, 0.0F)));

        /* 'bms_kestirim_adim:90' if d > en_buyuk */
        if (d > di) {
          /* 'bms_kestirim_adim:90' , */
          /* 'bms_kestirim_adim:90' en_buyuk = d; */
          di = d;
        }
      }

      /* 'bms_kestirim_adim:92' if ilk_ref || pencere_doldu */
      if (akim_yok || pencere_doldu) {
        /* 'bms_kestirim_adim:92' , */
        /* 'bms_kestirim_adim:92' b.ocv_ref(k) = b.ocv_f(k); */
        b->ocv_ref[k] = b->ocv_f[k];
      }
    }

    /* 'bms_kestirim_adim:94' if ilk_ref || pencere_doldu */
    if (akim_yok || pencere_doldu) {
      /* 'bms_kestirim_adim:94' , */
      /* 'bms_kestirim_adim:94' b.Ah_pencere = b.Ah; */
      b->Ah_pencere = b->Ah;
    }

    /* 'bms_kestirim_adim:95' if b.t_dinlenme < single(1e4) */
    if (b->t_dinlenme < 10000.0F) {
      /* 'bms_kestirim_adim:95' , */
      /* 'bms_kestirim_adim:95' b.t_dinlenme = b.t_dinlenme + Ts; */
      b->t_dinlenme += p->Ts;
    }

    /* 'bms_kestirim_adim:96' if pencere_doldu */
    if (pencere_doldu) {
      /* 'bms_kestirim_adim:97' if en_buyuk < p.dV_kararli */
      if (di < p->dV_kararli) {
        /* 'bms_kestirim_adim:97' , */
        /* 'bms_kestirim_adim:97' b.kararli = true; */
        b->kararli = true;
      }

      /* 'bms_kestirim_adim:98' b.t_pencere = single(0); */
      b->t_pencere = 0.0F;
    }
  } else if (!akim_yok) {
    /* 'bms_kestirim_adim:100' elseif ~akim_yok */
    /* 'bms_kestirim_adim:101' if b.t_dinlenme > 0 */
    if (b->t_dinlenme > 0.0F) {
      /* 'bms_kestirim_adim:102' [b, islendi] = bms_kapasite_isle(b, p); */
      akim_yok = bms_karta_gid_bms_kapasite_isle(b, p->sig_ofset,
        p->kurtarma_orani, p->sigma_ocv, p->esik_soh, p->dS_min, p->soh_surec,
        p->hiz_esik);

      /* 'bms_kestirim_adim:103' if islendi */
      if (akim_yok) {
        /* 'bms_kestirim_adim:103' , */
        /* 'bms_kestirim_adim:103' bayrak = bitor(bayrak, KAPASITE_OLC); */
        bayrak = (uint8_t)(bayrak | 8);
      }
    }

    /* 'bms_kestirim_adim:105' b.t_dinlenme = single(0); */
    b->t_dinlenme = 0.0F;

    /* 'bms_kestirim_adim:106' b.kararli = false; */
    b->kararli = false;
  }

  /* 'bms_kestirim_adim:108' dinlenmis = akim_yok && v_gecerli && b.kararli && b.t_dinlenme >= p.t_dinlenme_min; */
  v_verilmedi = (v_verilmedi && b->kararli && (b->t_dinlenme >=
    p->t_dinlenme_min));

  /* 'bms_kestirim_adim:109' if dinlenmis */
  if (v_verilmedi) {
    /* 'bms_kestirim_adim:109' , */
    /* 'bms_kestirim_adim:109' bayrak = bitor(bayrak, DINLENMIS); */
    bayrak |= 1;
  }

  /* 'bms_kestirim_adim:112' b.Ah     = b.Ah     + double(ig) * double(Ts) / 3600; */
  b->Ah += (double)K * p->Ts / 3600.0;

  /* 'bms_kestirim_adim:113' b.Ah_top = b.Ah_top + abs(double(ig)) * double(Ts) / 3600; */
  b->Ah_top += fabs(K) * p->Ts / 3600.0;

  /* 'bms_kestirim_adim:114' for k = 1:NS */
  /* 'bms_kestirim_adim:119' for k = 1:NS */
  for (k = 0; k < 8; k++) {
    /* 'bms_kestirim_adim:115' b.Q(k) = max(b.Q_olc(k) - b.hiz * single(b.Ah_top - b.Ah_top_olc(k)), single(0.3) * p.Qnom); */
    di = fmaxf(b->Q_olc[k] - (float)(b->Ah_top - b->Ah_top_olc[k]) * b->hiz,
               0.3F * p->Qnom);
    b->Q[k] = di;

    /* 'bms_kestirim_adim:121' adim = Ts / (single(3600) * b.Q(k)); */
    di = p->Ts / (3600.0F * di);

    /* 'bms_kestirim_adim:122' b.soc(k) = b.soc(k) - double(adim) * double(ig); */
    b->soc[k] -= (double)di * K;

    /* 'bms_kestirim_adim:123' b.v1(k)  = b.a * b.v1(k) + p.R1 * (single(1) - b.a) * ig; */
    b->v1[k] = (1.0F - b->a) * p->R1 * K + b->a * b->v1[k];

    /* 'bms_kestirim_adim:124' b.P12(k) = b.a * b.P12(k); */
    b->P12[k] *= b->a;

    /* 'bms_kestirim_adim:125' b.P22(k) = b.a * b.a * b.P22(k) + p.q_v1; */
    b->P22[k] = b->a * b->a * b->P22[k] + p->q_v1;

    /* 'bms_kestirim_adim:126' if ~yol_acik */
    if (!yol_acik) {
      /* 'bms_kestirim_adim:128' sig = sqrt(b.P11(k)) + adim * (p.sig_ofset + sqrt(b.Pb) + abs(ig) * (p.kazanc_bel + sqrt(b.PQ(k)) / b.Q(k))); */
      di = ((sqrtf(b->PQ[k]) / b->Q[k] + p->kazanc_bel) * soc_ort +
            (p->sig_ofset + sqrtf(b->Pb))) * di + sqrtf(b->P11[k]);

      /* 'bms_kestirim_adim:129' if sig > single(0.5) */
      if (di > 0.5F) {
        /* 'bms_kestirim_adim:129' , */
        /* 'bms_kestirim_adim:129' b.P11(k) = single(0.25); */
        b->P11[k] = 0.25F;
      } else {
        /* 'bms_kestirim_adim:129' else */
        /* 'bms_kestirim_adim:129' , */
        /* 'bms_kestirim_adim:129' b.P11(k) = sig * sig; */
        b->P11[k] = di * di;
      }
    }

    /* 'bms_kestirim_adim:131' s   = sinirla(single(b.soc(k)), single(0), single(1)); */
    /* 'bms_kestirim_adim:261' y = min(max(x, alt), ust); */
    di = fminf(fmaxf((float)b->soc[k], 0.0F), 1.0F);

    /* 'bms_kestirim_adim:132' r0k = tablo_oku(p.r0, s) * b.r0_oran; */
    alfa = bms_karta_giden_tablo_oku(p->r0, di) * b->r0_oran;

    /* 'bms_kestirim_adim:134' if dinlenmis */
    if (v_verilmedi) {
      /* 'bms_kestirim_adim:136' z = b.ocv_f(k); */
      /* 'bms_kestirim_adim:137' sig_v = max(single(0.5) * (ocv_ters(b.ocv_mono, z + p.sigma_ocv) - ocv_ters(b.ocv_mono, z - p.sigma_ocv)), single(0.001)); */
      sig_v = fmaxf((bms_karta_giden_ocv_ters(b->ocv_mono, b->ocv_f[k] +
        p->sigma_ocv) - bms_karta_giden_ocv_ters(b->ocv_mono, b->ocv_f[k] -
        p->sigma_ocv)) * 0.5F, 0.001F);

      /* 'bms_kestirim_adim:138' soc_v = ocv_ters(b.ocv_mono, z); */
      HP1 = bms_karta_giden_ocv_ters(b->ocv_mono, b->ocv_f[k]);

      /* 'bms_kestirim_adim:139' R = sig_v * sig_v; */
      R = sig_v * sig_v;

      /* 'bms_kestirim_adim:141' if sig_v <= p.sigma_ocv / p.esik_dinlenme || b.P11(k) > p.kurtarma_orani * p.kurtarma_orani * sig_v * sig_v */
      if ((sig_v <= p->sigma_ocv / p->esik_dinlenme) || (b->P11[k] >
           p->kurtarma_orani * p->kurtarma_orani * sig_v * sig_v)) {
        /* 'bms_kestirim_adim:142' S  = b.P11(k) + R; */
        d = b->P11[k];
        e_v1 = d + R;

        /* 'bms_kestirim_adim:143' K1 = b.P11(k) / S; */
        s0 = d / e_v1;

        /* 'bms_kestirim_adim:144' K2 = b.P12(k) / S; */
        alfa = b->P12[k];
        e_v1 = alfa / e_v1;

        /* 'bms_kestirim_adim:145' e  = soc_v - s; */
        di = HP1 - di;

        /* 'bms_kestirim_adim:146' b.soc(k) = b.soc(k) + double(K1 * e); */
        b->soc[k] += s0 * di;

        /* 'bms_kestirim_adim:147' b.v1(k)  = b.v1(k) + K2 * e; */
        b->v1[k] += e_v1 * di;

        /* 'bms_kestirim_adim:148' b.P22(k) = max(b.P22(k) - K2 * b.P12(k), single(1e-9)); */
        b->P22[k] = fmaxf(b->P22[k] - e_v1 * alfa, 1.0E-9F);

        /* 'bms_kestirim_adim:149' b.P12(k) = b.P12(k) - K1 * b.P12(k); */
        b->P12[k] = alfa - s0 * alfa;

        /* 'bms_kestirim_adim:150' b.P11(k) = max(b.P11(k) - K1 * b.P11(k), R); */
        b->P11[k] = fmaxf(d - s0 * d, R);

        /* 'bms_kestirim_adim:151' bayrak = bitor(bayrak, GERILIM_KULL); */
        bayrak = (uint8_t)(bayrak | 2);
      }

      /* 'bms_kestirim_adim:153' if sicaklik >= p.T_kap_min */
      if (sicaklik >= p->T_kap_min) {
        /* 'bms_kestirim_adim:154' b.aday_var(k) = true; */
        b->aday_var[k] = true;

        /* 'bms_kestirim_adim:155' b.aday_soc(k) = soc_v; */
        b->aday_soc[k] = HP1;

        /* 'bms_kestirim_adim:156' b.aday_sig(k) = sig_v; */
        b->aday_sig[k] = sig_v;

        /* 'bms_kestirim_adim:157' if sicaklik > p.T_kap_max */
        if (sicaklik > p->T_kap_max) {
          /* 'bms_kestirim_adim:157' , */
          /* 'bms_kestirim_adim:157' b.aday_sig(k) = sig_v + p.kap_sicak_bel; */
          b->aday_sig[k] = sig_v + p->kap_sicak_bel;
        }

        /* 'bms_kestirim_adim:158' b.aday_Ah(k)    = b.Ah; */
        b->aday_Ah[k] = b->Ah;

        /* 'bms_kestirim_adim:159' b.aday_zaman(k) = b.zaman; */
        b->aday_zaman[k] = b->zaman;
      }
    } else {
      /* 'bms_kestirim_adim:161' else */
      /* 'bms_kestirim_adim:163' e_r0 = p.r0_bel * r0k * ig; */
      s0 = p->r0_bel * alfa * K;

      /* 'bms_kestirim_adim:164' e_v1 = p.v1_bel * b.v1(k); */
      d = b->v1[k];
      e_v1 = p->v1_bel * d;

      /* 'bms_kestirim_adim:165' R = p.Rn + b.n_kor * (e_r0 * e_r0 + e_v1 * e_v1); */
      /* 'bms_kestirim_adim:166' z = v_hucre(k) + b.v1(k) + r0k * ig; */
      z = (giris[k + 1] + d) + alfa * K;

      /* 'bms_kestirim_adim:167' soc_v = ocv_ters(b.ocv_mono, z); */
      /* 'bms_kestirim_adim:168' [egim, egim_kapi] = egim_bul(b, p, s, soc_v, ig); */
      bms_karta_giden_egim_bul(b->r0_oran, p->ocv, p->r0, di,
        bms_karta_giden_ocv_ters(b->ocv_mono, z), K, &sig_v, &alfa);

      /* 'bms_kestirim_adim:169' if v_gecerli && egim_kapi >= p.esik_yuk && egim >= p.esik_yuk && ~adim_bekle */
      if (v_gecerli && (alfa >= p->esik_yuk) && (sig_v >= p->esik_yuk) &&
          !i_gecerli) {
        /* 'bms_kestirim_adim:170' HP1 = egim * b.P11(k) - b.P12(k); */
        alfa = b->P12[k];
        d = b->P11[k];
        HP1 = sig_v * d - alfa;

        /* 'bms_kestirim_adim:171' HP2 = egim * b.P12(k) - b.P22(k); */
        R = b->P22[k];
        HP2 = sig_v * alfa - R;

        /* 'bms_kestirim_adim:172' S   = egim * HP1 - HP2 + R; */
        e_v1 = ((s0 * s0 + e_v1 * e_v1) * b->n_kor + p->Rn) + (sig_v * HP1 - HP2);

        /* 'bms_kestirim_adim:173' K1  = HP1 / S; */
        s0 = HP1 / e_v1;

        /* 'bms_kestirim_adim:174' K2  = HP2 / S; */
        e_v1 = HP2 / e_v1;

        /* 'bms_kestirim_adim:175' taban = (p.sigma_ocv / egim) * (p.sigma_ocv / egim); */
        /* 'bms_kestirim_adim:176' e = z - tablo_oku(p.ocv, s); */
        di = z - bms_karta_giden_tablo_oku(p->ocv, di);

        /* 'bms_kestirim_adim:177' b.soc(k) = b.soc(k) + double(K1 * e); */
        b->soc[k] += s0 * di;

        /* 'bms_kestirim_adim:178' b.v1(k)  = b.v1(k) + K2 * e; */
        b->v1[k] += e_v1 * di;

        /* 'bms_kestirim_adim:179' b.P11(k) = max(b.P11(k) - K1 * HP1, taban); */
        di = p->sigma_ocv / sig_v;
        b->P11[k] = fmaxf(d - s0 * HP1, di * di);

        /* 'bms_kestirim_adim:180' b.P12(k) = b.P12(k) - K1 * HP2; */
        b->P12[k] = alfa - s0 * HP2;

        /* 'bms_kestirim_adim:181' b.P22(k) = max(b.P22(k) - K2 * HP2, single(1e-9)); */
        b->P22[k] = fmaxf(R - e_v1 * HP2, 1.0E-9F);

        /* 'bms_kestirim_adim:182' bayrak = bitor(bayrak, GERILIM_KULL); */
        bayrak = (uint8_t)(bayrak | 2);
      }
    }

    /* 'bms_kestirim_adim:185' b.soc(k) = min(max(b.soc(k), 0), 1); */
    b->soc[k] = fmin(fmax(b->soc[k], 0.0), 1.0);
  }

  /* 'bms_kestirim_adim:189' cikis = zeros(1, 24, 'single'); */
  memset(&cikis[0], 0, 24U * sizeof(float));

  /* 'bms_kestirim_adim:190' soc_top = single(0); */
  sicaklik = 0.0F;

  /* 'bms_kestirim_adim:190' Q_top = single(0); */
  soc_ort = 0.0F;

  /* 'bms_kestirim_adim:190' P_top = single(0); */
  alfa = 0.0F;

  /* 'bms_kestirim_adim:190' kalan = single(1e9); */
  d = 1.0E+9F;

  /* 'bms_kestirim_adim:191' for k = 1:NS */
  for (k = 0; k < 8; k++) {
    /* 'bms_kestirim_adim:192' s = single(b.soc(k)); */
    /* 'bms_kestirim_adim:193' cikis(1 + k)  = s; */
    b_soc = b->soc[k];
    cikis[k + 1] = (float)b_soc;

    /* 'bms_kestirim_adim:194' cikis(10 + k) = b.Q(k); */
    di = b->Q[k];
    cikis[k + 10] = di;

    /* 'bms_kestirim_adim:195' soc_top = soc_top + s; */
    sicaklik += (float)b_soc;

    /* 'bms_kestirim_adim:195' Q_top = Q_top + b.Q(k); */
    soc_ort += di;

    /* 'bms_kestirim_adim:195' P_top = P_top + b.P11(k); */
    alfa += b->P11[k];

    /* 'bms_kestirim_adim:196' kalan = min(kalan, s * b.Q(k)); */
    d = fminf(d, (float)b_soc * di);
  }

  /* 'bms_kestirim_adim:198' hedef = Q_top / (single(NS) * p.Qnom); */
  di = soc_ort / (8.0F * p->Qnom);

  /* 'bms_kestirim_adim:199' if hedef < b.soh_goster */
  if (di < b->soh_goster) {
    /* 'bms_kestirim_adim:200' b.soh_goster = b.soh_goster + (Ts / p.tau_soh) * (hedef - b.soh_goster); */
    b->soh_goster += p->Ts / p->tau_soh * (di - b->soh_goster);
  }

  /* 'bms_kestirim_adim:202' if b.hiz > single(1e-9) */
  if (b->hiz > 1.0E-9F) {
    /* 'bms_kestirim_adim:203' kalan_kap = Q_top / single(NS) - p.soh_omur_sonu * p.Qnom; */
    /* 'bms_kestirim_adim:204' kalan_cevrim = max(kalan_kap, single(0)) / b.hiz / (single(2) * p.Qnom); */
    cikis[21] = fmaxf(soc_ort / 8.0F - p->soh_omur_sonu * p->Qnom, 0.0F) /
      b->hiz / (2.0F * p->Qnom);
  } else {
    /* 'bms_kestirim_adim:205' else */
    /* 'bms_kestirim_adim:206' kalan_cevrim = single(1e6); */
    cikis[21] = 1.0E+6F;
  }

  /* 'bms_kestirim_adim:208' cikis(1)  = soc_top / single(NS); */
  cikis[0] = sicaklik / 8.0F;

  /* 'bms_kestirim_adim:209' cikis(10) = b.soh_goster; */
  cikis[9] = b->soh_goster;

  /* 'bms_kestirim_adim:210' cikis(19) = b.ofset; */
  cikis[18] = b->ofset;

  /* 'bms_kestirim_adim:211' cikis(20) = b.r0_oran; */
  cikis[19] = b->r0_oran;

  /* 'bms_kestirim_adim:212' cikis(21) = kalan; */
  cikis[20] = d;

  /* 'bms_kestirim_adim:213' cikis(22) = kalan_cevrim; */
  /* 'bms_kestirim_adim:214' cikis(23) = sqrt(P_top / single(NS)); */
  cikis[22] = sqrtf(alfa / 8.0F);

  /* 'bms_kestirim_adim:215' cikis(24) = single(bayrak); */
  cikis[23] = bayrak;

  /* 'bms_kestirim_adim:217' b.i_onceki = ig; */
  b->i_onceki = K;

  /* 'bms_kestirim_adim:217' b.vort_onceki = vort; */
  b->vort_onceki = vort;

  /* 'bms_kestirim_adim:217' b.onceki_var = true; */
  b->onceki_var = true;
}

float rt_roundf_snf(float u)
{
  float y;
  if (fabsf(u) < 8.388608E+6F) {
    if (u >= 0.5F) {
      y = floorf(u + 0.5F);
    } else if (u > -0.5F) {
      y = u * 0.0F;
    } else {
      y = ceilf(u - 0.5F);
    }
  } else {
    y = u;
  }

  return y;
}

/*
 * Function for MATLAB Function: '<S1>/Kestirim'
 * function [b, islendi] = bms_kapasite_isle(b, p)
 */
static void bms_karta_g_bms_kapasite_isle_n(sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T *b,
  float p_sig_ofset, float p_kurtarma_orani, float p_sigma_ocv, float p_esik_soh,
  float p_dS_min, float p_soh_surec, float p_hiz_esik)
{
  double n_guclu_olcum;
  float sig_guclu;
  int32_t k;

  /* 'bms_kapasite_isle:4' NS = 8; */
  /* 'bms_kapasite_isle:5' sig_guclu = p.sigma_ocv / p.esik_soh; */
  sig_guclu = p_sigma_ocv / p_esik_soh;

  /* 'bms_kapasite_isle:6' islendi = false; */
  /* 'bms_kapasite_isle:6' n_guclu_olcum = 0; */
  n_guclu_olcum = 0.0;

  /* 'bms_kapasite_isle:7' for k = 1:NS */
  for (k = 0; k < 8; k++) {
    /* 'bms_kapasite_isle:8' if ~b.aday_var(k) */
    if (b->aday_var[k]) {
      float K;
      float RQ;
      float dS;
      bool aday_guclu;
      bool guard1;

      /* 'bms_kapasite_isle:9' aday_guclu = b.aday_sig(k) <= sig_guclu; */
      RQ = b->aday_sig[k];
      aday_guclu = (RQ <= sig_guclu);

      /* 'bms_kapasite_isle:10' dS = abs(b.aday_soc(k) - b.ref_soc(k)); */
      dS = fabsf(b->aday_soc[k] - b->ref_soc[k]);

      /* 'bms_kapasite_isle:11' if b.ref_var(k) && dS > p.dS_min */
      if (b->ref_var[k] && (dS > p_dS_min)) {
        float Qy;
        float sAh;

        /* 'bms_kapasite_isle:12' Qy  = single(abs(b.aday_Ah(k) - b.ref_Ah(k))) / dS; */
        Qy = (float)fabs(b->aday_Ah[k] - b->ref_Ah[k]) / dS;

        /* 'bms_kapasite_isle:13' sAh = (p.sig_ofset + sqrt(b.Pb)) * single((b.aday_zaman(k) - b.ref_zaman(k)) / 3600); */
        sAh = (float)((b->aday_zaman[k] - b->ref_zaman[k]) / 3600.0) *
          (p_sig_ofset + sqrtf(b->Pb));

        /* 'bms_kapasite_isle:14' RQ  = (Qy * Qy * (b.aday_sig(k) * b.aday_sig(k) + b.ref_sig(k) * b.ref_sig(k)) + sAh * sAh) / (dS * dS); */
        K = b->ref_sig[k];
        RQ = ((RQ * RQ + K * K) * (Qy * Qy) + sAh * sAh) / (dS * dS);

        /* 'bms_kapasite_isle:15' fark = Qy - b.Q(k); */
        dS = b->Q[k];
        Qy -= dS;

        /* 'bms_kapasite_isle:16' if aday_guclu && b.ref_sig(k) <= sig_guclu */
        if (aday_guclu && (K <= sig_guclu)) {
          /* 'bms_kapasite_isle:17' PQ = b.PQ(k) + p.soh_surec * p.soh_surec; */
          sAh = p_soh_surec * p_soh_surec + b->PQ[k];

          /* 'bms_kapasite_isle:18' if fark * fark <= single(9) * (PQ + RQ) */
          K = sAh + RQ;
          if (Qy * Qy <= K * 9.0F) {
            /* 'bms_kapasite_isle:19' K = PQ / (PQ + RQ); */
            K = sAh / K;

            /* 'bms_kapasite_isle:20' b.Q(k)  = b.Q(k) + K * fark; */
            dS += K * Qy;
            b->Q[k] = dS;

            /* 'bms_kapasite_isle:21' b.PQ(k) = (single(1) - K) * PQ; */
            b->PQ[k] = (1.0F - K) * sAh;

            /* 'bms_kapasite_isle:22' b.Q_olc(k) = b.Q(k); */
            b->Q_olc[k] = dS;

            /* 'bms_kapasite_isle:22' b.Ah_top_olc(k) = b.Ah_top; */
            b->Ah_top_olc[k] = b->Ah_top;

            /* 'bms_kapasite_isle:23' islendi = true; */
            /* 'bms_kapasite_isle:24' if RQ < p.hiz_esik * p.hiz_esik */
            if (RQ < p_hiz_esik * p_hiz_esik) {
              /* 'bms_kapasite_isle:24' , */
              /* 'bms_kapasite_isle:24' n_guclu_olcum = n_guclu_olcum + 1; */
              n_guclu_olcum++;
            }
          } else {
            /* 'bms_kapasite_isle:25' else */
            /* 'bms_kapasite_isle:26' b.PQ(k) = PQ; */
            b->PQ[k] = sAh;
          }
        } else {
          sAh = b->PQ[k];
          if (sAh > p_kurtarma_orani * p_kurtarma_orani * RQ) {
            /* 'bms_kapasite_isle:28' elseif b.PQ(k) > p.kurtarma_orani * p.kurtarma_orani * RQ */
            /* 'bms_kapasite_isle:29' K = b.PQ(k) / (b.PQ(k) + RQ); */
            K = sAh / (sAh + RQ);

            /* 'bms_kapasite_isle:30' b.Q(k)  = b.Q(k) + K * fark; */
            dS += K * Qy;
            b->Q[k] = dS;

            /* 'bms_kapasite_isle:31' b.PQ(k) = max((single(1) - K) * b.PQ(k), RQ); */
            b->PQ[k] = fmaxf((1.0F - K) * sAh, RQ);

            /* 'bms_kapasite_isle:32' b.Q_olc(k) = b.Q(k); */
            b->Q_olc[k] = dS;

            /* 'bms_kapasite_isle:32' b.Ah_top_olc(k) = b.Ah_top; */
            b->Ah_top_olc[k] = b->Ah_top;

            /* 'bms_kapasite_isle:33' islendi = true; */
          }
        }
      }

      /* 'bms_kapasite_isle:37' if aday_guclu || ~b.ref_var(k) || (b.ref_sig(k) > sig_guclu && b.aday_sig(k) <= b.ref_sig(k)) */
      guard1 = false;
      if (aday_guclu || !b->ref_var[k]) {
        guard1 = true;
      } else {
        K = b->ref_sig[k];
        if ((K > sig_guclu) && (b->aday_sig[k] <= K)) {
          guard1 = true;
        }
      }

      if (guard1) {
        /* 'bms_kapasite_isle:38' b.ref_var(k) = true; */
        b->ref_var[k] = true;

        /* 'bms_kapasite_isle:38' b.ref_soc(k)   = b.aday_soc(k); */
        b->ref_soc[k] = b->aday_soc[k];

        /* 'bms_kapasite_isle:38' b.ref_sig(k) = b.aday_sig(k); */
        b->ref_sig[k] = b->aday_sig[k];

        /* 'bms_kapasite_isle:39' b.ref_Ah(k)  = b.aday_Ah(k); */
        b->ref_Ah[k] = b->aday_Ah[k];

        /* 'bms_kapasite_isle:39' b.ref_zaman(k) = b.aday_zaman(k); */
        b->ref_zaman[k] = b->aday_zaman[k];
      }

      /* 'bms_kapasite_isle:41' b.aday_var(k) = false; */
      b->aday_var[k] = false;
    } else {
      /* 'bms_kapasite_isle:8' , */
    }
  }

  /* 'bms_kapasite_isle:43' if n_guclu_olcum == NS */
  if (n_guclu_olcum == 8.0) {
    uint32_t qY;

    /* 'bms_kapasite_isle:44' Qort = single(0); */
    sig_guclu = 0.0F;

    /* 'bms_kapasite_isle:45' for k = 1:NS */
    for (k = 0; k < 8; k++) {
      /* 'bms_kapasite_isle:45' , */
      /* 'bms_kapasite_isle:45' Qort = Qort + b.Q(k); */
      sig_guclu += b->Q[k];
    }

    /* 'bms_kapasite_isle:46' Qort = Qort / single(NS); */
    sig_guclu /= 8.0F;

    /* 'bms_kapasite_isle:47' if b.n_guclu >= 1 && b.Ah_top > b.Ah_top_guclu + 1 */
    if ((b->n_guclu >= 1U) && (b->Ah_top > b->Ah_top_guclu + 1.0)) {
      /* 'bms_kapasite_isle:48' hiz_yeni = max((b.Q_guclu - Qort) / single(b.Ah_top - b.Ah_top_guclu), single(0)); */
      /* 'bms_kapasite_isle:49' b.hiz = single(0.5) * b.hiz + single(0.5) * hiz_yeni; */
      b->hiz = fmaxf((b->Q_guclu - sig_guclu) / (float)(b->Ah_top -
        b->Ah_top_guclu), 0.0F) * 0.5F + 0.5F * b->hiz;
    }

    /* 'bms_kapasite_isle:51' b.n_guclu = b.n_guclu + uint32(1); */
    qY = b->n_guclu + /*MW:OvSatOk*/ 1U;
    if (b->n_guclu + 1U < b->n_guclu) {
      qY = UINT32_MAX;
    }

    b->n_guclu = qY;

    /* 'bms_kapasite_isle:52' b.Q_guclu = Qort; */
    b->Q_guclu = sig_guclu;

    /* 'bms_kapasite_isle:52' b.Ah_top_guclu = b.Ah_top; */
    b->Ah_top_guclu = b->Ah_top;
  }
}

/* Output and update for atomic system: '<Root>/BMS Kestirimi' */
void bms_kestirim(void)
{
  double ma;
  float g[11];
  float giris[11];
  float Q0[8];
  float x[4];
  float p_ocv;
  int32_t i;
  uint32_t e_y[16];
  uint32_t b_y[8];
  uint32_t c_y[4];
  uint32_t d_y[2];
  uint32_t kal_onceki;
  uint32_t qY;
  uint8_t tmp;
  bool ok;
  bool yol_acik;

  /* MATLAB Function: '<S1>/Kestirim' incorporates:
   *  Inport: '<Root>/akim'
   *  Inport: '<Root>/eski_kayit'
   *  Inport: '<Root>/hucre_gerilimi'
   *  Inport: '<Root>/kapanis'
   *  Inport: '<Root>/mosfet_kapali'
   *  Inport: '<Root>/sicaklik'
   */
  /* :  if isempty(b) */
  if (!bms_karta_giden_DW.b_not_empty) {
    /* :  p = bms_parametreler(); */
    bms_karta_giden_DW.p.Qnom = 2.5F;
    bms_karta_giden_DW.p.Ts = 0.1F;
    bms_karta_giden_DW.p.P0_soc = 0.04F;
    bms_karta_giden_DW.p.P0_v1 = 0.0001F;
    bms_karta_giden_DW.p.soc_kapali_bel = 0.02F;
    bms_karta_giden_DW.p.q_v1 = 1.0E-7F;
    bms_karta_giden_DW.p.sig_ofset = 0.02F;
    bms_karta_giden_DW.p.kazanc_bel = 0.01F;
    bms_karta_giden_DW.p.Rn = 0.0001F;
    bms_karta_giden_DW.p.r0_bel = 0.1F;
    bms_karta_giden_DW.p.v1_bel = 0.3F;
    bms_karta_giden_DW.p.tau_kor = 30.0F;
    bms_karta_giden_DW.p.esik_yuk = 0.5F;
    bms_karta_giden_DW.p.esik_dinlenme = 0.3F;
    bms_karta_giden_DW.p.kurtarma_orani = 2.0F;
    bms_karta_giden_DW.p.sigma_ocv = 0.005F;
    bms_karta_giden_DW.p.I_adim = 3.0F;
    bms_karta_giden_DW.p.I_dinlenme = 0.3F;
    bms_karta_giden_DW.p.t_dinlenme_min = 40.0F;
    bms_karta_giden_DW.p.t_pencere = 30.0F;
    bms_karta_giden_DW.p.dV_kararli = 0.001F;
    bms_karta_giden_DW.p.tau_vf = 10.0F;
    bms_karta_giden_DW.p.sigma_i = 0.05F;
    bms_karta_giden_DW.p.Pb0 = 0.01F;
    bms_karta_giden_DW.p.Pb_kayit = 0.0001F;
    bms_karta_giden_DW.p.q_ofset = 1.0E-10F;
    bms_karta_giden_DW.p.n_kal = 150U;
    bms_karta_giden_DW.p.esik_soh = 0.3F;
    bms_karta_giden_DW.p.dS_min = 0.5F;
    bms_karta_giden_DW.p.PQ0 = 0.0625F;
    bms_karta_giden_DW.p.soh_surec = 0.025F;
    bms_karta_giden_DW.p.hiz_esik = 0.01F;
    bms_karta_giden_DW.p.tau_soh = 3600.0F;
    bms_karta_giden_DW.p.T_kap_min = 10.0F;
    bms_karta_giden_DW.p.T_kap_max = 45.0F;
    bms_karta_giden_DW.p.kap_sicak_bel = 0.02F;
    bms_karta_giden_DW.p.soh_omur_sonu = 0.8F;
    bms_karta_giden_DW.p.r0_kazanc = 0.1F;
    bms_karta_giden_DW.p.V_min_gecerli = 1.0F;
    bms_karta_giden_DW.p.V_max_gecerli = 4.5F;
    bms_karta_giden_DW.p.I_max_gecerli = 500.0F;

    /* :  p.ocv = single(ekf.ocv(:)'); */
    /* :  p.r0 = single(ekf.r0(:)'); */
    /* :  p.R1 = single(ekf.R1); */
    bms_karta_giden_DW.p.R1 = (float)bms_karta_giden_P.ekf.R1;

    /* :  p.tau1 = single(ekf.tau1); */
    bms_karta_giden_DW.p.tau1 = (float)bms_karta_giden_P.ekf.tau1;

    /* :  p.hiz0 = single(ekf.hiz0); */
    bms_karta_giden_DW.p.hiz0 = (float)bms_karta_giden_P.ekf.hiz0;

    /* :  p.soc0 = single(ekf.SoC0); */
    bms_karta_giden_DW.p.soc0 = (float)bms_karta_giden_P.ekf.SoC0;

    /* :  b = bms_kestirim_baslat(p); */
    /* 'bms_kestirim_baslat:3' sifir8 = zeros(1, 8, 'single'); */
    /* 'bms_kestirim_baslat:3' dsifir8 = zeros(1, 8); */
    /* 'bms_kestirim_baslat:3' yok8 = false(1, 8); */
    /* 'bms_kestirim_baslat:6' ocv_mono = p.ocv; */
    for (i = 0; i < 101; i++) {
      p_ocv = (float)bms_karta_giden_P.ekf.ocv[i];
      bms_karta_giden_DW.p.ocv[i] = p_ocv;
      bms_karta_giden_DW.p.r0[i] = (float)bms_karta_giden_P.ekf.r0[i];
      bms_karta_giden_DW.b.ocv_mono[i] = p_ocv;
    }

    /* 'bms_kestirim_baslat:7' for k = 2:101 */
    for (i = 0; i < 100; i++) {
      /* 'bms_kestirim_baslat:8' en_az = ocv_mono(k-1) + single(1e-6); */
      /* 'bms_kestirim_baslat:9' if ocv_mono(k) < en_az */
      p_ocv = bms_karta_giden_DW.b.ocv_mono[i];
      if (bms_karta_giden_DW.b.ocv_mono[i + 1] < p_ocv + 1.0E-6F) {
        /* 'bms_kestirim_baslat:9' , */
        /* 'bms_kestirim_baslat:9' ocv_mono(k) = en_az; */
        bms_karta_giden_DW.b.ocv_mono[i + 1] = p_ocv + 1.0E-6F;
      }
    }

    /* 'bms_kestirim_baslat:11' b.ocv_mono = ocv_mono; */
    /* 'bms_kestirim_baslat:12' b.a = exp(-p.Ts / p.tau1); */
    bms_karta_giden_DW.b.a = expf(-0.1F / bms_karta_giden_DW.p.tau1);

    /* 'bms_kestirim_baslat:13' if p.tau_kor > p.Ts */
    /* 'bms_kestirim_baslat:13' , */
    /* 'bms_kestirim_baslat:13' n_kor = p.tau_kor / p.Ts; */
    bms_karta_giden_DW.b.n_kor = 300.0F;

    /* 'bms_kestirim_baslat:14' b.n_kor = n_kor; */
    /* 'bms_kestirim_baslat:17' b.soc = double(p.soc0) * ones(1, 8); */
    /* 'bms_kestirim_baslat:18' b.v1  = sifir8; */
    /* 'bms_kestirim_baslat:19' b.P11 = p.P0_soc * ones(1, 8, 'single'); */
    /* 'bms_kestirim_baslat:20' b.P12 = sifir8; */
    /* 'bms_kestirim_baslat:21' b.P22 = p.P0_v1 * ones(1, 8, 'single'); */
    /* 'bms_kestirim_baslat:24' b.ofset = single(0); */
    bms_karta_giden_DW.b.ofset = 0.0F;

    /* 'bms_kestirim_baslat:24' b.Pb = p.Pb0; */
    bms_karta_giden_DW.b.Pb = 0.01F;

    /* 'bms_kestirim_baslat:24' b.kal_n = uint32(0); */
    bms_karta_giden_DW.b.kal_n = 0U;

    /* 'bms_kestirim_baslat:25' b.i_onceki = single(0); */
    bms_karta_giden_DW.b.i_onceki = 0.0F;

    /* 'bms_kestirim_baslat:25' b.vort_onceki = single(0); */
    bms_karta_giden_DW.b.vort_onceki = 0.0F;

    /* 'bms_kestirim_baslat:25' b.onceki_var = false; */
    bms_karta_giden_DW.b.onceki_var = false;

    /* 'bms_kestirim_baslat:26' b.t_adim = single(1e4); */
    bms_karta_giden_DW.b.t_adim = 10000.0F;

    /* 'bms_kestirim_baslat:27' b.r0_oran = single(1); */
    bms_karta_giden_DW.b.r0_oran = 1.0F;

    /* 'bms_kestirim_baslat:30' b.t_dinlenme = p.t_dinlenme_min; */
    bms_karta_giden_DW.b.t_dinlenme = 40.0F;

    /* 'bms_kestirim_baslat:30' b.t_pencere = single(0); */
    bms_karta_giden_DW.b.t_pencere = 0.0F;

    /* 'bms_kestirim_baslat:30' b.n_filtre = single(0); */
    bms_karta_giden_DW.b.n_filtre = 0.0F;

    /* 'bms_kestirim_baslat:31' b.ocv_f = sifir8; */
    /* 'bms_kestirim_baslat:31' b.ocv_ref = sifir8; */
    /* 'bms_kestirim_baslat:31' b.Ah_pencere = 0; */
    bms_karta_giden_DW.b.Ah_pencere = 0.0;

    /* 'bms_kestirim_baslat:31' b.kararli = false; */
    bms_karta_giden_DW.b.kararli = false;

    /* 'bms_kestirim_baslat:34' b.zaman = 0; */
    bms_karta_giden_DW.b.zaman = 0.0;

    /* 'bms_kestirim_baslat:34' b.Ah = 0; */
    bms_karta_giden_DW.b.Ah = 0.0;

    /* 'bms_kestirim_baslat:34' b.Ah_top = 0; */
    bms_karta_giden_DW.b.Ah_top = 0.0;

    /* 'bms_kestirim_baslat:35' Q0 = p.Qnom * ones(1, 8, 'single'); */
    /* 'bms_kestirim_baslat:36' b.Q  = Q0; */
    /* 'bms_kestirim_baslat:37' b.PQ = p.PQ0 * ones(1, 8, 'single'); */
    /* 'bms_kestirim_baslat:38' b.Q_olc = Q0; */
    /* 'bms_kestirim_baslat:38' b.Ah_top_olc = dsifir8; */
    /* 'bms_kestirim_baslat:39' b.ref_var  = yok8; */
    /* 'bms_kestirim_baslat:39' b.ref_soc  = sifir8; */
    /* 'bms_kestirim_baslat:39' b.ref_sig  = sifir8; */
    /* 'bms_kestirim_baslat:39' b.ref_Ah  = dsifir8; */
    /* 'bms_kestirim_baslat:39' b.ref_zaman  = dsifir8; */
    /* 'bms_kestirim_baslat:40' b.aday_var = yok8; */
    /* 'bms_kestirim_baslat:40' b.aday_soc = sifir8; */
    /* 'bms_kestirim_baslat:40' b.aday_sig = sifir8; */
    /* 'bms_kestirim_baslat:40' b.aday_Ah = dsifir8; */
    /* 'bms_kestirim_baslat:40' b.aday_zaman = dsifir8; */
    for (i = 0; i < 8; i++) {
      bms_karta_giden_DW.b.soc[i] = bms_karta_giden_DW.p.soc0;
      bms_karta_giden_DW.b.v1[i] = 0.0F;
      bms_karta_giden_DW.b.P11[i] = 0.04F;
      bms_karta_giden_DW.b.P12[i] = 0.0F;
      bms_karta_giden_DW.b.P22[i] = 0.0001F;
      bms_karta_giden_DW.b.ocv_f[i] = 0.0F;
      bms_karta_giden_DW.b.ocv_ref[i] = 0.0F;
      bms_karta_giden_DW.b.Q[i] = 2.5F;
      bms_karta_giden_DW.b.PQ[i] = 0.0625F;
      bms_karta_giden_DW.b.Q_olc[i] = 2.5F;
      bms_karta_giden_DW.b.Ah_top_olc[i] = 0.0;
      bms_karta_giden_DW.b.ref_var[i] = false;
      bms_karta_giden_DW.b.ref_soc[i] = 0.0F;
      bms_karta_giden_DW.b.ref_sig[i] = 0.0F;
      bms_karta_giden_DW.b.ref_Ah[i] = 0.0;
      bms_karta_giden_DW.b.ref_zaman[i] = 0.0;
      bms_karta_giden_DW.b.aday_var[i] = false;
      bms_karta_giden_DW.b.aday_soc[i] = 0.0F;
      bms_karta_giden_DW.b.aday_sig[i] = 0.0F;
      bms_karta_giden_DW.b.aday_Ah[i] = 0.0;
      bms_karta_giden_DW.b.aday_zaman[i] = 0.0;
    }

    /* 'bms_kestirim_baslat:41' b.hiz = p.hiz0; */
    bms_karta_giden_DW.b.hiz = bms_karta_giden_DW.p.hiz0;

    /* 'bms_kestirim_baslat:41' b.n_guclu = uint32(0); */
    bms_karta_giden_DW.b.n_guclu = 0U;

    /* 'bms_kestirim_baslat:41' b.Q_guclu = p.Qnom; */
    bms_karta_giden_DW.b.Q_guclu = 2.5F;

    /* 'bms_kestirim_baslat:41' b.Ah_top_guclu = 0; */
    bms_karta_giden_DW.b.Ah_top_guclu = 0.0;

    /* 'bms_kestirim_baslat:42' b.soh_goster = single(1); */
    bms_karta_giden_DW.b.soh_goster = 1.0F;
    bms_karta_giden_DW.b_not_empty = true;

    /* :  b = bms_kayit_yukle(b, p, uint32(eski_kayit(:)')); */
    bms_karta_giden_bms_kayit_yukle(&bms_karta_giden_DW.b, 0.02F, 0.0001F, 150U,
      bms_karta_giden_U.eski_kayit);

    /* :  yol_ms = uint32(0); */
    /* :  w = zeros(1, 88, 'uint32'); */
    /* :  n_kayit = uint32(0); */
    /* :  var_kayit = false; */
    /* :  kayitli_soc = single(0); */
    /* :  onceki_kapanis = false; */
  }

  /* :  giris = single([akim, v_hucre(:)', sicaklik, mosfet_kapali]); */
  giris[0] = (float)bms_karta_giden_U.akim;
  for (i = 0; i < 8; i++) {
    giris[i + 1] = (float)bms_karta_giden_U.hucre_gerilimi[i];
  }

  giris[9] = (float)bms_karta_giden_U.sicaklik;
  giris[10] = (float)bms_karta_giden_U.mosfet_kapali;

  /* :  [yol_ms, g] = bms_olcum_cevir(yol_ms, giris, b.ofset); */
  /* 'bms_olcum_cevir:6' BEKLE_MS = uint32(500); */
  /* 'bms_olcum_cevir:6' KALIBRE_MS = uint32(60000); */
  /* 'bms_olcum_cevir:6' PERIYOT_MS = uint32(100); */
  /* 'bms_olcum_cevir:7' YOL_ACIK_MAX_MA = 500; */
  /* 'bms_olcum_cevir:7' KART_A = single(50) / single(1000); */
  /* 'bms_olcum_cevir:9' g = giris; */
  for (i = 0; i < 11; i++) {
    g[i] = giris[i];
  }

  /* 'bms_olcum_cevir:10' ok = isfinite(giris(1)) && isfinite(giris(10)); */
  ok = (!rtIsInfF(giris[0]) && !rtIsNaNF(giris[0]) && (!rtIsInfF((float)
          bms_karta_giden_U.sicaklik) && !rtIsNaNF((float)
          bms_karta_giden_U.sicaklik)));

  /* 'bms_olcum_cevir:11' ma = 0; */
  ma = 0.0;

  /* 'bms_olcum_cevir:12' if ok */
  if (ok) {
    /* 'bms_olcum_cevir:13' ma = round(double(-giris(1) * single(1000))); */
    ma = rt_roundd_snf((double)(-giris[0] * 1000.0F));

    /* 'bms_olcum_cevir:14' g(1) = -single(ma) / single(1000); */
    g[0] = -(float)ma / 1000.0F;

    /* 'bms_olcum_cevir:15' for k = 2:9 */
    for (i = 0; i < 8; i++) {
      /* 'bms_olcum_cevir:16' if isfinite(giris(k)) */
      p_ocv = giris[i + 1];
      if (!rtIsInfF(p_ocv) && !rtIsNaNF(p_ocv)) {
        /* 'bms_olcum_cevir:17' mv = min(max(round(double(giris(k) * single(1000))), 0), 65535); */
        /* 'bms_olcum_cevir:18' g(k) = single(mv) / single(1000); */
        g[i + 1] = (float)fmin(fmax(rt_roundd_snf((double)(p_ocv * 1000.0F)),
          0.0), 65535.0) / 1000.0F;
      }
    }

    /* 'bms_olcum_cevir:21' g(10) = single(round(double(giris(10) * single(10)))) / single(10); */
    g[9] = (float)rt_roundd_snf((double)((float)bms_karta_giden_U.sicaklik *
      10.0F)) / 10.0F;
  } else {
    /* 'bms_olcum_cevir:22' else */
    /* 'bms_olcum_cevir:23' g(1:10) = single(NaN); */
    for (i = 0; i < 10; i++) {
      g[i] = (rtNaNF);
    }
  }

  /* 'bms_olcum_cevir:26' yol_acik = false; */
  yol_acik = false;

  /* 'bms_olcum_cevir:27' if giris(11) > 0.5 */
  if ((float)bms_karta_giden_U.mosfet_kapali > 0.5F) {
    /* 'bms_olcum_cevir:28' if yol_ms < BEKLE_MS + KALIBRE_MS */
    if (bms_karta_giden_DW.yol_ms < 60500U) {
      /* 'bms_olcum_cevir:28' , */
      /* 'bms_olcum_cevir:28' yol_ms = yol_ms + PERIYOT_MS; */
      bms_karta_giden_DW.yol_ms += /*MW:OvSatOk*/ 100U;
    }

    /* 'bms_olcum_cevir:29' yol_acik = yol_ms >= BEKLE_MS && ~(ok && abs(ma) > YOL_ACIK_MAX_MA); */
    if (bms_karta_giden_DW.yol_ms >= 500U) {
      yol_acik = (!ok || !(fabs(ma) > 500.0));
    }
  } else {
    /* 'bms_olcum_cevir:30' else */
    /* 'bms_olcum_cevir:31' yol_ms = uint32(0); */
    bms_karta_giden_DW.yol_ms = 0U;
  }

  /* 'bms_olcum_cevir:34' if ~yol_acik */
  if (!yol_acik) {
    /* 'bms_olcum_cevir:35' g(1) = g(1) + KART_A; */
    g[0] += 0.05F;
  } else if (bms_karta_giden_DW.yol_ms >= 60500U) {
    /* 'bms_olcum_cevir:36' elseif yol_ms >= BEKLE_MS + KALIBRE_MS */
    /* 'bms_olcum_cevir:37' g(1) = KART_A + ofset; */
    g[0] = bms_karta_giden_DW.b.ofset + 0.05F;

    /* 'bms_olcum_cevir:38' yol_acik = false; */
    yol_acik = false;
  }

  /* 'bms_olcum_cevir:40' g(11) = single(yol_acik); */
  g[10] = yol_acik;

  /* :  kal_onceki = b.kal_n; */
  kal_onceki = bms_karta_giden_DW.b.kal_n;

  /* :  [b, y] = bms_kestirim_adim(b, p, g); */
  bms_karta_gid_bms_kestirim_adim(&bms_karta_giden_DW.b, &bms_karta_giden_DW.p,
    g, bms_karta_giden_Y.cikislar);

  /* :  kayit_yaz = false; */
  bms_karta_giden_Y.kayit_yaz = false;

  /* :  bayrak = uint8(y(24)); */
  p_ocv = rt_roundf_snf(bms_karta_giden_Y.cikislar[23]);
  if (p_ocv < 256.0F) {
    if (p_ocv >= 0.0F) {
      tmp = (uint8_t)p_ocv;
    } else {
      tmp = 0U;
    }
  } else {
    tmp = UINT8_MAX;
  }

  /* :  n_kayit = n_kayit + uint32(1); */
  qY = bms_karta_giden_DW.n_kayit + /*MW:OvSatOk*/ 1U;
  if (bms_karta_giden_DW.n_kayit + 1U < bms_karta_giden_DW.n_kayit) {
    qY = UINT32_MAX;
  }

  bms_karta_giden_DW.n_kayit = qY;

  /* :  if bitand(bayrak, uint8(4)) == 0 */
  if ((tmp & 4U) == 0U) {
    /* :  kayit_yaz = var_kayit && (n_kayit >= 6000 || abs(y(1) - kayitli_soc) >= single(0.01) || bitand(bayrak, uint8(8)) ~= 0); */
    bms_karta_giden_Y.kayit_yaz = (bms_karta_giden_DW.var_kayit &&
      ((bms_karta_giden_DW.n_kayit >= 6000U) || ((fabsf
      (bms_karta_giden_Y.cikislar[0] - bms_karta_giden_DW.kayitli_soc) >= 0.01F)
      || ((tmp & 8U) != 0U))));

    /* :  if ~var_kayit || kayit_yaz */
    if (!bms_karta_giden_DW.var_kayit || bms_karta_giden_Y.kayit_yaz) {
      /* :  , */
      /* :  var_kayit = true; */
      bms_karta_giden_DW.var_kayit = true;

      /* :  n_kayit = uint32(0); */
      bms_karta_giden_DW.n_kayit = 0U;

      /* :  kayitli_soc = y(1); */
      bms_karta_giden_DW.kayitli_soc = bms_karta_giden_Y.cikislar[0];
    }
  }

  /* :  if kapanis && ~onceki_kapanis */
  if (bms_karta_giden_U.kapanis && !bms_karta_giden_DW.onceki_kapanis) {
    /* :  b = bms_kapasite_isle(b, p); */
    bms_karta_g_bms_kapasite_isle_n(&bms_karta_giden_DW.b,
      bms_karta_giden_DW.p.sig_ofset, bms_karta_giden_DW.p.kurtarma_orani,
      bms_karta_giden_DW.p.sigma_ocv, bms_karta_giden_DW.p.esik_soh,
      bms_karta_giden_DW.p.dS_min, bms_karta_giden_DW.p.soh_surec,
      bms_karta_giden_DW.p.hiz_esik);

    /* :  kayit_yaz = true; */
    bms_karta_giden_Y.kayit_yaz = true;
  }

  /* :  if kal_onceki < p.n_kal && b.kal_n >= p.n_kal */
  if ((kal_onceki < bms_karta_giden_DW.p.n_kal) && (bms_karta_giden_DW.b.kal_n >=
       bms_karta_giden_DW.p.n_kal)) {
    /* :  kayit_yaz = true; */
    bms_karta_giden_Y.kayit_yaz = true;

    /* :  n_kayit = uint32(0); */
    bms_karta_giden_DW.n_kayit = 0U;
  }

  /* :  onceki_kapanis = kapanis; */
  bms_karta_giden_DW.onceki_kapanis = bms_karta_giden_U.kapanis;

  /* :  if kayit_yaz */
  if (bms_karta_giden_Y.kayit_yaz) {
    /* :  , */
    /* :  w = bms_kayit_olustur(b, p); */
    /* 'bms_kayit_olustur:4' w = zeros(1, 88, 'uint32'); */
    memset(&bms_karta_giden_DW.w[0], 0, 88U * sizeof(uint32_t));

    /* 'bms_kayit_olustur:5' w(1)     = uint32(5); */
    bms_karta_giden_DW.w[0] = 5U;

    /* 'bms_kayit_olustur:6' w(2:9)   = typecast(single(b.soc), 'uint32'); */
    for (i = 0; i < 8; i++) {
      Q0[i] = (float)bms_karta_giden_DW.b.soc[i];
    }

    memcpy((void *)&b_y[0], (void *)&Q0[0], (size_t)8 * sizeof(uint32_t));
    for (i = 0; i < 8; i++) {
      bms_karta_giden_DW.w[i + 1] = b_y[i];
    }

    /* 'bms_kayit_olustur:7' w(10:17) = typecast(b.Q, 'uint32'); */
    memcpy((void *)&b_y[0], (void *)&bms_karta_giden_DW.b.Q[0], (size_t)8 *
           sizeof(uint32_t));
    for (i = 0; i < 8; i++) {
      bms_karta_giden_DW.w[i + 9] = b_y[i];
    }

    /* 'bms_kayit_olustur:8' w(18:25) = typecast(b.PQ, 'uint32'); */
    memcpy((void *)&b_y[0], (void *)&bms_karta_giden_DW.b.PQ[0], (size_t)8 *
           sizeof(uint32_t));
    for (i = 0; i < 8; i++) {
      bms_karta_giden_DW.w[i + 17] = b_y[i];
    }

    /* 'bms_kayit_olustur:9' w(26:33) = typecast(b.P11, 'uint32'); */
    memcpy((void *)&b_y[0], (void *)&bms_karta_giden_DW.b.P11[0], (size_t)8 *
           sizeof(uint32_t));
    for (i = 0; i < 8; i++) {
      bms_karta_giden_DW.w[i + 25] = b_y[i];
    }

    /* 'bms_kayit_olustur:10' w(34:37) = typecast([b.ofset, b.r0_oran, b.hiz, b.soh_goster], 'uint32'); */
    x[0] = bms_karta_giden_DW.b.ofset;
    x[1] = bms_karta_giden_DW.b.r0_oran;
    x[2] = bms_karta_giden_DW.b.hiz;
    x[3] = bms_karta_giden_DW.b.soh_goster;
    memcpy((void *)&c_y[0], (void *)&x[0], (size_t)4 * sizeof(uint32_t));
    bms_karta_giden_DW.w[33] = c_y[0];
    bms_karta_giden_DW.w[34] = c_y[1];
    bms_karta_giden_DW.w[35] = c_y[2];
    bms_karta_giden_DW.w[36] = c_y[3];

    /* 'bms_kayit_olustur:11' w(38)    = uint32(b.kal_n >= p.n_kal); */
    bms_karta_giden_DW.w[37] = (uint32_t)(bms_karta_giden_DW.b.kal_n >=
      bms_karta_giden_DW.p.n_kal);

    /* 'bms_kayit_olustur:12' w(39:40) = typecast(b.Ah_top, 'uint32'); */
    memcpy((void *)&d_y[0], (void *)&bms_karta_giden_DW.b.Ah_top, (size_t)2 *
           sizeof(uint32_t));
    bms_karta_giden_DW.w[38] = d_y[0];
    bms_karta_giden_DW.w[39] = d_y[1];

    /* 'bms_kayit_olustur:13' w(41)    = b.n_guclu; */
    bms_karta_giden_DW.w[40] = bms_karta_giden_DW.b.n_guclu;

    /* 'bms_kayit_olustur:14' w(42)    = typecast(b.Q_guclu, 'uint32'); */
    memcpy((void *)&bms_karta_giden_DW.w[41], (void *)
           &bms_karta_giden_DW.b.Q_guclu, (size_t)1 * sizeof(uint32_t));

    /* 'bms_kayit_olustur:15' w(43:44) = typecast(b.Ah_top_guclu, 'uint32'); */
    memcpy((void *)&d_y[0], (void *)&bms_karta_giden_DW.b.Ah_top_guclu, (size_t)
           2 * sizeof(uint32_t));
    bms_karta_giden_DW.w[42] = d_y[0];
    bms_karta_giden_DW.w[43] = d_y[1];

    /* 'bms_kayit_olustur:16' w(45:46) = typecast(b.Ah, 'uint32'); */
    memcpy((void *)&d_y[0], (void *)&bms_karta_giden_DW.b.Ah, (size_t)2 * sizeof
           (uint32_t));
    bms_karta_giden_DW.w[44] = d_y[0];
    bms_karta_giden_DW.w[45] = d_y[1];

    /* 'bms_kayit_olustur:17' w(47:62) = typecast(b.ref_Ah, 'uint32'); */
    memcpy((void *)&e_y[0], (void *)&bms_karta_giden_DW.b.ref_Ah[0], (size_t)16 *
           sizeof(uint32_t));
    memcpy(&bms_karta_giden_DW.w[46], &e_y[0], sizeof(uint32_t) << 4U);

    /* 'bms_kayit_olustur:18' w(63:70) = typecast(b.ref_soc, 'uint32'); */
    memcpy((void *)&b_y[0], (void *)&bms_karta_giden_DW.b.ref_soc[0], (size_t)8 *
           sizeof(uint32_t));
    for (i = 0; i < 8; i++) {
      bms_karta_giden_DW.w[i + 62] = b_y[i];
    }

    /* 'bms_kayit_olustur:19' w(71:78) = typecast(b.ref_sig, 'uint32'); */
    memcpy((void *)&b_y[0], (void *)&bms_karta_giden_DW.b.ref_sig[0], (size_t)8 *
           sizeof(uint32_t));

    /* 'bms_kayit_olustur:20' yas = zeros(1, 8, 'single'); */
    /* 'bms_kayit_olustur:20' var = uint32(0); */
    kal_onceki = 0U;

    /* 'bms_kayit_olustur:21' for k = 1:8 */
    for (i = 0; i < 8; i++) {
      bms_karta_giden_DW.w[i + 70] = b_y[i];
      Q0[i] = 0.0F;

      /* 'bms_kayit_olustur:22' if b.ref_var(k) */
      if (bms_karta_giden_DW.b.ref_var[i]) {
        /* 'bms_kayit_olustur:23' yas(k) = single(b.zaman - b.ref_zaman(k)); */
        Q0[i] = (float)(bms_karta_giden_DW.b.zaman -
                        bms_karta_giden_DW.b.ref_zaman[i]);

        /* 'bms_kayit_olustur:24' var = bitor(var, bitshift(uint32(1), k - 1)); */
        kal_onceki |= 1U << i;
      }
    }

    /* 'bms_kayit_olustur:27' w(79:86) = typecast(yas, 'uint32'); */
    memcpy((void *)&b_y[0], (void *)&Q0[0], (size_t)8 * sizeof(uint32_t));
    for (i = 0; i < 8; i++) {
      bms_karta_giden_DW.w[i + 78] = b_y[i];
    }

    /* 'bms_kayit_olustur:28' w(87)    = var; */
    bms_karta_giden_DW.w[86] = kal_onceki;

    /* 'bms_kayit_olustur:29' w(88)    = bms_crc32(w); */
    bms_karta_giden_DW.w[87] = bms_karta_giden_bms_crc32(bms_karta_giden_DW.w);
  }

  /* Outport: '<Root>/kayit' incorporates:
   *  MATLAB Function: '<S1>/Kestirim'
   */
  /* :  cikis = y(:); */
  /* :  kayit = w(:); */
  memcpy(&bms_karta_giden_Y.kayit[0], &bms_karta_giden_DW.w[0], 88U * sizeof
         (uint32_t));

  /* Outport: '<Root>/SoC' incorporates:
   *  MATLAB Function: '<S1>/Kestirim'
   */
  /* :  soc   = double(y(1)); */
  bms_karta_giden_Y.SoC = bms_karta_giden_Y.cikislar[0];

  /* Outport: '<Root>/SoH' incorporates:
   *  MATLAB Function: '<S1>/Kestirim'
   */
  /* :  soh   = double(y(10)); */
  bms_karta_giden_Y.SoH = bms_karta_giden_Y.cikislar[9];

  /* Outport: '<Root>/ofset' incorporates:
   *  MATLAB Function: '<S1>/Kestirim'
   */
  /* :  ofset = double(y(19)); */
  bms_karta_giden_Y.ofset = bms_karta_giden_Y.cikislar[18];
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
