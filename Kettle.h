#ifndef KETTLE_H
#define KETTLE_H

struct SensorDate {
  int number;
  float temperature;
  // время в минутах от начала работы, когда были данные сенсора были обновлены
  unsigned long UpdateTime;
};

struct Notification {
  // начальная температура, с которой проверяется текущая
  float temperature;
  // оповещать, если температура изменилась на temp_changes 
  float temp_changes;
  // необходимо оповещять при изменении на temp_chages;
  bool IsNeedNotify;
  bool IsInit;
  bool IsAlert = false;
  String message = "";
};


class Kettle {
public:
  /// Конструктор
  /// pin - пин управления реле
  /// adress - с какого адреса писать/читать EEPROM
  /// InversControl - "обратное" управелние - для котла ( LOW для реле - котёл включен)
  Kettle(int pin, int adress, bool InversControl, const char* _prefix);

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
    const char* prefix;
    String error_checkTemp = "";
    Notification notif;


private:
  int cntrlEEPROM;
  int pin_kettle;
  int EEPROM_StartAdress;
  // Инверсное управление реле
  // Для котла - должно быть true
  bool IsInversControl;
  
};

#endif