/** @file bsp_can.c
 *
 * @brief CAN erişimi, HAL üzerinden. HAL'in RX FIFO0 ve hata durumu geri çağrıları buradadır.
 *
 * Kesmedeki alma tamponu 64 bayttır: HAL, klasik çerçevede DLC 9-15 gelirse 64 bayta kadar kopyalar.
 */

#include <stddef.h>
#include <string.h>

#include "bsp_can.h"
#include "board.h"

#define CAN_STD_ID_MAX        0x7FFU
#define CAN_HW_DATA_MAX       64U
#define CAN_HW_RX_FIFO_DEPTH  3U
#define CAN_RX_QUEUE_SIZE     32U

static can_frame_t rx_buf[CAN_RX_QUEUE_SIZE];
static volatile uint16_t rx_head;
static volatile uint16_t rx_tail;
static volatile uint16_t rx_dropped;
static volatile uint16_t rx_lost;
static volatile uint16_t bus_off_count;
static void (*volatile rx_cb)(void);
static bool init_called;
static bool started;

static const uint32_t dlc_code[CAN_DATA_MAX + 1U] =
{
    FDCAN_DLC_BYTES_0, FDCAN_DLC_BYTES_1, FDCAN_DLC_BYTES_2,
    FDCAN_DLC_BYTES_3, FDCAN_DLC_BYTES_4, FDCAN_DLC_BYTES_5,
    FDCAN_DLC_BYTES_6, FDCAN_DLC_BYTES_7, FDCAN_DLC_BYTES_8
};

static bms_status_t hal_to_status(HAL_StatusTypeDef hal)
{
    switch (hal)
    {
    case HAL_OK:      return BMS_OK;
    case HAL_TIMEOUT: return BMS_ERR_TIMEOUT;
    case HAL_BUSY:    return BMS_ERR_BUSY;
    default:          return BMS_ERR_COMM;
    }
}

static uint16_t next_index(uint16_t index)
{
    return (uint16_t)(((uint32_t)index + 1U) % CAN_RX_QUEUE_SIZE);
}

static void count_up(volatile uint16_t *count)
{
    if (*count < UINT16_MAX)
    {
        (*count)++;
    }
}

static uint8_t dlc_from_code(uint32_t code)
{
    uint8_t dlc = CAN_DATA_MAX;
    uint8_t i;

    for (i = 0U; i <= CAN_DATA_MAX; i++)
    {
        if (dlc_code[i] == code)
        {
            dlc = i;
            break;
        }
    }
    return dlc;
}

static bool is_bus_off(void)
{
    FDCAN_ProtocolStatusTypeDef ps;

    (void)HAL_FDCAN_GetProtocolStatus(BSP_CAN_HANDLE, &ps);
    return (ps.BusOff != 0U);
}

static void rx_push(const FDCAN_RxHeaderTypeDef *header, const uint8_t *data)
{
    uint16_t head = rx_head;
    uint16_t next = next_index(head);
    can_frame_t *slot;

    if (next == rx_tail)
    {
        count_up(&rx_dropped);
    }
    else
    {
        slot = &rx_buf[head];
        slot->id = (uint16_t)(header->Identifier & CAN_STD_ID_MAX);
        slot->dlc = dlc_from_code(header->DataLength);
        (void)memset(slot->data, 0, CAN_DATA_MAX);
        (void)memcpy(slot->data, data, slot->dlc);
        slot->time_ms = HAL_GetTick();
        rx_head = next;
    }
}

static bms_status_t accept_only(uint16_t rx_id)
{
    FDCAN_FilterTypeDef filter = { 0 };
    bms_status_t status;

    BSP_CAN_HANDLE->Init.StdFiltersNbr = 1U;
    status = hal_to_status(HAL_FDCAN_Init(BSP_CAN_HANDLE));
    if (status != BMS_OK)
    {
        return status;
    }

    filter.IdType = FDCAN_STANDARD_ID;
    filter.FilterIndex = 0U;
    filter.FilterType = FDCAN_FILTER_MASK;
    filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    filter.FilterID1 = rx_id;
    filter.FilterID2 = CAN_STD_ID_MAX;
    status = hal_to_status(HAL_FDCAN_ConfigFilter(BSP_CAN_HANDLE, &filter));
    if (status != BMS_OK)
    {
        return status;
    }

    return hal_to_status(HAL_FDCAN_ConfigGlobalFilter(BSP_CAN_HANDLE, FDCAN_REJECT, FDCAN_REJECT,
                                                      FDCAN_REJECT_REMOTE, FDCAN_REJECT_REMOTE));
}

bms_status_t bsp_can_init(uint16_t rx_id)
{
    bms_status_t status;

    if (rx_id > CAN_STD_ID_MAX)
    {
        return BMS_ERR_PARAM;
    }
    if (init_called)
    {
        return BMS_ERR_STATE;
    }
    init_called = true;

    status = accept_only(rx_id);
    if (status != BMS_OK)
    {
        return status;
    }

    status = hal_to_status(HAL_FDCAN_ActivateNotification(BSP_CAN_HANDLE,
                                                          FDCAN_IT_RX_FIFO0_NEW_MESSAGE |
                                                          FDCAN_IT_RX_FIFO0_MESSAGE_LOST |
                                                          FDCAN_IT_BUS_OFF, 0U));
    if (status != BMS_OK)
    {
        return status;
    }

    status = hal_to_status(HAL_FDCAN_Start(BSP_CAN_HANDLE));
    if (status == BMS_OK)
    {
        started = true;
    }
    return status;
}

bms_status_t bsp_can_send(const can_frame_t *frame)
{
    FDCAN_TxHeaderTypeDef header;

    if ((frame == NULL) || (frame->id > CAN_STD_ID_MAX) || (frame->dlc > CAN_DATA_MAX))
    {
        return BMS_ERR_PARAM;
    }
    if (!started)
    {
        return BMS_ERR_STATE;
    }
    if (is_bus_off())
    {
        return BMS_ERR_COMM;
    }
    if (HAL_FDCAN_GetTxFifoFreeLevel(BSP_CAN_HANDLE) == 0U)
    {
        return BMS_ERR_BUSY;
    }

    header.Identifier = frame->id;
    header.IdType = FDCAN_STANDARD_ID;
    header.TxFrameType = FDCAN_DATA_FRAME;
    header.DataLength = dlc_code[frame->dlc];
    header.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    header.BitRateSwitch = FDCAN_BRS_OFF;
    header.FDFormat = FDCAN_CLASSIC_CAN;
    header.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    header.MessageMarker = 0U;

    return hal_to_status(HAL_FDCAN_AddMessageToTxFifoQ(BSP_CAN_HANDLE, &header, frame->data));
}

uint16_t bsp_can_read(can_frame_t *frames, uint16_t max)
{
    uint16_t count = 0U;
    uint16_t tail;
    uint32_t primask;
    bool empty;

    if ((frames == NULL) || !started)
    {
        return 0U;
    }

    while (count < max)
    {
        primask = __get_PRIMASK();
        __disable_irq();
        tail = rx_tail;
        empty = (tail == rx_head);
        if (!empty)
        {
            frames[count] = rx_buf[tail];
            rx_tail = next_index(tail);
        }
        __set_PRIMASK(primask);

        if (empty)
        {
            break;
        }
        count++;
    }
    return count;
}

bms_status_t bsp_can_get_status(can_status_t *status)
{
    FDCAN_ProtocolStatusTypeDef ps;
    FDCAN_ErrorCountersTypeDef ec;
    can_status_t copy;
    uint32_t primask;

    if (status == NULL)
    {
        return BMS_ERR_PARAM;
    }
    if (!started)
    {
        return BMS_ERR_STATE;
    }

    (void)HAL_FDCAN_GetProtocolStatus(BSP_CAN_HANDLE, &ps);
    (void)HAL_FDCAN_GetErrorCounters(BSP_CAN_HANDLE, &ec);

    copy.bus_off = (ps.BusOff != 0U);
    copy.error_passive = (ps.ErrorPassive != 0U);
    copy.warning = (ps.Warning != 0U);
    copy.tx_err = (uint8_t)ec.TxErrorCnt;
    copy.rx_err = (uint8_t)ec.RxErrorCnt;

    primask = __get_PRIMASK();
    __disable_irq();
    copy.rx_dropped = rx_dropped;
    copy.rx_lost = rx_lost;
    copy.bus_off_count = bus_off_count;
    __set_PRIMASK(primask);

    *status = copy;
    return BMS_OK;
}

bms_status_t bsp_can_recover(void)
{
    bms_status_t status = BMS_OK;

    if (!started)
    {
        return BMS_ERR_STATE;
    }

    if (is_bus_off())
    {
        status = hal_to_status(HAL_FDCAN_Stop(BSP_CAN_HANDLE));
        if (status == BMS_OK)
        {
            status = hal_to_status(HAL_FDCAN_Start(BSP_CAN_HANDLE));
        }
    }
    return status;
}

void bsp_can_set_rx_callback(void (*cb)(void))
{
    rx_cb = cb;
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    FDCAN_RxHeaderTypeDef header;
    uint8_t data[CAN_HW_DATA_MAX];
    void (*cb)(void);
    uint32_t i;

    if (hfdcan == BSP_CAN_HANDLE)
    {
        if ((RxFifo0ITs & FDCAN_IT_RX_FIFO0_MESSAGE_LOST) != 0U)
        {
            count_up(&rx_lost);
        }

        if ((RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) != 0U)
        {
            for (i = 0U; (i < CAN_HW_RX_FIFO_DEPTH) &&
                         (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) != 0U); i++)
            {
                if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &header, data) != HAL_OK)
                {
                    break;
                }
                if ((header.IdType == FDCAN_STANDARD_ID) && (header.RxFrameType == FDCAN_DATA_FRAME))
                {
                    rx_push(&header, data);
                }
            }

            cb = rx_cb;
            if (cb != NULL)
            {
                cb();
            }
        }
    }
}

void HAL_FDCAN_ErrorStatusCallback(FDCAN_HandleTypeDef *hfdcan, uint32_t ErrorStatusITs)
{
    if ((hfdcan == BSP_CAN_HANDLE) && ((ErrorStatusITs & FDCAN_IT_BUS_OFF) != 0U) && is_bus_off())
    {
        count_up(&bus_off_count);
    }
}
