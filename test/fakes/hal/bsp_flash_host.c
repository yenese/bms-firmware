/** @file bsp_flash_host.c
 *
 * @brief Gerçek bsp_flash.c'yi host'ta derler: BSP_FLASH_BASE işaretçi genişliğine çevrilir.
 *
 * Hedefte işaretçi 32 bit olduğu için (const void *)(BSP_FLASH_BASE + offset) sorunsuzdur; 64 bit host'ta
 * aynı satır -Wint-to-pointer-cast verir. Uyarı kapatılmaz, yalnız sabitin tipi burada değiştirilir.
 * Süit, bms/drivers/bsp/bsp_flash.c yerine bu dosyayı listeler.
 */

#include <stdint.h>

#include "board.h"

#undef BSP_FLASH_BASE
#define BSP_FLASH_BASE ((uintptr_t)0x08040000UL)

#include "../../../bms/drivers/bsp/bsp_flash.c"
