#ifndef GLOBAL_H                                                     //
#define GLOBAL_H                                                     //
//==========Описывает структуру распределения памяти=================
struct strConfig{                                                    //
  String ssid = "ZyXEL";                                                                    // Назва локального WiFi
  String password = "QWERTYASDFGZXC";                                                           // Пароль локального WiFi
  String ssidAP = "Termostat-ESP01";                                                      // Назва точки доступу
  String passwordAP = "";                                                                 // Пароль точки доступу
  String mqtt_server = "m14.cloudmqtt.com";                                               // Имя сервера MQTT
  String mqtt_user = "s*******";                                                          // Логи от сервер
  String mqtt_pass = "S***********";                                                      // Пароль от сервера
  int mqtt_port = 11111;                                                                  // Порт для подключения к серверу MQTT
  float tempOn;                                                      // 4 Byte
  float tempOff;                                                     // 4 Byte
} config;                                                            //
//==========Запись в ЕЕПРОМ длинных чисел с разбивкой их побайтно====
void EEPROMWritelong(int address, long value){                       //
  byte four = (value & 0xFF);                                        //
  byte three = ((value >> 8) & 0xFF);                                //
  byte two = ((value >> 16) & 0xFF);                                 //
  byte one = ((value >> 24) & 0xFF);                                 //
  EEPROM.write(address, four);                                       //
  EEPROM.write(address + 1, three);                                  //
  EEPROM.write(address + 2, two);                                    //
  EEPROM.write(address + 3, one);                                    //
}                                                                    //
//==========Запись в ЕЕПРОМ чисел с плавающей запятой ====
void EEPROMWriteFloat(int address, float value){                     //
  int Hpart = int(value);
  int Lpart = (value - Hpart) * 100 ;
  EEPROMWritelong(address, Hpart);
  EEPROM.write(address + 4, (Lpart& 0xFF));
  Serial.println("Save float(" + String(value) + ") - " + String (Lpart));
}                                                                    //
//==========Чтение из ЕЕПРОМа длинных чисел и выдача результата после сложения всех байт
long EEPROMReadlong(long address){                                   //
  long four = EEPROM.read(address);                                  // 
  long three = EEPROM.read(address + 1);                             //
  long two = EEPROM.read(address + 2);                               //
  long one = EEPROM.read(address + 3);                               //
  return ((four << 0) & 0xFF) + ((three << 8) & 0xFFFF) + ((two << 16) & 0xFFFFFF) + ((one << 24) & 0xFFFFFFFF);  
}
//==========Чтение из ЕЕПРОМа длинных чисел и выдача результата после сложения всех байт
float EEPROMReadFloat(int address){                                   //
  int Hpart = ((EEPROM.read(address) << 0) & 0xFF) + ((EEPROM.read(address + 1) << 8) & 0xFFFF) + ((EEPROM.read(address + 2) << 16) & 0xFFFFFF) + ((EEPROM.read(address + 3) << 24) & 0xFFFFFFFF);
  int Lpart = ((EEPROM.read(address + 4) << 0) & 0xFF);
  float HLpart = float(Hpart) + float(Lpart) / 100;
  Serial.println("Load float(" + String(HLpart) + ")");
  return (HLpart);  //
}                                                                //
//==========Провека на соответствия числа диаппазону 0-255===========
boolean checkRange(String Value){                                    // Данную функцию можно использовать для проверки вводимых значений в веб форме
  if(Value.toInt() < 0 || Value.toInt() > 255){                      //
    return false;                                                    //
  } else{                                                            //
    return true;                                                     //
  }                                                                  //
}                                                                    //
//==========Запись строк в EEPROM====================================
void WriteStringToEEPROM(int beginaddress, String string){           //
  char charBuf[string.length() + 1];                                 // Создаем буфер charBuf размером по количеству символов переменной string +1
  string.toCharArray(charBuf, string.length() + 1);                  // Записываем в буфер charBuf посимвольно символы из переменной string +1
  for(int t = 0; t < sizeof(charBuf); t++){                          // Создаем цикл по размеру буфера
    EEPROM.write(beginaddress + t, charBuf[t]);                      // Записываем в ЕЕПРОМ смиволы из буфера
  }                                                                  //
}                                                                    //
//==========Чтение строки из ЕЕПРОМ==================================
String ReadStringFromEEPROM(int beginaddress){                       //
  volatile byte counter = 0;                                         //
  char rChar;                                                        //
  String retString = "";                                             //
  while(1){                                                          //
    rChar = EEPROM.read(beginaddress + counter);                     // читаем значение ячейки памяти
    if(rChar == 0) break;                                            // если пришел 0 то выходим
    if(counter > 31) break;                                          // если прочитали 32 байта то выходим
    counter++;                                                       //
    retString.concat(rChar);                                         // конвертируем значерие в символ и слаживаем его в строку
  }                                                                  //
  return retString;                                                  //
}                                                                    //
//==========Записываем в ЕЕПРОМ значения наших переменных============
void WriteConfigDefault(){                                           //
  EEPROM.write(0, 'C');                                              // В первые 3 ячейки записываем CFG - как индикатор того что там уже есть данные
  EEPROM.write(1, 'F');                                              //
  EEPROM.write(2, 'G');                                              //
  WriteStringToEEPROM(16, config.ssid);                              // 32 Byte
  WriteStringToEEPROM(48, config.password);                          // 32 Byte
  WriteStringToEEPROM(80, config.ssidAP);                            // 32 Byte
  WriteStringToEEPROM(112, config.passwordAP);                       // 32 Byte
  WriteStringToEEPROM(144, config.mqtt_server);                      // 32 Byte
  WriteStringToEEPROM(176, config.mqtt_user);                        // 32 Byte
  WriteStringToEEPROM(208, config.mqtt_pass);                        // 32 Byte
  EEPROMWritelong(240, config.mqtt_port);                            // 4 Byte
  EEPROMWriteFloat(244, config.tempOn);                               // 5 Byte!!!
  EEPROMWriteFloat(249, config.tempOff);                              // 5 Byte!!!
  EEPROM.commit();                                                   //
  Serial.println("WRITE Configurarion!!!");                          //
}                                                                    //
//==========Чтение из ЕЕПРОМ - данных в наши переменные==============
boolean ReadConfig(){                                                //
  if(EEPROM.read(0) == 'C' && EEPROM.read(1) == 'F' && EEPROM.read(2) == 'G'){ // Если в первых ячейках CFG - память содержит данные
    Serial.println("Configurarion Found!");                          //
    config.ssid        = ReadStringFromEEPROM(16);                   // 32 Byte
    config.password    = ReadStringFromEEPROM(48);                   // 32 Byte
    config.ssidAP      = ReadStringFromEEPROM(80);                   // 32 Byte
    config.passwordAP  = ReadStringFromEEPROM(112);                  // 32 Byte
    config.mqtt_server = ReadStringFromEEPROM(144);                  // 32 Byte
    config.mqtt_user   = ReadStringFromEEPROM(176);                  // 32 Byte
    config.mqtt_pass   = ReadStringFromEEPROM(208);                  // 32 Byte
    config.mqtt_port   = EEPROMReadlong(240);                        // 4 Byte
    config.tempOn      = EEPROMReadFloat(244);                        // 5 Byte!!!
    config.tempOff     = EEPROMReadFloat(249);                        // 5 Byte!!!
    return true;
  } else{                                                            //
    Serial.println("NOT Configurarion!!!");                          //
    WriteConfigDefault();                                            //
    return false;
  }                                                                  //
}                                                                    //
//==========Печать конфигурации======================================
void printConfig(){                                                  // Функция необходима только для процесса отладки
  Serial.println("Printing Config...........");                      //
  Serial.printf("C:%s\n", String(EEPROM.read(0)).c_str());           //
  Serial.printf("F:%s\n", String(EEPROM.read(1)).c_str());           //
  Serial.printf("G:%s\n", String(EEPROM.read(2)).c_str());           //
  Serial.printf("SSID:%s\n", config.ssid.c_str());                   //
  Serial.printf("PWD:%s\n", config.password.c_str());                //
  Serial.printf("SSID_AP:%s\n", config.ssidAP.c_str());              //
  Serial.printf("PWD_AP:%s\n", config.passwordAP.c_str());           //
  Serial.printf("mqtt_server:%s\n", config.mqtt_server.c_str());     //
  Serial.printf("mqtt_user:%s\n", config.mqtt_user.c_str());         //
  Serial.printf("mqtt_pass:%s\n", config.mqtt_pass.c_str());         //
  Serial.printf("mqtt_port: %ld\n", config.mqtt_port);               //
  Serial.printf("tempOn: %ld\n", config.tempOn);                     //
  Serial.printf("tempOff %ld\n", config.tempOff);                    //
}                                                                    //
//==========Форматирование памяти====================================
void ResetAll(){                                                     //
  EEPROM.begin(512);                                                 //
  for(int i = 0; i < 512; i++){                                      //
    EEPROM.write(i, 0);                                              // write a 0 to all 512 bytes of the EEPROM
  }                                                                  //
  EEPROM.end();                                                      //
  Serial.println("FORMAT EEPROM!!!");                                //
  //ESP.reset();                                                       //
}                                                                    //
//==========Конвертирование шестнацатиричного числа(символа) в десятичное(число)
unsigned char h2int(char c){                                         // from https://code.google.com/p/avr-netino/
  if(c >= '0' && c <= '9') return ((unsigned char)c - '0');          //
  if(c >= 'a' && c <= 'f') return ((unsigned char)c - 'a' + 10);     //
  if(c >= 'A' && c <= 'F') return ((unsigned char)c - 'A' + 10);     //
  return (0);                                                        //
}                                                                    //
//==========Декодировани url адресов=================================
String urldecode(String input){                                      //
  char c;                                                            //
  String ret = "";                                                   //
  for(byte t = 0; t < input.length(); t++){                          //
    c = input[t];                                                    //
    if(c == '+') c = ' ';                                            //
    if(c == '%'){                                                    //
      t++;                                                           //
      c = input[t];                                                  //
      t++;                                                           //
      c = (h2int(c) << 4) | h2int(input[t]);                         //
    }                                                                //
    ret.concat(c);                                                   //
  }                                                                  //
  return ret;                                                        //
}                                                                    //
#endif                                                               //
//===================================================================
