/** @file bq76952_prot.c
 *
 * @brief BQ76952 yedek koruma eşikleri (SLUUBY2B): COV, CUV, OCC, OTC, OTD.
 *
 * Tüm eşik ve gecikme kodları bms_limits.h ve board.h'teki fiziksel sınırlardan MCU'dan uzağa
 * yuvarlanarak türetilir; _Static_assert sırayı ve TRM aralıklarını derleme zamanında doğrular.
 * OCD1/OCD2/OCD3/SCD kapalı bırakılır. Yazılan her kayıt geri okunup karşılaştırılır.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "bq76952_prot.h"
#include "bq76952_regs.h"
#include "bms_limits.h"
#include "board.h"

#define BQ_VOLT_STEP_TENTH_MV          (506U)
#define BQ_VOLT_DELAY_STEP_TENTH_MS    (33U)
#define BQ_VOLT_DELAY_OFFSET_TENTH_MS  (66U)
#define BQ_VOLT_MARGIN_MV              (90U)
#define BQ_VOLT_DELAY_MARGIN_MS        (1000U)

#define BQ_OCC_MARGIN_MA               (2000U)
#define BQ_OCC_DELAY_MAX_CODE          (127U)
#define BQ_TEMP_DELAY_MARGIN_MS        (2000U)
#define BQ_OTC_MARGIN_DC               (50)
#define BQ_OTD_MARGIN_DC               (30)

#define BQ_CUV_TARGET_MV               ((uint32_t)LIM_CELL_UV_TRIP_MV - BQ_VOLT_MARGIN_MV)
#define BQ_CUV_CODE                    ((BQ_CUV_TARGET_MV * 10U) / BQ_VOLT_STEP_TENTH_MV)
#define BQ_CUV_MV                      ((BQ_CUV_CODE * BQ_VOLT_STEP_TENTH_MV) / 10U)
#define BQ_CUV_REC_HYS_CODE            (2U)

#define BQ_COV_TARGET_MV               ((uint32_t)LIM_CELL_OV_TRIP_MV + BQ_VOLT_MARGIN_MV)
#define BQ_COV_CODE                    (((BQ_COV_TARGET_MV * 10U) + BQ_VOLT_STEP_TENTH_MV - 1U) / BQ_VOLT_STEP_TENTH_MV)
#define BQ_COV_MV                      (((BQ_COV_CODE * BQ_VOLT_STEP_TENTH_MV) + 9U) / 10U)
#define BQ_COV_REC_HYS_CODE            (2U)

#define BQ_VOLT_DELAY_TARGET_TENTH_MS  ((LIM_VOLT_TEMP_TRIP_DELAY_MS + BQ_VOLT_DELAY_MARGIN_MS) * 10U)
#define BQ_VOLT_DELAY_NUM              (BQ_VOLT_DELAY_TARGET_TENTH_MS - BQ_VOLT_DELAY_OFFSET_TENTH_MS)
#define BQ_VOLT_DELAY_CODE             ((BQ_VOLT_DELAY_NUM + BQ_VOLT_DELAY_STEP_TENTH_MS - 1U) / BQ_VOLT_DELAY_STEP_TENTH_MS)
#define BQ_VOLT_DELAY_MS               (((BQ_VOLT_DELAY_CODE * BQ_VOLT_DELAY_STEP_TENTH_MS) + BQ_VOLT_DELAY_OFFSET_TENTH_MS) / 10U)

#define BQ_OCC_STEP_MA                 ((2U * 1000000U) / BOARD_AFE_SHUNT_UOHM)
#define BQ_OCC_TARGET_MA               ((uint32_t)LIM_CHG_OC_TRIP_MA + BQ_OCC_MARGIN_MA)
#define BQ_OCC_CODE                    ((BQ_OCC_TARGET_MA + BQ_OCC_STEP_MA - 1U) / BQ_OCC_STEP_MA)
#define BQ_OCC_MA                      (BQ_OCC_CODE * BQ_OCC_STEP_MA)
#define BQ_OCC_DELAY_CODE              (BQ_OCC_DELAY_MAX_CODE)

#define BQ_OTC_CODE                    ((LIM_CHG_TEMP_HIGH_TRIP_DC + BQ_OTC_MARGIN_DC + 9) / 10)
#define BQ_OTC_REC_CODE                (LIM_CHG_TEMP_HIGH_CLEAR_DC / 10)
#define BQ_OTC_DELAY_S                 ((LIM_VOLT_TEMP_TRIP_DELAY_MS + BQ_TEMP_DELAY_MARGIN_MS + 999U) / 1000U)

#define BQ_OTD_CODE                    ((LIM_DSG_TEMP_HIGH_TRIP_DC + BQ_OTD_MARGIN_DC + 9) / 10)
#define BQ_OTD_REC_CODE                (LIM_DSG_TEMP_HIGH_CLEAR_DC / 10)
#define BQ_OTD_DELAY_S                 ((LIM_VOLT_TEMP_TRIP_DELAY_MS + BQ_TEMP_DELAY_MARGIN_MS + 999U) / 1000U)

#define BQ_PROT_A_VALUE                (BQ76952_PROT_A_OCC | BQ76952_PROT_A_COV | BQ76952_PROT_A_CUV)
#define BQ_PROT_B_VALUE                (BQ76952_PROT_B_OTD | BQ76952_PROT_B_OTC)
#define BQ_PROT_C_VALUE                (0x00U)

_Static_assert((BQ_CUV_CODE >= 20U) && (BQ_CUV_CODE <= 90U), "CUV kodu TRM disi");
_Static_assert(BQ_CUV_MV < (uint32_t)LIM_CELL_UV_TRIP_MV, "BQ CUV MCU'dan dusuk olmali");
_Static_assert((BQ_COV_CODE >= 20U) && (BQ_COV_CODE <= 110U), "COV kodu TRM disi");
_Static_assert(BQ_COV_MV > (uint32_t)LIM_CELL_OV_TRIP_MV, "BQ COV MCU'dan yuksek olmali");
_Static_assert((BQ_VOLT_DELAY_CODE >= 1U) && (BQ_VOLT_DELAY_CODE <= 2047U), "Gerilim gecikme kodu TRM disi");
_Static_assert(BQ_VOLT_DELAY_MS > LIM_VOLT_TEMP_TRIP_DELAY_MS, "BQ gerilim gecikmesi MCU'dan uzun olmali");

_Static_assert((BQ_OCC_CODE >= 2U) && (BQ_OCC_CODE <= 62U), "OCC kodu TRM disi");
_Static_assert(BQ_OCC_MA > (uint32_t)LIM_CHG_OC_TRIP_MA, "BQ OCC MCU'dan yuksek olmali");

_Static_assert((BQ_OTC_CODE >= -40) && (BQ_OTC_CODE <= 120), "OTC kodu TRM disi");
_Static_assert((BQ_OTC_CODE * 10) > LIM_CHG_TEMP_HIGH_TRIP_DC, "BQ OTC MCU'dan yuksek olmali");
_Static_assert(BQ_OTC_REC_CODE < BQ_OTC_CODE, "OTC toparlanma esikten dusuk olmali");
_Static_assert((BQ_OTC_DELAY_S >= 1U) && (BQ_OTC_DELAY_S <= 255U), "OTC gecikmesi TRM disi");
_Static_assert((BQ_OTC_DELAY_S * 1000U) > LIM_VOLT_TEMP_TRIP_DELAY_MS, "BQ OTC gecikmesi MCU'dan uzun olmali");

_Static_assert((BQ_OTD_CODE >= -40) && (BQ_OTD_CODE <= 120), "OTD kodu TRM disi");
_Static_assert((BQ_OTD_CODE * 10) > LIM_DSG_TEMP_HIGH_TRIP_DC, "BQ OTD MCU'dan yuksek olmali");
_Static_assert(BQ_OTD_REC_CODE < BQ_OTD_CODE, "OTD toparlanma esikten dusuk olmali");
_Static_assert((BQ_OTD_DELAY_S >= 1U) && (BQ_OTD_DELAY_S <= 255U), "OTD gecikmesi TRM disi");
_Static_assert((BQ_OTD_DELAY_S * 1000U) > LIM_VOLT_TEMP_TRIP_DELAY_MS, "BQ OTD gecikmesi MCU'dan uzun olmali");

typedef struct
{
    uint16_t addr;
    uint8_t  len;
    uint16_t value;
} dm_entry_t;

static const dm_entry_t prot_entries[] =
{
    { BQ76952_DM_CUV_THRESHOLD,  1U, (uint16_t)BQ_CUV_CODE },
    { BQ76952_DM_CUV_DELAY,      2U, (uint16_t)BQ_VOLT_DELAY_CODE },
    { BQ76952_DM_CUV_REC_HYS,    1U, (uint16_t)BQ_CUV_REC_HYS_CODE },

    { BQ76952_DM_COV_THRESHOLD,  1U, (uint16_t)BQ_COV_CODE },
    { BQ76952_DM_COV_DELAY,      2U, (uint16_t)BQ_VOLT_DELAY_CODE },
    { BQ76952_DM_COV_REC_HYS,    1U, (uint16_t)BQ_COV_REC_HYS_CODE },

    { BQ76952_DM_OCC_THRESHOLD,  1U, (uint16_t)BQ_OCC_CODE },
    { BQ76952_DM_OCC_DELAY,      1U, (uint16_t)BQ_OCC_DELAY_CODE },

    { BQ76952_DM_OTC_THRESHOLD,  1U, (uint16_t)(uint8_t)(int8_t)BQ_OTC_CODE },
    { BQ76952_DM_OTC_DELAY,      1U, (uint16_t)BQ_OTC_DELAY_S },
    { BQ76952_DM_OTC_RECOVERY,   1U, (uint16_t)(uint8_t)(int8_t)BQ_OTC_REC_CODE },

    { BQ76952_DM_OTD_THRESHOLD,  1U, (uint16_t)(uint8_t)(int8_t)BQ_OTD_CODE },
    { BQ76952_DM_OTD_DELAY,      1U, (uint16_t)BQ_OTD_DELAY_S },
    { BQ76952_DM_OTD_RECOVERY,   1U, (uint16_t)(uint8_t)(int8_t)BQ_OTD_REC_CODE },

    { BQ76952_DM_ENABLED_PROT_A, 1U, (uint16_t)BQ_PROT_A_VALUE },
    { BQ76952_DM_ENABLED_PROT_B, 1U, (uint16_t)BQ_PROT_B_VALUE },
    { BQ76952_DM_ENABLED_PROT_C, 1U, (uint16_t)BQ_PROT_C_VALUE }
};

static bms_status_t write_and_verify(const bq76952_dev_t *self, const dm_entry_t *entry)
{
    uint8_t tx[2];
    uint8_t rx[2];
    bms_status_t st;

    tx[0] = (uint8_t)(entry->value & 0xFFU);
    tx[1] = (uint8_t)(entry->value >> 8);

    st = bq76952_subcmd_write(self, entry->addr, tx, entry->len);
    if (st != BMS_OK)
    {
        return st;
    }

    st = bq76952_subcmd_read(self, entry->addr, rx, entry->len);
    if (st != BMS_OK)
    {
        return st;
    }

    if (memcmp(tx, rx, entry->len) != 0)
    {
        return BMS_ERR_COMM;
    }

    return BMS_OK;
}

bms_status_t bq76952_prot_write(const bq76952_dev_t *self)
{
    size_t i;
    bms_status_t st;

    if (self == NULL)
    {
        return BMS_ERR_PARAM;
    }

    for (i = 0U; i < (sizeof(prot_entries) / sizeof(prot_entries[0])); i++)
    {
        st = write_and_verify(self, &prot_entries[i]);
        if (st != BMS_OK)
        {
            return st;
        }
    }

    return BMS_OK;
}
