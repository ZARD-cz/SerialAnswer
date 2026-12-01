#ifndef CRC_16_H
#define CRC_16_H
#include <stdint.h>
#include <stddef.h>


void crc_16(const uint8_t *data, size_t len, uint8_t *out);


#endif