#include <EEPROM.h>   
#include "Kettle.h"

Kettle::Kettle( int pin, int adress, bool InversControl, String _prefix) {
  // котёл - выход теплоносителя - номер сенсора = 3;
    work_sensor.number = 0;
    tempON = 14;
    tempOFF = 20;
    cntrlEEPROM = 97; //-128..128
    pin_kettle = pin;
    EEPROM_StartAdress = adress;
    IsInversControl = InversControl;
    prefix = _prefix;
}

// Реализация метода setValue
bool Kettle::EEPROM_load() {
  int address = EEPROM_StartAdress;

  Serial.println("EEPROM_load "+ prefix + " adress "+ String(address));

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
  }
}

void Kettle::checkTemp() {
  // Serial.println("\ncheckTemp for " + prefix);
  // Serial.println("sensor temperature =  " + String( work_sensor.temperature));
  // Serial.println("Last time update = " + String(millis()/60000 - work_sensor.UpdateTime) + " минут назад");

  //TODO
  // если сенсор отвалился, и давно, что делать? в аварийной ситуации
  // коли пока нет аварийных сенсоров!!

  bool IsError = false;
  if ( work_sensor.number == 0 ) {
    error_checkTemp = "</br><span style=\"color:red;\">" + prefix + " Рабочий сенсор не определён. Включаем!!</span>";
    IsError = true;    
  }
  else {
    long diff = millis()/60000 - work_sensor.UpdateTime;
    if ( diff > 1) {    
      error_checkTemp = "</br><span style=\"color:red;\">" + prefix + " Значение рабочего сенсора не обновлялось уже "+ String(diff) + " минут. Включаем!!</span>";
      IsError = true;
    }
  }
  if ( IsError ) {
    ON();
    return;
  }

  if ( work_sensor.temperature < tempON && ! status) {
    Serial.println("\nВключили tempON "+ prefix + " " + String (tempON));
    ON();
  }
  if ( work_sensor.temperature > tempOFF && status) {    
    Serial.println("\nОТключили tempOFF "+ prefix + " " + String (tempOFF));
    OFF();
  }
  error_checkTemp = "";

}
