#include <EEPROM.h>   
#include "Kettle.h"

Kettle::Kettle( int pin, int adress, bool InversControl, const char* _prefix) {
  // котёл - выход теплоносителя - номер сенсора = 3;
    work_sensor.number = 0;
    tempON = 14;
    tempOFF = 20;
    lasttempON = tempON;
    lasttempOFF = tempOFF;
    cntrlEEPROM = 97; //-128..128
    pin_kettle = pin;
    EEPROM_StartAdress = adress;
    IsInversControl = InversControl;
    prefix = _prefix;
    notif.temp_changes = 1;
    notif.IsInit = false;
    notif.IsNeedNotify = true;
    notif.event = Event::NotEvent;
    // Если данные сенсора не обновлялись более этого времени (минут), включать
    MoreTimeUpdate = 30;
}

// Реализация метода setValue
bool Kettle::EEPROM_load() {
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
  lasttempON = tempON;
  lasttempOFF = tempOFF;

  return true;
}

void Kettle::EEPROM_save() {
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

void Kettle::ON() {
  status = true;
  if ( IsInversControl )
    digitalWrite( pin_kettle, LOW);
  else
    digitalWrite( pin_kettle, HIGH);
}

void Kettle::OFF() {
  status = false;
  if ( IsInversControl )
    digitalWrite( pin_kettle, HIGH);
  else
    digitalWrite( pin_kettle, LOW);
}

bool Kettle::readStatus() {
  bool RS = digitalRead( pin_kettle);
  if ( IsInversControl )
    RS = ! RS;
  return RS;
}

void Kettle::tempSave( int NumSens, float tempC){
  if ( work_sensor.number == NumSens) {
    work_sensor.temperature = tempC;
    work_sensor.UpdateTime = millis()/60000;
    if (!notif.IsInit) 
      notif.temperature = tempC;
      notif.IsInit = true;
  }
}

void Kettle::SetWorkSensor( int numsens ) {
  work_sensor.number= numsens;
}

void Kettle::SetEvent( Event event) {
  notif.IsAlert = true;
  notif.event = event;  
}

void Kettle::checkTemp() {
  // Serial.println("\ncheckTemp for " + prefix);
  // Serial.println("sensor temperature =  " + String( work_sensor.temperature));
  // Serial.println("Last time update = " + String(millis()/60000 - work_sensor.UpdateTime) + " минут назад");

  //TODO
  // если сенсор отвалился, и давно, что делать? в аварийной ситуации
  // коли пока нет аварийных сенсоров!!

  String mesError = "";
  if ( work_sensor.number == 0 ) {  
    SetEvent( Event::NotWorkSensorDefined);
    ON();
    return;
  }
  else {
    // // Если данные сенсора не обновлялись более этого времени (минут), включать
    long diff = millis()/60000 - work_sensor.UpdateTime;
    if ( diff > MoreTimeUpdate) {    
      SetEvent( Event::MoreTimeUpdate);
      ON();
      return;
    }
  }
  SetEvent( Event::NotEvent);

  if ( work_sensor.temperature < tempON && ! status) {
    SetEvent( Event::ON);
    ON();
  }
  if ( work_sensor.temperature > tempOFF && status) {    
    SetEvent( Event::OFF);
    OFF();
  }

  if (notif.IsNeedNotify && notif.IsInit) 
  {
    float differ =  work_sensor.temperature - notif.temperature;
    if ( abs(differ) >= notif.temp_changes ) {
      notif.temperature= work_sensor.temperature;
      Serial.println("\nTemperature notify");
      SetEvent( Event::TempNotify);
      
        // String mess = sensorconfig.getName(work_sensor.number)+" "+String(work_sensor.temperature) + "\n";
        // mess += notif.message;
        // notif.message = "";
        // bot_sendMessage(CHAT_ID, mess, "");
    }

  }
}
