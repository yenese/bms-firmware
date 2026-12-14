/** @file system.h
 *
 * @brief Sistem açılışı: driver init'leri, görevlerin oluşturulması, güvenli durma.
 *
 * system_start() main() içinde, zamanlayıcı başlamadan önce bir kez çağrılır; zamanlayıcıyı başlatmaz.
 * system_halt() geri dönmez: kesmeleri ve üç FET'i kapatır, IWDG'yi başlatır, reset bekler.
 * system_halt() kesmeleri kapattıktan sonra IWDG'yi başlatır; HAL_IWDG_Init IWDG'yi ilk adımında
 * başlattığı için kesmeler kapalıyken tick ilerlemese de reset gelir. Error_Handler da system_halt çağırır.
 * system_send_command() StateMachine komut kuyruğuna yazar ve görevi uyandırır; kuyruk doluysa komut atılır.
 * Başlık FreeRTOS ve HAL tipi içermez.
 */

#ifndef SYSTEM_H
#define SYSTEM_H

#include "statemachine.h"

void system_start(void);
void system_halt(void);

void system_send_command(sm_command_t command);

#endif /* SYSTEM_H */
