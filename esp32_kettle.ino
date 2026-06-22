/*
  To upload through terminal you can use: curl -F "image=@firmware.bin" esp8266-webupdate.local/update
*/
#include <WiFi.h>
#include <WiFiClient.h>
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

//#define IPMANUAL 
#ifdef IPMANUAL 
  IPAddress ip(192,168,0,206);  
  IPAddress gateway(192,168,0,150);
  IPAddress subnet(255,255,255,0);
#endif

WebServer server(80);
HTTPUpdateServer httpUpdater;

WiFiClientSecure  client;
WiFiClient  clientUnSecur;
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

// Когда запущен/рестартнут модуль в секундах
unsigned long StartTime;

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
  unsigned long previousMillis = millis();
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
  // Checks for new messages every 3 second.
  // Значение критически важно, если будет менее 3-х секунд интервал опроса, то будут существенные задержки в ответе
  int botRequestDelay = 3000;
  unsigned long lastTimeBotRan;
  // Максимальное количество попыток соединения с ботом до его отключения
  uint8_t botMaxConnectAttempt = 5;
  // Количество попыток - сбрасывается при успешном соединении
  uint8_t botCurrentAttempt = 4;
  // Через какое время будет проверка связи с ботом, в минутах
  uint16_t botNextTestConnectionMinutes = 10;
  // Временное отключение бота
  bool IsTelegaTemporarilyOff = false;
  // момент, когда временное отключение бота истечёт
  unsigned long botTempTimeOn;
  // Доступен ли бот глобально
  bool IsTelegramBotAvailable = false;
  // Приветствие
  bool IsBotFirstHello = false;


// Когда происходит перезапуск ESP-ки
  // адрес EEPROM для записи
  uint16_t WresetAdress = 500;
  // контрольная точка
  uint16_t WresetCntrl = 0;


#include "global.h"
//#include "P_script.h"
//#include "P_style.h"
//#include "P_general.h"

#include "Kettle.h"

///////////////////////////////
void bot_sendMessage( char* param1, StringSumHelper param2, char* param3){
  if ( ! IsTelegaTemporarilyOff  && IsTelegramBotAvailable && WiFiIsOk) {
    client.setTimeout(5000);
    bot.sendMessage( param1, param2, param3);
  }
}


//сколько памяти свободно
int freeHeap=0;

const char* kettle_prefix = "Kettle";
const char* well_prefix = "Well";
char kettle_alert[300] = "\0";
char well_alert[300] = "\0";

Kettle kettle(PIN_KETTLE, 0, true, kettle_prefix);
Kettle well(PIN_RELE, 100, false, well_prefix);

// строб для WDT
TaskHandle_t Task1;
//TaskHandle_t Task2;

long SizeHtmlHandleRoot = 0;

bool IsNeedReboot = false;

////////////////////////////////////////////////////////////////////////////////
void handleReboot() {
  String trendstr;  
  String dopmessage = "<a href='/reboot?isrealreboot=yes'>Перезагрузить модуль.</a>";
  if(server.args() > 0){
    for(uint8_t i = 0; i < server.args(); i++ ){
      if(server.argName(i) == "isrealreboot" ){  
        dopmessage = "Отправляем в перезагрузку.";
        IsNeedReboot = true;
      }     
    }
  }
  trendstr = F("<!doctype html><html><head><meta charset='UTF-8'><title>Daily temperature</title></head><body>");
  trendstr += F("<div style='width: 100%; '>");
  trendstr += dopmessage;
  trendstr += F("</div></body></html>");
  server.send ( 200, F("text/html"), trendstr );
}



////////////////////////////////////////////////////////////////////////////////////////////////////////////
void handleRoot() {
  String trendstr;
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader("Transfer-Encoding", "chunked");
  server.send(200, "text/html", "");
  
  //<meta http-equiv='refresh' content='1000'/>
  server.sendContent("<!doctype html><html><head><meta charset='UTF-8'><title>Daily temperature</title>");  
  if (wtm_tick >= 0) {
    trendstr = F("<script type='text/javascript' src='https://www.gstatic.com/charts/loader.js'></script>\  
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

    server.sendContent(trendstr);

    // отдавать частями, не всё сразу
    int start = 0;
    int amount = 50;
    trendstr = "";
    bool IsAll = false;
    while ( ! IsAll ) {
      // возвращает false, если ряд закончен
      IsAll = ! GetGrafDate( start, amount, trendstr);
      server.sendContent( trendstr );  
      start += amount;
      trendstr = "";
    }  
    
    // long trendstrSize = trendstr.length();
    // if ( SizeHtmlHandleRoot < trendstrSize) {
    //   SizeHtmlHandleRoot = trendstrSize;
    //   Serial.println("trendstr.length = " + String(SizeHtmlHandleRoot));
    // }
  
    trendstr = F("]);\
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
    ");
    server.sendContent(trendstr);
  }
  server.sendContent("</head><body>");

  char timeString[15]; 
  unsigned long uptime = millis()/1000 - StartTime;
  formatDayTime( uptime, timeString);
  trendstr = F("<div id='plate'>ESP32S2 Dev Modul<a href=\"http://192.168.0.175\">e<a href=\"http://192.168.0.202\"> 2</a><a href=\"http://192.168.0.203\"> 3</a><a href=\"http://192.168.0.204\"> 4</a><a href=\"http://192.168.0.205\"> 5</a><a href=\"http://192.168.0.206\"> 6<a href=\"/control\" style=\"color:brown\"> c</a></div>");
  trendstr += "<div>Uptime " + String(timeString) + ". Is can reboot.</div>";

  server.sendContent(trendstr);
  server.sendContent( Print_html()); 
  server.sendContent( showTemp());
  //trendstr += "<div id='update'><a href='\\update'>update</a></div>";
  trendstr = F("<div id='curve_chart' style='width: 100%; height: 600px'></div></body></html>");
  server.sendContent(trendstr);
  
  server.sendContent("0\r\n\r\n");

  server.client().stop();

  Serial.println("Free memory = " + String(ESP.getFreeHeap()));

  //server.send ( 200, F("text/html; charset=utf-8"), trendstr );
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
   sout = F("<div id='temp' style='text-align: center;paddig-top: 40px;'><pre>");
   int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
    for ( int i = 0; i < cnt ; i++) {  
      //sout += "<p>Temp"+ String(Numsens[i]) + ": " + String(curTemp[i]) + "</p>";
      String time_expire = "";
      String style = "";
      unsigned long shift = currentSecond - curTempUpdate[i];
      if ( shift > 5 ) {
        time_expire = "(" + String(shift) + " сек. назад)";
        style = "style=\"color:red;\"";
      }
      sout += "<span " + String(style) + ">"+ sensorconfig.getName(Numsens[i]) + ": " + String(curTemp[i]) + " " + time_expire + "</span>          ";      
    }   
   sout += "</pre></div>";
   freeHeap = ESP.getFreeHeap();
    sout += "</br>Свободной памяти " + String(freeHeap);
    sout += "</br>tick=" + String(tick);
    sout += "</br>wtm_tick=" + String(wtm_tick);
    sout += "</br>lengt=" + String(lengt);
    char timeString[9]; 
    formatTime(interval/1000, timeString);
    sout += "</br>interval= " + String(timeString);
    formatTime( (millis()-previousMillis)/1000, timeString);
    sout += " (" + String(timeString) + ")";

    if ( ! IsCanSendThing )
      sout += F("</br>Отправка данных в ThingSpeak отключена.");
    else {
      sout += "</br>";
      for ( int i = 0; i < cnt; i++) {
        sout += String(SendRequestResult[i]) + " ";
      }
    }
    sout += "</br>IP is "+ String(curIpInt);
    if (!  IsWorkModule) 
      sout += F("</br>Тестовый модуль.");
    if ( IsTelegaTemporarilyOff )
      sout += F("</br>Телега временно отключена.");
    if ( ! IsTelegramBotAvailable )
      sout += F("</br>Телега отключена.");

    //sout += "</br>trendstr.length = " + String(SizeHtmlHandleRoot);
    //sout += kettle.error_checkTemp + well.error_checkTemp;
    sout += String(kettle_alert) + String(well_alert);
   return sout;
}

//////////////////////////////////////////////////////////////////////////////////
void formatDayTime(long totalSeconds, char* output) {
    // Вычисляем часы, минуты и секунды    
    int day = totalSeconds / 86400; // Дни
    unsigned int hours = (totalSeconds / 3600 ) % 24;         // Часы
    unsigned int minutes = (totalSeconds % 3600) / 60; // Минуты
    unsigned int seconds = totalSeconds % 60;         // Секунды

    // Форматируем строку в формате hh:MM:ss
    sprintf(output, "%dd %02d:%02d:%02d", day, hours, minutes, seconds);
}


//////////////////////////////////////////////////////////////////////////////////
void formatTime(long totalSeconds, char* output) {
    // Вычисляем часы, минуты и секунды
    unsigned int hours = totalSeconds / 3600;         // Часы
    unsigned int minutes = (totalSeconds % 3600) / 60; // Минуты
    unsigned int seconds = totalSeconds % 60;         // Секунды

    // Форматируем строку в формате hh:MM:ss
    sprintf(output, "%02d:%02d:%02d", hours, minutes, seconds);
}


/////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////
void setup(void){

  StartTime = millis() / 1000;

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
  #ifdef IPMANUAL
    WiFi.config(ip, gateway, subnet);
  #endif

  Serial.println("");

  // Wait for connection
  int attemptConnect = 0;
  int MaxAttemptConnect = 10;
  while (WiFi.status() != WL_CONNECTED && attemptConnect++ < MaxAttemptConnect) {
    delay(500);
    Serial.print(".");
  }
  WiFiIsOk = ( WiFi.status() == WL_CONNECTED );
  WiFiConnect();

  SensorsInit();

  //tochka();
  ThingSpeak.begin(clientUnSecur);  // Initialize ThingSpeak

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
  server.on("/reboot", handleReboot);
  //server.on("/sensorinit", handleSensorInit);
  server.on("/set_kettle", handleSetParameterKettle);
  server.on("/set_well", handleSetParameterWell);
  // server.on("/general.html", send_general_html); 
  // server.on("/style.css", [](){Serial.println("style.css"); server.send_P ( 200, "text/plain", PAGE_Style_css);});
  // server.on("/microajax.js", [](){Serial.println("microajax.js"); server.send_P ( 200, "text/plain", PAGE_microajax_js);});
  // server.on("/admin/generalvalues", send_general_configuration_values_html); 
  server.on("/get_temp", send_current_sensor_information); 
  server.on("/control", send_control_html); 
  
    server.on("/control/getParams", HTTP_GET, handleGetParams);
    server.on("/control/setParams", HTTP_POST, handleSetParams);

  server.on("/sensorsInit", handleSensorsInit);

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
      0); /* Core where the task should run */
    
  // loop start работают на ядре 1
  // wifi - на ядре 0
  // это для двухядреных, а ESP32s2mini - одноядерный

  client.setCACert(TELEGRAM_CERTIFICATE_ROOT);
    
  if (IsWorkModule)
  //CntrlPointRead( );

  lastTimeBotRan = millis();  

  previousMillis = millis() - interval + 10000;

}




//////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////
void loop(void){
  
  server.handleClient();    
  if (IsNeedReboot)
    ESP.restart();
  
  unsigned long timerStart = millis();
  getTemperature();  
  
  unsigned long elapsedTime = millis() - timerStart;
  if ( elapsedTime > 1000) {
    Serial.println("getTemperature work " + String(elapsedTime));
  }
  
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
        WiFiConnect();
      }
      tochka();
      IsNeedSendRequest= true;
      int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
      for (int i = 0; i < cnt; i++) {
        SendRequestResult[i]= -1;
      }
      kettle.checkTemp();      
      well.checkTemp();
      processingEvent(kettle);      

      //Serial.print("Strobe ");
      //Serial.println(millis()/counterTickStrobe);

      //bot.sendMessage(CHAT_ID, "welcome", "");
    } 

    if ( IsCanSendThing && WiFiIsOk )
      SendThingSpeakData();

    delay(100);
 
    if ( IsTelegaTemporarilyOff && millis() > botTempTimeOn) {
      IsTelegaTemporarilyOff = false;
      botCurrentAttempt = botMaxConnectAttempt - 1;
      IsBotFirstHello = false;
    }

    if ( ! IsTelegaTemporarilyOff && IsTelegramBotAvailable && WiFiIsOk && millis() > lastTimeBotRan + botRequestDelay)  {
      int timeOut = 5000;
      client.setTimeout(timeOut);
      unsigned long startTime = millis();
      int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
      unsigned long requestTime = millis() - startTime;
      if (requestTime >= timeOut) {
        Serial.println( F("❌ Таймаут! Бот не ответил за 5 секунд"));
        String mess= F("</br><span style=\"color:red;\">Проблемы с ботом телеги. Он слишком долго отвечает.!!</span>");
        mess.toCharArray( kettle_alert, sizeof(kettle_alert));
        botCurrentAttempt++;
        if ( botCurrentAttempt >= botMaxConnectAttempt ) {
          IsTelegaTemporarilyOff = true;
          botTempTimeOn = millis()+ botNextTestConnectionMinutes * 60000;
        }
      }
      else {
        botCurrentAttempt = 0;
        if (! IsBotFirstHello) {
          IsBotFirstHello = true;
          bot_sendMessage(CHAT_ID, "Я на связи!  " + curIp, "");
        }
      }

      while(numNewMessages) {
        Serial.println("Bot response");
        handleNewMessages(numNewMessages);
        client.setTimeout(5000);
        numNewMessages = bot.getUpdates(bot.last_message_received + 1);
      }
      lastTimeBotRan = millis();
    }
  }
  
  elapsedTime = (millis() - timerStart)/1000;
  if ( elapsedTime > 1) {
    Serial.println("Loop is " + String(elapsedTime) + " second");
  }
}


void TelegaHello() {
    
    unsigned long ttt = millis();
    Serial.println("sendMessage start");
    
    bot_sendMessage(CHAT_ID, "I am ready!!!!!  " + curIp, "");
    
    Serial.print("sendMessage end from ");
    unsigned long wttt = (millis() - ttt)/1000;
    Serial.print(wttt);
    Serial.println(" second");
}

void WiFiConnect(){  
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
    configTime(4*3600, 0, "pool.ntp.org", "time.nist.gov"); //NTP sayti dlia schitivaniya vremeni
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
    interval = 300000;
    IsTelegramBotAvailable = false;
  }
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
  for (int i=0; i < sensCntMax; i++) Numsens[i] = 0;

  DeviceAddress tempDeviceAddress;
  int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
  for (int i = 0; i < cnt; i++) {
      DS18B20.getAddress(tempDeviceAddress, i);
      int number = sensorconfig.getSensorNumber(tempDeviceAddress);
      Numsens[i] = number;
      Serial.print( String(number) + ", address = ");  
      printAddress(tempDeviceAddress);
      Serial.println(); 
  }

}



////////////////////////////////////////////////////////////////////////////////
void processingEvent( Kettle &kettle) {
  String mess = "";
  String mess2 = "";
  if ( kettle.notif.IsAlert) {
    switch ( kettle.notif.event) {
      case Event::NotWorkSensorDefined: {
        mess = F("Рабочий сенсор не определён. Включаем ");
        mess += String(kettle.prefix);
        mess2 = F("</br><span style=\"color:red;\">");
        mess2 += mess + "!!</span>";
        mess2.toCharArray( kettle_alert, sizeof(kettle_alert));
        break;
      }
      case Event::MoreTimeUpdate: {
        unsigned long diff =  millis()/60000 - kettle.work_sensor.UpdateTime;
        mess = F(" Значение рабочего сенсора не обновлялось уже ");
        mess += String(diff) + " минут. Включаем "+ String(kettle.prefix);
        mess2 = "</br><span style=\"color:red;\">" + mess + "!!</span>";
        mess2.toCharArray( kettle_alert, sizeof(kettle_alert));
        break;
      }
      case Event::ON: {
        mess = "Включили "+ String(kettle.prefix) + " tempON =" + String (kettle.tempON);
        break;
      }
      case Event::OFF: {
        mess = "Выключили "+ String(kettle.prefix) + " tempOFF =" + String (kettle.tempOFF);
        break;
      }
      case Event::TempNotify:  {
        mess = sensorconfig.getName(kettle.work_sensor.number)+" "+String(kettle.work_sensor.temperature);        
        break;
      }
      case Event::NotEvent: {
        mess2.toCharArray( kettle_alert, sizeof(kettle_alert));
        break;
      }
      default:
        break;
    }
    kettle.notif.IsAlert = false;
    if ( ! mess.isEmpty()) {
      Serial.println( mess );
      bot_sendMessage(CHAT_ID, mess, "");
    }
  }
}


///////////////////////////////////////////////////////////////////////////////////////////////
void SendThingSpeakData() {
  // Отпрвлять мона лишь раз в 15 секунд.

  //Serial.println("SendThingSpeakData()");

  if ( IsNeedSendRequest) {    
    unsigned long currentMillis = millis();
    if (currentMillis -  SendRequestPrevMillis >= PeriodSendRequest*1000) {
      Serial.println("SendThingSpeakData() Iteracion");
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
            Serial.println("Channel update successful.");
          }
            else{
              Serial.println("Problem updating channel. HTTP error code " + String(x));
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
void printAddress(DeviceAddress deviceAddress) {
  for (uint8_t i = 0; i < 8; i++)
  {
    // zero pad the address if necessary
    if (deviceAddress[i] < 16) Serial.print("0");
    Serial.print(deviceAddress[i], HEX);
  }
}


