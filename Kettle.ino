
struct SensorDate1 {
  int number;
  float temperature;
  // время в минутах от начала работы, когда были данные сенсора были обновлены
  unsigned long UpdateTime;
};

struct Notification1 {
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


class Kettle1 {
public:

    // Публичные свойства
    SensorDate1 work_sensor;    
    SensorDate1 alartONsensor;
    SensorDate1 alartOFFsensor;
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
    Notification1 notif;


  /// Конструктор
  /// pin - пин управления реле
  /// adress - с какого адреса писать/читать EEPROM
  /// InversControl - "обратное" управелние - для котла ( LOW для реле - котёл включен)
  //Kettle1(int pin, int adress, bool InversControl, const char* _prefix);


  Kettle1( int pin, int adress, bool InversControl, const char* _prefix) {
    // котёл - выход теплоносителя - номер сенсора = 3;
      work_sensor.number = 0;
      tempON = 14;
      tempOFF = 20;
      cntrlEEPROM = 97; //-128..128
      pin_kettle = pin;
      EEPROM_StartAdress = adress;
      IsInversControl = InversControl;
      prefix = _prefix;
      notif.temp_changes = 1;
      notif.IsInit = false;
      notif.IsNeedNotify = true;
  }

  // Реализация метода setValue
  bool EEPROM_load() {
    int address = EEPROM_StartAdress;

    Serial.println("EEPROM_load "+ String(prefix) + " adress "+ String(address));

    if ( EEPROM.readByte(address) != (byte)cntrlEEPROM )
      return false;    
    address += sizeof(byte);
    work_sensor.number= EEPROM.readByte(address); 
    address += sizeof(byte);
    tempON = EEPROM.readByte(address ); 
    address += sizeof(byte);
    tempOFF = EEPROM.readByte(address ); 
    address += sizeof(byte);
    status = EEPROM.readBool(address );  
    address += sizeof(bool);

    return true;
  }

  void EEPROM_save() {
    int address = EEPROM_StartAdress;
    // контрольный параметр. Если он = 99 при чтении, значит было сохраненние.
    EEPROM.writeByte(address, (byte)cntrlEEPROM);  
    address += sizeof(byte);  
    EEPROM.writeByte(address, (byte)work_sensor.number); 
    address += sizeof(byte);
    EEPROM.writeByte(address, (byte)tempON); 
    address += sizeof(byte);
    EEPROM.writeByte(address, (byte)tempOFF); 
    address += sizeof(byte);
    EEPROM.writeBool(address, status); 
    address += sizeof(bool);

    EEPROM.commit();
  }

  void ON() {
    status = true;
    if ( IsInversControl )
      digitalWrite( pin_kettle, LOW);
    else
      digitalWrite( pin_kettle, HIGH);
  }

  void OFF() {
    status = false;
    if ( IsInversControl )
      digitalWrite( pin_kettle, HIGH);
    else
      digitalWrite( pin_kettle, LOW);
  }

  bool readStatus() {
    bool RS = digitalRead( pin_kettle);
    if ( IsInversControl )
      RS = ! RS;
    return RS;
  }

  void tempSave( int NumSens, float tempC){
    if ( work_sensor.number == NumSens) {
      work_sensor.temperature = tempC;
      work_sensor.UpdateTime = millis()/60000;
      if (!notif.IsInit) 
        notif.temperature = tempC;
        notif.IsInit = true;
    }
  }

  void checkTemp() {
    // Serial.println("\ncheckTemp for " + prefix);
    // Serial.println("sensor temperature =  " + String( work_sensor.temperature));
    // Serial.println("Last time update = " + String(millis()/60000 - work_sensor.UpdateTime) + " минут назад");

    //TODO
    // если сенсор отвалился, и давно, что делать? в аварийной ситуации
    // коли пока нет аварийных сенсоров!!

    bool IsError = false;
    String mesError = "";
    if ( work_sensor.number == 0 ) {
      mesError = "Рабочий сенсор не определён. Включаем";
      error_checkTemp = "</br><span style=\"color:red;\">" + String(prefix) + " " + mesError + "!!</span>";
      IsError = true;    
    }
    else {
      long diff = millis()/60000 - work_sensor.UpdateTime;
      if ( diff > 1) {    
        mesError = " Значение рабочего сенсора не обновлялось уже "+ String(diff) + " минут. Включаем";
        error_checkTemp = "</br><span style=\"color:red;\">" + String(prefix) + mesError + "!!</span>";
        IsError = true;
      }
    }
    if ( IsError ) {
      notif.IsAlert = true;
      notif.message = mesError;
      ON();
      return;
    }

    if ( work_sensor.temperature < tempON && ! status) {
      notif.IsAlert = true;
      mesError = "Включили "+ String(prefix) + " tempON =" + String (tempON);
      notif.message = mesError;
      Serial.println("\n" + mesError );
      ON();
    }
    if ( work_sensor.temperature > tempOFF && status) {    
      notif.IsAlert = true;
      mesError = "Выключили "+ String(prefix) + " tempOFF =" + String (tempOFF);
      notif.message = mesError;
      Serial.println("\n" + mesError );
      OFF();
    }
    error_checkTemp = "";

    if (notif.IsNeedNotify && notif.IsInit) 
    {
      float differ =  work_sensor.temperature - notif.temperature;

      if ( abs(differ) > notif.temp_changes ) {
        Serial.println("\nTemperature notify");
        notif.temperature= work_sensor.temperature;
        notif.IsAlert = true;
        
        String mess = sensorconfig.getName(work_sensor.number)+" "+String(work_sensor.temperature) + "\n";
        bot_sendMessage(CHAT_ID, mess, "");
      }

    }



  }

private:
  int cntrlEEPROM;
  int pin_kettle;
  int EEPROM_StartAdress;
  // Инверсное управление реле
  // Для котла - должно быть true
  bool IsInversControl;
  
};

