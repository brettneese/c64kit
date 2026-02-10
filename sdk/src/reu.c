/**
 * c64kit - REU API implementation
 */
#include <c64kit/mem/reu.h>

#define REU_STATUS      (*(volatile uint8_t *)0xDF00)
#define REU_COMMAND     (*(volatile uint8_t *)0xDF01)
#define REU_C64_ADDR_LO (*(volatile uint8_t *)0xDF02)
#define REU_C64_ADDR_HI (*(volatile uint8_t *)0xDF03)
#define REU_REU_ADDR_LO (*(volatile uint8_t *)0xDF04)
#define REU_REU_ADDR_MI (*(volatile uint8_t *)0xDF05)
#define REU_REU_ADDR_HI (*(volatile uint8_t *)0xDF06)
#define REU_LENGTH_LO   (*(volatile uint8_t *)0xDF07)
#define REU_LENGTH_HI   (*(volatile uint8_t *)0xDF08)
#define REU_CTRL        (*(volatile uint8_t *)0xDF09)

static bool g_reu_present = false;

static bool reu_program_transfer(uint16_t c64_address, uint32_t reu_address, uint16_t length, uint8_t command) {
    if (!g_reu_present || length == 0) {
        return false;
    }

    REU_C64_ADDR_LO = (uint8_t)(c64_address & 0xFFu);
    REU_C64_ADDR_HI = (uint8_t)(c64_address >> 8);

    REU_REU_ADDR_LO = (uint8_t)(reu_address & 0xFFu);
    REU_REU_ADDR_MI = (uint8_t)((reu_address >> 8) & 0xFFu);
    REU_REU_ADDR_HI = (uint8_t)((reu_address >> 16) & 0xFFu);

    REU_LENGTH_LO = (uint8_t)(length & 0xFFu);
    REU_LENGTH_HI = (uint8_t)(length >> 8);

    REU_CTRL = 0x80u;
    REU_COMMAND = (uint8_t)(command | 0x90u);

    return true;
}

bool reu_detect(void) {
    uint8_t status = REU_STATUS;
    g_reu_present = status != 0xFFu;
    return g_reu_present;
}

void reu_init(void) {
    g_reu_present = reu_detect();
    if (g_reu_present) {
        REU_CTRL = 0x00u;
    }
}

bool reu_transfer_to_reu(uint16_t c64_address, uint32_t reu_address, uint16_t length) {
    return reu_program_transfer(c64_address, reu_address, length, 0x00u);
}

bool reu_transfer_from_reu(uint16_t c64_address, uint32_t reu_address, uint16_t length) {
    return reu_program_transfer(c64_address, reu_address, length, 0x01u);
}
