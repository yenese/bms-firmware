/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * File: bms_karta_giden.h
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

#ifndef bms_karta_giden_h_
#define bms_karta_giden_h_
#ifndef bms_karta_giden_COMMON_INCLUDES_
#define bms_karta_giden_COMMON_INCLUDES_
#include <stdbool.h>
#include <stdint.h>
#include "complex_types.h"
#include "rt_nonfinite.h"
#include "math.h"
#endif                                 /* bms_karta_giden_COMMON_INCLUDES_ */

#include "bms_karta_giden_types.h"

/* Macros for accessing real-time model data structure */
#ifndef rtmGetErrorStatus
#define rtmGetErrorStatus(rtm)         ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
#define rtmSetErrorStatus(rtm, val)    ((rtm)->errorStatus = (val))
#endif

/* Block signals and states (default storage) for system '<Root>' */
typedef struct {
  sEyTJvDfrwGGx2i4GEiaOP_bms_ka_T b;   /* '<S1>/Kestirim' */
  swBRova9JWG6lJUb0Sm9vQ_bms_ka_T p;   /* '<S1>/Kestirim' */
  float kayitli_soc;                   /* '<S1>/Kestirim' */
  uint32_t w[88];                      /* '<S1>/Kestirim' */
  uint32_t yol_ms;                     /* '<S1>/Kestirim' */
  uint32_t n_kayit;                    /* '<S1>/Kestirim' */
  bool b_not_empty;                    /* '<S1>/Kestirim' */
  bool var_kayit;                      /* '<S1>/Kestirim' */
  bool onceki_kapanis;                 /* '<S1>/Kestirim' */
} DW_bms_karta_giden_T;

/* External inputs (root inport signals with default storage) */
typedef struct {
  double akim;                         /* '<Root>/akim' */
  double hucre_gerilimi[8];            /* '<Root>/hucre_gerilimi' */
  double sicaklik;                     /* '<Root>/sicaklik' */
  double mosfet_kapali;                /* '<Root>/mosfet_kapali' */
  uint32_t eski_kayit[88];             /* '<Root>/eski_kayit' */
  bool kapanis;                        /* '<Root>/kapanis' */
} ExtU_bms_karta_giden_T;

/* External outputs (root outports fed by signals with default storage) */
typedef struct {
  double SoC;                          /* '<Root>/SoC' */
  double SoH;                          /* '<Root>/SoH' */
  double ofset;                        /* '<Root>/ofset' */
  float cikislar[24];                  /* '<Root>/cikislar' */
  uint32_t kayit[88];                  /* '<Root>/kayit' */
  bool kayit_yaz;                      /* '<Root>/kayit_yaz' */
} ExtY_bms_karta_giden_T;

/* Parameters (default storage) */
struct P_bms_karta_giden_T_ {
  struct_DBqQDwKKp0q3sFTidJ1CGD ekf;   /* Variable: ekf
                                        * Referenced by: '<S1>/Kestirim'
                                        */
};

/* Real-time Model Data Structure */
struct tag_RTM_bms_karta_giden_T {
  const char * volatile errorStatus;
};

/* Block parameters (default storage) */
extern P_bms_karta_giden_T bms_karta_giden_P;

/* Block signals and states (default storage) */
extern DW_bms_karta_giden_T bms_karta_giden_DW;

/* External inputs (root inport signals with default storage) */
extern ExtU_bms_karta_giden_T bms_karta_giden_U;

/* External outputs (root outports fed by signals with default storage) */
extern ExtY_bms_karta_giden_T bms_karta_giden_Y;

/* Model entry point functions */
extern void bms_karta_giden_initialize(void);
extern void bms_karta_giden_step(void);
extern void bms_karta_giden_terminate(void);

/* Real-time Model object */
extern RT_MODEL_bms_karta_giden_T *const bms_karta_giden_M;

/*-
 * The generated code includes comments that allow you to trace directly
 * back to the appropriate location in the model.  The basic format
 * is <system>/block_name, where system is the system number (uniquely
 * assigned by Simulink) and block_name is the name of the block.
 *
 * Use the MATLAB hilite_system command to trace the generated code back
 * to the model.  For example,
 *
 * hilite_system('<S3>')    - opens system 3
 * hilite_system('<S3>/Kp') - opens and selects block Kp which resides in S3
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'bms_karta_giden'
 * '<S1>'   : 'bms_karta_giden/BMS Kestirimi'
 * '<S2>'   : 'bms_karta_giden/BMS Kestirimi/Kestirim'
 */
#endif                                 /* bms_karta_giden_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
