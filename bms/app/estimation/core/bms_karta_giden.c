/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * File: bms_karta_giden.c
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

#include "bms_karta_giden.h"
#include "bms_kestirim.h"

/* Block signals and states (default storage) */
DW_bms_karta_giden_T bms_karta_giden_DW;

/* External inputs (root inport signals with default storage) */
ExtU_bms_karta_giden_T bms_karta_giden_U;

/* External outputs (root outports fed by signals with default storage) */
ExtY_bms_karta_giden_T bms_karta_giden_Y;

/* Real-time model */
static RT_MODEL_bms_karta_giden_T bms_karta_giden_M_;
RT_MODEL_bms_karta_giden_T *const bms_karta_giden_M = &bms_karta_giden_M_;

/* Model step function */
void bms_karta_giden_step(void)
{
  /* Outputs for Atomic SubSystem: '<Root>/BMS Kestirimi' */
  bms_kestirim();

  /* End of Outputs for SubSystem: '<Root>/BMS Kestirimi' */
}

/* Model initialize function */
void bms_karta_giden_initialize(void)
{
  /* (no initialization code required) */
}

/* Model terminate function */
void bms_karta_giden_terminate(void)
{
  /* (no terminate code required) */
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
