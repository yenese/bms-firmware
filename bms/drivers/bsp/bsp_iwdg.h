/** @file bsp_iwdg.h
 *
 * @brief Bağımsız watchdog (IWDG): başlat, besle, reset nedenini oku.
 *
 * Süre CubeMX'te sabittir (~500 ms). Başladıktan sonra durdurulamaz, debug durdurmada donar.
 * Kimin ve ne zaman besleyeceği çağıranın işidir. bsp_iwdg_start() ikinci kez çağrılırsa ve
 * bsp_iwdg_feed() başlamadan çağrılırsa BMS_ERR_STATE döner. bsp_iwdg_caused_reset() IWDG reset
 * bayrağını okuyup bütün reset bayraklarını temizler, açılışta bir kez çağrılmalıdır.
 * Başlatma bir kez denenir; MX_IWDG_Init içinden hata yoluyla yeniden çağrılırsa BMS_ERR_STATE döner
 * (IWDG HAL_IWDG_Init'in ilk adımında başlamış olur).
 * Başlık HAL tipi içermez.
 */

#ifndef BSP_IWDG_H
#define BSP_IWDG_H

#include <stdbool.h>

#include "bms_status.h"

bms_status_t bsp_iwdg_start(void);
bms_status_t bsp_iwdg_feed(void);
bool bsp_iwdg_caused_reset(void);

#endif /* BSP_IWDG_H */
