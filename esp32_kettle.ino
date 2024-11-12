/*
  To upload through terminal you can use: curl -F "image=@firmware.bin" esp8266-webupdate.local/update
*/
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <time.h>
#include <DallasTemperature.h>
#include "ThingSpeak.h"
#include <HTTPUpdateServer.h>
#include "SensorConfig.h"
#include <EEPROM.h>
#include <UniversalTelegramBot.h>   // Universal Telegram Bot Library written by Brian Lough: https://github.com/witnessmenow/Universal-Arduino-Telegram-Bot
#include <ArduinoJson.h>

// Initialize Telegram BOT
  #define BOTtoken "7414464907:AAEl2TplBE-VeNuGNt1MkD7Jn3M6OQJQUoM"  // your Bot Token (Get from Botfather)

  // Use @myidbot to find out the chat ID of an individual or a group
  // Also note that you need to click "start" on a bot before it can
  // message you
  #define CHAT_ID "1256594115"

#define PIN_STROBE 13
#define PIN_CNTRL 14  //безконтрольно
#define PIN_KETTLE 15   // котёл
#define PIN_RELE 16
#define PIN_TEMPER 17

#define ONE_WIRE_BUS PIN_TEMPER
// D4 (GPIO2)- для 	80:7d:3a:61:62:d6 (.203) - esp8266
// D1 (GPIO5) - esp8266 - макетка
// ESP32C3 Dev Module - GPIO2
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature DS18B20(&oneWire);

const char* ssid = "ZyXEL";
const char* password = "QWERTYASDFGZXC";

String curIp;
/*
IPAddress ip(192,168,1,17);  //IP adres dlia prosmotra grafika web-brayzerom
IPAddress gateway(192,168,1,1);
IPAddress subnet(255,255,255,0);
*/
WebServer server(80);
HTTPUpdateServer httpUpdater;

WiFiClientSecure  client;
bool WiFiIsOk = false;


// кол-во точек на графике
#define LENGTH_SERIES 500

const uint16_t lengt=LENGTH_SERIES; //max kol tochek trenda
const uint16_t sensCntMax = 7;
int sensCnt=0;
int tick=-1;
// Вотермарк - какое значение tick является последним - для построения графиков
// график строится от 0 до tick, если wtm_tick < lengt
// если wtm_tick = lengt, то в 2 этапа - от tick до lengt и от 0 до tick
int wtm_tick = -1;

time_t tnow[lengt];
float h[lengt], t[lengt];
float temp[sensCntMax][lengt];
// текущая температура сенсоров
float curTemp[sensCntMax];
// время последнего обновления ( в секундах от начала работы МК)
unsigned long curTempUpdate[sensCntMax];
// хранит номер сенсора из списка сенсоров
int Numsens[sensCntMax];
float tempC;
float tempF;
bool SensorsOverflow = false;
// количество отвалов сенсоров
int CntFaultSensor = 0;


// ThingSpeak
//
  unsigned long myChannelNumber = 1;  // 2644411
  //const char * myWriteAPIKey = "X8T6T18LVRASJHTI";
  const char *myWriteAPIKey[] = {"X8T6T18LVRASJHTI", "UJD29EZ4CHS3KWFW", "7NB70N9ZLZ4T5Q6I"};
  // отправлять данные не чаще 1 раза в 15 секунд
  const int PeriodSendRequest = 16;
  // успешно или нет отправлены данные для каждого сенсора
  // 200 - успешно
  int SendRequestResult[sensCntMax];
  // Пришло время передавать данные сенсоров
  bool IsNeedSendRequest = false;
  // Момент времени сеанса связи
  unsigned long SendRequestPrevMillis = 0;
  // интервал для получения точки на графике и отправки данных в ThingSpeak
  long interval = 300000; 
  unsigned long previousMillis = 0;
  // глобальное разрешение на оптравку данных
  bool IsCanSendThing = true;

//DeviceAddress dopsens[5];


// Последний октет IP адреса
int curIpInt = 0;
int workIp = 206;
bool IsWorkModule = true;

SensorConfig sensorconfig;
// телеграмм 
//
  UniversalTelegramBot bot(BOTtoken, client);
  // Checks for new messages every 1 second.
  int botRequestDelay = 1000;
  unsigned long lastTimeBotRan;
  bool IsTelegramBotAvailable = false;

  const int ledPin = 2;
  bool ledState = LOW;


// Когда происходит перезапуск ESP-ки
  // адрес EEPROM для записи
  uint16_t WresetAdress = 500;
  // контрольная точка
  uint16_t WresetCntrl = 0;


#include "global.h"
#include "P_script.h"
#include "P_style.h"
#include "P_general.h"
#include "Kettle.h"


//сколько памяти свободно
int freeHeap=0;

const char* kettle_prefix = "Kettle";
const char* well_prefix = "Well";

Kettle kettle(PIN_KETTLE, 0, true, kettle_prefix);
Kettle well(PIN_RELE, 100, false, well_prefix);

// строб для WDT
TaskHandle_t Task1;
//TaskHandle_t Task2;

////////////////////////////////////////////////////////////////////////////////////////////////////////////
void handleRoot() {
  String trendstr;
  
  trendstr = F("<html>\
  <head>\
    <script type='text/javascript' src='https://www.gstatic.com/charts/loader.js'></script>\
    <meta http-equiv='refresh' content='1000'/>\
    <meta charset='UTF-8'>\
    <title>Daily temperature</title>\
    <script type='text/javascript'>\
      google.charts.load('current', {'packages':['corechart']});\
      google.charts.setOnLoadCallback(drawChart);\
\
      function drawChart() {\
        var data = new google.visualization.DataTable();\
      data.addColumn('datetime', 'Time');");

  int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
  for ( int i = 0; i < cnt ; i++) {  
    trendstr += "data.addColumn('number', '" + sensorconfig.getName(Numsens[i]) +", C');";
  }
  trendstr += "data.addRows(["; 

  trendstr += GetGrafDate();
 
      trendstr += F("]);\
\
        var options = {width: '100%',\
          title: 'Home temp & thingSpeak',\
          curveType: 'function',\
          legend: { position: 'bottom' },\
          hAxis: {format: 'dd.MM.yy HH:mm',\
          gridlines: {\
            count: 10,\
          },\
        }\
        };\
\
        var chart = new google.visualization.LineChart(document.getElementById('curve_chart'));\
        var formatter = new google.visualization.DateFormat({pattern: 'dd.MM.yyyy HH:mm'});\
        formatter.format(data, 0);\
        chart.draw(data, options);\
      }\
    </script>\
  </head>\
  <body>");
  trendstr += F("<div id='plate'>ESP32S2 Dev Modul<a href=\"http://192.168.0.175\">e<a href=\"http://192.168.0.202\">e</a><a href=\"http://192.168.0.203\">e</a><a href=\"http://192.168.0.204\">e</a><a href=\"http://192.168.0.205\">e</a><a href=\"http://192.168.0.206\">e<a href=\"/control\" style=\"color:brown\">e</a></div>");

  //trendstr += Print_html(); 

  trendstr += showTemp();
  //trendstr += "<div id='update'><a href='\\update'>update</a></div>";
  trendstr += F("<div id='curve_chart' style='width: 100%; height: 600px'></div>\
  </body>\
</html>");
  server.send ( 200, F("text/html; charset=utf-8"), trendstr );
}

///////////////////////////////
void bot_sendMessage( char* param1, StringSumHelper param2, char* param3){
  if ( IsTelegramBotAvailable && WiFiIsOk)
    bot.sendMessage( param1, param2, param3);
}

//////////////////////////////
// отслеживаем выполнение промежуточных точек, для определения проблемного кода
void CntrlPointSave( int CPoint) {
  EEPROM.writeInt( WresetAdress, CPoint);
}

/////////////////////////////
int CntrlPointRead( ) {
  int cntrlP = EEPROM.readInt( WresetAdress);
  bot_sendMessage( CHAT_ID, "Control point = " + String(cntrlP), "");
}

////////////////////////////////////////////////////////////////////////////////////////////////////
String showTemp() {
   String sout;
   unsigned long currentSecond = millis()/1000;
   sout = "<div id='temp' style='text-align: center;paddig-top: 40px;'><pre>";
   int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
    for ( int i = 0; i < cnt ; i++) {  
      //sout += "<p>Temp"+ String(Numsens[i]) + ": " + String(curTemp[i]) + "</p>";
      String time_expire = "";
      unsigned long shift = currentSecond - curTempUpdate[i];
      if ( shift > 5 )
        time_expire = "(" + String(shift) + " сек. назад)";
      sout += ""+ sensorconfig.getName(Numsens[i]) + ": " + String(curTemp[i]) + " " + time_expire + "          ";      
    }   
   sout += "</pre></div>";
    sout += "</br>Свободной памяти " + String(freeHeap);
    sout += "</br>tick=" + String(tick);
    sout += "</br>wtm_tick=" + String(wtm_tick);
    sout += "</br>lengt=" + String(lengt);
    if ( ! IsCanSendThing )
      sout += "</br>Отправка данных в ThingSpeak отключена.";
    if (!  IsWorkModule) 
      sout += "</br>Тестовый модуль.";
    sout += kettle.error_checkTemp + well.error_checkTemp;
   return sout;
}


/////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
void setup(void){

  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, ledState);

  pinMode( PIN_STROBE, OUTPUT);
  pinMode( PIN_RELE, OUTPUT);
  pinMode( PIN_KETTLE, OUTPUT);
  pinMode( PIN_CNTRL, INPUT);
  digitalWrite( PIN_RELE, LOW); // low - отключено и розетка на NO
  // пин PIN_KETTLE подключен к IN реле и если WDT жив, WDT подаёт низкий (открытый коллектор) на пин реле COM
  // котёл подключен к реле к NC - нормально-замкнутым контактам
  // чтобы включить котёл, надо PIN_KETTLE установить в LOW.
  // включенное реле - отключенный котёл.
  digitalWrite( PIN_KETTLE, LOW);  

  Serial.begin(115200); 
  EEPROM.begin(512);

  delay(2000);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  //WiFi.config(ip, gateway, subnet);

  configTime(4*3600, 0, "pool.ntp.org", "time.nist.gov"); //NTP sayti dlia schitivaniya vremeni

  Serial.println("");

  // Wait for connection
  int attemptConnect = 0;
  int MaxAttemptConnect = 10;
  while (WiFi.status() != WL_CONNECTED && attemptConnect++ < MaxAttemptConnect) {
    delay(500);
    Serial.print(".");
  }
  WiFiIsOk = ( WiFi.status() == WL_CONNECTED );
  if ( ! WiFiIsOk) 
    Serial.println("WiFi is _NOT_ available, but I'm working anyway.");
  else {
    Serial.println("");
    Serial.print("Connected to ");
    Serial.println(ssid);
    Serial.print("IP address: ");
    IPAddress localIP = WiFi.localIP();
    curIp= localIP.toString();
    curIpInt = localIP[3];
    Serial.println(curIp);
    Serial.println("HTTP server started");
  }
  IsWorkModule = (curIpInt == workIp );
  if ( IsWorkModule || ! WiFiIsOk) {
    Serial.println("Рабочий модуль");    
    IsTelegramBotAvailable = true;    
    IsCanSendThing = true;
  }
  else 
  {
    Serial.println("Тестовый модуль");
    IsCanSendThing = false;
    interval = 10000;
    IsTelegramBotAvailable = true;
  }
  
  
  SensorsInit();

  //tochka();
  ThingSpeak.begin(client);  // Initialize ThingSpeak

  if (kettle.EEPROM_load()) {
    if ( kettle.status) kettle.ON(); else kettle.OFF();
  }

  if (well.EEPROM_load()) {
    Serial.println("well.EEPROM OK");
    if ( well.status) well.ON(); else well.OFF();
  }
  else
    Serial.println("well.EEPROM FAILED");

  httpUpdater.setup(&server);
  server.on("/", handleRoot);
  server.on("/set_kettle", handleSetParameterKettle);
  server.on("/set_well", handleSetParameterWell);
  server.on("/general.html", send_general_html); 
  server.on("/style.css", [](){Serial.println("style.css"); server.send_P ( 200, "text/plain", PAGE_Style_css);});
  server.on("/microajax.js", [](){Serial.println("microajax.js"); server.send_P ( 200, "text/plain", PAGE_microajax_js);});
  server.on("/admin/generalvalues", send_general_configuration_values_html); 
  server.on("/get_temp", send_current_sensor_information); 
  server.on("/control", send_control_html); 
  server.on("/graf", HTTP_GET, handleGrafHtml);
  server.on("/graf/data", HTTP_GET, handleGrafData);

  server.begin();
  //server.setTimeout(10000);
 
  //Serial.printf("HTTPUpdateServer ready! Open http://%s.local/update in your browser\n", host);
  

   // Получение количества свободной памяти
    freeHeap = ESP.getFreeHeap();
    
    Serial.print("Свободная память: ");
    Serial.print(freeHeap);
    Serial.println(" байт");

  xTaskCreatePinnedToCore(
      Task1code, /* Function to implement the task */
      "Task1", /* Name of the task */
      10000,  /* Stack size in words */
      NULL,  /* Task input parameter */
      1,  /* Priority of the task */  // 0 - наинизший
      &Task1,  /* Task handle. */
      1); /* Core where the task should run */
    
  // loop start работают на ядре 1
  // wifi - на ядре 0

  client.setCACert(TELEGRAM_CERTIFICATE_ROOT);

  bot_sendMessage(CHAT_ID, "I am ready!!!!!  " + curIp, "");
  //CntrlPointRead( );

}

////////////////////////////////////////////////////////////////////////////////////////////////

const TickType_t xDelay = (100 / portTICK_PERIOD_MS);  // portTICK_PERIOD_MS - где-то 1 ms
//xDelay = (1000 / portTICK_PERIOD_MS);   //  - пауза в 1 sec

uint64_t counterTickStrobe = 0;

void Task1code( void * parameter) {
  for(;;) {
      digitalWrite( PIN_STROBE, HIGH);
      vTaskDelay(xDelay); 
      digitalWrite( PIN_STROBE, LOW); 
      vTaskDelay(xDelay); 
      counterTickStrobe++;
  }
}


//////////////////////////////////////////////////////////////////////////////////////
void SensorsInit() {  
  DS18B20.begin(); // по умолчанию разрешение датчика – 9-битное;
  DS18B20.setResolution( 10);
  sensCnt = DS18B20.getDeviceCount();  
  Serial.printf("Plugged sensors %d\n", sensCnt);
  if ( sensCnt > sensCntMax) {
    SensorsOverflow = true;
    Serial.printf("Max amount sensors only %d\n", sensCntMax);
  }
  for (int i=0; i < sensCntMax; i++)
    {
      Numsens[i] = 0;
    }  
}


//////////////////////////////////////////////////////////////////////////////////
void loop(void){
  server.handleClient();  
  
  //getTemperature();  
  if (true) {

    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= interval) {
      previousMillis = currentMillis;
      
      // Connect or reconnect to WiFi
      int attemptConnect = 0;
      int MaxAttemptConnect = 10;
      if(WiFi.status() != WL_CONNECTED){
        Serial.print("Attempting to connect");
        while(WiFi.status() != WL_CONNECTED && attemptConnect++ < MaxAttemptConnect ){
          Serial.println("\nWiFi reconnect.");
          WiFi.begin(ssid, password); 
          delay(5000);     
        } 
        Serial.println("\nConnected.");
        WiFiIsOk = ( WiFi.status() == WL_CONNECTED );
      }
      tochka();
      IsNeedSendRequest= true;
      int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
      for (int i = 0; i < cnt; i++) {
        SendRequestResult[i]= -1;
      }
      kettle.checkTemp();
      well.checkTemp();

      if ( kettle.notif.IsAlert) 
      {
        kettle.notif.IsAlert = false;
        String mess = sensorconfig.getName(kettle.work_sensor.number)+" "+String(kettle.work_sensor.temperature) + "\n";
        mess += kettle.notif.message;
        kettle.notif.message = "";
        bot_sendMessage(CHAT_ID, mess, "");
      }

      //Serial.print("Strobe ");
      //Serial.println(millis()/counterTickStrobe);

      //bot.sendMessage(CHAT_ID, "welcome", "");
    } 

    if ( IsCanSendThing && WiFiIsOk )
      SendThingSpeakData();

    delay(100);

    if (millis() > lastTimeBotRan + botRequestDelay && IsTelegramBotAvailable && WiFiIsOk)  {
      int numNewMessages = bot.getUpdates(bot.last_message_received + 1);

      while(numNewMessages) {
        Serial.println("got response");
        handleNewMessages(numNewMessages);
        numNewMessages = bot.getUpdates(bot.last_message_received + 1);
      }
      lastTimeBotRan = millis();
    }
  }

}

///////////////////////////////////////////////////////////////////////////////////////////////
void SendThingSpeakData() {
  // Отпрвлять мона лишь раз в 15 секунд.
  if ( IsNeedSendRequest) {    
    unsigned long currentMillis = millis();
    if (currentMillis -  SendRequestPrevMillis >= PeriodSendRequest*1000) {
      SendRequestPrevMillis = currentMillis;      
      int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
      bool FndForSend = false;
      for (int i = 0; i < cnt; i++) 
      {
        if (SendRequestResult[i] == -1) {
          int channel = sensorconfig.getChannel(Numsens[i]);
          int field =  sensorconfig.getField(Numsens[i]);
          if (channel == -1 || field == -1) {
            SendRequestResult[i]= -100;
            continue;
          }
          int x = ThingSpeak.writeField( channel, field, curTemp[i], myWriteAPIKey[channel-1]);
          SendRequestResult[i] = x;
          if(x == 200){
            Serial.println("\nChannel update successful.");
          }
            else{
              Serial.println("\nProblem updating channel. HTTP error code " + String(x));
          }
          FndForSend = true;
          break;
        }
      }
      if (! FndForSend)
        IsNeedSendRequest = false;
    }
  }
}

/////////////////////////////////////////////////////////////////////////////////
void printAddress(DeviceAddress deviceAddress)
{
  for (uint8_t i = 0; i < 8; i++)
  {
    // zero pad the address if necessary
    if (deviceAddress[i] < 16) Serial.print("0");
    Serial.print(deviceAddress[i], HEX);
  }
}
