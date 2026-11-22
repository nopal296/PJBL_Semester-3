#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include <Arduino.h>  

bool rxValidationData (uint8_t rxBuff[11] , uint8_t expectedData[11]);

#endif