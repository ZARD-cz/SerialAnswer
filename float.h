#ifndef FLOAT_H_
#define FLOAT_H_H

void pack_float(float x,uint8_t data[4]);

float unpack_float(const uint8_t data[4]);

#endif