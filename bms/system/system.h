/** @file system.h
 *
 * @brief Sistem açılışı: driver init'leri, görevlerin oluşturulması, güvenli durma.
 *
 * system_start() main() içinde, zamanlayıcı başlamadan önce bir kez çağrılır; zamanlayıcıyı başlatmaz.
 * system_halt() geri dönmez: kesmeleri kapatır, IWDG'yi başlatır ve reset bekler.
 * system_halt() kesmeleri kapattıktan sonra IWDG'yi başlatır; HAL_IWDG_Init IWDG'yi ilk adımında
 * başlattığı için kesmeler kapalıyken tick ilerlemese de reset gelir. Error_Handler da system_halt çağırır.
 * Başlık FreeRTOS ve HAL tipi içermez.
 */

#ifndef SYSTEM_H
#define SYSTEM_H

void system_start(void);
void system_halt(void);

#endif /* SYSTEM_H */
