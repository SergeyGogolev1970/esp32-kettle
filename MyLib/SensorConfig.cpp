// SensorConfig.cpp

#include "SensorConfig.h"

// Конструктор
SensorConfig::SensorConfig() {
  // Инициализация массива с ID и номерами датчиков
  sensorList[0] = { {0x28, 0xFA, 0xA9, 0x7B, 0x04, 0x00, 0x00, 0xC1}, 1 }; 
  sensorList[1] = { {0x28, 0xC7, 0x52, 0x5D, 0x05, 0x00, 0x00, 0x62}, 2 };
  sensorList[2] = { {0x28, 0x62, 0x34, 0x37, 0x00, 0x00, 0x00, 0xE6}, 3 }; 
  sensorList[3] = { {0x28, 0x79, 0x3C, 0x5D, 0x05, 0x00, 0x00, 0xC5}, 4 };
  sensorList[4] = { {0x28, 0x5E, 0x88, 0x5D, 0x05, 0x00, 0x00, 0xA6}, 5 }; 
  sensorList[5] = { {0x28, 0x7A, 0xEA, 0x37, 0x00, 0x00, 0x00, 0xE0}, 6 };
  sensorList[6] = { {0x28, 0x48, 0xBA, 0x43, 0x00, 0x00, 0x00, 0x50}, 7 };
  sensorList[7] = { {0x28, 0xE7, 0xF6, 0x43, 0x00, 0x00, 0x00, 0xE0}, 8 }; 
  sensorCount = 8; // Количество датчиков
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