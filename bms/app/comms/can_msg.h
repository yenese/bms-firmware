/** @file can_msg.h
 *
 * @brief CAN mesajları (şartname Rev 3.4 §4.2): 0x100-0x104 telemetri gönderir, 0x200 komutunu çözer.
 *
 * Yalnızca Comms görevi çağırır; beklemez, FreeRTOS çağırmaz. can_msg_step() zamanı gelen mesajları gönderir,
 * arıza bitleri değişince 0x101'i beklemeden gönderir, bus-off'ta 100 ms'de bir çıkmayı dener. Gönderme kuyruğu
 * doluysa mesaj sonraki çağrıda güncel veriyle gönderilir. NULL parametrede hiçbir şey yapmaz.
 * can_msg_read_command() alınan çerçeveleri okur; StateMachine'e gidecek komut bulursa true döner, kuyruk bitince
 * false. Dengeleme komutlarını kendisi uygular, sıfırlama komutlarını storage_request_reset() ile bırakır. Anahtarı 0xA5 olmayan ve tanınmayan komut yok sayılır.
 * can_msg_send_all() beş telemetri mesajını sonraki can_msg_step() çağrısında periyodu beklemeden bir kez
 * gönderilecek diye işaretler; periyodik zamanlamayı değiştirmez.
 * Kalan fonksiyonlar telemetrideki hesapları komut satırıyla paylaşır: durum (BMS_State), kestirimin tazeliği
 * (500 ms), oranın yüzdesi (0-100) ve en yüksek/en düşük hücre gerilimi (mV).
 */

#ifndef CAN_MSG_H
#define CAN_MSG_H

#include <stdbool.h>

#include "bms_types.h"
#include "estimation.h"
#include "measurement.h"
#include "protection.h"
#include "statemachine.h"

#define CAN_MSG_HOST_ID 0x200U

typedef enum
{
    STATE_INIT   = 0,
    STATE_IDLE   = 1,
    STATE_PRECHG = 2,
    STATE_DSG    = 3,
    STATE_CHG    = 4,
    STATE_BOTH   = 5,
    STATE_FAULT  = 6
} can_state_t;

void can_msg_step(const meas_adc_t *adc, const meas_bq_t *bq, const est_out_t *est, prot_faults_t faults,
                  bms_time_ms_t now_ms);
bool can_msg_read_command(bms_time_ms_t now_ms, sm_command_t *command);
void can_msg_send_all(void);

can_state_t can_msg_get_state(prot_faults_t faults);
bool can_msg_est_fresh(const est_out_t *est, bms_time_ms_t now_ms);
uint8_t can_msg_to_percent(float ratio);
void can_msg_get_cell_range(const meas_bq_t *bq, bms_cell_mv_t *max_mv, bms_cell_mv_t *min_mv);

#endif /* CAN_MSG_H */
