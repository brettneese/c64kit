/**
 * c64kit - Bank switching helper implementation
 */
#include <c64kit/mem/banking.h>

static banking_cart_mode_t g_cart_mode = BANKING_CART_8K;
static uint8_t g_cart_bank = 0;
static uint16_t g_reu_bank = 0;

void banking_set_cartridge_mode(banking_cart_mode_t mode) {
    g_cart_mode = mode;
}

banking_cart_mode_t banking_get_cartridge_mode(void) {
    return g_cart_mode;
}

void banking_set_cartridge_bank(uint8_t bank) {
    g_cart_bank = bank;
    *(volatile uint8_t *)0xDE00 = bank;
}

uint8_t banking_get_cartridge_bank(void) {
    return g_cart_bank;
}

void banking_set_reu_bank(uint16_t bank) {
    g_reu_bank = bank;
}

uint16_t banking_get_reu_bank(void) {
    return g_reu_bank;
}
