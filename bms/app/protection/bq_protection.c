/** @file bq_protection.c
 *
 * @brief BQ76952 Safety A/B/C ve PF durum bayraklarını prot_faults_t bitlerine eşler.
 */

#include <stddef.h>

#include "bq_protection.h"
#include "bq76952_regs.h"

typedef struct
{
    uint8_t       bq_mask;
    prot_faults_t prot_bit;
} bq_fault_map_t;

static const bq_fault_map_t safety_a_map[] =
{
    { BQ76952_SAFETY_A_COV,  PROT_CELL_OV  },
    { BQ76952_SAFETY_A_CUV,  PROT_CELL_UV  },
    { BQ76952_SAFETY_A_OCC,  PROT_CHG_OC   },
    { BQ76952_SAFETY_A_OCD1, PROT_OC_INST  },
    { BQ76952_SAFETY_A_OCD2, PROT_OC_INST  },
    { BQ76952_SAFETY_A_SCD,  PROT_OC_INST  }
};

static const bq_fault_map_t safety_b_map[] =
{
    { BQ76952_SAFETY_B_UTC,   PROT_CHG_UT   },
    { BQ76952_SAFETY_B_OTC,   PROT_CHG_OT   },
    { BQ76952_SAFETY_B_UTD,   PROT_DSG_UT   },
    { BQ76952_SAFETY_B_OTD,   PROT_DSG_OT   },
    { BQ76952_SAFETY_B_UTINT, PROT_BQ_ALARM },
    { BQ76952_SAFETY_B_OTINT, PROT_BQ_ALARM },
    { BQ76952_SAFETY_B_OTF,   PROT_BQ_ALARM }
};

static const bq_fault_map_t safety_c_map[] =
{
    { BQ76952_SAFETY_C_OCD3, PROT_OC_INST  },
    { BQ76952_SAFETY_C_SCDL, PROT_OC_INST  },
    { BQ76952_SAFETY_C_OCDL, PROT_OC_INST  },
    { BQ76952_SAFETY_C_COVL, PROT_BQ_ALARM },
    { BQ76952_SAFETY_C_PTO,  PROT_BQ_ALARM },
    { BQ76952_SAFETY_C_HWDF, PROT_BQ_ALARM }
};

static prot_faults_t alarm_bits = 0U;

static prot_faults_t map_byte(uint8_t status, const bq_fault_map_t *map, size_t count)
{
    prot_faults_t bits = 0U;
    uint8_t covered = 0U;
    size_t i;

    for (i = 0U; i < count; i++)
    {
        covered |= map[i].bq_mask;
        if ((status & map[i].bq_mask) != 0U)
        {
            bits |= map[i].prot_bit;
        }
    }

    if ((status & (uint8_t)(~covered)) != 0U)
    {
        bits |= PROT_BQ_ALARM;
    }

    return bits;
}

void bq_protection_init(void)
{
    alarm_bits = 0U;
}

void bq_protection_step(const meas_bq_alarm_t *alarm_data, prot_faults_t *faults)
{
    prot_faults_t bits = 0U;

    if ((alarm_data == NULL) || (faults == NULL))
    {
        return;
    }

    if (alarm_data->valid)
    {
        bits |= map_byte(alarm_data->safety_a, safety_a_map, sizeof(safety_a_map) / sizeof(safety_a_map[0]));
        bits |= map_byte(alarm_data->safety_b, safety_b_map, sizeof(safety_b_map) / sizeof(safety_b_map[0]));
        bits |= map_byte(alarm_data->safety_c, safety_c_map, sizeof(safety_c_map) / sizeof(safety_c_map[0]));

        if ((alarm_data->pf_a | alarm_data->pf_b | alarm_data->pf_c | alarm_data->pf_d) != 0U)
        {
            bits |= PROT_BQ_ALARM;
        }

        alarm_bits = bits;
    }

    *faults = alarm_bits;
}
