/** @file test_can_cmd.c
 *
 * @brief can_msg 0x200 komutları: anahtar/DLC/kimlik denetimi, komut dönüşümü, CAN_WD_TIMEOUT ve sıfırlama koşulları.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 57, 58, 61, 62, 68, 69, 70, 71, 75, 81.
 */

#include "fixture.h"

BMS_TEST_SETUP()
{
    fixture_init();
}

BMS_TEST(can_167, "T-APP-CAN-167", "0x200 komut 0x01 ENABLE_DSG → true ve CMD_DSG_ON; FET pinlerine doğrudan dokunmaz",
         "Şartname §4.2, K-28")
{
    sm_command_t command = CMD_NONE;

    push_frame(0x200U, 2U, 1U, 0xA5U);

    CHECK_TRUE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_DSG_ON);
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(can_168, "T-APP-CAN-168", "0x200 komut 0x02 ENABLE_CHG → true ve CMD_CHG_ON; FET pinlerine doğrudan dokunmaz",
         "Şartname §4.2, K-28")
{
    sm_command_t command = CMD_NONE;

    push_frame(0x200U, 2U, 2U, 0xA5U);

    CHECK_TRUE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_CHG_ON);
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(can_169, "T-APP-CAN-169", "0x200 komut 0x03 ENABLE_BOTH → true ve CMD_ALL_ON; FET pinlerine doğrudan dokunmaz",
         "Şartname §4.2, K-28")
{
    sm_command_t command = CMD_NONE;

    push_frame(0x200U, 2U, 3U, 0xA5U);

    CHECK_TRUE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_ALL_ON);
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(can_170, "T-APP-CAN-170", "0x200 komut 0x04 SAFE_OFF → true ve CMD_ALL_OFF; FET pinlerine doğrudan dokunmaz",
         "Şartname §4.2, K-28")
{
    sm_command_t command = CMD_NONE;

    push_frame(0x200U, 2U, 4U, 0xA5U);

    CHECK_TRUE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_ALL_OFF);
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(can_171, "T-APP-CAN-171", "0x200 komut 0x05 RESET_HW_LATCH → true ve CMD_LATCH_RESET; FET pinlerine doğrudan dokunmaz",
         "Şartname §4.2, K-28")
{
    sm_command_t command = CMD_NONE;

    push_frame(0x200U, 2U, 5U, 0xA5U);

    CHECK_TRUE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_LATCH_RESET);
    CHECK_EQ_UINT(fake_gpio.fet_on_count[FET_DSG] + fake_gpio.fet_on_count[FET_CHG], 0U);
    CHECK_EQ_UINT(fake_gpio.latch_reset_on_count, 0U);
}

BMS_TEST(can_172, "T-APP-CAN-172", "0x200 komut 0x06 BAL_AUTO dengelemeyi açar, StateMachine komutu üretmez",
         "Şartname §4.2, K-29")
{
    sm_command_t command = CMD_ALL_ON;

    stubs.balancing_enabled = !true;
    push_frame(0x200U, 2U, 6U, 0xA5U);

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(stubs.balancing_set_count, 1U);
    CHECK_EQ_INT(stubs.balancing_enabled, true);
}

BMS_TEST(can_173, "T-APP-CAN-173", "0x200 komut 0x07 BAL_FORCE_OFF dengelemeyi kapatır, StateMachine komutu üretmez",
         "Şartname §4.2, K-29")
{
    sm_command_t command = CMD_ALL_ON;

    stubs.balancing_enabled = !false;
    push_frame(0x200U, 2U, 7U, 0xA5U);

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(stubs.balancing_set_count, 1U);
    CHECK_EQ_INT(stubs.balancing_enabled, false);
}

BMS_TEST(can_174, "T-APP-CAN-174", "Anahtar 0x00 ise ENABLE yok sayılır ve heartbeat sayılmaz",
         "Şartname §4.2, REQ-SYS-024, REQ-SW-025")
{
    sm_command_t command = CMD_DSG_ON;

    push_frame(0x200U, 2U, 3U, 0x00U);

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(fake_can.rx_count, 0U);
    step(T0 + 5000U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_175, "T-APP-CAN-175", "Anahtar 0xA4 (bir eksik) ise komut yok sayılır",
         "Şartname §4.2, REQ-SYS-024, REQ-SW-025")
{
    sm_command_t command = CMD_DSG_ON;

    push_frame(0x200U, 2U, 3U, 0xA4U);

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(fake_can.rx_count, 0U);
    step(T0 + 5000U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_176, "T-APP-CAN-176", "Anahtar 0x5A (yarım bayt takası) ise komut yok sayılır",
         "Şartname §4.2, REQ-SYS-024, REQ-SW-025")
{
    sm_command_t command = CMD_DSG_ON;

    push_frame(0x200U, 2U, 3U, 0x5AU);

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(fake_can.rx_count, 0U);
    step(T0 + 5000U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_177, "T-APP-CAN-177", "Anahtar ile komut baytı yer değiştirmişse yok sayılır",
         "Şartname §4.2, REQ-SYS-024, REQ-SW-025")
{
    sm_command_t command = CMD_DSG_ON;

    push_frame(0x200U, 2U, 0xA5U, 3U);

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(fake_can.rx_count, 0U);
    step(T0 + 5000U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_178, "T-APP-CAN-178", "DLC 1 ise tamponda 0xA5 dursa da komut yok sayılır",
         "Şartname §4.2, REQ-SYS-024, REQ-SW-025")
{
    sm_command_t command = CMD_DSG_ON;

    push_frame(0x200U, 1U, 3U, 0xA5U);

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(fake_can.rx_count, 0U);
    step(T0 + 5000U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_179, "T-APP-CAN-179", "DLC 0 ise komut yok sayılır",
         "Şartname §4.2, REQ-SYS-024, REQ-SW-025")
{
    sm_command_t command = CMD_DSG_ON;

    push_frame(0x200U, 0U, 3U, 0xA5U);

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(fake_can.rx_count, 0U);
    step(T0 + 5000U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_180, "T-APP-CAN-180", "Kimlik 0x201 ise komut yok sayılır",
         "Şartname §4.2, REQ-SYS-024, REQ-SW-025")
{
    sm_command_t command = CMD_DSG_ON;

    push_frame(0x201U, 2U, 3U, 0xA5U);

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(fake_can.rx_count, 0U);
    step(T0 + 5000U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_181, "T-APP-CAN-181", "Kimlik 0x100 (kendi telemetrisi) ise komut yok sayılır",
         "Şartname §4.2, REQ-SYS-024, REQ-SW-025")
{
    sm_command_t command = CMD_DSG_ON;

    push_frame(0x100U, 8U, 3U, 0xA5U);

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(fake_can.rx_count, 0U);
    step(T0 + 5000U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_182, "T-APP-CAN-182", "DLC 8 ve dolgu baytlı komut kabul edilir",
         "Şartname §4.2, K-28")
{
    sm_command_t command = CMD_NONE;

    push_frame(0x200U, 8U, 2U, 0xA5U);

    CHECK_TRUE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_CHG_ON);
}

BMS_TEST(can_183, "T-APP-CAN-183", "Komut 0x00 hiçbir iş yapmaz ama geçerli anahtarla heartbeat süresini başlatır",
         "K-32")
{
    CHECK_EQ_INT(host(0U, T0), CMD_NONE);
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    step(T0 + 3000U);

    CHECK_EQ_UINT(fault_word(), 1024U);
}

BMS_TEST(can_184, "T-APP-CAN-184", "Komut 0x0A hiçbir iş yapmaz ama geçerli anahtarla heartbeat süresini başlatır",
         "K-32")
{
    CHECK_EQ_INT(host(10U, T0), CMD_NONE);
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    step(T0 + 3000U);

    CHECK_EQ_UINT(fault_word(), 1024U);
}

BMS_TEST(can_185, "T-APP-CAN-185", "Komut 0xFF hiçbir iş yapmaz ama geçerli anahtarla heartbeat süresini başlatır",
         "K-32")
{
    CHECK_EQ_INT(host(255U, T0), CMD_NONE);
    CHECK_EQ_UINT(stubs.balancing_set_count, 0U);
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    step(T0 + 3000U);

    CHECK_EQ_UINT(fault_word(), 1024U);
}

BMS_TEST(can_186, "T-APP-CAN-186", "Kuyrukta çerçeve yokken false ve CMD_NONE döner",
         "Şartname §4.2, K-28")
{
    sm_command_t command = CMD_ALL_ON;

    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
}

BMS_TEST(can_187, "T-APP-CAN-187", "Komutlar geliş sırasıyla, çağrı başına bir tane verilir",
         "Şartname §4.2, K-28")
{
    sm_command_t command = CMD_NONE;

    push_frame(0x200U, 2U, 2U, 0xA5U);
    push_frame(0x200U, 2U, 4U, 0xA5U);

    CHECK_TRUE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_CHG_ON);
    CHECK_EQ_UINT(fake_can.rx_count, 1U);
    CHECK_TRUE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_ALL_OFF);
    CHECK_FALSE(can_msg_read_command(T0, &command));
}

BMS_TEST(can_188, "T-APP-CAN-188", "Komut üretmeyen ve geçersiz çerçeveler aynı çağrıda atlanıp arkadaki komut bulunur",
         "Şartname §4.2, K-28")
{
    sm_command_t command = CMD_NONE;

    push_frame(0x200U, 2U, 0U, 0xA5U);
    push_frame(0x200U, 2U, 3U, 0x11U);
    push_frame(0x200U, 2U, 6U, 0xA5U);
    push_frame(0x200U, 2U, 4U, 0xA5U);

    CHECK_TRUE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_ALL_OFF);
    CHECK_EQ_UINT(stubs.balancing_set_count, 1U);
    CHECK_EQ_UINT(fake_can.rx_count, 0U);
}

BMS_TEST(can_189, "T-APP-CAN-189", "command NULL ise false döner ve çerçeve kuyrukta kalır",
         "REQ-SW-010")
{
    push_frame(0x200U, 2U, 3U, 0xA5U);

    CHECK_FALSE(can_msg_read_command(T0, NULL));
    CHECK_EQ_UINT(fake_can.rx_count, 1U);
}

BMS_TEST(can_190, "T-APP-CAN-190", "Hiç 0x200 gelmediyse CAN_WD_TIMEOUT uzun süre sonra da kurulmaz",
         "K-32, REQ-COM-007")
{
    run(T0, T0 + 20000U, 100U);

    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_191, "T-APP-CAN-191", "Son geçerli 0x200'den 2999 ms sonra CAN_WD_TIMEOUT kurulmaz, 3000 ms'de kurulur ve 0x101 hemen gider",
         "K-32, REQ-COM-007, Şartname §4.2")
{
    (void)host(0x00U, T0);
    step(T0 + 2950U);
    step(T0 + 2999U);
    CHECK_EQ_UINT(fault_word(), 0U);
    fake_can_clear_tx();

    step(T0 + 3000U);
    CHECK_EQ_UINT(count(0x101U), 1U);
    CHECK_EQ_UINT(fault_word(), 1024U);
}

BMS_TEST(can_192, "T-APP-CAN-192", "1 Hz 'buradayım' mesajı sürdükçe CAN_WD_TIMEOUT hiç kurulmaz",
         "K-32, REQ-COM-007")
{
    bms_time_ms_t now_ms;

    for (now_ms = T0; now_ms <= (T0 + 15000U); now_ms += 100U)
    {
        if ((now_ms % 1000U) == 0U)
        {
            (void)host(0x00U, now_ms);
        }
        step(now_ms);
        CHECK_EQ_UINT(fault_word(), 0U);
    }
}

BMS_TEST(can_193, "T-APP-CAN-193", "Zaman aşımından sonra geçerli 0x200 gelince bit kalkar ve 0x101 hemen gider",
         "K-32, REQ-COM-007")
{
    (void)host(0x00U, T0);
    step(T0 + 4000U);
    CHECK_EQ_UINT(fault_word(), 1024U);
    fake_can_clear_tx();

    (void)host(0x00U, T0 + 4010U);
    step(T0 + 4010U);
    CHECK_EQ_UINT(count(0x101U), 1U);
    CHECK_EQ_UINT(fault_word(), 0U);
}

BMS_TEST(can_194, "T-APP-CAN-194", "CAN_WD_TIMEOUT FET'lere dokunmaz, komut üretmez ve durumu değiştirmez",
         "K-32, REQ-COM-007")
{
    sm_command_t command = CMD_NONE;

    fake_gpio.fet[FET_DSG] = true;
    fake_gpio.fet[FET_CHG] = true;
    (void)host(0x00U, T0);
    step(T0 + 5000U);

    CHECK_EQ_UINT(fault_word(), 1024U);
    CHECK_EQ_UINT(last(0x100U)->data[0], 5U);
    CHECK_EQ_UINT(fake_gpio.fet_off_count[FET_DSG] + fake_gpio.fet_off_count[FET_CHG], 0U);
    CHECK_FALSE(can_msg_read_command(T0 + 5000U, &command));
}

BMS_TEST(can_195, "T-APP-CAN-195", "Açılıştan beri SAFE_OFF gelmediyse FET'ler kapalı olsa da OFFSET_RESET yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(8U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_196, "T-APP-CAN-196", "Açılıştan beri SAFE_OFF gelmediyse FULL_RESET yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_197, "T-APP-CAN-197", "SAFE_OFF sonrası FET'ler kapalıyken OFFSET_RESET isteği bırakılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    (void)host(8U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 1U);
    CHECK_EQ_INT(stubs.storage_last_request, STORAGE_RESET_OFFSET);
}

BMS_TEST(can_198, "T-APP-CAN-198", "SAFE_OFF sonrası FET'ler kapalıyken FULL_RESET isteği bırakılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 1U);
    CHECK_EQ_INT(stubs.storage_last_request, STORAGE_RESET_FULL);
}

BMS_TEST(can_199, "T-APP-CAN-199", "SAFE_OFF gelmiş ama DSG hâlâ açıksa OFFSET_RESET yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    fake_gpio.fet[FET_DSG] = true;
    (void)host(8U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_200, "T-APP-CAN-200", "SAFE_OFF gelmiş ama DSG hâlâ açıksa FULL_RESET yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    fake_gpio.fet[FET_DSG] = true;
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_201, "T-APP-CAN-201", "SAFE_OFF gelmiş ama CHG hâlâ açıksa OFFSET_RESET yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    fake_gpio.fet[FET_CHG] = true;
    (void)host(8U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_202, "T-APP-CAN-202", "SAFE_OFF gelmiş ama CHG hâlâ açıksa FULL_RESET yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    fake_gpio.fet[FET_CHG] = true;
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_203, "T-APP-CAN-203", "SAFE_OFF gelmiş ama PRECHG hâlâ açıksa OFFSET_RESET yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    fake_gpio.fet[FET_PRECHG] = true;
    (void)host(8U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_204, "T-APP-CAN-204", "SAFE_OFF gelmiş ama PRECHG hâlâ açıksa FULL_RESET yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    fake_gpio.fet[FET_PRECHG] = true;
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_205, "T-APP-CAN-205", "SAFE_OFF ardından ENABLE_DSG gelirse FET'ler kapalı kalsa da sıfırlama yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    (void)host(1U, T0);
    (void)host(8U, T0);
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_206, "T-APP-CAN-206", "SAFE_OFF ardından ENABLE_CHG gelirse FET'ler kapalı kalsa da sıfırlama yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    (void)host(2U, T0);
    (void)host(8U, T0);
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_207, "T-APP-CAN-207", "SAFE_OFF ardından ENABLE_BOTH gelirse FET'ler kapalı kalsa da sıfırlama yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    (void)host(3U, T0);
    (void)host(8U, T0);
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_208, "T-APP-CAN-208", "ENABLE sonrası yeni bir SAFE_OFF sıfırlama iznini geri verir",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    (void)host(3U, T0);
    (void)host(4U, T0);
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 1U);
    CHECK_EQ_INT(stubs.storage_last_request, STORAGE_RESET_FULL);
}

BMS_TEST(can_209, "T-APP-CAN-209", "Heartbeat, mandal silme ve dengeleme komutları SAFE_OFF iznini bozmaz",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    (void)host(0U, T0);
    (void)host(5U, T0);
    (void)host(6U, T0);
    (void)host(7U, T0);
    (void)host(8U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 1U);
    CHECK_EQ_INT(stubs.storage_last_request, STORAGE_RESET_OFFSET);
}

BMS_TEST(can_210, "T-APP-CAN-210", "Anahtarı yanlış SAFE_OFF sıfırlama izni vermez",
         "K-31, REQ-SYS-024")
{
    push_frame(0x200U, 2U, 4U, 0x00U);
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_211, "T-APP-CAN-211", "Anahtarı yanlış ENABLE verilmiş izni bozmaz",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    push_frame(0x200U, 2U, 3U, 0x00U);
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 1U);
    CHECK_EQ_INT(stubs.storage_last_request, STORAGE_RESET_FULL);
}

BMS_TEST(can_212, "T-APP-CAN-212", "FET açık diye reddedilen sıfırlama, FET kapandıktan sonra yinelenince kabul edilir",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    fake_gpio.fet[FET_DSG] = true;
    (void)host(8U, T0);
    fake_gpio.fet[FET_DSG] = false;
    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
    (void)host(8U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 1U);
    CHECK_EQ_INT(stubs.storage_last_request, STORAGE_RESET_OFFSET);
}

BMS_TEST(can_213, "T-APP-CAN-213", "Anahtarı yanlış sıfırlama komutu SAFE_OFF sonrası da yok sayılır",
         "K-31, REQ-SYS-024")
{
    (void)host(4U, T0);
    push_frame(0x200U, 2U, 9U, 0x00U);
    (void)host(0U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 0U);
}

BMS_TEST(can_214, "T-APP-CAN-214", "Katman 2 mandalı atıkken de SAFE_OFF sonrası sıfırlama kabul edilir",
         "K-31")
{
    fake_gpio.pin[PIN_L2_FAULT] = 1U;
    (void)host(4U, T0);
    (void)host(9U, T0);

    CHECK_EQ_UINT(stubs.storage_request_count, 1U);
}

BMS_TEST(can_215, "T-APP-CAN-215", "PC6 yükselince (Katman 2) b0'lı 0x101 periyodu beklemeden sonraki adımda gider",
         "Şartname §4.2, REQ-COM-002")
{
    step(T0);
    fake_gpio.pin[PIN_L2_FAULT] = 1U;
    step(T0 + 1U);

    CHECK_EQ_UINT(count(0x101U), 2U);
    CHECK_EQ_UINT(fault_word(), 1U);
}

BMS_TEST(can_216, "T-APP-CAN-216", "CAN sürücüsü başlatılmamışsa gönderim olmaz ve komut okunmaz; başlatılınca bekleyen mesajlar gider",
         "REQ-SW-010, REQ-COM-007")
{
    sm_command_t command = CMD_ALL_ON;

    fake_can.initialized = false;
    push_frame(0x200U, 2U, 3U, 0xA5U);
    step(T0);
    CHECK_FALSE(can_msg_read_command(T0, &command));
    CHECK_EQ_INT(command, CMD_NONE);
    CHECK_EQ_UINT(fake_can.tx_count, 0U);

    fake_can.initialized = true;
    step(T0 + 5U);
    CHECK_EQ_UINT(fake_can.tx_count, 5U);
}
