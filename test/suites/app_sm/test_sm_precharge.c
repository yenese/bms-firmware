/** @file test_sm_precharge.c
 *
 * @brief Ön şarj sırası: eşik, 5 ms birlikte açık kalma, 100 ms zaman aşımı, iptal yolları, zaman taşması.
 * Kartta sınanacaklar: KART_TESTLERI 46 (gerçek ön şarj süresi, PACK_N, zaman aşımı).
 */

#include "sm_helpers.h"

static void start_precharge(void)
{
    sm_boot();
    sm.pack_n_mv = PACK_UNCHARGED_MV;
    sm_step(0U);
    CHECK_FETS(1, 0, 1);
}

BMS_TEST(sm_072, "T-APP-SM-072", "PACK_N 2000 mV iken ön şarj bitmiş sayılmaz",
         "K-28, Şartname §2.2, KART_TESTLERI 46")
{
    start_precharge();
    sm.pack_n_mv = 2000U;

    sm_step(1U);

    CHECK_FETS(1, 0, 1);
}

BMS_TEST(sm_073, "T-APP-SM-073", "PACK_N 1999 mV olunca DSG açılır ve PRECHG ile birlikte açık kalır",
         "K-28, Şartname §2.2, KART_TESTLERI 46")
{
    start_precharge();
    sm.pack_n_mv = 1999U;

    sm_step(1U);

    CHECK_FETS(1, 1, 1);
}

BMS_TEST(sm_074, "T-APP-SM-074", "DSG açıldıktan 4 ms sonra PRECHG hâlâ açıktır", "K-28, Şartname §2.2")
{
    start_precharge();
    sm.pack_n_mv = 0U;
    sm_step(10U);

    sm_step(4U);

    CHECK_FETS(1, 1, 1);
}

BMS_TEST(sm_075, "T-APP-SM-075", "DSG açıldıktan 5 ms sonra PRECHG kapanır, DSG açık kalır", "K-28, Şartname §2.2")
{
    start_precharge();
    sm.pack_n_mv = 0U;
    sm_step(10U);

    sm_step(5U);

    CHECK_FETS(1, 1, 0);
}

BMS_TEST(sm_076, "T-APP-SM-076", "FET sırası PRECHG açık, DSG açık, PRECHG kapalıdır",
         "K-28, Şartname §2.2")
{
    start_precharge();
    sm.pack_n_mv = 0U;
    sm_step(20U);
    sm_step(5U);

    CHECK_EQ_UINT(fake_gpio.fet_log_count, 4U);
    CHECK_EQ_INT(fake_gpio.fet_log[1].fet, FET_PRECHG);
    CHECK_TRUE(fake_gpio.fet_log[1].on);
    CHECK_EQ_INT(fake_gpio.fet_log[2].fet, FET_DSG);
    CHECK_TRUE(fake_gpio.fet_log[2].on);
    CHECK_EQ_INT(fake_gpio.fet_log[3].fet, FET_PRECHG);
    CHECK_FALSE(fake_gpio.fet_log[3].on);
}

BMS_TEST(sm_077, "T-APP-SM-077", "Yük yokken (PACK_N baştan 0) DSG aynı çağrıda açılır, PRECHG 5 ms sonra kapanır",
         "K-28, KART_TESTLERI 46")
{
    sm_boot();
    sm_step(0U);
    CHECK_FETS(1, 1, 1);

    sm_step(5U);

    CHECK_FETS(1, 1, 0);
}

BMS_TEST(sm_078, "T-APP-SM-078", "Ön şarj 99 ms'de henüz zaman aşımına uğramaz",
         "K-28, Şartname §2.2, KART_TESTLERI 46")
{
    start_precharge();

    sm_step(99U);

    CHECK_FETS(1, 0, 1);
    CHECK_FALSE(statemachine_prechg_timed_out());
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_079, "T-APP-SM-079", "Ön şarj 100 ms'de bitmezse PRECHG kapanır, DSG açılmaz, bayraklar kurulur",
         "REQ-SYS-009, K-28, Şartname §2.2, KART_TESTLERI 46")
{
    start_precharge();

    sm_step(100U);

    CHECK_FETS(1, 0, 0);
    CHECK_TRUE(statemachine_prechg_timed_out());
    CHECK_TRUE(statemachine_fault_waiting());
}

BMS_TEST(sm_080, "T-APP-SM-080", "PACK_N tam 100 ms anında eşiğin altına inerse zaman aşımı yerine DSG açılır",
         "K-28")
{
    start_precharge();
    sm.pack_n_mv = 100U;

    sm_step(100U);

    CHECK_FETS(1, 1, 1);
    CHECK_FALSE(statemachine_prechg_timed_out());
}

BMS_TEST(sm_081, "T-APP-SM-081", "Zaman aşımından sonra PACK_N düşse de otomatik tekrar deneme yapılmaz",
         "K-28, KART_TESTLERI 46")
{
    start_precharge();
    sm_step(100U);

    sm.pack_n_mv = 0U;
    sm_run(1000U);

    CHECK_FETS(1, 0, 0);
    CHECK_EQ_UINT(fake_gpio.fet_rise_count[FET_PRECHG], 1U);
}

BMS_TEST(sm_082, "T-APP-SM-082", "Zaman aşımından sonra DSG ON ön şarjı yeniden başlatır ve bayrakları siler",
         "K-28, KART_TESTLERI 46")
{
    start_precharge();
    sm_step(100U);

    sm_command(CMD_DSG_ON);

    CHECK_FETS(1, 0, 1);
    CHECK_FALSE(statemachine_prechg_timed_out());
    CHECK_FALSE(statemachine_fault_waiting());
}

BMS_TEST(sm_083, "T-APP-SM-083", "Zaman aşımından sonra ALL ON da zaman aşımı bayrağını siler", "K-28")
{
    start_precharge();
    sm_step(100U);

    sm_command(CMD_ALL_ON);

    CHECK_FALSE(statemachine_prechg_timed_out());
    CHECK_FETS(1, 0, 1);
}

BMS_TEST(sm_084, "T-APP-SM-084", "CHG ON, DSG OFF ve ALL OFF zaman aşımı bayrağını silmez", "K-28")
{
    start_precharge();
    sm_step(100U);

    sm_command(CMD_CHG_ON);
    sm_command(CMD_DSG_OFF);
    sm_command(CMD_ALL_OFF);

    CHECK_TRUE(statemachine_prechg_timed_out());
}

BMS_TEST(sm_085, "T-APP-SM-085", "Reddedilen DSG ON zaman aşımı bayrağını silmez", "K-28")
{
    start_precharge();
    sm_step(100U);
    sm.faults = PROT_CELL_UV;
    sm_command(CMD_DSG_ON);
    sm.faults = 0U;
    sm.bq_valid = false;
    sm_command(CMD_DSG_ON);

    CHECK_TRUE(statemachine_prechg_timed_out());
}

BMS_TEST(sm_086, "T-APP-SM-086", "Yeniden denenen ön şarj yine 100 ms sonra zaman aşımına uğrar", "K-28")
{
    start_precharge();
    sm_step(100U);
    sm_command(CMD_DSG_ON);

    sm_step(99U);
    CHECK_FETS(1, 0, 1);
    sm_step(1U);

    CHECK_FETS(1, 0, 0);
    CHECK_TRUE(statemachine_prechg_timed_out());
}

BMS_TEST(sm_087, "T-APP-SM-087", "ADC verisi geçersizken PACK_N düşük okunsa da DSG açılmaz ve zaman aşımı olur",
         "REQ-SW-025, K-28")
{
    start_precharge();
    sm.adc_valid = false;
    sm.pack_n_mv = 0U;

    sm_step(50U);
    CHECK_FETS(1, 0, 1);
    sm_step(50U);

    CHECK_FETS(1, 0, 0);
    CHECK_TRUE(statemachine_prechg_timed_out());
}

BMS_TEST(sm_088, "T-APP-SM-088", "Başlamış ön şarjda devir kararı yalnız ADC geçerliliğine bakar", "K-28")
{
    start_precharge();
    sm.bq_valid = false;
    sm.pack_n_mv = 0U;

    sm_step(1U);

    CHECK_FETS(1, 1, 1);
}

BMS_TEST(sm_089, "T-APP-SM-089", "Ön şarj sürerken deşarj arızası gelirse PRECHG hemen kapanır, DSG açılmaz",
         "REQ-SYS-009, K-28")
{
    start_precharge();
    sm.faults = PROT_CELL_UV;
    sm.pack_n_mv = 0U;

    sm_step(1U);

    CHECK_FETS(1, 0, 0);
    CHECK_EQ_UINT(fake_gpio.fet_rise_count[FET_DSG], 0U);
}

BMS_TEST(sm_090, "T-APP-SM-090", "Deşarjı kapatan her bit süren ön şarjı iptal eder", "REQ-SYS-009, K-28")
{
    static const prot_faults_t bits[] = { PROT_CELL_UV, PROT_I2T, PROT_OC_INST, PROT_ADC_FAULT, PROT_DSG_UT,
                                          PROT_DSG_OT, PROT_SHUNT_OPEN, PROT_BQ_FAULT, PROT_BQ_ALARM };
    size_t i;

    start_precharge();
    for (i = 0U; i < (sizeof(bits) / sizeof(bits[0])); i++)
    {
        sm.faults = bits[i];
        sm_step(1U);
        CHECK_FALSE(bsp_fet_is_on(FET_PRECHG));
        CHECK_FALSE(bsp_fet_is_on(FET_DSG));
        sm.faults = 0U;
        sm_command(CMD_DSG_ON);
        CHECK_TRUE(bsp_fet_is_on(FET_PRECHG));
    }
}

BMS_TEST(sm_091, "T-APP-SM-091", "Şarjı kapatan arıza süren ön şarjı bozmaz", "K-28")
{
    start_precharge();
    sm.faults = PROT_CELL_OV;
    sm.pack_n_mv = 0U;

    sm_step(1U);

    CHECK_FETS(0, 1, 1);
}

BMS_TEST(sm_092, "T-APP-SM-092", "İptal edilen ön şarjın süresi yeni denemeye taşınmaz", "K-28")
{
    start_precharge();
    sm_step(90U);
    sm.faults = PROT_CELL_UV;
    sm_step(1U);
    sm.faults = 0U;
    sm_step(1U);

    sm_step(99U);

    CHECK_FETS(1, 0, 1);
    CHECK_FALSE(statemachine_prechg_timed_out());
}

BMS_TEST(sm_093, "T-APP-SM-093", "Devir sırasında deşarj arızası gelirse DSG ve PRECHG birlikte kapanır",
         "REQ-SYS-009, K-28")
{
    start_precharge();
    sm.pack_n_mv = 0U;
    sm_step(1U);
    CHECK_FETS(1, 1, 1);
    sm.faults = PROT_OC_INST;

    sm_step(1U);

    CHECK_FETS(1, 0, 0);
}

BMS_TEST(sm_094, "T-APP-SM-094", "Ön şarj sırasında DSG OFF ön şarjı iptal eder ve sonradan DSG açılmaz", "K-28")
{
    start_precharge();
    sm_command(CMD_DSG_OFF);

    sm.pack_n_mv = 0U;
    sm_run(200U);

    CHECK_FETS(1, 0, 0);
    CHECK_FALSE(statemachine_prechg_timed_out());
}

BMS_TEST(sm_095, "T-APP-SM-095", "Ön şarj sırasında ALL OFF üç FET'i kapatır ve zaman aşımı oluşmaz", "K-28")
{
    start_precharge();

    sm_command(CMD_ALL_OFF);
    sm_run(200U);

    CHECK_FETS(0, 0, 0);
    CHECK_FALSE(statemachine_prechg_timed_out());
}

BMS_TEST(sm_096, "T-APP-SM-096", "Ön şarj sırasında Katman 2 tetiklenirse üç FET kapanır, zaman aşımı oluşmaz",
         "REQ-HW-011, K-28, KART_TESTLERI 48")
{
    start_precharge();
    sm_l2(true);

    sm_step(1U);
    sm.pack_n_mv = 0U;
    sm_step(200U);

    CHECK_FETS(0, 0, 0);
    CHECK_FALSE(statemachine_prechg_timed_out());
}

BMS_TEST(sm_097, "T-APP-SM-097", "Ön şarj sürerken gelen DSG ON süreyi yeniden başlatmaz", "K-28")
{
    start_precharge();
    sm_step(60U);
    sm_command(CMD_DSG_ON);

    sm_step(39U);

    CHECK_FETS(1, 0, 0);
    CHECK_TRUE(statemachine_prechg_timed_out());
}

BMS_TEST(sm_098, "T-APP-SM-098", "DSG açıkken gelen DSG ON ön şarjı yeniden başlatmaz", "K-28")
{
    sm_open_all();
    sm.pack_n_mv = PACK_UNCHARGED_MV;

    sm_command(CMD_DSG_ON);
    sm_run(200U);

    CHECK_FETS(1, 1, 0);
    CHECK_EQ_UINT(fake_gpio.fet_rise_count[FET_PRECHG], 1U);
}

BMS_TEST(sm_099, "T-APP-SM-099", "DSG açıkken PACK_N yükselse de FET'ler değişmez", "K-28")
{
    sm_open_all();
    sm.pack_n_mv = PACK_UNCHARGED_MV;

    sm_run(500U);

    CHECK_FETS(1, 1, 0);
}

BMS_TEST(sm_100, "T-APP-SM-100", "Zaman sayacı taşarken 100 ms zaman aşımı ve 5 ms devir doğru ölçülür",
         "REQ-SW-025, K-28")
{
    sm_boot();
    sm.now_ms = UINT32_MAX - 50U;
    sm.pack_n_mv = PACK_UNCHARGED_MV;
    sm_step(0U);

    sm_step(99U);
    CHECK_FETS(1, 0, 1);
    sm.pack_n_mv = 0U;
    sm_step(0U);
    CHECK_FETS(1, 1, 1);
    sm_step(4U);
    CHECK_FETS(1, 1, 1);
    sm_step(1U);

    CHECK_FETS(1, 1, 0);
}
