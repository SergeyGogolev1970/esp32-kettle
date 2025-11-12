#ifndef KETTLE_H
#define KETTLE_H

class MyString {
private:
    char text[200]; // Массив символов для хранения строки

public:
    // Конструктор по умолчанию
    MyString() {
      text[0] = '\0';    
    } 

    MyString(const char* newText) {
        strncpy(text, newText, sizeof(text)); // Копируем новую строку в массив text
    }

    void setString(const char* newText) {
        strncpy(text, newText, sizeof(text)); // Копируем новую строку в массив text
    }

    const char* getString() {
        return text; // Возвращаем указатель на массив text
    }

    operator String() const {
        return String(text); // Преобразование MyString в String
    }

    MyString& operator=(const char* newText) {
        setString(newText); // Перегруженный оператор присваивания для MyString
        return *this;
    }

    MyString& operator=(const String& str) {
        str.toCharArray(text, sizeof(text)); // Копируем строку из объекта String в массив text
        return *this;
    }
    
    MyString operator+(const MyString& other) const {
        MyString result;
        snprintf(result.text, sizeof(result.text), "%s%s", text, other.text);
        return result;
    }
};


enum class Event {
  NotEvent,
  NotWorkSensorDefined,
  MoreTimeUpdate, 
  ON,
  OFF,
  TempNotify
};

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
  //String message = "";
  Event event;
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
  void SetWorkSensor( int numsens );
  void SetEvent( Event event) ;

    // Публичные свойства
    SensorDate work_sensor;    
    SensorDate alartONsensor;
    SensorDate alartOFFsensor;
    bool IsHandleRejim;
    bool IsHandleStatus;
    int tempON, lasttempON;
    int tempOFF, lasttempOFF;
    int alartONtemp;
    int alartOFFtemp;
    // котёл включен = true (реле выключено)
    bool status;
    const char* prefix;
    //String error_checkTemp = "";
    Notification notif;
    // Если данные сенсора не обновлялись более этого времени (минут), включать
    int MoreTimeUpdate;


private:
  int cntrlEEPROM;
  int pin_kettle;
  int EEPROM_StartAdress;
  // Инверсное управление реле
  // Для котла - должно быть true
  bool IsInversControl;
  
};

#endif