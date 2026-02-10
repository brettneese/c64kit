/**
 * c64kit - REU (RAM Expansion Unit) API
 */
#ifndef C64KIT_REU_H
#define C64KIT_REU_H

#include <stdbool.h>
#include <stdint.h>

bool reu_detect(void);
void reu_init(void);

bool reu_transfer_to_reu(uint16_t c64_address, uint32_t reu_address, uint16_t length);
bool reu_transfer_from_reu(uint16_t c64_address, uint32_t reu_address, uint16_t length);

#endif /* C64KIT_REU_H */
