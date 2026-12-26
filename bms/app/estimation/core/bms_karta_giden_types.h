/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * File: bms_karta_giden_types.h
 *
 * Code generated for Simulink model 'bms_karta_giden'.
 *
 * Model version                  : 1.6
 * Simulink Coder version         : 26.2 (R2026b) 22-May-2026
 * C/C++ source code generated on : Sat Dec 26 18:22:31 2026
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM Cortex-M
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#ifndef bms_karta_giden_types_h_
#define bms_karta_giden_types_h_
#include <stdbool.h>
#include <stdint.h>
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
#ifndef struct_tag_sbXoWamwnOK43pNuLbWFSWH
#define struct_tag_sbXoWamwnOK43pNuLbWFSWH

struct tag_sbXoWamwnOK43pNuLbWFSWH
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
  float q_ofset;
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

#endif                                 /* struct_tag_sbXoWamwnOK43pNuLbWFSWH */

#ifndef typedef_sbXoWamwnOK43pNuLbWFSWH_bms_k_T
#define typedef_sbXoWamwnOK43pNuLbWFSWH_bms_k_T

typedef struct tag_sbXoWamwnOK43pNuLbWFSWH sbXoWamwnOK43pNuLbWFSWH_bms_k_T;

#endif                             /* typedef_sbXoWamwnOK43pNuLbWFSWH_bms_k_T */

#ifndef struct_tag_sHR9cr3vSG7HOupu46H18vB
#define struct_tag_sHR9cr3vSG7HOupu46H18vB

struct tag_sHR9cr3vSG7HOupu46H18vB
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

#endif                                 /* struct_tag_sHR9cr3vSG7HOupu46H18vB */

#ifndef typedef_sHR9cr3vSG7HOupu46H18vB_bms_k_T
#define typedef_sHR9cr3vSG7HOupu46H18vB_bms_k_T

typedef struct tag_sHR9cr3vSG7HOupu46H18vB sHR9cr3vSG7HOupu46H18vB_bms_k_T;

#endif                             /* typedef_sHR9cr3vSG7HOupu46H18vB_bms_k_T */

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
