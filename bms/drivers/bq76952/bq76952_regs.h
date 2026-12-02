/** @file bq76952_regs.h
 *
 * @brief BQ76952 direct command, subcommand ve veri belleği adresleri (SLUUBY2B).
 */

#ifndef BQ76952_REGS_H
#define BQ76952_REGS_H

#define BQ76952_I2C_ADDR_7B                (0x08U)
#define BQ76952_XFER_BUF_SIZE              (32U)

#define BQ76952_CMD_SAFETY_ALERT_A         (0x02U)
#define BQ76952_CMD_PF_ALERT_A             (0x0AU)
#define BQ76952_CMD_BATTERY_STATUS         (0x12U)
#define BQ76952_CMD_CELL1_VOLTAGE          (0x14U)
#define BQ76952_CMD_STACK_VOLTAGE          (0x34U)
#define BQ76952_CMD_PACK_VOLTAGE           (0x36U)
#define BQ76952_CMD_LD_VOLTAGE             (0x38U)
#define BQ76952_CMD_CC2_CURRENT            (0x3AU)
#define BQ76952_CMD_SUBCMD                 (0x3EU)
#define BQ76952_CMD_XFER_BUF               (0x40U)
#define BQ76952_CMD_XFER_CHECKSUM          (0x60U)
#define BQ76952_CMD_XFER_LEN               (0x61U)
#define BQ76952_CMD_ALARM_STATUS           (0x62U)
#define BQ76952_CMD_INT_TEMP              (0x68U)
#define BQ76952_CMD_TS1_TEMP               (0x70U)
#define BQ76952_CMD_TS2_TEMP               (0x72U)
#define BQ76952_CMD_TS3_TEMP               (0x74U)

#define BQ76952_SUBCMD_DEVICE_NUMBER       (0x0001U)
#define BQ76952_SUBCMD_DASTATUS5           (0x0075U)
#define BQ76952_SUBCMD_DASTATUS6           (0x0076U)
#define BQ76952_SUBCMD_RESET_PASSQ         (0x0082U)
#define BQ76952_SUBCMD_SET_CFGUPDATE       (0x0090U)
#define BQ76952_SUBCMD_EXIT_CFGUPDATE      (0x0092U)
#define BQ76952_SUBCMD_SWAP_COMM_MODE      (0x29BCU)

#define BQ76952_DM_CC_GAIN                 (0x91A8U)
#define BQ76952_DM_CAPACITY_GAIN           (0x91ACU)
#define BQ76952_DM_REG12_CONFIG            (0x9236U)
#define BQ76952_DM_COMM_TYPE               (0x9239U)
#define BQ76952_DM_DEFAULT_ALARM_MASK      (0x926DU)
#define BQ76952_DM_ALERT_PIN_CONFIG        (0x92FCU)
#define BQ76952_DM_TS1_CONFIG              (0x92FDU)
#define BQ76952_DM_TS2_CONFIG              (0x92FEU)
#define BQ76952_DM_TS3_CONFIG              (0x92FFU)
#define BQ76952_DM_DA_CONFIG               (0x9303U)
#define BQ76952_DM_VCELL_MODE              (0x9304U)
#define BQ76952_DM_FET_OPTIONS             (0x9308U)
#define BQ76952_DM_CHG_PUMP_CONTROL        (0x9309U)

#define BQ76952_DEVICE_NUMBER_ID           (0x7695U)
#define BQ76952_BATTERY_STATUS_CFGUPDATE   (0x01U)
#define BQ76952_COMM_TYPE_I2C_FAST_CRC     (0x12U)
#define BQ76952_DA_USER_AMPS_MASK          (0x03U)
#define BQ76952_DA_USER_AMPS_10MA          (0x02U)
#define BQ76952_DA_USER_VOLTS_CV           (0x04U)

#define BQ76952_VCELL_MODE_VALUE           (0x807FU)
#define BQ76952_FET_OPTIONS_VALUE          (0x00U)
#define BQ76952_CHG_PUMP_CONTROL_VALUE     (0x00U)
#define BQ76952_REG12_CONFIG_VALUE         (0x00U)
#define BQ76952_ALERT_PIN_CONFIG_VALUE     (0x82U)
#define BQ76952_TS_CONFIG_VALUE            (0x07U)
#define BQ76952_DEFAULT_ALARM_MASK_VALUE   (0xE000U)
#define BQ76952_CC_GAIN_CONST              (7.4768f)
#define BQ76952_CAPACITY_GAIN_FACTOR       (298261.6178f)

#define BQ76952_ALARM_SSBC                 (0x8000U)
#define BQ76952_ALARM_SSA                  (0x4000U)
#define BQ76952_ALARM_PF                   (0x2000U)

#define BQ76952_SAFETY_A_SCD               (0x80U)
#define BQ76952_SAFETY_A_OCD2              (0x40U)
#define BQ76952_SAFETY_A_OCD1              (0x20U)
#define BQ76952_SAFETY_A_OCC               (0x10U)
#define BQ76952_SAFETY_A_COV               (0x08U)
#define BQ76952_SAFETY_A_CUV               (0x04U)

#define BQ76952_SAFETY_B_OTF               (0x80U)
#define BQ76952_SAFETY_B_OTINT             (0x40U)
#define BQ76952_SAFETY_B_OTD               (0x20U)
#define BQ76952_SAFETY_B_OTC               (0x10U)
#define BQ76952_SAFETY_B_UTINT             (0x04U)
#define BQ76952_SAFETY_B_UTD               (0x02U)
#define BQ76952_SAFETY_B_UTC               (0x01U)

#define BQ76952_SAFETY_C_OCD3              (0x80U)
#define BQ76952_SAFETY_C_SCDL              (0x40U)
#define BQ76952_SAFETY_C_OCDL              (0x20U)
#define BQ76952_SAFETY_C_COVL              (0x10U)
#define BQ76952_SAFETY_C_PTO               (0x04U)
#define BQ76952_SAFETY_C_HWDF              (0x02U)

#endif /* BQ76952_REGS_H */
