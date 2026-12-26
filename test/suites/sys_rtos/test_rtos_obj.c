/** @file test_rtos_obj.c
 *
 * @brief rtos_obj: statik görev ve tek elemanlı kuyruk oluşturma, parametre ve tekrar kurma hataları.
 * Kartta sınanacak: gerçek görev oluşturma, yığın boyutları ve zamanlama.
 */

#include "bms_test.h"
#include "rtos_obj.h"

static StackType_t stack[128];
static uint8_t box_storage[4];
static rtos_task_t task;
static rtos_mailbox_t box;

static void dummy_task(void *arg)
{
    (void)arg;
}

BMS_TEST_SETUP()
{
    task = (rtos_task_t){ .name = "T", .fn = dummy_task, .priority = 3U, .stack_words = 128U, .stack = stack };
    box = (rtos_mailbox_t){ .storage = box_storage, .item_size = sizeof(box_storage) };
}

BMS_TEST(rtos_001, "T-SYS-RTOS-001",
         "Geçerli görev statik olarak oluşturulur, ad, yığın ve öncelik FreeRTOS'a aynen geçer",
         "REQ-SW-005, REQ-SW-001")
{
    CHECK_EQ_INT(rtos_task_create(&task), BMS_OK);

    CHECK_EQ_UINT(fake_rtos.task_create_count, 1U);
    CHECK_STR_EQ(fake_rtos.last_task_name, "T");
    CHECK_EQ_UINT(fake_rtos.last_task_stack_words, 128U);
    CHECK_EQ_UINT(fake_rtos.last_task_priority, 3U);
    CHECK(task.handle != NULL);
}

BMS_TEST(rtos_002, "T-SYS-RTOS-002",
         "Görev oluşturmada self NULL BMS_ERR_PARAM döner ve FreeRTOS çağrılmaz",
         "REQ-SW-010")
{
    CHECK_EQ_INT(rtos_task_create(NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.task_create_count, 0U);
}

BMS_TEST(rtos_003, "T-SYS-RTOS-003",
         "Görev oluşturmada name NULL BMS_ERR_PARAM döner ve FreeRTOS çağrılmaz",
         "REQ-SW-010")
{
    task.name = NULL;

    CHECK_EQ_INT(rtos_task_create(&task), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.task_create_count, 0U);
}

BMS_TEST(rtos_004, "T-SYS-RTOS-004",
         "Görev oluşturmada fn NULL BMS_ERR_PARAM döner ve FreeRTOS çağrılmaz",
         "REQ-SW-010")
{
    task.fn = NULL;

    CHECK_EQ_INT(rtos_task_create(&task), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.task_create_count, 0U);
}

BMS_TEST(rtos_005, "T-SYS-RTOS-005",
         "Görev oluşturmada stack NULL BMS_ERR_PARAM döner ve FreeRTOS çağrılmaz",
         "REQ-SW-010")
{
    task.stack = NULL;

    CHECK_EQ_INT(rtos_task_create(&task), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.task_create_count, 0U);
}

BMS_TEST(rtos_006, "T-SYS-RTOS-006",
         "Görev oluşturmada stack_words 0 BMS_ERR_PARAM döner ve FreeRTOS çağrılmaz",
         "REQ-SW-010")
{
    task.stack_words = 0U;

    CHECK_EQ_INT(rtos_task_create(&task), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.task_create_count, 0U);
}

BMS_TEST(rtos_007, "T-SYS-RTOS-007",
         "Aynı görev ikinci kez oluşturulursa BMS_ERR_STATE döner, FreeRTOS yeniden çağrılmaz",
         "REQ-SW-010, altyapı")
{
    CHECK_EQ_INT(rtos_task_create(&task), BMS_OK);

    CHECK_EQ_INT(rtos_task_create(&task), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_rtos.task_create_count, 1U);
}

BMS_TEST(rtos_008, "T-SYS-RTOS-008",
         "FreeRTOS görevi oluşturamazsa BMS_ERR_STATE döner ve yeniden denenebilir",
         "REQ-SW-025, REQ-SW-010")
{
    fake_rtos.create_fails = true;
    CHECK_EQ_INT(rtos_task_create(&task), BMS_ERR_STATE);
    CHECK(task.handle == NULL);

    fake_rtos.create_fails = false;
    CHECK_EQ_INT(rtos_task_create(&task), BMS_OK);
}

BMS_TEST(rtos_009, "T-SYS-RTOS-009",
         "Geçerli veri kutusu tek elemanlı ve istenen boyutta statik kuyruk olarak oluşturulur",
         "REQ-SW-005, REQ-SW-006")
{
    CHECK_EQ_INT(rtos_mailbox_init(&box), BMS_OK);

    CHECK_EQ_UINT(fake_rtos.queue_create_count, 1U);
    CHECK_EQ_UINT(fake_rtos.last_queue_length, 1U);
    CHECK_EQ_UINT(fake_rtos.last_queue_item_size, 4U);
    CHECK(box.handle != NULL);
}

BMS_TEST(rtos_010, "T-SYS-RTOS-010",
         "Veri kutusunda self NULL BMS_ERR_PARAM döner ve kuyruk oluşturulmaz",
         "REQ-SW-010")
{
    CHECK_EQ_INT(rtos_mailbox_init(NULL), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.queue_create_count, 0U);
}

BMS_TEST(rtos_011, "T-SYS-RTOS-011",
         "Veri kutusunda storage NULL BMS_ERR_PARAM döner ve kuyruk oluşturulmaz",
         "REQ-SW-010")
{
    box.storage = NULL;

    CHECK_EQ_INT(rtos_mailbox_init(&box), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.queue_create_count, 0U);
}

BMS_TEST(rtos_012, "T-SYS-RTOS-012",
         "Veri kutusunda item_size 0 BMS_ERR_PARAM döner ve kuyruk oluşturulmaz",
         "REQ-SW-010")
{
    box.item_size = 0U;

    CHECK_EQ_INT(rtos_mailbox_init(&box), BMS_ERR_PARAM);
    CHECK_EQ_UINT(fake_rtos.queue_create_count, 0U);
}

BMS_TEST(rtos_013, "T-SYS-RTOS-013",
         "Aynı veri kutusu ikinci kez kurulursa BMS_ERR_STATE döner",
         "REQ-SW-010, altyapı")
{
    CHECK_EQ_INT(rtos_mailbox_init(&box), BMS_OK);

    CHECK_EQ_INT(rtos_mailbox_init(&box), BMS_ERR_STATE);
    CHECK_EQ_UINT(fake_rtos.queue_create_count, 1U);
}

BMS_TEST(rtos_014, "T-SYS-RTOS-014",
         "Kuyruk oluşturulamazsa BMS_ERR_STATE döner ve yeniden denenebilir",
         "REQ-SW-025, REQ-SW-010")
{
    fake_rtos.create_fails = true;
    CHECK_EQ_INT(rtos_mailbox_init(&box), BMS_ERR_STATE);
    CHECK(box.handle == NULL);

    fake_rtos.create_fails = false;
    CHECK_EQ_INT(rtos_mailbox_init(&box), BMS_OK);
}
