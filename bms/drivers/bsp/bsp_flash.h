/** @file bsp_flash.h
 *
 * @brief İç flash bank 2 ham erişimi: sayfa sil, yaz, oku.
 *
 * Alan, bank 2 başına göre offset ile adreslenir (0 .. 128 sayfa x 2048 bayt). Yazma double word (8 bayt)
 * birimindedir: offset ve len 8'in katı olmalı, hedef silinmiş olmalı. Silme bloklayıcıdır. Okuma bellekten
 * kopyalar; okuma sırasında ECC çift hata olursa BMS_ERR_CRC döner. bsp_flash_init() DBANK bitini kontrol eder,
 * option byte yazmaz; başarısızsa diğer fonksiyonlar BMS_ERR_STATE döner. bsp_flash_nmi() NMI_Handler'dan
 * çağrılır: yalnızca bank 2'deki (system flash dışı) ECC çift hatada bayrağı temizler ve true döner;
 * bank 1'deki ya da başka NMI'da bayrağa dokunmaz, false döner.
 * Kayıt biçimi, CRC ve yazma sıklığı çağıranın işidir. Çok görevli kullanımda kilit yoktur.
 * Başlık HAL tipi içermez.
 */

#ifndef BSP_FLASH_H
#define BSP_FLASH_H

#include <stdbool.h>
#include <stdint.h>

#include "bms_status.h"

bms_status_t bsp_flash_init(void);

bms_status_t bsp_flash_erase(uint32_t page);
bms_status_t bsp_flash_write(uint32_t offset, const uint8_t *data, uint32_t len);
bms_status_t bsp_flash_read(uint32_t offset, uint8_t *buffer, uint32_t len);

bool bsp_flash_nmi(void);

#endif /* BSP_FLASH_H */
