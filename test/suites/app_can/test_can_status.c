/** @file test_can_status.c
 *
 * @brief can_msg arıza bitleri (b0-b13), uyarı bitleri (eşik altı/üstü) ve BMS_State sırası.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 57, 58, 61, 62, 68, 69, 70, 71, 75, 81.
 */

#include "fixture.h"

BMS_TEST_SETUP()
{
    fixture_init();
}

BMS_TEST(can_115, "T-APP-CAN-115", "0x101 b0 HW_LATCH_102A (PC6 HIGH): yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    fake_gpio.pin[PIN_L2_FAULT] = 1U;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 1U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_116, "T-APP-CAN-116", "0x101 b1 CELL_OVP: yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_CELL_OV;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 2U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_117, "T-APP-CAN-117", "0x101 b2 CELL_UVP: yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_CELL_UV;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 4U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_118, "T-APP-CAN-118", "0x101 b3 SW_OCP_DSG (I²t): yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_I2T;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 8U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_119, "T-APP-CAN-119", "0x101 b3 SW_OCP_DSG (100 A anlık): yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_OC_INST;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 8U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_120, "T-APP-CAN-120", "0x101 b4 SW_OCP_CHG: yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_CHG_OC;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 16U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_121, "T-APP-CAN-121", "0x101 b5 OTP (şarj yönü): yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_CHG_OT;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 32U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_122, "T-APP-CAN-122", "0x101 b5 OTP (deşarj yönü): yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_DSG_OT;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 32U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_123, "T-APP-CAN-123", "0x101 b6 UTP_CHG (şarj yönü): yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_CHG_UT;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 64U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_124, "T-APP-CAN-124", "0x101 b6 UTP_CHG (deşarj yönü düşük sıcaklık): yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_DSG_UT;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 64U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_125, "T-APP-CAN-125", "0x101 b7 PRECHG_TIMEOUT: yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    stubs.prechg_timed_out = true;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 128U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_126, "T-APP-CAN-126", "0x101 b8 SHUNT_OPEN_DIFF: yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_SHUNT_OPEN;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 256U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_127, "T-APP-CAN-127", "0x101 b9 AFE_I2C_LOST: yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_BQ_FAULT;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 512U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_128, "T-APP-CAN-128", "0x101 b10 CAN_WD_TIMEOUT: geçerli 0x200 sonrası 3 s sessizlikte kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2, K-32")
{
    (void)host(0x00U, T0);
    step(T0 + 3000U);

    CHECK_EQ_UINT(fault_word(), 1024U);
}

BMS_TEST(can_129, "T-APP-CAN-129", "0x101 b11 ADC_FAULT: yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2, K-32")
{
    faults = PROT_ADC_FAULT;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 2048U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_130, "T-APP-CAN-130", "0x101 b12 BQ_ALARM: yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2, K-32")
{
    faults = PROT_BQ_ALARM;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 4096U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_131, "T-APP-CAN-131", "0x101 b13 CHG_TIMEOUT: yalnız ilgili kaynak varken kurulan tek bit budur",
         "REQ-COM-002, Şartname §4.2, K-32")
{
    faults = PROT_CHG_TIMEOUT;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 8192U);
    CHECK_EQ_UINT(warning_word(), 0U);
}

BMS_TEST(can_132, "T-APP-CAN-132", "Bütün arıza kaynakları birlikteyken b0-b13 kurulur, b14 ve b15 boş kalır",
         "REQ-COM-002, Şartname §4.2, K-32")
{
    (void)host(0x00U, T0);
    faults = UINT32_MAX;
    fake_gpio.pin[PIN_L2_FAULT] = 1U;
    stubs.prechg_timed_out = true;
    step(T0 + 3000U);

    CHECK_EQ_UINT(fault_word(), 0x3FFFU);
}

BMS_TEST(can_133, "T-APP-CAN-133", "Tanımsız koruma maskesi bitleri CAN arıza sözcüğüne sızmaz",
         "REQ-COM-002, Şartname §4.2")
{
    faults = 0xFFFC00F0U;
    step(T0);

    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_134, "T-APP-CAN-134", "En yüksek hücre 3599 mV iken OV uyarısı yok",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.cell_mv[5] = 3599U;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 0U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_135, "T-APP-CAN-135", "En yüksek hücre 3600 mV olunca b0 OV uyarısı",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.cell_mv[5] = 3600U;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 1U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_136, "T-APP-CAN-136", "İlk hücre 3601 mV olunca b0 OV uyarısı",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.cell_mv[0] = 3601U;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 1U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_137, "T-APP-CAN-137", "En düşük hücre 2701 mV iken UV uyarısı yok",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.cell_mv[7] = 2701U;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 0U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_138, "T-APP-CAN-138", "En düşük hücre 2700 mV olunca b1 UV uyarısı",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.cell_mv[7] = 2700U;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 2U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_139, "T-APP-CAN-139", "NTC1 41,9 °C iken OT uyarısı yok",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 419;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 0U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_140, "T-APP-CAN-140", "NTC1 42,0 °C olunca b2 OT uyarısı",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_TS1] = 420;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 4U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_141, "T-APP-CAN-141", "İç sıcaklık, NTC2 ve NTC3 OT uyarısı üretmez",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.temp_dc[MEAS_TEMP_INT] = 900;
    bq.ntc_dc[MEAS_NTC_TS2] = 900;
    bq.ntc_dc[MEAS_NTC_TS3] = 900;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 0U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_142, "T-APP-CAN-142", "9,999 A şarjda OC uyarısı yok",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.current_ma = 9999;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 0U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_143, "T-APP-CAN-143", "10 A şarjda b3 OC uyarısı",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.current_ma = 10000;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 8U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_144, "T-APP-CAN-144", "10 A deşarjda OC uyarısı yok (eşik yöne göre farklı)",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.current_ma = -10000;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 0U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_145, "T-APP-CAN-145", "49,999 A deşarjda OC uyarısı yok",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.current_ma = -49999;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 0U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_146, "T-APP-CAN-146", "50 A deşarjda b3 OC uyarısı",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.current_ma = -50000;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 8U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_147, "T-APP-CAN-147", "Dört uyarı birlikte b0-b3 kurulur",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.cell_mv[0] = 3650U;
    bq.cell_mv[1] = 2500U;
    bq.temp_dc[MEAS_TEMP_TS1] = 600;
    bq.current_ma = -60000;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 15U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_148, "T-APP-CAN-148", "BQ ölçümü geçersizken hiçbir uyarı kurulmaz",
         "REQ-COM-002, K-32, Şartname §4.2")
{
    bq.valid = false;
    bq.cell_mv[0] = 3650U;
    bq.cell_mv[1] = 2000U;
    bq.temp_dc[MEAS_TEMP_TS1] = 600;
    bq.current_ma = -60000;
    step(T0);

    CHECK_EQ_UINT(warning_word(), 0U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_149, "T-APP-CAN-149", "Uyarı FET çıkışlarına dokunmaz",
         "K-32, Şartname §4.2")
{
    fake_gpio.fet[FET_DSG] = true;
    fake_gpio.fet[FET_CHG] = true;
    bq.cell_mv[0] = 3620U;
    step(T0);

    CHECK_EQ_UINT(fake_gpio.fet_off_count[FET_DSG] + fake_gpio.fet_off_count[FET_CHG], 0U);
    CHECK_EQ_UINT(last(0x100U)->data[0], 5U);
}

BMS_TEST(can_150, "T-APP-CAN-150", "Geçerli veri var, arıza yok, FET kapalı → IDLE (1)",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 1U);
}

BMS_TEST(can_151, "T-APP-CAN-151", "ADC ve BQ verisi henüz geçerli olmadı → INIT (0)",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    adc.valid = false;
    bq.valid = false;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 0U);
}

BMS_TEST(can_152, "T-APP-CAN-152", "Yalnız ADC geçerli, BQ henüz gelmedi → INIT",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    bq.valid = false;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 0U);
}

BMS_TEST(can_153, "T-APP-CAN-153", "Yalnız BQ geçerli, ADC henüz gelmedi → INIT",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    adc.valid = false;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 0U);
}

BMS_TEST(can_154, "T-APP-CAN-154", "Yalnız DSG açık → DSG (3)",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    fake_gpio.fet[FET_DSG] = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 3U);
}

BMS_TEST(can_155, "T-APP-CAN-155", "Yalnız CHG açık → CHG (4)",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    fake_gpio.fet[FET_CHG] = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 4U);
}

BMS_TEST(can_156, "T-APP-CAN-156", "CHG ve DSG açık → BOTH (5)",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    fake_gpio.fet[FET_DSG] = true;
    fake_gpio.fet[FET_CHG] = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 5U);
}

BMS_TEST(can_157, "T-APP-CAN-157", "Yalnız PRECHG açık → PRECHG (2)",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    fake_gpio.fet[FET_PRECHG] = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 2U);
}

BMS_TEST(can_158, "T-APP-CAN-158", "Devirde PRECHG ve DSG birlikte açık → PRECHG",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    fake_gpio.fet[FET_PRECHG] = true;
    fake_gpio.fet[FET_DSG] = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 2U);
}

BMS_TEST(can_159, "T-APP-CAN-159", "PRECHG, DSG ve CHG birlikte açık → PRECHG",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    fake_gpio.fet[FET_PRECHG] = true;
    fake_gpio.fet[FET_DSG] = true;
    fake_gpio.fet[FET_CHG] = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 2U);
}

BMS_TEST(can_160, "T-APP-CAN-160", "Tek yönü kapatan arıza varken öbür FET açıksa durum FET'ten gelir (DSG)",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    fake_gpio.fet[FET_DSG] = true;
    faults = PROT_CELL_OV;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 3U);
}

BMS_TEST(can_161, "T-APP-CAN-161", "FET'ler kapalı ve koruma biti var → FAULT (6)",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    faults = PROT_CELL_OV;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 6U);
}

BMS_TEST(can_162, "T-APP-CAN-162", "FET'ler kapalı ve PC6 HIGH → FAULT",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    fake_gpio.pin[PIN_L2_FAULT] = 1U;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 6U);
}

BMS_TEST(can_163, "T-APP-CAN-163", "FET'ler kapalı ve arıza sonrası komut bekleniyor → FAULT",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    stubs.fault_waiting = true;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 6U);
}

BMS_TEST(can_164, "T-APP-CAN-164", "Arıza varken veri hiç gelmemişse FAULT, INIT'ten önceliklidir",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    adc.valid = false;
    bq.valid = false;
    faults = PROT_BQ_FAULT;
    step(T0);

    CHECK_EQ_UINT(last(0x100U)->data[0], 6U);
}

BMS_TEST(can_165, "T-APP-CAN-165", "Veri bir kez geçerli olduktan sonra geçersizleşirse (arıza biti yokken) INIT'e dönülmez",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    step(T0);
    adc.valid = false;
    bq.valid = false;
    step(T0 + 100U);

    CHECK_EQ_UINT(last(0x100U)->data[0], 1U);
}

BMS_TEST(can_166, "T-APP-CAN-166", "ADC ve BQ farklı turlarda geçerli olursa ikisi aynı turda görülene kadar INIT kalır",
         "REQ-SW-026, K-28, Şartname §4.2")
{
    bq.valid = false;
    step(T0);
    bq.valid = true;
    adc.valid = false;
    step(T0 + 100U);
    CHECK_EQ_UINT(last(0x100U)->data[0], 0U);

    adc.valid = true;
    step(T0 + 200U);
    CHECK_EQ_UINT(last(0x100U)->data[0], 1U);
}
