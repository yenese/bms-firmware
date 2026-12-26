/** @file bsp_can.h
 *
 * @brief CAN (FDCAN1, klasik CAN): gönder, alınan çerçeveleri oku, hat durumunu oku.
 *
 * Yalnızca 11 bit standart kimlikli veri çerçevesi; donanım filtresi yalnız bsp_can_init()'e verilen
 * kimliği alır, diğerleri donanımda reddedilir. bsp_can_init() bir kez çağrılır; ikinci çağrı ve init olmadan yapılan çağrılar BMS_ERR_STATE döner.
 * bsp_can_send() beklemez: gönderme kuyruğu (3) doluysa BMS_ERR_BUSY, bus-off'ta BMS_ERR_COMM döner.
 * Alınan çerçeveler kesmede kuyruğa (31) yazılır, bsp_can_read() ne varsa okur (yoksa 0); kuyruk doluysa
 * çerçeve atılır ve sayılır. Bus-off'tan çıkışı çağıran bsp_can_recover() ile yapar. bsp_can_set_rx_callback()
 * ile kaydedilen fonksiyon kesmede çağrılır; NULL ile kaldırılır. Yalnızca Comms task'ı kullanır, kilit yoktur.
 * Başlık HAL tipi içermez.
 */

#ifndef BSP_CAN_H
#define BSP_CAN_H

#include <stdbool.h>
#include <stdint.h>

#include "bms_status.h"
#include "bms_types.h"

#define CAN_DATA_MAX 8U

typedef struct
{
    uint16_t      id;
    uint8_t       dlc;
    uint8_t       data[CAN_DATA_MAX];
    bms_time_ms_t time_ms;
} can_frame_t;

typedef struct
{
    bool     bus_off;
    bool     error_passive;
    bool     warning;
    uint8_t  tx_err;
    uint8_t  rx_err;
    uint16_t rx_dropped;
    uint16_t rx_lost;
    uint16_t bus_off_count;
} can_status_t;

bms_status_t bsp_can_init(uint16_t rx_id);

bms_status_t bsp_can_send(const can_frame_t *frame);
uint16_t bsp_can_read(can_frame_t *frames, uint16_t max);

bms_status_t bsp_can_get_status(can_status_t *status);
bms_status_t bsp_can_recover(void);

void bsp_can_set_rx_callback(void (*cb)(void));

#endif /* BSP_CAN_H */
