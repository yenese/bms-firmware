/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * File: bms_karta_giden_types.h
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

#ifndef bms_karta_giden_types_h_
#define bms_karta_giden_types_h_
#include <stdint.h>
#include <stdbool.h>
#ifndef DEFINED_TYPEDEF_FOR_struct_DBqQDwKKp0q3sFTidJ1CGD_
#define DEFINED_TYPEDEF_FOR_struct_DBqQDwKKp0q3sFTidJ1CGD_

typedef struct {
  double soc_bp[101];
  double ocv[101];
  double r0[101];
  double R1;
  double tau1;
  double Ns;
  double Ts;
  double Q;
  double SoC0;
  double Qnom;
  double hiz0;
  double adaptor;
  double fet_bos_kapali;
  double t_acilis_kal;
} struct_DBqQDwKKp0q3sFTidJ1CGD;

#endif

/* Custom Type definition for MATLAB Function: '<S1>/Kestirim' */
#ifndef struct_tag_swBRova9JWG6lJUb0Sm9vQ
#define struct_tag_swBRova9JWG6lJUb0Sm9vQ

struct tag_swBRova9JWG6lJUb0Sm9vQ
{
  float ocv[101];
  float r0[101];
  float R1;
  float tau1;
  float Qnom;
  float Ts;
  float soc0;
  float P0_soc;
  float P0_v1;
  float soc_kapali_bel;
  float q_v1;
  float sig_ofset;
  float kazanc_bel;
  float Rn;
  float r0_bel;
  float v1_bel;
  float tau_kor;
  float esik_yuk;
  float esik_dinlenme;
  float kurtarma_orani;
  float sigma_ocv;
  float I_adim;
  float I_dinlenme;
  float t_dinlenme_min;
  float t_pencere;
  float dV_kararli;
  float tau_vf;
  float sigma_i;
  float Pb0;
  float Pb_kayit;
  float q_ofset;
  uint32_t n_kal;
  float esik_soh;
  float dS_min;
  float PQ0;
  float soh_surec;
  float hiz0;
  float hiz_esik;
  float tau_soh;
  float T_kap_min;
  float T_kap_max;
  float kap_sicak_bel;
  float soh_omur_sonu;
  float r0_kazanc;
  float V_min_gecerli;
  float V_max_gecerli;
  float I_max_gecerli;
};

#endif                                 /* struct_tag_swBRova9JWG6lJUb0Sm9vQ */

#ifndef typedef_swBRova9JWG6lJUb0Sm9vQ_bms_ka_T
#define typedef_swBRova9JWG6lJUb0Sm9vQ_bms_ka_T

typedef struct tag_swBRova9JWG6lJUb0Sm9vQ swBRova9JWG6lJUb0Sm9vQ_bms_ka_T;

#endif                             /* typedef_swBRova9JWG6lJUb0Sm9vQ_bms_ka_T */

#ifndef struct_tag_sEyTJvDfrwGGx2i4GEiaOP
#define struct_tag_sEyTJvDfrwGGx2i4GEiaOP

struct tag_sEyTJvDfrwGGx2i4GEiaOP
{
  float ocv_mono[101];
  float a;
  float n_kor;
  double soc[8];
  float v1[8];
  float P11[8];
  float P12[8];
  float P22[8];
  float ofset;
  float Pb;
  uint32_t kal_n;
  float i_onceki;
  float vort_onceki;
  bool onceki_var;
  float t_adim;
  float r0_oran;
  float t_dinlenme;
  float t_pencere;
  float n_filtre;
  float ocv_f[8];
  float ocv_ref[8];
  double Ah_pencere;
  bool kararli;
  double zaman;
  double Ah;
  double Ah_top;
  float Q[8];
  float PQ[8];
  float Q_olc[8];
  double Ah_top_olc[8];
  bool ref_var[8];
  float ref_soc[8];
  float ref_sig[8];
  double ref_Ah[8];
  double ref_zaman[8];
  bool aday_var[8];
  float aday_soc[8];
  float aday_sig[8];
  double aday_Ah[8];
  double aday_zaman[8];
  float hiz;
  uint32_t n_guclu;
  float Q_guclu;
  double Ah_top_guclu;
  float soh_goster;
};

#endif                                 /* struct_tag_sEyTJvDfrwGGx2i4GEiaOP */

#ifndef typedef_sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T
#define typedef_sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T

typedef struct tag_sEyTJvDfrwGGx2i4GEiaOP sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T;

#endif                             /* typedef_sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T */

/* Parameters (default storage) */
typedef struct P_bms_karta_giden_T_ P_bms_karta_giden_T;

/* Forward declaration for rtModel */
typedef struct tag_RTM_bms_karta_giden_T RT_MODEL_bms_karta_giden_T;

#endif                                 /* bms_karta_giden_types_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
