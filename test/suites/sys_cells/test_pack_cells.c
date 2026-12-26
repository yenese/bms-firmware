/** @file test_pack_cells.c
 *
 * @brief pack_cells: init, ID eşlemesi, toplu ve tekil okuma/yazma, parametre ve mutex hata yolları.
 * Kartta sınanacak: görevler arası eşzamanlı erişim (gerçek mutex ve öncelik devralma).
 */

#include <string.h>

#include "FreeRTOS.h"
#include "bms_test.h"
#include "pack_cells.h"

static void start(void)
{
    CHECK_EQ_INT(pack_cells_init(), BMS_OK);
}

BMS_TEST(cells_001, "T-SYS-CELLS-001",
         "Açılışta init mutex'i statik olarak bir kez oluşturur ve BMS_OK döner",
         "REQ-SW-005, REQ-SW-006")
{
    CHECK_EQ_INT(pack_cells_init(), BMS_OK);
    CHECK_EQ_UINT(fake_rtos.mutex_create_count, 1U);
}

BMS_TEST(cells_002, "T-SYS-CELLS-002",
         "İkinci init BMS_ERR_STATE döner ve tabloyu sıfırlamaz",
         "REQ-SW-010, altyapı")
{
    bms_cell_t cell;

    start();
    CHECK_EQ_INT(pack_cells_write_voltage_by_id(0xC1U, 3300U, 10U, true), BMS_OK);

    CHECK_EQ_INT(pack_cells_init(), BMS_ERR_STATE);
    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, &cell), BMS_OK);
    CHECK_EQ_UINT(cell.voltage_mv, 3300U);
}

BMS_TEST(cells_003, "T-SYS-CELLS-003",
         "Mutex oluşturulamazsa init BMS_ERR_STATE döner, sonraki başarılı init çalışır",
         "REQ-SW-025, REQ-SW-010")
{
    fake_rtos.create_fails = true;
    CHECK_EQ_INT(pack_cells_init(), BMS_ERR_STATE);
    fake_rtos.create_fails = false;
    CHECK_EQ_INT(pack_cells_init(), BMS_OK);
}

BMS_TEST(cells_004, "T-SYS-CELLS-004",
         "init öncesi bütün erişimler BMS_ERR_STATE döner ve mutex alınmaz",
         "REQ-SW-010, REQ-SW-026")
{
    bms_cell_t all[BMS_CELLS_IN_SERIES];
    bms_cell_t cell;
    bms_cell_mv_t mv[BMS_CELLS_IN_SERIES] = { 0 };
    float soc[BMS_CELLS_IN_SERIES] = { 0 };

    CHECK_EQ_INT(pack_cells_read_all(all), BMS_ERR_STATE);
    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, &cell), BMS_ERR_STATE);
    CHECK_EQ_INT(pack_cells_write_voltages_all(mv, 0U, true), BMS_ERR_STATE);
    CHECK_EQ_INT(pack_cells_write_voltage_by_id(0xC1U, 0U, 0U, true), BMS_ERR_STATE);
    CHECK_EQ_INT(pack_cells_write_est_all(soc, soc), BMS_ERR_STATE);
    CHECK_EQ_INT(pack_cells_write_est_by_id(0xC1U, 0.0f, 0.0f), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_rtos.take_count, 0U);
}

BMS_TEST(cells_005, "T-SYS-CELLS-005",
         "init sonrası sekiz hücre 0xC1-0xC8 kimlikli, VC1-VC7 ve VC16 girişli, geçersiz ve sıfır değerlidir",
         "REQ-SYS-001, REQ-PRT-005")
{
    bms_cell_t all[BMS_CELLS_IN_SERIES];
    const uint8_t inputs[8] = { 1U, 2U, 3U, 4U, 5U, 6U, 7U, 16U };
    uint32_t i;

    memset(all, 0xA5, sizeof(all));
    start();
    CHECK_EQ_INT(pack_cells_read_all(all), BMS_OK);

    for (i = 0U; i < 8U; i++)
    {
        CHECK_EQ_UINT(all[i].id, 0xC1U + i);
        CHECK_EQ_UINT(all[i].afe_input, inputs[i]);
        CHECK_EQ_UINT(all[i].voltage_mv, 0U);
        CHECK_EQ_UINT(all[i].voltage_time_ms, 0U);
        CHECK_FALSE(all[i].voltage_valid);
        CHECK_NEAR(all[i].soc, 0.0, 0.0);
        CHECK_NEAR(all[i].soh, 0.0, 0.0);
    }
}

BMS_TEST(cells_006, "T-SYS-CELLS-006",
         "read_all NULL işaretçiyle BMS_ERR_PARAM döner ve mutex alınmaz",
         "REQ-SW-010")
{
    start();

    CHECK_EQ_INT(pack_cells_read_all(NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.take_count, 0U);
}

BMS_TEST(cells_007, "T-SYS-CELLS-007",
         "read_by_id NULL işaretçiyle BMS_ERR_PARAM döner ve mutex alınmaz",
         "REQ-SW-010")
{
    start();

    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.take_count, 0U);
}

BMS_TEST(cells_008, "T-SYS-CELLS-008",
         "write_voltages_all NULL işaretçiyle BMS_ERR_PARAM döner ve mutex alınmaz",
         "REQ-SW-010")
{
    start();

    CHECK_EQ_INT(pack_cells_write_voltages_all(NULL, 0U, true), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.take_count, 0U);
}

BMS_TEST(cells_009, "T-SYS-CELLS-009",
         "write_est_all (soc NULL) NULL işaretçiyle BMS_ERR_PARAM döner ve mutex alınmaz",
         "REQ-SW-010")
{
    float values[BMS_CELLS_IN_SERIES] = { 0 };

    start();

    CHECK_EQ_INT(pack_cells_write_est_all(NULL, values), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.take_count, 0U);
}

BMS_TEST(cells_010, "T-SYS-CELLS-010",
         "write_est_all (soh NULL) NULL işaretçiyle BMS_ERR_PARAM döner ve mutex alınmaz",
         "REQ-SW-010")
{
    float values[BMS_CELLS_IN_SERIES] = { 0 };

    start();

    CHECK_EQ_INT(pack_cells_write_est_all(values, NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.take_count, 0U);
}

BMS_TEST(cells_011, "T-SYS-CELLS-011",
         "Toplu gerilim yazımı sekiz hücreye sırayla değer, zaman ve geçerlilik yazar; SoC/SoH değişmez",
         "REQ-PRT-005, REQ-SW-006")
{
    bms_cell_t all[BMS_CELLS_IN_SERIES];
    bms_cell_mv_t mv[BMS_CELLS_IN_SERIES];
    uint32_t i;

    start();
    for (i = 0U; i < 8U; i++)
    {
        mv[i] = (bms_cell_mv_t)(3200U + i);
        CHECK_EQ_INT(pack_cells_write_est_by_id((uint8_t)(0xC1U + i), 0.5f, 0.9f), BMS_OK);
    }
    CHECK_EQ_INT(pack_cells_write_voltages_all(mv, 123456U, true), BMS_OK);
    CHECK_EQ_INT(pack_cells_read_all(all), BMS_OK);

    for (i = 0U; i < 8U; i++)
    {
        CHECK_EQ_UINT(all[i].voltage_mv, 3200U + i);
        CHECK_EQ_UINT(all[i].voltage_time_ms, 123456U);
        CHECK_TRUE(all[i].voltage_valid);
        CHECK_NEAR(all[i].soc, 0.5f, 0.0);
        CHECK_NEAR(all[i].soh, 0.9f, 0.0);
    }
}

BMS_TEST(cells_012, "T-SYS-CELLS-012",
         "Geçersiz ölçüm yazımında geçerlilik bayrağı düşer, son iyi gerilim saklanmaz",
         "REQ-SW-025, REQ-PRT-012")
{
    bms_cell_t cell;
    bms_cell_mv_t good[BMS_CELLS_IN_SERIES] = { 3300U, 3300U, 3300U, 3300U, 3300U, 3300U, 3300U, 3300U };
    bms_cell_mv_t bad[BMS_CELLS_IN_SERIES] = { 0 };

    start();
    CHECK_EQ_INT(pack_cells_write_voltages_all(good, 10U, true), BMS_OK);
    CHECK_EQ_INT(pack_cells_write_voltages_all(bad, 20U, false), BMS_OK);
    CHECK_EQ_INT(pack_cells_read_by_id(0xC4U, &cell), BMS_OK);

    CHECK_FALSE(cell.voltage_valid);
    CHECK_EQ_UINT(cell.voltage_mv, 0U);
    CHECK_EQ_UINT(cell.voltage_time_ms, 20U);
}

BMS_TEST(cells_013, "T-SYS-CELLS-013",
         "Toplu kestirim yazımı sekiz hücreye SoC ve SoH yazar; gerilim alanları değişmez",
         "REQ-EST-001, REQ-SW-006")
{
    bms_cell_t all[BMS_CELLS_IN_SERIES];
    bms_cell_mv_t mv[BMS_CELLS_IN_SERIES] = { 3301U, 3302U, 3303U, 3304U, 3305U, 3306U, 3307U, 3308U };
    float soc[BMS_CELLS_IN_SERIES];
    float soh[BMS_CELLS_IN_SERIES];
    uint32_t i;

    start();
    for (i = 0U; i < 8U; i++)
    {
        soc[i] = 0.1f * (float)i;
        soh[i] = 1.0f - (0.01f * (float)i);
    }
    CHECK_EQ_INT(pack_cells_write_voltages_all(mv, 55U, true), BMS_OK);
    CHECK_EQ_INT(pack_cells_write_est_all(soc, soh), BMS_OK);
    CHECK_EQ_INT(pack_cells_read_all(all), BMS_OK);

    for (i = 0U; i < 8U; i++)
    {
        CHECK_NEAR(all[i].soc, soc[i], 0.0);
        CHECK_NEAR(all[i].soh, soh[i], 0.0);
        CHECK_EQ_UINT(all[i].voltage_mv, mv[i]);
        CHECK_EQ_UINT(all[i].voltage_time_ms, 55U);
        CHECK_TRUE(all[i].voltage_valid);
    }
}

BMS_TEST(cells_014, "T-SYS-CELLS-014",
         "Kimlikle gerilim yazımı yalnız o hücreyi değiştirir (ilk ve son hücre)",
         "REQ-PRT-005")
{
    bms_cell_t all[BMS_CELLS_IN_SERIES];
    uint32_t i;

    start();
    CHECK_EQ_INT(pack_cells_write_voltage_by_id(0xC1U, 3111U, 7U, true), BMS_OK);
    CHECK_EQ_INT(pack_cells_write_voltage_by_id(0xC8U, 3222U, 8U, true), BMS_OK);
    CHECK_EQ_INT(pack_cells_read_all(all), BMS_OK);

    CHECK_EQ_UINT(all[0].voltage_mv, 3111U);
    CHECK_EQ_UINT(all[7].voltage_mv, 3222U);
    CHECK_EQ_UINT(all[7].voltage_time_ms, 8U);
    for (i = 1U; i < 7U; i++)
    {
        CHECK_EQ_UINT(all[i].voltage_mv, 0U);
        CHECK_FALSE(all[i].voltage_valid);
    }
}

BMS_TEST(cells_015, "T-SYS-CELLS-015",
         "Kimlikle kestirim yazımı yalnız o hücrenin SoC/SoH değerini değiştirir",
         "REQ-EST-001")
{
    bms_cell_t a;
    bms_cell_t b;

    start();
    CHECK_EQ_INT(pack_cells_write_est_by_id(0xC3U, 0.25f, 0.75f), BMS_OK);
    CHECK_EQ_INT(pack_cells_read_by_id(0xC3U, &a), BMS_OK);
    CHECK_EQ_INT(pack_cells_read_by_id(0xC4U, &b), BMS_OK);

    CHECK_NEAR(a.soc, 0.25f, 0.0);
    CHECK_NEAR(a.soh, 0.75f, 0.0);
    CHECK_NEAR(b.soc, 0.0, 0.0);
    CHECK_NEAR(b.soh, 0.0, 0.0);
}

BMS_TEST(cells_016, "T-SYS-CELLS-016",
         "Tabloda olmayan kimlik (0x00) okuma ve yazmada BMS_ERR_PARAM döner, tablo değişmez, mutex geri verilir",
         "REQ-SW-010, REQ-SW-007")
{
    bms_cell_t cell;
    bms_cell_t before[BMS_CELLS_IN_SERIES];
    bms_cell_t after[BMS_CELLS_IN_SERIES];

    memset(before, 0, sizeof(before));
    memset(after, 0, sizeof(after));
    start();
    CHECK_EQ_INT(pack_cells_read_all(before), BMS_OK);
    memset(&cell, 0xA5, sizeof(cell));

    CHECK_EQ_INT(pack_cells_read_by_id(0x00U, &cell), BMS_ERR_PARAM);
    CHECK_EQ_INT(pack_cells_write_voltage_by_id(0x00U, 3300U, 1U, true), BMS_ERR_PARAM);
    CHECK_EQ_INT(pack_cells_write_est_by_id(0x00U, 1.0f, 1.0f), BMS_ERR_PARAM);
    CHECK_EQ_UINT(cell.id, 0xA5U);
    CHECK_EQ_INT(pack_cells_read_all(after), BMS_OK);
    CHECK_MEM_EQ(after, before, sizeof(after));
    CHECK_EQ_UINT(fake_rtos.give_count, fake_rtos.take_count);
}

BMS_TEST(cells_017, "T-SYS-CELLS-017",
         "Tabloda olmayan kimlik (0xC0) okuma ve yazmada BMS_ERR_PARAM döner, tablo değişmez, mutex geri verilir",
         "REQ-SW-010, REQ-SW-007")
{
    bms_cell_t cell;
    bms_cell_t before[BMS_CELLS_IN_SERIES];
    bms_cell_t after[BMS_CELLS_IN_SERIES];

    memset(before, 0, sizeof(before));
    memset(after, 0, sizeof(after));
    start();
    CHECK_EQ_INT(pack_cells_read_all(before), BMS_OK);
    memset(&cell, 0xA5, sizeof(cell));

    CHECK_EQ_INT(pack_cells_read_by_id(0xC0U, &cell), BMS_ERR_PARAM);
    CHECK_EQ_INT(pack_cells_write_voltage_by_id(0xC0U, 3300U, 1U, true), BMS_ERR_PARAM);
    CHECK_EQ_INT(pack_cells_write_est_by_id(0xC0U, 1.0f, 1.0f), BMS_ERR_PARAM);
    CHECK_EQ_UINT(cell.id, 0xA5U);
    CHECK_EQ_INT(pack_cells_read_all(after), BMS_OK);
    CHECK_MEM_EQ(after, before, sizeof(after));
    CHECK_EQ_UINT(fake_rtos.give_count, fake_rtos.take_count);
}

BMS_TEST(cells_018, "T-SYS-CELLS-018",
         "Tabloda olmayan kimlik (0xC9) okuma ve yazmada BMS_ERR_PARAM döner, tablo değişmez, mutex geri verilir",
         "REQ-SW-010, REQ-SW-007")
{
    bms_cell_t cell;
    bms_cell_t before[BMS_CELLS_IN_SERIES];
    bms_cell_t after[BMS_CELLS_IN_SERIES];

    memset(before, 0, sizeof(before));
    memset(after, 0, sizeof(after));
    start();
    CHECK_EQ_INT(pack_cells_read_all(before), BMS_OK);
    memset(&cell, 0xA5, sizeof(cell));

    CHECK_EQ_INT(pack_cells_read_by_id(0xC9U, &cell), BMS_ERR_PARAM);
    CHECK_EQ_INT(pack_cells_write_voltage_by_id(0xC9U, 3300U, 1U, true), BMS_ERR_PARAM);
    CHECK_EQ_INT(pack_cells_write_est_by_id(0xC9U, 1.0f, 1.0f), BMS_ERR_PARAM);
    CHECK_EQ_UINT(cell.id, 0xA5U);
    CHECK_EQ_INT(pack_cells_read_all(after), BMS_OK);
    CHECK_MEM_EQ(after, before, sizeof(after));
    CHECK_EQ_UINT(fake_rtos.give_count, fake_rtos.take_count);
}

BMS_TEST(cells_019, "T-SYS-CELLS-019",
         "Tabloda olmayan kimlik (0xFF) okuma ve yazmada BMS_ERR_PARAM döner, tablo değişmez, mutex geri verilir",
         "REQ-SW-010, REQ-SW-007")
{
    bms_cell_t cell;
    bms_cell_t before[BMS_CELLS_IN_SERIES];
    bms_cell_t after[BMS_CELLS_IN_SERIES];

    memset(before, 0, sizeof(before));
    memset(after, 0, sizeof(after));
    start();
    CHECK_EQ_INT(pack_cells_read_all(before), BMS_OK);
    memset(&cell, 0xA5, sizeof(cell));

    CHECK_EQ_INT(pack_cells_read_by_id(0xFFU, &cell), BMS_ERR_PARAM);
    CHECK_EQ_INT(pack_cells_write_voltage_by_id(0xFFU, 3300U, 1U, true), BMS_ERR_PARAM);
    CHECK_EQ_INT(pack_cells_write_est_by_id(0xFFU, 1.0f, 1.0f), BMS_ERR_PARAM);
    CHECK_EQ_UINT(cell.id, 0xA5U);
    CHECK_EQ_INT(pack_cells_read_all(after), BMS_OK);
    CHECK_MEM_EQ(after, before, sizeof(after));
    CHECK_EQ_UINT(fake_rtos.give_count, fake_rtos.take_count);
}

BMS_TEST(cells_020, "T-SYS-CELLS-020",
         "read_all: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez",
         "REQ-SW-006, REQ-SW-007, REQ-SW-025")
{
    bms_cell_t all[BMS_CELLS_IN_SERIES];
    bms_cell_t cell;

    start();
    fake_rtos.take_fails = true;

    CHECK_EQ_INT(pack_cells_read_all(all), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(fake_rtos.last_take_ticks, 2U);
    CHECK_EQ_UINT(fake_rtos.give_count, 0U);
    fake_rtos.take_fails = false;
    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, &cell), BMS_OK);
    CHECK_EQ_UINT(cell.voltage_mv, 0U);
    CHECK_NEAR(cell.soc, 0.0, 0.0);
}

BMS_TEST(cells_021, "T-SYS-CELLS-021",
         "read_by_id: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez",
         "REQ-SW-006, REQ-SW-007, REQ-SW-025")
{
    bms_cell_t all[BMS_CELLS_IN_SERIES];
    bms_cell_t cell;

    start();
    fake_rtos.take_fails = true;

    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, &all[0]), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(fake_rtos.last_take_ticks, 2U);
    CHECK_EQ_UINT(fake_rtos.give_count, 0U);
    fake_rtos.take_fails = false;
    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, &cell), BMS_OK);
    CHECK_EQ_UINT(cell.voltage_mv, 0U);
    CHECK_NEAR(cell.soc, 0.0, 0.0);
}

BMS_TEST(cells_022, "T-SYS-CELLS-022",
         "write_voltages_all: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez",
         "REQ-SW-006, REQ-SW-007, REQ-SW-025")
{
    bms_cell_mv_t mv[BMS_CELLS_IN_SERIES] = { 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U };
    bms_cell_t cell;

    start();
    fake_rtos.take_fails = true;

    CHECK_EQ_INT(pack_cells_write_voltages_all(mv, 1U, true), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(fake_rtos.last_take_ticks, 2U);
    CHECK_EQ_UINT(fake_rtos.give_count, 0U);
    fake_rtos.take_fails = false;
    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, &cell), BMS_OK);
    CHECK_EQ_UINT(cell.voltage_mv, 0U);
    CHECK_NEAR(cell.soc, 0.0, 0.0);
}

BMS_TEST(cells_023, "T-SYS-CELLS-023",
         "write_voltage_by_id: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez",
         "REQ-SW-006, REQ-SW-007, REQ-SW-025")
{
    bms_cell_t cell;

    start();
    fake_rtos.take_fails = true;

    CHECK_EQ_INT(pack_cells_write_voltage_by_id(0xC1U, 3300U, 1U, true), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(fake_rtos.last_take_ticks, 2U);
    CHECK_EQ_UINT(fake_rtos.give_count, 0U);
    fake_rtos.take_fails = false;
    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, &cell), BMS_OK);
    CHECK_EQ_UINT(cell.voltage_mv, 0U);
    CHECK_NEAR(cell.soc, 0.0, 0.0);
}

BMS_TEST(cells_024, "T-SYS-CELLS-024",
         "write_est_all: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez",
         "REQ-SW-006, REQ-SW-007, REQ-SW-025")
{
    float values[BMS_CELLS_IN_SERIES] = { 1.0f };
    bms_cell_t cell;

    start();
    fake_rtos.take_fails = true;

    CHECK_EQ_INT(pack_cells_write_est_all(values, values), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(fake_rtos.last_take_ticks, 2U);
    CHECK_EQ_UINT(fake_rtos.give_count, 0U);
    fake_rtos.take_fails = false;
    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, &cell), BMS_OK);
    CHECK_EQ_UINT(cell.voltage_mv, 0U);
    CHECK_NEAR(cell.soc, 0.0, 0.0);
}

BMS_TEST(cells_025, "T-SYS-CELLS-025",
         "write_est_by_id: mutex 2 ms'de alınamazsa BMS_ERR_TIMEOUT döner, veriye dokunulmaz ve mutex verilmez",
         "REQ-SW-006, REQ-SW-007, REQ-SW-025")
{
    bms_cell_t cell;

    start();
    fake_rtos.take_fails = true;

    CHECK_EQ_INT(pack_cells_write_est_by_id(0xC1U, 1.0f, 1.0f), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(fake_rtos.last_take_ticks, 2U);
    CHECK_EQ_UINT(fake_rtos.give_count, 0U);
    fake_rtos.take_fails = false;
    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, &cell), BMS_OK);
    CHECK_EQ_UINT(cell.voltage_mv, 0U);
    CHECK_NEAR(cell.soc, 0.0, 0.0);
}

BMS_TEST(cells_026, "T-SYS-CELLS-026",
         "Başarılı her erişim mutex'i bir kez alır ve bir kez verir",
         "REQ-SW-007")
{
    bms_cell_t all[BMS_CELLS_IN_SERIES];
    bms_cell_mv_t mv[BMS_CELLS_IN_SERIES] = { 0 };
    float values[BMS_CELLS_IN_SERIES] = { 0 };

    start();
    CHECK_EQ_INT(pack_cells_read_all(all), BMS_OK);
    CHECK_EQ_INT(pack_cells_read_by_id(0xC2U, &all[0]), BMS_OK);
    CHECK_EQ_INT(pack_cells_write_voltages_all(mv, 0U, true), BMS_OK);
    CHECK_EQ_INT(pack_cells_write_voltage_by_id(0xC2U, 0U, 0U, true), BMS_OK);
    CHECK_EQ_INT(pack_cells_write_est_all(values, values), BMS_OK);
    CHECK_EQ_INT(pack_cells_write_est_by_id(0xC2U, 0.0f, 0.0f), BMS_OK);

    CHECK_EQ_UINT(fake_rtos.take_count, 6U);
    CHECK_EQ_UINT(fake_rtos.give_count, 6U);
}

BMS_TEST(cells_027, "T-SYS-CELLS-027",
         "Okunan değer bir kopyadır: çağıranın değiştirmesi tabloyu etkilemez",
         "REQ-SW-006, altyapı")
{
    bms_cell_t all[BMS_CELLS_IN_SERIES];
    bms_cell_t cell;

    start();
    CHECK_EQ_INT(pack_cells_read_all(all), BMS_OK);
    all[0].voltage_mv = 9999U;
    all[0].id = 0U;

    CHECK_EQ_INT(pack_cells_read_by_id(0xC1U, &cell), BMS_OK);
    CHECK_EQ_UINT(cell.voltage_mv, 0U);
}
