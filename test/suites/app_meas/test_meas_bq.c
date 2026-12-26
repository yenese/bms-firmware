/** @file test_meas_bq.c
 *
 * @brief measurement.c BQ76952 yolu (gerçek sürücü, sahte BQ): okuma sırası, birimler, makullük aralıkları,
 * haberleşme hatası sayacı, yeniden init ve kurtarma, TS2/TS3, alarm okuma ve PC11.
 *
 * PC'de sınanamayan, kartta sınanacaklar (docs/KART_TESTLERI.md): 1 (CRC'ye geçiş), 8 (akım işareti), 9 (hücre
 * giriş listesi), 10 ve 11 (BQ açıkken MCU reset), 15 (sıcaklıklar), 19 (ALERT pini), 37 (init ve tur süresi),
 * 72 (NTC2/NTC3), 73 (takılan BQ'nun PC12 ile başlatılması).
 */

#include <string.h>

#include "bms_test.h"
#include "bq76952_regs.h"
#include "fake_bq76952.h"
#include "fake_bsp.h"
#include "measurement.h"

static meas_bq_t       bq;
static meas_bq_alarm_t alarm;

BMS_TEST_SETUP()
{
    measurement_init();
    memset(&bq, 0, sizeof(bq));
    memset(&alarm, 0, sizeof(alarm));
}

static void step(void)
{
    measurement_bq_step(&bq);
}

static void steps(uint32_t count)
{
    uint32_t i;

    for (i = 0U; i < count; i++)
    {
        step();
    }
}

static void start(void)
{
    step();
    CHECK_TRUE(bq.valid);
}

static void break_bus(void)
{
    fake_bq.stuck = true;
    fake_bq.stuck_clears_on_bq_reset = false;
}

static void set_cells(const uint16_t mv[8])
{
    int32_t sum = 0;
    uint32_t i;

    fake_bq_set_board_cells(mv);
    for (i = 0U; i < 8U; i++)
    {
        sum += mv[i];
    }
    fake_bq.stack_mv = sum;
}

static void set_one_cell(uint32_t index, uint16_t value)
{
    uint16_t mv[8] = { 3300, 3300, 3300, 3300, 3300, 3300, 3300, 3300 };

    mv[index] = value;
    set_cells(mv);
}

static void check_all_zero(void)
{
    meas_bq_t zero;

    memset(&zero, 0, sizeof(zero));
    CHECK_FALSE(bq.valid);
    CHECK_MEM_EQ(&bq, &zero, sizeof(zero));
}

BMS_TEST(m019, "T-APP-MEAS-019", "İlk BQ adımı AFE'yi init eder ve aynı turda geçerli ölçüm verir", "REQ-SW-020, REQ-PRT-005, K-25")
{
    step();

    CHECK_TRUE(bq.valid);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(BQ76952_SUBCMD_SET_CFGUPDATE), 1U);
    CHECK_TRUE(fake_bq.crc_active);
    CHECK_EQ_UINT(bq.cell_mv[0], 3300U);
    CHECK_EQ_UINT(bq.stack_mv, 26400U);
}

BMS_TEST(m020, "T-APP-MEAS-020", "Hazır BQ sonraki turlarda yeniden init edilmez", "K-25")
{
    steps(50U);

    CHECK_EQ_UINT(fake_bq_subcmd_seen(BQ76952_SUBCMD_SET_CFGUPDATE), 1U);
}

BMS_TEST(m021, "T-APP-MEAS-021", "8 hücre kart eşlemesine göre (VC1-VC7, VC16) sırayla mV olarak gelir", "REQ-PRT-005, K-25")
{
    const uint16_t mv[8] = { 3001, 3102, 3203, 3304, 3405, 3506, 3207, 3608 };
    uint32_t i;

    set_cells(mv);
    fake_bq.cell_mv[7] = 0;
    step();

    CHECK_TRUE(bq.valid);
    for (i = 0U; i < 8U; i++)
    {
        CHECK_EQ_UINT(bq.cell_mv[i], mv[i]);
    }
}

BMS_TEST(m022, "T-APP-MEAS-022", "BQ akımı işaretiyle mA gelir (şarj +, deşarj -)", "REQ-PRT-006, K-25")
{
    fake_bq.current_ma = 9870;
    step();
    CHECK_EQ_INT(bq.current_ma, 9870);
    fake_bq.current_ma = -84000;
    step();
    CHECK_EQ_INT(bq.current_ma, -84000);
}

BMS_TEST(m023, "T-APP-MEAS-023", "Geçen yük mAh ve süre saniye olarak gelir", "K-25")
{
    start();
    fake_bq.passq_userah = -123;
    fake_bq.passq_time_s = 4567U;
    step();

    CHECK_EQ_INT(bq.passed_charge_mah, -1230);
    CHECK_EQ_UINT(bq.passed_time_s, 4567U);
}

BMS_TEST(m024, "T-APP-MEAS-024", "İç sıcaklık ve TS1 0,1 °C olarak kendi indekslerine yazılır", "REQ-PRT-007, K-26")
{
    fake_bq.temp_dc[FAKE_BQ_TEMP_INT] = 312;
    fake_bq.temp_dc[FAKE_BQ_TEMP_TS1] = -123;
    step();

    CHECK_EQ_INT(bq.temp_dc[MEAS_TEMP_INT], 312);
    CHECK_EQ_INT(bq.temp_dc[MEAS_TEMP_TS1], -123);
}

BMS_TEST(m025, "T-APP-MEAS-025", "measurement zaman damgasını ve dengeleme bayrağını doldurmaz (0 yazar)", "K-25, K-29")
{
    memset(&bq, 0xFF, sizeof(bq));
    step();

    CHECK_EQ_UINT(bq.time_ms, 0U);
    CHECK_FALSE(bq.measured_while_balancing);
}

BMS_TEST(m026, "T-APP-MEAS-026", "Tur başına TS2 ya da TS3'ten yalnız biri okunur: ilk turda TS2, ikinci turda TS3", "K-25")
{
    fake_bq.temp_dc[FAKE_BQ_TEMP_TS2] = 111;
    fake_bq.temp_dc[FAKE_BQ_TEMP_TS3] = 222;
    step();
    CHECK_EQ_INT(bq.ntc_dc[MEAS_NTC_TS2], 111);
    CHECK_EQ_INT(bq.ntc_dc[MEAS_NTC_TS3], MEAS_NTC_NONE);
    step();
    CHECK_EQ_INT(bq.ntc_dc[MEAS_NTC_TS3], 222);
    fake_bq.temp_dc[FAKE_BQ_TEMP_TS2] = 333;
    fake_bq.temp_dc[FAKE_BQ_TEMP_TS3] = 444;
    step();
    CHECK_EQ_INT(bq.ntc_dc[MEAS_NTC_TS2], 333);
    CHECK_EQ_INT(bq.ntc_dc[MEAS_NTC_TS3], 222);
}

BMS_TEST(m027, "T-APP-MEAS-027", "TS2 -40,0 ve 100,0 °C'de değer verir, bir adım dışında NONE olur ve tur geçerli kalır", "REQ-PRT-012, K-25")
{
    const int16_t value[4] = { -400, 1000, -401, 1001 };
    const int16_t expected[4] = { -400, 1000, MEAS_NTC_NONE, MEAS_NTC_NONE };
    uint32_t i;

    for (i = 0U; i < 4U; i++)
    {
        fake_bq.temp_dc[FAKE_BQ_TEMP_TS2] = value[i];
        fake_bq.temp_dc[FAKE_BQ_TEMP_TS3] = value[i];
        step();
        CHECK_TRUE(bq.valid);
        CHECK_EQ_INT(bq.ntc_dc[i % 2U], expected[i]);
    }
}

BMS_TEST(m028, "T-APP-MEAS-028", "Bir turda 11 I2C işlemi yapılır (hücreler tek blok, TS2/TS3'ten biri)", "REQ-SW-019, K-25")
{
    uint32_t before;

    start();
    before = fake_bq.transaction_count;
    step();

    CHECK_EQ_UINT(fake_bq.transaction_count - before, 11U);
}

BMS_TEST(m029, "T-APP-MEAS-029", "Her okuma adımında (hücre, stack, akım, yük, sıcaklıklar, NTC) hata olursa tur geçersiz ve sıfırdır", "REQ-PRT-012, REQ-SW-010, K-25")
{
    int32_t n;

    start();
    for (n = 0; n <= 10; n++)
    {
        fake_bq.fail_after = n;
        step();
        check_all_zero();
        fake_bq.fail_after = -1;
        step();
        CHECK_TRUE(bq.valid);
    }
}

BMS_TEST(m030, "T-APP-MEAS-030", "İlk başarısız okumada tur bırakılır (hücre hatasından sonra başka okuma yok)", "K-25")
{
    uint32_t before;

    start();
    before = fake_bq.transaction_count;
    fake_bq.fail_count = 1U;
    step();

    CHECK_EQ_UINT(fake_bq.transaction_count - before, 1U);
    check_all_zero();
}

BMS_TEST(m031, "T-APP-MEAS-031", "Okunan veride CRC hatası turu geçersiz yapar", "REQ-PRT-012, REQ-SW-025, K-25")
{
    start();
    fake_bq.corrupt_read_crc_count = 1U;
    step();

    check_all_zero();
}

BMS_TEST(m032, "T-APP-MEAS-032", "Negatif hücre ya da stack okuması turu geçersiz yapar", "REQ-PRT-012, K-25")
{
    start();
    fake_bq.cell_mv[2] = -5;
    step();
    check_all_zero();
    fake_bq.cell_mv[2] = 3300;
    fake_bq.stack_mv = -100;
    step();
    check_all_zero();
}

BMS_TEST(m033, "T-APP-MEAS-033", "Her hücre için 500 mV geçerli, 499 mV geçersizdir", "REQ-PRT-012, K-25")
{
    uint32_t i;

    start();
    for (i = 0U; i < 8U; i++)
    {
        set_one_cell(i, 500U);
        step();
        CHECK_TRUE(bq.valid);
        set_one_cell(i, 499U);
        step();
        check_all_zero();
    }
}

BMS_TEST(m034, "T-APP-MEAS-034", "Her hücre için 4500 mV geçerli, 4501 mV geçersizdir", "REQ-PRT-012, K-25")
{
    uint32_t i;

    start();
    for (i = 0U; i < 8U; i++)
    {
        set_one_cell(i, 4500U);
        step();
        CHECK_TRUE(bq.valid);
        set_one_cell(i, 4501U);
        step();
        check_all_zero();
    }
}

BMS_TEST(m035, "T-APP-MEAS-035", "Hücre toplamı ile stack farkı +1000 mV geçerli, +1001 mV geçersizdir", "REQ-PRT-012, K-25")
{
    start();
    fake_bq.stack_mv = 25400;
    step();
    CHECK_TRUE(bq.valid);
    fake_bq.cell_mv[0] = 3301;
    step();
    check_all_zero();
}

BMS_TEST(m036, "T-APP-MEAS-036", "Hücre toplamı ile stack farkı -1000 mV geçerli, -1001 mV geçersizdir", "REQ-PRT-012, K-25")
{
    start();
    fake_bq.stack_mv = 27400;
    step();
    CHECK_TRUE(bq.valid);
    fake_bq.cell_mv[0] = 3299;
    step();
    check_all_zero();
}

BMS_TEST(m037, "T-APP-MEAS-037", "İç sıcaklık ve TS1 -40,0 ile 100,0 °C'de geçerli, bir adım dışında tur geçersizdir", "REQ-PRT-007, REQ-PRT-012, K-25")
{
    const fake_bq_temp_t sensor[2] = { FAKE_BQ_TEMP_INT, FAKE_BQ_TEMP_TS1 };
    uint32_t i;

    start();
    for (i = 0U; i < 2U; i++)
    {
        fake_bq.temp_dc[sensor[i]] = -400;
        step();
        CHECK_TRUE(bq.valid);
        fake_bq.temp_dc[sensor[i]] = -401;
        step();
        check_all_zero();
        fake_bq.temp_dc[sensor[i]] = 1000;
        step();
        CHECK_TRUE(bq.valid);
        fake_bq.temp_dc[sensor[i]] = 1001;
        step();
        check_all_zero();
        fake_bq.temp_dc[sensor[i]] = 250;
    }
}

BMS_TEST(m038, "T-APP-MEAS-038", "Makul olmayan veri 40 tur sürse de BQ yeniden init edilmez", "K-25, K-28")
{
    start();
    fake_bq.cell_mv[0] = 100;
    steps(40U);

    CHECK_EQ_UINT(fake_bq_subcmd_seen(BQ76952_SUBCMD_SET_CFGUPDATE), 1U);
    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 0U);
}

BMS_TEST(m039, "T-APP-MEAS-039", "Açılışta BQ yanıt vermezse tur geçersiz olur ve PC12 darbesi ile I2C sıfırlaması yapılır", "REQ-SW-020, REQ-SW-025, K-28")
{
    break_bus();
    step();

    check_all_zero();
    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 1U);
    CHECK_EQ_UINT(fake_i2c.reset_count, 1U);
}

BMS_TEST(m040, "T-APP-MEAS-040", "Başarısız init sonrası 7 tur I2C'ye dokunulmaz, 8. turda (~0,5 s) yeniden denenir", "K-28")
{
    uint32_t before;
    uint32_t i;

    break_bus();
    step();
    before = fake_bq.transaction_count;
    for (i = 0U; i < 7U; i++)
    {
        step();
        check_all_zero();
    }
    CHECK_EQ_UINT(fake_bq.transaction_count, before);
    step();
    CHECK(fake_bq.transaction_count > before);
    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 2U);
}

BMS_TEST(m041, "T-APP-MEAS-041", "Deneme sınırı yoktur: BQ uzun süre yoksa her 8 turda bir kurtarma sürer", "K-28")
{
    break_bus();
    steps(801U);

    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 101U);
}

BMS_TEST(m042, "T-APP-MEAS-042", "BQ sonradan yanıt verince bir sonraki deneme turunda init olur ve ölçüm geçerli olur", "K-28")
{
    break_bus();
    step();
    fake_bq.stuck = false;
    steps(7U);
    check_all_zero();
    step();

    CHECK_TRUE(bq.valid);
}

BMS_TEST(m043, "T-APP-MEAS-043", "15 ardışık iletişim hatasında init yenilenmez, 16.'dan sonraki turda (~1 s) yenilenir", "K-28")
{
    start();
    break_bus();
    steps(15U);
    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 0U);
    step();
    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 0U);
    step();
    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 1U);
}

BMS_TEST(m044, "T-APP-MEAS-044", "15 hatadan sonra gelen tek başarılı tur sayacı sıfırlar", "K-28")
{
    start();
    fake_bq.stuck = true;
    steps(15U);
    fake_bq.stuck = false;
    step();
    CHECK_TRUE(bq.valid);
    fake_bq.stuck = true;
    steps(15U);
    fake_bq.stuck = false;
    step();

    CHECK_TRUE(bq.valid);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(BQ76952_SUBCMD_SET_CFGUPDATE), 1U);
}

BMS_TEST(m045, "T-APP-MEAS-045", "16 hatadan sonra hat düzelmişse sonraki turda yeniden init ve geçerli ölçüm, PC12 darbesi yok", "K-28")
{
    start();
    fake_bq.stuck = true;
    steps(16U);
    fake_bq.stuck = false;
    step();

    CHECK_TRUE(bq.valid);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(BQ76952_SUBCMD_SET_CFGUPDATE), 2U);
    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 0U);
}

BMS_TEST(m046, "T-APP-MEAS-046", "Takılı hat PC12 darbesiyle açılırsa BQ yeniden init edilip ölçüm geri gelir", "K-28, REQ-SW-025")
{
    start();
    fake_bq.stuck = true;
    steps(17U);
    CHECK_EQ_UINT(fake_gpio.bq_reset_count, 1U);
    steps(7U);
    check_all_zero();
    step();

    CHECK_TRUE(bq.valid);
}

BMS_TEST(m047, "T-APP-MEAS-047", "Yeniden init sonrası eski TS2/TS3 değerleri silinir", "K-25")
{
    steps(2U);
    CHECK_EQ_INT(bq.ntc_dc[MEAS_NTC_TS3], 250);
    fake_bq.stuck = true;
    steps(16U);
    fake_bq.stuck = false;
    step();

    CHECK_EQ_INT(bq.ntc_dc[MEAS_NTC_TS2], 250);
    CHECK_EQ_INT(bq.ntc_dc[MEAS_NTC_TS3], MEAS_NTC_NONE);
}

BMS_TEST(m048, "T-APP-MEAS-048", "measurement_bq_step NULL ile çağrılınca BQ'ya erişmez", "REQ-SW-010")
{
    measurement_bq_step(NULL);

    CHECK_EQ_UINT(fake_bq.transaction_count, 0U);
}

BMS_TEST(m049, "T-APP-MEAS-049", "BQ hazır değilken alarm adımı I2C'ye dokunmaz, çıktı sıfır ve geçersizdir", "REQ-PRT-012, K-28")
{
    memset(&alarm, 0xFF, sizeof(alarm));
    measurement_bq_alarm_step(&alarm);

    CHECK_FALSE(alarm.valid);
    CHECK_EQ_UINT(alarm.alarm_status, 0U);
    CHECK_EQ_UINT(alarm.safety_a, 0U);
    CHECK_EQ_UINT(fake_bq.transaction_count, 0U);
}

BMS_TEST(m050, "T-APP-MEAS-050", "Alarm yok ve PC11 yüksekken yalnız ALARM_STATUS okunur, sonuç geçerlidir", "K-28")
{
    uint32_t before;

    start();
    before = fake_bq.transaction_count;
    fake_bq.safety_status_a = BQ76952_SAFETY_A_COV;
    measurement_bq_alarm_step(&alarm);

    CHECK_TRUE(alarm.valid);
    CHECK_EQ_UINT(alarm.safety_a, 0U);
    CHECK_EQ_UINT(fake_bq.transaction_count - before, 1U);
}

BMS_TEST(m051, "T-APP-MEAS-051", "SSA, SSBC ve PF alarm bitlerinin her biri Safety ve PF okumasını tetikler", "REQ-PRT-012, K-28")
{
    const uint16_t bits[3] = { BQ76952_ALARM_SSA, BQ76952_ALARM_SSBC, BQ76952_ALARM_PF };
    uint32_t i;

    start();
    fake_bq.safety_status_a = 0x11U;
    fake_bq.safety_status_b = 0x22U;
    fake_bq.safety_status_c = 0x44U;
    fake_bq.pf[1] = 0x01U;
    fake_bq.pf[3] = 0x02U;
    fake_bq.pf[5] = 0x03U;
    fake_bq.pf[7] = 0x04U;
    for (i = 0U; i < 3U; i++)
    {
        fake_bq.alarm_status = bits[i];
        measurement_bq_alarm_step(&alarm);
        CHECK_TRUE(alarm.valid);
        CHECK_EQ_UINT(alarm.alarm_status, bits[i]);
        CHECK_EQ_UINT(alarm.safety_a, 0x11U);
        CHECK_EQ_UINT(alarm.safety_b, 0x22U);
        CHECK_EQ_UINT(alarm.safety_c, 0x44U);
        CHECK_EQ_UINT(alarm.pf_a, 1U);
        CHECK_EQ_UINT(alarm.pf_b, 2U);
        CHECK_EQ_UINT(alarm.pf_c, 3U);
        CHECK_EQ_UINT(alarm.pf_d, 4U);
    }
}

BMS_TEST(m052, "T-APP-MEAS-052", "Alarm bitleri dışındaki durum bitleri okumayı tetiklemez ve temizlenmez", "K-28")
{
    uint32_t clears;

    start();
    clears = fake_bq.alarm_clear_count;
    fake_bq.alarm_status = 0x0080U;
    fake_bq.safety_status_a = BQ76952_SAFETY_A_COV;
    measurement_bq_alarm_step(&alarm);

    CHECK_TRUE(alarm.valid);
    CHECK_EQ_UINT(alarm.safety_a, 0U);
    CHECK_EQ_UINT(fake_bq.alarm_clear_count, clears);
}

BMS_TEST(m053, "T-APP-MEAS-053", "PC11 düşükse alarm biti olmasa da Safety okunur, temizlenecek bit yoksa yazılmaz", "K-28")
{
    uint32_t clears;

    start();
    clears = fake_bq.alarm_clear_count;
    fake_gpio.pin[PIN_BQ_ALERT] = 0U;
    fake_bq.safety_status_b = BQ76952_SAFETY_B_OTC;
    measurement_bq_alarm_step(&alarm);
    CHECK_EQ_UINT(alarm.safety_b, BQ76952_SAFETY_B_OTC);

    fake_bq.safety_status_b = 0U;
    measurement_bq_alarm_step(&alarm);
    CHECK_TRUE(alarm.valid);
    CHECK_EQ_UINT(fake_bq.alarm_clear_count, clears);
}

BMS_TEST(m054, "T-APP-MEAS-054", "Arıza sürerken alarm temizlenmez, arıza bitince yalnız okunan bitler temizlenir", "K-28")
{
    uint32_t clears;

    start();
    clears = fake_bq.alarm_clear_count;
    fake_bq.alarm_status = BQ76952_ALARM_SSA;
    fake_bq.safety_status_a = BQ76952_SAFETY_A_CUV;
    measurement_bq_alarm_step(&alarm);
    CHECK_EQ_UINT(fake_bq.alarm_clear_count, clears);

    fake_bq.safety_status_a = 0U;
    measurement_bq_alarm_step(&alarm);
    CHECK_EQ_UINT(fake_bq.alarm_clear_count, clears + 1U);
    CHECK_EQ_UINT(fake_bq.last_alarm_clear, BQ76952_ALARM_SSA);
    CHECK_EQ_UINT(fake_bq.alarm_status, 0U);
}

BMS_TEST(m055, "T-APP-MEAS-055", "Yalnız PF bayrağı bile olsa alarm temizlenmez", "K-28")
{
    uint32_t clears;

    start();
    clears = fake_bq.alarm_clear_count;
    fake_bq.alarm_status = BQ76952_ALARM_PF;
    fake_bq.pf[7] = 0x10U;
    measurement_bq_alarm_step(&alarm);

    CHECK_EQ_UINT(alarm.pf_d, 0x10U);
    CHECK_EQ_UINT(fake_bq.alarm_clear_count, clears);
}

BMS_TEST(m056, "T-APP-MEAS-056", "ALARM_STATUS, Safety ya da PF okuması başarısızsa alarm sonucu geçersizdir", "REQ-PRT-012, REQ-SW-010, K-28")
{
    int32_t n;

    start();
    for (n = 0; n <= 2; n++)
    {
        fake_bq.alarm_status = BQ76952_ALARM_SSA;
        fake_bq.safety_status_a = BQ76952_SAFETY_A_COV;
        fake_bq.fail_after = n;
        measurement_bq_alarm_step(&alarm);
        CHECK_FALSE(alarm.valid);
        CHECK_EQ_UINT(alarm.safety_a, 0U);
        fake_bq.fail_after = -1;
    }
}

BMS_TEST(m057, "T-APP-MEAS-057", "Alarm adımındaki hatalar yeniden init sayacına eklenmez", "K-28")
{
    uint32_t i;

    start();
    fake_bq.stuck = true;
    for (i = 0U; i < 100U; i++)
    {
        measurement_bq_alarm_step(&alarm);
    }
    fake_bq.stuck = false;
    step();

    CHECK_TRUE(bq.valid);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(BQ76952_SUBCMD_SET_CFGUPDATE), 1U);
}

BMS_TEST(m058, "T-APP-MEAS-058", "measurement_bq_alarm_step NULL ile çağrılınca BQ'ya erişmez", "REQ-SW-010")
{
    uint32_t before;

    start();
    before = fake_bq.transaction_count;
    measurement_bq_alarm_step(NULL);

    CHECK_EQ_UINT(fake_bq.transaction_count, before);
}

BMS_TEST(m059, "T-APP-MEAS-059", "measurement_init sonrası BQ yeniden init edilir", "K-25")
{
    start();
    measurement_init();
    step();

    CHECK_TRUE(bq.valid);
    CHECK_EQ_UINT(fake_bq_subcmd_seen(BQ76952_SUBCMD_SET_CFGUPDATE), 2U);
}
