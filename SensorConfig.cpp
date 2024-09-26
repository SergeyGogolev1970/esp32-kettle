// SensorConfig.cpp

#include "SensorConfig.h"


/*
1	-	28FAA97B040000C1
2	-	28C7525D05000062
3	-	28623437000000E6
4	-	28793C5D050000C5
5	-	285E885D050000A6
6	-	287AEA37000000E0	- немного завышает температуру на 0,5 градуса
7	-	2848BA4300000050
8	-	28E7F643000000E0

*/

// Конструктор
SensorConfig::SensorConfig() {
  // Инициализация массива с ID и номерами датчиков
  sensorList[0] = { {0x28, 0xFF, 0x6A, 0x1C, 0x32, 0x17, 0x04, 0x5C}, 1 };
  sensorList[1] = { {0x28, 0xFF, 0x6A, 0x1C, 0x32, 0x17, 0x04, 0x5D}, 2 };
  sensorList[2] = { {0x28, 0xFF, 0x6A, 0x1C, 0x32, 0x17, 0x04, 0x5E}, 3 };
  sensorCount = 3; // Количество датчиков
}

// Метод для получения номера сенсора по его ID
int SensorConfig::getSensorNumber(const DeviceAddress& id) const {
  for (int i = 0; i < sensorCount; i++) {
    if (memcmp(sensorList[i].id, id, 8) == 0) {
      return sensorList[i].number;
    }
  }
  return -1; // Если ID не найден
}

// Метод для получения ID сенсора по его номеру
bool SensorConfig::getSensorID(int number, DeviceAddress& id) const {
  for (int i = 0; i < sensorCount; i++) {
    if (sensorList[i].number == number) {
      memcpy(id, sensorList[i].id, 8);
      return true;
    }
  }
  return false; // Если номер не найден
}