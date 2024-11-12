
int tempint = 0;

void Ftemp() {

}

class Person {
private:
    // Свойства класса
    String name;
    int age;

public:
    // Конструктор по умолчанию
    Person() : name(""), age(0) {}

    // Конструктор с параметрами
    Person(const String& name, int age) : name(name), age(age) {}

    // Методы для установки и получения имени
    void setName(const String& name) {
        this->name = name;
    }

    String getName() const {
        return name;
    }

    // Методы для установки и получения возраста
    void setAge(int age) {
        this->age = age;
    }

    int getAge() const {
      Ftemp();
      tempint = 1;
        return age;
    }

    // Метод для вывода информации о человеке
    void displayInfo() const {
        Serial.print( "Name: "); 
    }
};
