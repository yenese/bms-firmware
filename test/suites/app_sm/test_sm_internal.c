/** @file test_sm_internal.c
 *
 * @brief Dışarıdan ulaşılamayan savunma dalları: bozuk adım değişkenleri ve mandal silmede açık FET denetimi.
 * statemachine.c bu dosyaya #include edilir.
 */

#include "bms/app/state_machine/statemachine.c"
#include "sm_helpers.h"

BMS_TEST(sm_143, "T-APP-SM-143", "Bozulmuş ön şarj adımı DSG ve PRECHG'yi kapatıp baştan başlatılır",
         "REQ-SW-025, REQ-SW-024, K-28")
{
    bsp_fet_on(FET_DSG);
    bsp_fet_on(FET_PRECHG);
    dsg_step = (dsg_step_t)99;

    update_dsg_step(&sm);

    CHECK_FETS(0, 0, 0);
    CHECK_EQ_INT(dsg_step, DSG_OFF);
    CHECK_FALSE(step_timer.active);
}

BMS_TEST(sm_144, "T-APP-SM-144", "Bozulmuş mandal silme adımı PC10'u LOW yapıp boşa döner",
         "REQ-SW-025, REQ-HW-011, K-28")
{
    bsp_latch_reset_on();
    latch_step = (latch_step_t)99;

    update_latch_reset(&sm, true);

    CHECK_FALSE(fake_gpio.latch_reset);
    CHECK_EQ_INT(latch_step, LATCH_IDLE);
    CHECK_FALSE(latch_timer.active);
}

BMS_TEST(sm_145, "T-APP-SM-145", "Mandal silme koşulu herhangi bir FET açıkken sağlanmaz", "REQ-HW-011, K-28")
{
    static const fet_t fets[] = { FET_CHG, FET_DSG, FET_PRECHG };
    size_t i;

    sm_latch_trip_and_wait();
    CHECK_TRUE(latch_reset_ok(&sm, true));

    for (i = 0U; i < (sizeof(fets) / sizeof(fets[0])); i++)
    {
        bsp_fet_on(fets[i]);
        CHECK_FALSE(latch_reset_ok(&sm, true));
        bsp_fet_off(fets[i]);
    }
}
