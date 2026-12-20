#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include <Arduino.h>  

bool rxValidationData (uint8_t rxBuff[15] , uint8_t expectedData[15]);
int float_to_uint(float x, float x_min, float x_max, int bits);
float uint_to_float(int x_int, float x_min, float x_max, int bits);
#endif