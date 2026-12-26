/** @file test_byte_queue.c
 *
 * @brief byte_queue: boş, dolu, halka sarması, kısmi okuma/yazma ve NULL parametre.
 */

#include <string.h>

#include "bms_test.h"
#include "byte_queue.h"

#define CAPACITY (QUEUE_SIZE - 1U)

static queue_t queue;
static uint8_t input[2U * QUEUE_SIZE];
static uint8_t output[2U * QUEUE_SIZE];

BMS_TEST_SETUP()
{
    size_t i;

    queue_init(&queue);
    for (i = 0U; i < sizeof(input); i++)
    {
        input[i] = (uint8_t)(i * 7U + 3U);
    }
    memset(output, 0xAA, sizeof(output));
}

BMS_TEST(byq_001, "T-COM-BYQ-001", "Yeni kuyruk boştur: okuma 0 bayt döner, tampona yazmaz", "altyapı (UART alma)")
{
    CHECK_EQ_UINT(queue_read_data(&queue, output, 16U), 0U);
    CHECK_EQ_UINT(output[0], 0xAAU);
}

BMS_TEST(byq_002, "T-COM-BYQ-002", "Yazılan baytlar aynı sırayla okunur", "altyapı (UART alma)")
{
    CHECK_EQ_UINT(queue_write_data(&queue, input, 10U), 10U);
    CHECK_EQ_UINT(queue_read_data(&queue, output, 10U), 10U);
    CHECK_MEM_EQ(output, input, 10U);
}

BMS_TEST(byq_003, "T-COM-BYQ-003", "İstenenden az veri varsa yalnız olan kadarı okunur", "altyapı (UART alma)")
{
    (void)queue_write_data(&queue, input, 3U);

    CHECK_EQ_UINT(queue_read_data(&queue, output, 50U), 3U);
    CHECK_MEM_EQ(output, input, 3U);
    CHECK_EQ_UINT(output[3], 0xAAU);
}

BMS_TEST(byq_004, "T-COM-BYQ-004", "Kısmi okumadan sonra kalan baytlar kaldığı yerden gelir", "altyapı (UART alma)")
{
    (void)queue_write_data(&queue, input, 8U);
    CHECK_EQ_UINT(queue_read_data(&queue, output, 5U), 5U);
    CHECK_EQ_UINT(queue_read_data(&queue, &output[5], 5U), 3U);
    CHECK_MEM_EQ(output, input, 8U);
}

BMS_TEST(byq_005, "T-COM-BYQ-005", "Kapasite 255 bayttır; fazlası atılır", "altyapı (UART alma)")
{
    CHECK_EQ_UINT(queue_write_data(&queue, input, (uint16_t)(CAPACITY + 20U)), CAPACITY);
    CHECK_EQ_UINT(queue_read_data(&queue, output, (uint16_t)sizeof(output)), CAPACITY);
    CHECK_MEM_EQ(output, input, CAPACITY);
}

BMS_TEST(byq_006, "T-COM-BYQ-006", "Dolu kuyruğa yazma 0 döner ve eski veriyi bozmaz", "altyapı (UART alma)")
{
    (void)queue_write_data(&queue, input, CAPACITY);

    CHECK_EQ_UINT(queue_write_data(&queue, &input[CAPACITY], 1U), 0U);
    CHECK_EQ_UINT(queue_read_data(&queue, output, CAPACITY), CAPACITY);
    CHECK_MEM_EQ(output, input, CAPACITY);
}

BMS_TEST(byq_007, "T-COM-BYQ-007", "Dolu kuyruktan bir bayt okununca tam bir bayt yer açılır", "altyapı (UART alma)")
{
    (void)queue_write_data(&queue, input, CAPACITY);
    CHECK_EQ_UINT(queue_read_data(&queue, output, 1U), 1U);

    CHECK_EQ_UINT(queue_write_data(&queue, &input[CAPACITY], 5U), 1U);
    CHECK_EQ_UINT(queue_read_data(&queue, output, CAPACITY), CAPACITY);
    CHECK_MEM_EQ(output, &input[1], CAPACITY);
}

BMS_TEST(byq_008, "T-COM-BYQ-008", "Halka sonunu aşan yazma ve okuma sırayı korur", "altyapı (UART alma)")
{
    (void)queue_write_data(&queue, input, 200U);
    (void)queue_read_data(&queue, output, 200U);

    CHECK_EQ_UINT(queue_write_data(&queue, input, 100U), 100U);
    CHECK_TRUE(queue.head < queue.tail);
    CHECK_EQ_UINT(queue_read_data(&queue, output, 100U), 100U);
    CHECK_MEM_EQ(output, input, 100U);
}

BMS_TEST(byq_009, "T-COM-BYQ-009", "Binlerce bayt parça parça geçirilince kayıp ya da bozulma olmaz", "altyapı (UART alma)")
{
    uint8_t chunk[37];
    uint32_t written = 0U;
    uint32_t read = 0U;
    uint32_t round;
    uint32_t i;

    for (round = 0U; round < 300U; round++)
    {
        for (i = 0U; i < sizeof(chunk); i++)
        {
            chunk[i] = (uint8_t)(written + i);
        }
        written += queue_write_data(&queue, chunk, (uint16_t)sizeof(chunk));
        CHECK_EQ_UINT(queue_read_data(&queue, chunk, (uint16_t)sizeof(chunk)), sizeof(chunk));
        for (i = 0U; i < sizeof(chunk); i++)
        {
            CHECK_EQ_UINT(chunk[i], (uint8_t)(read + i));
        }
        read += sizeof(chunk);
    }
    CHECK_EQ_UINT(written, read);
}

BMS_TEST(byq_010, "T-COM-BYQ-010", "0 uzunluklu yazma ve okuma hiçbir şeyi değiştirmez", "altyapı (UART alma)")
{
    (void)queue_write_data(&queue, input, 4U);

    CHECK_EQ_UINT(queue_write_data(&queue, input, 0U), 0U);
    CHECK_EQ_UINT(queue_read_data(&queue, output, 0U), 0U);
    CHECK_EQ_UINT(queue_read_data(&queue, output, 10U), 4U);
}

BMS_TEST(byq_011, "T-COM-BYQ-011", "queue_init dolu kuyruğu boşaltır", "altyapı (UART alma)")
{
    (void)queue_write_data(&queue, input, 40U);
    queue_init(&queue);

    CHECK_EQ_UINT(queue_read_data(&queue, output, 40U), 0U);
}

BMS_TEST(byq_012, "T-COM-BYQ-012", "NULL kuyruk ya da tamponla çağrılar çökmez, 0 döner", "REQ-SW (parametre denetimi)")
{
    queue_init(NULL);

    CHECK_EQ_UINT(queue_write_data(NULL, input, 4U), 0U);
    CHECK_EQ_UINT(queue_write_data(&queue, NULL, 4U), 0U);
    CHECK_EQ_UINT(queue_read_data(NULL, output, 4U), 0U);
    CHECK_EQ_UINT(queue_read_data(&queue, NULL, 4U), 0U);
}
