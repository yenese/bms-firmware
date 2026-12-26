/** @file test_bsp_can.c
 *
 * @brief bsp_can: başlatma ve donanım filtresi, gönderme, alma kesmesi ve kuyruk, kayıp sayaçları, durum,
 * bus-off ve kurtarma (sahte HAL üzerinde). Sahte HAL global filtre ayarını ve çağrı sırasını kaydetmediği
 * için kaynak dosya burada dahil edilir ve iki HAL fonksiyonu araya girilerek gözlenir.
 *
 * Kartta sınanacaklar (docs/KART_TESTLERI.md): 57 (bit hızı), 58 (alma kesmesi), 59 (yoğun alma),
 * 60 (DLC 9-15), 61 (bus-off ve çıkış), 62 (ACK yokken davranış), 75 (kimlik süzme).
 */

#include <stddef.h>

#include "bms_test.h"
#include "fdcan.h"

static uint32_t global_std;
static uint32_t global_ext;
static uint32_t global_remote_std;
static uint32_t global_remote_ext;
static uint32_t global_calls;
static uint32_t starts_before_filter;

static HAL_StatusTypeDef spy_global_filter(FDCAN_HandleTypeDef *hfdcan, uint32_t std, uint32_t ext,
                                           uint32_t remote_std, uint32_t remote_ext)
{
    global_calls++;
    global_std = std;
    global_ext = ext;
    global_remote_std = remote_std;
    global_remote_ext = remote_ext;
    starts_before_filter = fake_hal.can_start_count;
    return HAL_FDCAN_ConfigGlobalFilter(hfdcan, std, ext, remote_std, remote_ext);
}

#define HAL_FDCAN_ConfigGlobalFilter spy_global_filter
#include "bms/drivers/bsp/bsp_can.c"

#define RX_ID 0x200U

static int callback_calls;

static void on_rx(void)
{
    callback_calls++;
}

static void init_ok(void)
{
    CHECK_EQ_INT(bsp_can_init(RX_ID), BMS_OK);
}

static void push(uint32_t id, uint32_t dlc, const uint8_t *data)
{
    fake_hal_can_push_rx(id, dlc, data, FDCAN_STANDARD_ID, FDCAN_DATA_FRAME);
}

static void isr(uint32_t flags)
{
    HAL_FDCAN_RxFifo0Callback(&hfdcan1, flags);
}

static void receive_one(uint8_t tag)
{
    uint8_t data[8] = { tag, 0U, 0U, 0U, 0U, 0U, 0U, 0U };

    push(RX_ID, FDCAN_DLC_BYTES_1, data);
    isr(FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
}

static can_status_t status_now(void)
{
    can_status_t status;

    CHECK_EQ_INT(bsp_can_get_status(&status), BMS_OK);
    return status;
}

static can_frame_t frame(uint16_t id, uint8_t dlc)
{
    can_frame_t out = { 0 };
    uint8_t i;

    out.id = id;
    out.dlc = dlc;
    for (i = 0U; i < CAN_DATA_MAX; i++)
    {
        out.data[i] = (uint8_t)(0x10U + i);
    }
    return out;
}

BMS_TEST(can_001, "T-BSP-CAN-001", "Filtre yalnız verilen 11 bit kimliği tam maskeyle RX FIFO0'a alır",
         "K-29, REQ-COM-001, KART_TESTLERI 75")
{
    init_ok();
    CHECK_EQ_UINT(hfdcan1.Init.StdFiltersNbr, 1U);
    CHECK_EQ_UINT(fake_hal.can_filter.IdType, FDCAN_STANDARD_ID);
    CHECK_EQ_UINT(fake_hal.can_filter.FilterIndex, 0U);
    CHECK_EQ_UINT(fake_hal.can_filter.FilterType, FDCAN_FILTER_MASK);
    CHECK_EQ_UINT(fake_hal.can_filter.FilterConfig, FDCAN_FILTER_TO_RXFIFO0);
    CHECK_EQ_UINT(fake_hal.can_filter.FilterID1, 0x200U);
    CHECK_EQ_UINT(fake_hal.can_filter.FilterID2, 0x7FFU);
}

BMS_TEST(can_002, "T-BSP-CAN-002", "Eşleşmeyen standart/genişletilmiş ve remote çerçeveler donanımda reddedilir",
         "K-29, REQ-COM-008, KART_TESTLERI 75")
{
    init_ok();
    CHECK_EQ_UINT(global_calls, 1U);
    CHECK_EQ_UINT(global_std, FDCAN_REJECT);
    CHECK_EQ_UINT(global_ext, FDCAN_REJECT);
    CHECK_EQ_UINT(global_remote_std, FDCAN_REJECT_REMOTE);
    CHECK_EQ_UINT(global_remote_ext, FDCAN_REJECT_REMOTE);
    CHECK_EQ_UINT(starts_before_filter, 0U);
}

BMS_TEST(can_003, "T-BSP-CAN-003", "Alma, kayıp ve bus-off bildirimleri açılır ve FDCAN başlatılır",
         "REQ-COM-001, REQ-COM-007, KART_TESTLERI 58")
{
    init_ok();
    CHECK_EQ_UINT(fake_hal.can_notification_its,
                  FDCAN_IT_RX_FIFO0_NEW_MESSAGE | FDCAN_IT_RX_FIFO0_MESSAGE_LOST | FDCAN_IT_BUS_OFF);
    CHECK_EQ_UINT(fake_hal.can_start_count, 1U);
}

BMS_TEST(can_004, "T-BSP-CAN-004", "11 biti aşan alma kimliği BMS_ERR_PARAM döner ve başlatma hakkı harcanmaz",
         "REQ-SW-010, K-29")
{
    CHECK_EQ_INT(bsp_can_init(0x800U), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_hal.can_start_count, 0U);
    CHECK_EQ_INT(bsp_can_init(0x7FFU), BMS_OK);
}

BMS_TEST(can_005, "T-BSP-CAN-005", "İkinci başlatma BMS_ERR_STATE döner ve filtreyi değiştirmez", "REQ-SW-010")
{
    init_ok();
    CHECK_EQ_INT(bsp_can_init(0x123U), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_hal.can_filter.FilterID1, 0x200U);
    CHECK_EQ_UINT(fake_hal.can_start_count, 1U);
}

BMS_TEST(can_006, "T-BSP-CAN-006", "HAL_FDCAN_Init hatasında BMS_ERR_COMM döner, filtre ve başlatma yapılmaz",
         "REQ-SW-010")
{
    fake_hal.can_init_status = HAL_ERROR;
    CHECK_EQ_INT(bsp_can_init(RX_ID), BMS_ERR_COMM);
    CHECK_EQ_UINT(fake_hal.can_filter.FilterID1, 0U);
    CHECK_EQ_UINT(global_calls, 0U);
    CHECK_EQ_UINT(fake_hal.can_start_count, 0U);
}

BMS_TEST(can_007, "T-BSP-CAN-007", "Filtre ayarı hatasında başlatma durur ve hata döner", "REQ-SW-010")
{
    fake_hal.can_filter_status = HAL_BUSY;
    CHECK_EQ_INT(bsp_can_init(RX_ID), BMS_ERR_BUSY);
    CHECK_EQ_UINT(global_calls, 0U);
    CHECK_EQ_UINT(fake_hal.can_start_count, 0U);
}

BMS_TEST(can_008, "T-BSP-CAN-008", "Global filtre hatasında bildirim açılmaz ve FDCAN başlatılmaz",
         "REQ-SW-010, K-29")
{
    fake_hal.can_global_filter_status = HAL_TIMEOUT;
    CHECK_EQ_INT(bsp_can_init(RX_ID), BMS_ERR_TIMEOUT);
    CHECK_EQ_UINT(fake_hal.can_notification_its, 0U);
    CHECK_EQ_UINT(fake_hal.can_start_count, 0U);
}

BMS_TEST(can_009, "T-BSP-CAN-009", "Bildirim açma hatasında FDCAN başlatılmaz", "REQ-SW-010")
{
    fake_hal.can_notification_status = HAL_ERROR;
    CHECK_EQ_INT(bsp_can_init(RX_ID), BMS_ERR_COMM);
    CHECK_EQ_UINT(fake_hal.can_start_count, 0U);
}

BMS_TEST(can_010, "T-BSP-CAN-010", "Başlatma hatasından sonra bütün fonksiyonlar BMS_ERR_STATE / 0 döner",
         "REQ-SW-010, REQ-COM-007")
{
    can_frame_t tx = frame(0x100U, 8U);
    can_frame_t rx;
    can_status_t status;

    fake_hal.can_start_status = HAL_ERROR;
    CHECK_EQ_INT(bsp_can_init(RX_ID), BMS_ERR_COMM);
    CHECK_EQ_INT(bsp_can_send(&tx), BMS_ERR_STATE);
    CHECK_EQ_UINT(bsp_can_read(&rx, 1U), 0U);
    CHECK_EQ_INT(bsp_can_get_status(&status), BMS_ERR_STATE);
    CHECK_EQ_INT(bsp_can_recover(), BMS_ERR_STATE);
    CHECK_EQ_INT(bsp_can_init(RX_ID), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_hal.can_tx_count, 0U);
}

BMS_TEST(can_011, "T-BSP-CAN-011", "Başlatılmadan gönderme ve kurtarma BMS_ERR_STATE döner", "REQ-SW-010")
{
    can_frame_t tx = frame(0x100U, 8U);

    CHECK_EQ_INT(bsp_can_send(&tx), BMS_ERR_STATE);
    CHECK_EQ_INT(bsp_can_recover(), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_hal.can_tx_count, 0U);
    CHECK_EQ_UINT(fake_hal.can_stop_count, 0U);
}

BMS_TEST(can_012, "T-BSP-CAN-012", "Gönderilen çerçeve 11 bit kimlikli klasik CAN veri çerçevesidir (BRS/FD kapalı)",
         "REQ-COM-001, Şartname §4.1")
{
    can_frame_t tx = frame(0x100U, 8U);

    init_ok();
    CHECK_EQ_INT(bsp_can_send(&tx), BMS_OK);
    CHECK_EQ_UINT(fake_hal.can_tx_count, 1U);
    CHECK_EQ_UINT(fake_hal.can_tx[0].header.Identifier, 0x100U);
    CHECK_EQ_UINT(fake_hal.can_tx[0].header.IdType, FDCAN_STANDARD_ID);
    CHECK_EQ_UINT(fake_hal.can_tx[0].header.TxFrameType, FDCAN_DATA_FRAME);
    CHECK_EQ_UINT(fake_hal.can_tx[0].header.FDFormat, FDCAN_CLASSIC_CAN);
    CHECK_EQ_UINT(fake_hal.can_tx[0].header.BitRateSwitch, FDCAN_BRS_OFF);
    CHECK_EQ_UINT(fake_hal.can_tx[0].header.ErrorStateIndicator, FDCAN_ESI_ACTIVE);
    CHECK_EQ_UINT(fake_hal.can_tx[0].header.TxEventFifoControl, FDCAN_NO_TX_EVENTS);
    CHECK_EQ_UINT(fake_hal.can_tx[0].header.MessageMarker, 0U);
    CHECK_EQ_UINT(fake_hal.can_tx[0].header.DataLength, FDCAN_DLC_BYTES_8);
    CHECK_MEM_EQ(fake_hal.can_tx[0].data, tx.data, 8U);
}

BMS_TEST(can_013, "T-BSP-CAN-013", "0..8 arası her DLC doğru HAL koduyla gönderilir", "REQ-COM-001")
{
    uint8_t dlc;

    init_ok();
    for (dlc = 0U; dlc <= 8U; dlc++)
    {
        can_frame_t tx = frame(0x101U, dlc);

        CHECK_EQ_INT(bsp_can_send(&tx), BMS_OK);
        CHECK_EQ_UINT(fake_hal.can_tx[dlc].header.DataLength, dlc);
    }
}

BMS_TEST(can_014, "T-BSP-CAN-014", "NULL, 11 biti aşan kimlik ve DLC 9 BMS_ERR_PARAM döner, hiçbir şey gönderilmez",
         "REQ-SW-010, REQ-SW-025")
{
    can_frame_t bad_id = frame(0x800U, 8U);
    can_frame_t bad_dlc = frame(0x100U, 9U);
    can_frame_t max_id = frame(0x7FFU, 8U);

    init_ok();
    CHECK_EQ_INT(bsp_can_send(NULL), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_can_send(&bad_id), BMS_ERR_PARAM);
    CHECK_EQ_INT(bsp_can_send(&bad_dlc), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_hal.can_tx_count, 0U);
    CHECK_EQ_INT(bsp_can_send(&max_id), BMS_OK);
}

BMS_TEST(can_015, "T-BSP-CAN-015", "Gönderme kuyruğu doluysa beklemeden BMS_ERR_BUSY döner",
         "REQ-SW-003, REQ-COM-008, KART_TESTLERI 62")
{
    can_frame_t tx = frame(0x100U, 8U);

    init_ok();
    fake_hal.can_tx_free = 0U;
    CHECK_EQ_INT(bsp_can_send(&tx), BMS_ERR_BUSY);
    CHECK_EQ_UINT(fake_hal.can_tx_count, 0U);
    CHECK_EQ_UINT(fake_hal.delay_calls, 0U);
    fake_hal.can_tx_free = 1U;
    CHECK_EQ_INT(bsp_can_send(&tx), BMS_OK);
}

BMS_TEST(can_016, "T-BSP-CAN-016", "Bus-off'ta gönderme BMS_ERR_COMM döner ve kuyruğa çerçeve konmaz",
         "REQ-COM-007, KART_TESTLERI 61")
{
    can_frame_t tx = frame(0x100U, 8U);

    init_ok();
    fake_hal.can_protocol.BusOff = 1U;
    CHECK_EQ_INT(bsp_can_send(&tx), BMS_ERR_COMM);
    fake_hal.can_tx_free = 0U;
    CHECK_EQ_INT(bsp_can_send(&tx), BMS_ERR_COMM);
    CHECK_EQ_UINT(fake_hal.can_tx_count, 0U);
}

BMS_TEST(can_017, "T-BSP-CAN-017", "HAL kuyruğa ekleme hatası BMS_ERR_COMM olarak döner", "REQ-SW-010")
{
    can_frame_t tx = frame(0x100U, 8U);

    init_ok();
    fake_hal.can_add_status = HAL_ERROR;
    CHECK_EQ_INT(bsp_can_send(&tx), BMS_ERR_COMM);
}

BMS_TEST(can_018, "T-BSP-CAN-018", "Alınan çerçeve kimlik, DLC, veri ve alma zamanıyla okunur; kalan baytlar 0",
         "REQ-COM-001, KART_TESTLERI 58")
{
    const uint8_t data[8] = { 1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U };
    const uint8_t expected[8] = { 1U, 2U, 3U, 0U, 0U, 0U, 0U, 0U };
    can_frame_t rx;

    init_ok();
    fake_hal_set_tick(4321U);
    push(RX_ID, FDCAN_DLC_BYTES_3, data);
    isr(FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
    CHECK_EQ_UINT(bsp_can_read(&rx, 1U), 1U);
    CHECK_EQ_UINT(rx.id, 0x200U);
    CHECK_EQ_UINT(rx.dlc, 3U);
    CHECK_EQ_UINT(rx.time_ms, 4321U);
    CHECK_MEM_EQ(rx.data, expected, 8U);
    CHECK_EQ_UINT(bsp_can_read(&rx, 1U), 0U);
}

BMS_TEST(can_019, "T-BSP-CAN-019", "Kuyruk yuvası yeniden kullanılınca önceki çerçevenin baytları sızmaz",
         "REQ-SW-025")
{
    const uint8_t full[8] = { 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU };
    const uint8_t expected[8] = { 0xFFU, 0U, 0U, 0U, 0U, 0U, 0U, 0U };
    can_frame_t rx;
    int i;

    init_ok();
    for (i = 0; i < 32; i++)
    {
        push(RX_ID, FDCAN_DLC_BYTES_8, full);
        isr(FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
        CHECK_EQ_UINT(bsp_can_read(&rx, 1U), 1U);
    }
    push(RX_ID, FDCAN_DLC_BYTES_1, full);
    isr(FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
    CHECK_EQ_UINT(bsp_can_read(&rx, 1U), 1U);
    CHECK_MEM_EQ(rx.data, expected, 8U);
}

BMS_TEST(can_020, "T-BSP-CAN-020", "DLC 15 (64 bayt kopyalanan) klasik çerçeve çökmeden 8 bayt olarak okunur",
         "REQ-SW-008, REQ-SW-025, KART_TESTLERI 60")
{
    uint8_t data[64];
    can_frame_t rx;
    int i;

    for (i = 0; i < 64; i++)
    {
        data[i] = (uint8_t)i;
    }
    init_ok();
    push(RX_ID, FDCAN_DLC_BYTES_64, data);
    isr(FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
    CHECK_EQ_UINT(bsp_can_read(&rx, 1U), 1U);
    CHECK_EQ_UINT(rx.dlc, 8U);
    CHECK_MEM_EQ(rx.data, data, 8U);
}

BMS_TEST(can_021, "T-BSP-CAN-021", "Genişletilmiş kimlikli ve remote çerçeveler yazılımda da kuyruğa alınmaz",
         "REQ-SW-025, K-29")
{
    uint8_t data[8] = { 0U };
    can_frame_t rx;

    init_ok();
    fake_hal_can_push_rx(RX_ID, FDCAN_DLC_BYTES_8, data, FDCAN_EXTENDED_ID, FDCAN_DATA_FRAME);
    fake_hal_can_push_rx(RX_ID, FDCAN_DLC_BYTES_8, data, FDCAN_STANDARD_ID, FDCAN_REMOTE_FRAME);
    isr(FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
    CHECK_EQ_UINT(bsp_can_read(&rx, 1U), 0U);
    CHECK_EQ_UINT(status_now().rx_dropped, 0U);
}

BMS_TEST(can_022, "T-BSP-CAN-022", "Bir kesmede en çok 3 çerçeve (donanım FIFO derinliği) alınır", "REQ-SW-003")
{
    uint8_t data[8] = { 0U };
    can_frame_t rx[8];
    int i;

    init_ok();
    for (i = 0; i < 5; i++)
    {
        push(RX_ID, FDCAN_DLC_BYTES_1, data);
    }
    isr(FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
    CHECK_EQ_UINT(bsp_can_read(rx, 8U), 3U);
    isr(FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
    CHECK_EQ_UINT(bsp_can_read(rx, 8U), 2U);
}

BMS_TEST(can_023, "T-BSP-CAN-023", "FIFO'dan okuma hatasında döngü biter, kuyruğa çöp yazılmaz", "REQ-SW-010")
{
    uint8_t data[8] = { 0U };
    can_frame_t rx;

    init_ok();
    bsp_can_set_rx_callback(on_rx);
    push(RX_ID, FDCAN_DLC_BYTES_1, data);
    fake_hal.can_get_rx_status = HAL_ERROR;
    isr(FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
    CHECK_EQ_UINT(bsp_can_read(&rx, 1U), 0U);
    CHECK_EQ_INT(callback_calls, 1);
}

BMS_TEST(can_024, "T-BSP-CAN-024", "Okuma geliş sırasını korur ve istenen sayıdan fazlasını almaz", "REQ-COM-001")
{
    can_frame_t rx[4];
    uint8_t i;

    init_ok();
    for (i = 1U; i <= 5U; i++)
    {
        receive_one(i);
    }
    CHECK_EQ_UINT(bsp_can_read(rx, 2U), 2U);
    CHECK_EQ_UINT(rx[0].data[0], 1U);
    CHECK_EQ_UINT(rx[1].data[0], 2U);
    CHECK_EQ_UINT(bsp_can_read(rx, 4U), 3U);
    CHECK_EQ_UINT(rx[0].data[0], 3U);
    CHECK_EQ_UINT(rx[2].data[0], 5U);
}

BMS_TEST(can_025, "T-BSP-CAN-025", "NULL tampon ve max 0 ile okuma 0 döner, kuyruk bozulmaz", "REQ-SW-010")
{
    can_frame_t rx;

    init_ok();
    receive_one(9U);
    CHECK_EQ_UINT(bsp_can_read(NULL, 4U), 0U);
    CHECK_EQ_UINT(bsp_can_read(&rx, 0U), 0U);
    CHECK_EQ_UINT(bsp_can_read(&rx, 4U), 1U);
    CHECK_EQ_UINT(rx.data[0], 9U);
}

BMS_TEST(can_026, "T-BSP-CAN-026", "Okuma kesmeleri kapatıp PRIMASK'i eski değerine döndürür", "REQ-SW-014")
{
    can_frame_t rx;

    init_ok();
    receive_one(1U);
    CHECK_EQ_UINT(bsp_can_read(&rx, 4U), 1U);
    CHECK_EQ_UINT(fake_hal.primask, 0U);
    CHECK(fake_hal.irq_disable_count >= 1U);
    fake_hal.primask = 1U;
    (void)bsp_can_read(&rx, 1U);
    CHECK_EQ_UINT(fake_hal.primask, 1U);
}

BMS_TEST(can_027, "T-BSP-CAN-027", "Kuyruk 31 çerçeve tutar; fazlası atılır, eskiler korunur ve rx_dropped sayılır",
         "REQ-COM-008, K-29, KART_TESTLERI 59")
{
    can_frame_t rx[40];
    uint8_t i;

    init_ok();
    for (i = 0U; i < 31U; i++)
    {
        receive_one(i);
    }
    CHECK_EQ_UINT(status_now().rx_dropped, 0U);
    receive_one(31U);
    receive_one(32U);
    CHECK_EQ_UINT(status_now().rx_dropped, 2U);
    CHECK_EQ_UINT(status_now().rx_lost, 0U);
    CHECK_EQ_UINT(bsp_can_read(rx, 40U), 31U);
    CHECK_EQ_UINT(rx[0].data[0], 0U);
    CHECK_EQ_UINT(rx[30].data[0], 30U);
    receive_one(77U);
    CHECK_EQ_UINT(bsp_can_read(rx, 40U), 1U);
    CHECK_EQ_UINT(rx[0].data[0], 77U);
}

BMS_TEST(can_028, "T-BSP-CAN-028", "rx_dropped 65535'te doyar, sıfıra dönmez", "REQ-SW-025")
{
    uint32_t i;

    init_ok();
    for (i = 0U; i < (31U + 65536U + 5U); i++)
    {
        receive_one(0U);
    }
    CHECK_EQ_UINT(status_now().rx_dropped, 65535U);
}

BMS_TEST(can_029, "T-BSP-CAN-029", "Donanım FIFO kaybı rx_lost sayılır; yalnız kayıp kesmesi bildirimi çağırmaz",
         "REQ-COM-008, KART_TESTLERI 59")
{
    init_ok();
    bsp_can_set_rx_callback(on_rx);
    isr(FDCAN_IT_RX_FIFO0_MESSAGE_LOST);
    isr(FDCAN_IT_RX_FIFO0_MESSAGE_LOST);
    CHECK_EQ_UINT(status_now().rx_lost, 2U);
    CHECK_EQ_UINT(status_now().rx_dropped, 0U);
    CHECK_EQ_INT(callback_calls, 0);
}

BMS_TEST(can_030, "T-BSP-CAN-030", "Kayıp ve yeni mesaj aynı kesmede gelirse ikisi de işlenir", "REQ-COM-008")
{
    uint8_t data[8] = { 0U };
    can_frame_t rx;

    init_ok();
    bsp_can_set_rx_callback(on_rx);
    push(RX_ID, FDCAN_DLC_BYTES_1, data);
    isr(FDCAN_IT_RX_FIFO0_MESSAGE_LOST | FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
    CHECK_EQ_UINT(status_now().rx_lost, 1U);
    CHECK_EQ_UINT(bsp_can_read(&rx, 1U), 1U);
    CHECK_EQ_INT(callback_calls, 1);
}

BMS_TEST(can_031, "T-BSP-CAN-031", "rx_lost 65535'te doyar", "REQ-SW-025")
{
    uint32_t i;

    init_ok();
    for (i = 0U; i < 65540U; i++)
    {
        isr(FDCAN_IT_RX_FIFO0_MESSAGE_LOST);
    }
    CHECK_EQ_UINT(status_now().rx_lost, 65535U);
}

BMS_TEST(can_032, "T-BSP-CAN-032", "Alma bildirimi kayıtlıyken kesmede çağrılır, NULL ile kaldırılınca çağrılmaz",
         "REQ-SW-014")
{
    init_ok();
    bsp_can_set_rx_callback(on_rx);
    receive_one(1U);
    CHECK_EQ_INT(callback_calls, 1);
    bsp_can_set_rx_callback(NULL);
    receive_one(2U);
    CHECK_EQ_INT(callback_calls, 1);
}

BMS_TEST(can_033, "T-BSP-CAN-033", "Başka bir FDCAN tutamacının alma ve hata kesmeleri yok sayılır",
         "REQ-SW-025")
{
    static FDCAN_HandleTypeDef other;
    uint8_t data[8] = { 0U };
    can_frame_t rx;

    init_ok();
    bsp_can_set_rx_callback(on_rx);
    push(RX_ID, FDCAN_DLC_BYTES_1, data);
    HAL_FDCAN_RxFifo0Callback(&other, FDCAN_IT_RX_FIFO0_NEW_MESSAGE | FDCAN_IT_RX_FIFO0_MESSAGE_LOST);
    fake_hal.can_protocol.BusOff = 1U;
    HAL_FDCAN_ErrorStatusCallback(&other, FDCAN_IT_BUS_OFF);
    CHECK_EQ_UINT(bsp_can_read(&rx, 1U), 0U);
    CHECK_EQ_UINT(status_now().rx_lost, 0U);
    CHECK_EQ_UINT(status_now().bus_off_count, 0U);
    CHECK_EQ_INT(callback_calls, 0);
}

BMS_TEST(can_034, "T-BSP-CAN-034", "Durum: bus-off, error passive, warning ve hata sayaçları HAL'den aktarılır",
         "REQ-COM-002, KART_TESTLERI 62")
{
    can_status_t status;

    init_ok();
    status = status_now();
    CHECK_FALSE(status.bus_off);
    CHECK_FALSE(status.error_passive);
    CHECK_FALSE(status.warning);
    fake_hal.can_protocol.ErrorPassive = 1U;
    fake_hal.can_protocol.Warning = 1U;
    fake_hal.can_errors.TxErrorCnt = 128U;
    fake_hal.can_errors.RxErrorCnt = 97U;
    status = status_now();
    CHECK_FALSE(status.bus_off);
    CHECK_TRUE(status.error_passive);
    CHECK_TRUE(status.warning);
    CHECK_EQ_UINT(status.tx_err, 128U);
    CHECK_EQ_UINT(status.rx_err, 97U);
}

BMS_TEST(can_035, "T-BSP-CAN-035", "Durum okumada NULL BMS_ERR_PARAM döner", "REQ-SW-010")
{
    init_ok();
    CHECK_EQ_INT(bsp_can_get_status(NULL), BMS_ERR_PARAM);
}

BMS_TEST(can_036, "T-BSP-CAN-036", "Bus-off'a girişte sayaç artar, çıkış bildirimi (BO temiz) saymaz",
         "REQ-COM-007, REQ-COM-005")
{
    init_ok();
    fake_hal.can_protocol.BusOff = 1U;
    HAL_FDCAN_ErrorStatusCallback(&hfdcan1, FDCAN_IT_BUS_OFF);
    CHECK_EQ_UINT(status_now().bus_off_count, 1U);
    CHECK_TRUE(status_now().bus_off);
    fake_hal.can_protocol.BusOff = 0U;
    HAL_FDCAN_ErrorStatusCallback(&hfdcan1, FDCAN_IT_BUS_OFF);
    CHECK_EQ_UINT(status_now().bus_off_count, 1U);
}

BMS_TEST(can_037, "T-BSP-CAN-037", "Bus-off biti olmayan hata kesmesi sayacı artırmaz", "REQ-COM-007")
{
    init_ok();
    fake_hal.can_protocol.BusOff = 1U;
    HAL_FDCAN_ErrorStatusCallback(&hfdcan1, 0U);
    CHECK_EQ_UINT(status_now().bus_off_count, 0U);
}

BMS_TEST(can_038, "T-BSP-CAN-038", "bus_off_count 65535'te doyar", "REQ-SW-025")
{
    uint32_t i;

    init_ok();
    fake_hal.can_protocol.BusOff = 1U;
    for (i = 0U; i < 65540U; i++)
    {
        HAL_FDCAN_ErrorStatusCallback(&hfdcan1, FDCAN_IT_BUS_OFF);
    }
    CHECK_EQ_UINT(status_now().bus_off_count, 65535U);
}

BMS_TEST(can_039, "T-BSP-CAN-039", "Hat sağlamken kurtarma çağrısı FDCAN'i durdurmaz", "REQ-COM-007, K-29")
{
    init_ok();
    CHECK_EQ_INT(bsp_can_recover(), BMS_OK);
    CHECK_EQ_UINT(fake_hal.can_stop_count, 0U);
    CHECK_EQ_UINT(fake_hal.can_start_count, 1U);
}

BMS_TEST(can_040, "T-BSP-CAN-040", "Bus-off'ta kurtarma Stop ve Start yapar, sonra gönderme yeniden çalışır",
         "REQ-COM-007, K-29, Şartname §4.1, KART_TESTLERI 61")
{
    can_frame_t tx = frame(0x100U, 8U);

    init_ok();
    fake_hal.can_protocol.BusOff = 1U;
    CHECK_EQ_INT(bsp_can_recover(), BMS_OK);
    CHECK_EQ_UINT(fake_hal.can_stop_count, 1U);
    CHECK_EQ_UINT(fake_hal.can_start_count, 2U);
    CHECK_EQ_INT(bsp_can_send(&tx), BMS_OK);
}

BMS_TEST(can_041, "T-BSP-CAN-041", "Kurtarmada Stop hatası dönerse Start çağrılmaz ve hata döner", "REQ-SW-010")
{
    init_ok();
    fake_hal.can_protocol.BusOff = 1U;
    fake_hal.can_stop_status = HAL_ERROR;
    CHECK_EQ_INT(bsp_can_recover(), BMS_ERR_COMM);
    CHECK_EQ_UINT(fake_hal.can_start_count, 1U);
}

BMS_TEST(can_042, "T-BSP-CAN-042", "Kurtarmada Start hatası çağırana döner, sınırsız yeniden denenebilir",
         "REQ-SW-010, K-29")
{
    int i;

    init_ok();
    fake_hal.can_protocol.BusOff = 1U;
    fake_hal.can_start_status = HAL_TIMEOUT;
    for (i = 0; i < 3; i++)
    {
        CHECK_EQ_INT(bsp_can_recover(), BMS_ERR_TIMEOUT);
    }
    fake_hal.can_start_status = HAL_OK;
    CHECK_EQ_INT(bsp_can_recover(), BMS_OK);
}
