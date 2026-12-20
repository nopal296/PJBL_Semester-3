#include "communication.h"


bool rxValidationData (uint8_t rxBuff[11] , uint8_t expectedData[11]) {
  for(int i = 0; i < 11; i++){
      if (rxBuff[i] != expectedData[i]){
        return false;
      }
  }
  return true;
}

int float_to_uint(float x, float x_min, float x_max, int bits) {
	float span = x_max - x_min;
	float offset = x_min;

	if(x > x_max) x = x_max;
	else if(x < x_min) x = x_min;

	return (int) ((x - offset)*((float)((1<<bits)-1))/span);
}

float uint_to_float(int x_int, float x_min, float x_max, int bits) {
	float span = x_max - x_min;
	return ((float)x_int) * span / ((float)((1 << bits) - 1)) + x_min;
}