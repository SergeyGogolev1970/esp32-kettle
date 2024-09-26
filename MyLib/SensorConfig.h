// SensorConfig.h

#ifndef SENSORCONFIG_H
#define SENSORCONFIG_H

#include <DallasTemperature.h>

class SensorConfig {
public:
  // Конструктор
  SensorConfig();

  // Метод для получения номера сенсора по его ID
  int getSensorNumber(const DeviceAddress& id) const;

  // Метод для получения ID сенсора по его номеру
  bool getSensorID(int number, DeviceAddress& id) const;

private:
  // Структура для хранения ID и номера датчика
  struct Sensor {
    DeviceAddress id;
    int number;
  };

  // Массив структур с ID и номерами датчиков
  Sensor sensorList[10];
  int sensorCount;
};

#endif