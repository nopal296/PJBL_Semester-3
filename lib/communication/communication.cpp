#include "communication.h"







bool rxValidationData (uint8_t rxBuff[11] , uint8_t expectedData[11]) {
  for(int i = 0; i < 11; i++){
      if (rxBuff[i] != expectedData[i]){
        return false;
      }
  }
  return true;
}