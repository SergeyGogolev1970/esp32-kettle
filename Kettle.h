#ifndef KETTLE_H
#define KETTLE_H

struct SensorDate {
  int number;
  float temperature;
  // время в минутах от начала работы, когда были данные сенсора были обновлены
  unsigned long UpdateTime;
};

class Kettle {
public:
  /// Конструктор
  /// pin - пин управления реле
  /// adress - с какого адреса писать/читать EEPROM
  /// InversControl - "обратное" управелние - для котла ( LOW для реле - котёл включен)
  Kettle(int pin, int adress, bool InversControl, String prefix);

  /// чтение сохранённых данных из EEPROM
  // нужен проверочный байт, по которому будет ясно, но ещё не было сохранений
  bool EEPROM_load();
  void EEPROM_save();
  void ON();
  void OFF();
  bool readStatus();
  void tempSave( int NumSens, float tempC);
  void checkTemp();

    // Публичные свойства
    SensorDate work_sensor;    
    SensorDate alartONsensor;
    SensorDate alartOFFsensor;
    bool IsHandleRejim;
    bool IsHandleStatus;
    int tempON;
    int tempOFF;
    int alartONtemp;
    int alartOFFtemp;
    // котёл включен = true (реле выключено)
    bool status;
    String prefix = "";
    String error_checkTemp = "";

private:
  int cntrlEEPROM;
  int pin_kettle;
  int EEPROM_StartAdress;
  // Инверсное управление реле
  // Для котла - должно быть true
  bool IsInversControl;
};

#endif