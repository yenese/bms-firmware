/** @file can_msg.h
 *
 * @brief CAN mesajları (şartname Rev 3.4 §4.2): 0x100-0x104 telemetri gönderir, 0x200 komutunu çözer.
 *
 * Yalnızca Comms görevi çağırır; beklemez, FreeRTOS çağırmaz. can_msg_step() zamanı gelen mesajları gönderir,
 * arıza bitleri değişince 0x101'i beklemeden gönderir, bus-off'ta 100 ms'de bir çıkmayı dener. Gönderme kuyruğu
 * doluysa mesaj sonraki çağrıda güncel veriyle gönderilir. NULL parametrede hiçbir şey yapmaz.
 * can_msg_read_command() alınan çerçeveleri okur; StateMachine'e gidecek komut bulursa true döner, kuyruk bitince
 * false. Dengeleme komutlarını kendisi uygular. Anahtarı 0xA5 olmayan ve tanınmayan komut yok sayılır.
 */

#ifndef CAN_MSG_H
#define CAN_MSG_H

#include <stdbool.h>

#include "bms_types.h"
#include "estimation.h"
#include "measurement.h"
#include "protection.h"
#include "statemachine.h"

void can_msg_step(const meas_adc_t *adc, const meas_bq_t *bq, const est_out_t *est, prot_faults_t faults,
                  bms_time_ms_t now_ms);
bool can_msg_read_command(bms_time_ms_t now_ms, sm_command_t *command);

#endif /* CAN_MSG_H */
