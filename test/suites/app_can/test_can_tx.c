/** @file test_can_tx.c
 *
 * @brief can_msg gönderme: beş mesajın periyodu, kaymasız zamanlama, acil 0x101, dolu kuyruk, canlılık sayacı,
 * send_all, NULL girdiler ve bus-off kurtarma.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 57, 58, 61, 62, 68, 69, 70, 71, 75, 81.
 */

#include "fixture.h"

BMS_TEST_SETUP()
{
    fixture_init();
}

BMS_TEST(can_001, "T-APP-CAN-001", "İlk adımda beş telemetri mesajı birer kez, 0x101, 0x100, 0x102, 0x103, 0x104 sırasıyla gider",
         "REQ-COM-001, REQ-COM-004, Şartname §4.2, REQ-COM-008")
{
    static const uint16_t order[] = { 0x101U, 0x100U, 0x102U, 0x103U, 0x104U };
    uint32_t i;

    step(T0);

    CHECK_EQ_UINT(fake_can.tx_count, 5U);
    for (i = 0U; i < 5U; i++)
    {
        CHECK_EQ_UINT(fake_can.tx[i].id, order[i]);
        CHECK_EQ_UINT(fake_can.tx[i].dlc, 8U);
    }
}

BMS_TEST(can_002, "T-APP-CAN-002", "Aynı anda ikinci adım atılınca hiçbir mesaj yinelenmez",
         "REQ-COM-001, REQ-COM-004, Şartname §4.2")
{
    step(T0);
    step(T0);

    CHECK_EQ_UINT(fake_can.tx_count, 5U);
}

BMS_TEST(can_003, "T-APP-CAN-003", "0x100 100 ms dolmadan 1 ms önce gitmez, 100. ms'de gider",
         "REQ-COM-001, REQ-COM-004, Şartname §4.2")
{
    step(T0);
    step(T0 + 99U);
    CHECK_EQ_UINT(count(0x100U), 1U);

    step(T0 + 100U);
    CHECK_EQ_UINT(count(0x100U), 2U);
}

BMS_TEST(can_004, "T-APP-CAN-004", "0x101 100 ms dolmadan 1 ms önce gitmez, 100. ms'de gider",
         "REQ-COM-001, REQ-COM-004, Şartname §4.2")
{
    step(T0);
    step(T0 + 99U);
    CHECK_EQ_UINT(count(0x101U), 1U);

    step(T0 + 100U);
    CHECK_EQ_UINT(count(0x101U), 2U);
}

BMS_TEST(can_005, "T-APP-CAN-005", "0x102 200 ms dolmadan 1 ms önce gitmez, 200. ms'de gider",
         "REQ-COM-001, REQ-COM-004, Şartname §4.2")
{
    step(T0);
    step(T0 + 199U);
    CHECK_EQ_UINT(count(0x102U), 1U);

    step(T0 + 200U);
    CHECK_EQ_UINT(count(0x102U), 2U);
}

BMS_TEST(can_006, "T-APP-CAN-006", "0x103 200 ms dolmadan 1 ms önce gitmez, 200. ms'de gider",
         "REQ-COM-001, REQ-COM-004, Şartname §4.2")
{
    step(T0);
    step(T0 + 199U);
    CHECK_EQ_UINT(count(0x103U), 1U);

    step(T0 + 200U);
    CHECK_EQ_UINT(count(0x103U), 2U);
}

BMS_TEST(can_007, "T-APP-CAN-007", "0x104 500 ms dolmadan 1 ms önce gitmez, 500. ms'de gider",
         "REQ-COM-001, REQ-COM-004, Şartname §4.2")
{
    step(T0);
    step(T0 + 499U);
    CHECK_EQ_UINT(count(0x104U), 1U);

    step(T0 + 500U);
    CHECK_EQ_UINT(count(0x104U), 2U);
}

BMS_TEST(can_008, "T-APP-CAN-008", "5 ms'lik görev turuyla 1 s'de 0x100 ve 0x101 11, 0x102 ve 0x103 6, 0x104 3 kez gider",
         "REQ-COM-001, REQ-COM-004, Şartname §4.2")
{
    run(T0, T0 + 1000U, 5U);

    CHECK_EQ_UINT(count(0x100U), 11U);
    CHECK_EQ_UINT(count(0x101U), 11U);
    CHECK_EQ_UINT(count(0x102U), 6U);
    CHECK_EQ_UINT(count(0x103U), 6U);
    CHECK_EQ_UINT(count(0x104U), 3U);
}

BMS_TEST(can_009, "T-APP-CAN-009", "Tur bir periyottan az gecikirse sonraki gönderim eski zamana göre yapılır (kayma birikmez)",
         "Şartname §4.2")
{
    step(T0);
    step(T0 + 130U);
    CHECK_EQ_UINT(count(0x100U), 2U);

    step(T0 + 199U);
    CHECK_EQ_UINT(count(0x100U), 2U);
    step(T0 + 200U);
    CHECK_EQ_UINT(count(0x100U), 3U);
}

BMS_TEST(can_010, "T-APP-CAN-010", "199 ms geç kalınan tur (iki periyottan 1 ms az) eski ızgarayı korur",
         "Şartname §4.2")
{
    step(T0);
    step(T0 + 199U);
    step(T0 + 200U);

    CHECK_EQ_UINT(count(0x100U), 3U);
}

BMS_TEST(can_011, "T-APP-CAN-011", "İki periyot ve üstü geç kalınırsa kaçan mesajlar yığılmaz, periyot şimdiden başlar",
         "REQ-COM-008, Şartname §4.2")
{
    step(T0);
    step(T0 + 200U);
    CHECK_EQ_UINT(count(0x100U), 2U);

    step(T0 + 299U);
    CHECK_EQ_UINT(count(0x100U), 2U);
    step(T0 + 300U);
    CHECK_EQ_UINT(count(0x100U), 3U);
}

BMS_TEST(can_012, "T-APP-CAN-012", "ms sayacı uint32 taşarken periyot bozulmaz",
         "Şartname §4.2")
{
    step(UINT32_MAX - 49U);
    step(49U);
    CHECK_EQ_UINT(count(0x100U), 1U);

    step(50U);
    CHECK_EQ_UINT(count(0x100U), 2U);
}

BMS_TEST(can_013, "T-APP-CAN-013", "Arıza biti kurulunca 0x101 periyodu beklemeden hemen gider",
         "REQ-COM-002, Şartname §4.2")
{
    step(T0);
    faults = PROT_CELL_OV;
    step(T0 + 1U);

    CHECK_EQ_UINT(count(0x101U), 2U);
    CHECK_EQ_UINT(count(0x100U), 1U);
    CHECK_EQ_UINT(fault_word(), 0x0002U);
}

BMS_TEST(can_014, "T-APP-CAN-014", "Arıza biti kalkınca da 0x101 hemen gider",
         "REQ-COM-002, Şartname §4.2")
{
    faults = PROT_CELL_OV;
    step(T0);
    faults = 0U;
    step(T0 + 1U);

    CHECK_EQ_UINT(count(0x101U), 2U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_015, "T-APP-CAN-015", "Arıza bitleri değişmediği sürece 0x101 yalnız periyodunda gider",
         "Şartname §4.2")
{
    faults = PROT_CELL_OV;
    run(T0, T0 + 99U, 1U);

    CHECK_EQ_UINT(count(0x101U), 1U);
}

BMS_TEST(can_016, "T-APP-CAN-016", "Aynı CAN bitine düşen ikinci koruma biti eklenince 0x101 yeniden gönderilmez",
         "Şartname §4.2")
{
    faults = PROT_CHG_OT;
    step(T0);
    faults = PROT_CHG_OT | PROT_DSG_OT;
    step(T0 + 1U);

    CHECK_EQ_UINT(count(0x101U), 1U);
}

BMS_TEST(can_017, "T-APP-CAN-017", "Yalnız uyarı biti değişince 0x101 hemen gönderilmez, periyodunda gider",
         "Şartname §4.2")
{
    step(T0);
    bq.cell_mv[0] = 3620U;
    step(T0 + 1U);
    CHECK_EQ_UINT(count(0x101U), 1U);

    step(T0 + 100U);
    CHECK_EQ_UINT(warning_word(), 0x0001U);
}

BMS_TEST(can_018, "T-APP-CAN-018", "Acil 0x101 gönderimi periyodik zamanlamayı kaydırmaz",
         "Şartname §4.2")
{
    step(T0);
    faults = PROT_CELL_OV;
    step(T0 + 50U);
    step(T0 + 100U);

    CHECK_EQ_UINT(count(0x101U), 3U);
}

BMS_TEST(can_019, "T-APP-CAN-019", "Arıza değişimi periyotla aynı tura denk gelirse tek 0x101 gider",
         "Şartname §4.2")
{
    step(T0);
    faults = PROT_CELL_OV;
    step(T0 + 100U);

    CHECK_EQ_UINT(count(0x101U), 2U);
}

BMS_TEST(can_020, "T-APP-CAN-020", "Gönderme kuyruğu doluyken mesaj bekler, sonraki turda o anki güncel veriyle bir kez gider",
         "REQ-COM-008, Şartname §4.2")
{
    fake_can.tx_full = true;
    step(T0);
    CHECK_EQ_UINT(fake_can.tx_count, 0U);

    fake_can.tx_full = false;
    bq.stack_mv = 25000U;
    step(T0 + 5U);

    CHECK_EQ_UINT(fake_can.tx_count, 5U);
    CHECK_EQ_UINT(le16(last(0x100U), 1U), 25000U);
}

BMS_TEST(can_021, "T-APP-CAN-021", "Kuyruk birkaç periyot dolu kalsa da boşalınca her mesajdan yalnız bir tane gider",
         "REQ-COM-008")
{
    fake_can.tx_full = true;
    run(T0, T0 + 1000U, 5U);
    fake_can.tx_full = false;
    step(T0 + 1001U);

    CHECK_EQ_UINT(fake_can.tx_count, 5U);
}

BMS_TEST(can_022, "T-APP-CAN-022", "Kuyrukta 3 boş yer varsa 0x101, 0x100, 0x102 gider; 0x103 ve 0x104 sonraki turda gider",
         "REQ-COM-008")
{
    can_free_slots = 3;
    step(T0);
    CHECK_EQ_UINT(fake_can.tx_count, 3U);
    CHECK_EQ_UINT(fake_can.tx[0].id, 0x101U);
    CHECK_EQ_UINT(fake_can.tx[1].id, 0x100U);
    CHECK_EQ_UINT(fake_can.tx[2].id, 0x102U);

    can_free_slots = 3;
    step(T0 + 5U);
    CHECK_EQ_UINT(fake_can.tx_count, 5U);
    CHECK_EQ_UINT(fake_can.tx[3].id, 0x103U);
    CHECK_EQ_UINT(fake_can.tx[4].id, 0x104U);
}

BMS_TEST(can_023, "T-APP-CAN-023", "Kuyrukta tek yer varsa arıza mesajı 0x101 önceliklidir",
         "REQ-COM-008, REQ-COM-002")
{
    step(T0);
    fake_can_clear_tx();
    faults = PROT_I2T;
    can_free_slots = 1;
    step(T0 + 500U);

    CHECK_EQ_UINT(fake_can.tx_count, 1U);
    CHECK_EQ_UINT(fake_can.tx[0].id, 0x101U);
}

BMS_TEST(can_024, "T-APP-CAN-024", "Acil 0x101 kuyruk doluyken gönderilemezse sonraki turda arıza bitiyle gider",
         "REQ-COM-002, REQ-COM-008")
{
    step(T0);
    faults = PROT_CELL_UV;
    fake_can.tx_full = true;
    step(T0 + 1U);
    CHECK_EQ_UINT(count(0x101U), 1U);

    fake_can.tx_full = false;
    step(T0 + 6U);
    CHECK_EQ_UINT(count(0x101U), 2U);
    CHECK_EQ_UINT(fault_word(), 0x0004U);
}

BMS_TEST(can_025, "T-APP-CAN-025", "Gönderme başka bir hata döndürünce de mesaj kaybolmaz, sonra gider",
         "REQ-SW-010, REQ-SW-025")
{
    fake_can.send_status = BMS_ERR_TIMEOUT;
    step(T0);
    CHECK_EQ_UINT(fake_can.tx_count, 0U);

    fake_can.send_status = BMS_OK;
    step(T0 + 5U);
    CHECK_EQ_UINT(fake_can.tx_count, 5U);
}

BMS_TEST(can_026, "T-APP-CAN-026", "Canlılık sayacı 0'dan başlar, her 0x100'de 1 artar ve 15'ten sonra 0 olur",
         "Şartname §4.2")
{
    uint32_t i;

    for (i = 0U; i < 18U; i++)
    {
        step(T0 + (i * 100U));
        CHECK_EQ_UINT(last(0x100U)->data[7] >> 4, i % 16U);
    }
}

BMS_TEST(can_027, "T-APP-CAN-027", "0x100 gönderilemeyen turlarda canlılık sayacı artmaz",
         "Şartname §4.2")
{
    step(T0);
    fake_can.tx_full = true;
    run(T0 + 100U, T0 + 500U, 100U);
    fake_can.tx_full = false;
    step(T0 + 600U);

    CHECK_EQ_UINT(count(0x100U), 2U);
    CHECK_EQ_UINT(last(0x100U)->data[7] >> 4, 1U);
}

BMS_TEST(can_028, "T-APP-CAN-028", "Yalnız 0x101 gidip 0x100 kuyrukta kalırsa canlılık sayacı artmaz",
         "Şartname §4.2")
{
    can_free_slots = 1;
    step(T0);
    can_free_slots = CAN_SLOTS_UNLIMITED;
    step(T0 + 5U);

    CHECK_EQ_UINT(last(0x100U)->data[7] >> 4, 0U);
}

BMS_TEST(can_029, "T-APP-CAN-029", "can_msg_send_all beş mesajı sonraki adımda periyodu beklemeden birer kez gönderir",
         "K-29, Şartname §4.3")
{
    step(T0);
    fake_can_clear_tx();
    can_msg_send_all();
    CHECK_EQ_UINT(fake_can.tx_count, 0U);

    step(T0 + 1U);
    CHECK_EQ_UINT(fake_can.tx_count, 5U);
    step(T0 + 2U);
    CHECK_EQ_UINT(fake_can.tx_count, 5U);
}

BMS_TEST(can_030, "T-APP-CAN-030", "can_msg_send_all periyodik zamanlamayı değiştirmez",
         "K-29")
{
    step(T0);
    can_msg_send_all();
    step(T0 + 60U);
    fake_can_clear_tx();

    step(T0 + 99U);
    CHECK_EQ_UINT(fake_can.tx_count, 0U);
    step(T0 + 100U);
    CHECK_EQ_UINT(count(0x100U), 1U);
    CHECK_EQ_UINT(count(0x101U), 1U);
}

BMS_TEST(can_031, "T-APP-CAN-031", "adc işaretçisi NULL ise hiçbir mesaj gönderilmez, bus-off denemesi de yapılmaz",
         "REQ-SW-010")
{
    fake_can.status.bus_off = true;
    can_msg_step(NULL, &bq, &est, 0U, T0);
    can_msg_step(NULL, &bq, &est, 0U, T0 + 200U);

    CHECK_EQ_UINT(fake_can.send_count, 0U);
    CHECK_EQ_UINT(fake_can.recover_count, 0U);
}

BMS_TEST(can_032, "T-APP-CAN-032", "bq işaretçisi NULL ise hiçbir mesaj gönderilmez, bus-off denemesi de yapılmaz",
         "REQ-SW-010")
{
    fake_can.status.bus_off = true;
    can_msg_step(&adc, NULL, &est, 0U, T0);
    can_msg_step(&adc, NULL, &est, 0U, T0 + 200U);

    CHECK_EQ_UINT(fake_can.send_count, 0U);
    CHECK_EQ_UINT(fake_can.recover_count, 0U);
}

BMS_TEST(can_033, "T-APP-CAN-033", "est işaretçisi NULL ise hiçbir mesaj gönderilmez, bus-off denemesi de yapılmaz",
         "REQ-SW-010")
{
    fake_can.status.bus_off = true;
    can_msg_step(&adc, &bq, NULL, 0U, T0);
    can_msg_step(&adc, &bq, NULL, 0U, T0 + 200U);

    CHECK_EQ_UINT(fake_can.send_count, 0U);
    CHECK_EQ_UINT(fake_can.recover_count, 0U);
}

BMS_TEST(can_034, "T-APP-CAN-034", "Bus-off'ta ilk kurtarma denemesi 99 ms'de yapılmaz, 100 ms'de yapılır",
         "K-29, Şartname §5 T7")
{
    fake_can.status.bus_off = true;
    fake_can.recover_clears_bus_off = false;
    step(T0);
    step(T0 + 99U);
    CHECK_EQ_UINT(fake_can.recover_count, 0U);

    step(T0 + 100U);
    CHECK_EQ_UINT(fake_can.recover_count, 1U);
}

BMS_TEST(can_035, "T-APP-CAN-035", "Bus-off sürdükçe kurtarma 100 ms'de bir sınırsız yinelenir",
         "K-29, Şartname §5 T7")
{
    fake_can.status.bus_off = true;
    fake_can.recover_clears_bus_off = false;
    run(T0, T0 + 10000U, 5U);

    CHECK_EQ_UINT(fake_can.recover_count, 100U);
}

BMS_TEST(can_036, "T-APP-CAN-036", "Kurtarma çağrısı hata dönse de 100 ms sonra yeniden denenir",
         "K-29, Şartname §5 T7, REQ-SW-010")
{
    fake_can.status.bus_off = true;
    fake_can.recover_status = BMS_ERR_COMM;
    run(T0, T0 + 300U, 5U);

    CHECK_EQ_UINT(fake_can.recover_count, 3U);
}

BMS_TEST(can_037, "T-APP-CAN-037", "Bus-off kendiliğinden geçip yeniden olursa 100 ms süresi baştan sayılır",
         "K-29, Şartname §5 T7")
{
    fake_can.status.bus_off = true;
    step(T0);
    fake_can.status.bus_off = false;
    step(T0 + 50U);
    fake_can.status.bus_off = true;
    step(T0 + 60U);
    step(T0 + 159U);
    CHECK_EQ_UINT(fake_can.recover_count, 0U);

    step(T0 + 160U);
    CHECK_EQ_UINT(fake_can.recover_count, 1U);
}

BMS_TEST(can_038, "T-APP-CAN-038", "Hat durumu okunamazsa kurtarma denenmez ve süre sıfırlanır",
         "K-29, Şartname §5 T7, REQ-SW-010")
{
    fake_can.status.bus_off = true;
    step(T0);
    fake_can.status_status = BMS_ERR_STATE;
    step(T0 + 100U);
    CHECK_EQ_UINT(fake_can.recover_count, 0U);

    fake_can.status_status = BMS_OK;
    step(T0 + 110U);
    step(T0 + 209U);
    CHECK_EQ_UINT(fake_can.recover_count, 0U);
    step(T0 + 210U);
    CHECK_EQ_UINT(fake_can.recover_count, 1U);
}

BMS_TEST(can_039, "T-APP-CAN-039", "Hat sağlamken kurtarma hiç çağrılmaz",
         "K-29, Şartname §5 T7")
{
    run(T0, T0 + 1000U, 5U);

    CHECK_EQ_UINT(fake_can.recover_count, 0U);
}

BMS_TEST(can_040, "T-APP-CAN-040", "Bus-off'ta biriken mesajlar kurtarma sonrası güncel veriyle gider",
         "K-29, Şartname §5 T7, REQ-COM-008")
{
    fake_can.status.bus_off = true;
    step(T0);
    CHECK_EQ_UINT(fake_can.tx_count, 0U);
    bq.stack_mv = 24000U;
    step(T0 + 100U);

    CHECK_EQ_UINT(fake_can.recover_count, 1U);
    CHECK_EQ_UINT(fake_can.tx_count, 5U);
    CHECK_EQ_UINT(le16(last(0x100U), 1U), 24000U);
}
