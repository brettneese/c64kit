/**
 * c64kit - Bank switching helpers
 */
#ifndef C64KIT_BANKING_H
#define C64KIT_BANKING_H

#include <stdint.h>

typedef enum {
    BANKING_CART_8K = 0,
    BANKING_CART_16K = 1,
} banking_cart_mode_t;

void banking_set_cartridge_mode(banking_cart_mode_t mode);
banking_cart_mode_t banking_get_cartridge_mode(void);

void banking_set_cartridge_bank(uint8_t bank);
uint8_t banking_get_cartridge_bank(void);

void banking_set_reu_bank(uint16_t bank);
uint16_t banking_get_reu_bank(void);

#endif /* C64KIT_BANKING_H */
