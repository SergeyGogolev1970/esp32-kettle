/*
  To upload through terminal you can use: curl -F "image=@firmware.bin" esp8266-webupdate.local/update
*/
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <time.h>
#include <DallasTemperature.h>
#include "ThingSpeak.h"
#include <ESP8266HTTPUpdateServer.h>
#include "SensorConfig.h"

#define ONE_WIRE_BUS D1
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
ESP8266WebServer server(80);
ESP8266HTTPUpdateServer httpUpdater;

WiFiClient  client;
unsigned long myChannelNumber = 1;  // 2644411
const char * myWriteAPIKey = "X8T6T18LVRASJHTI";


const uint16_t lengt=36; //max kol tochek trenda
const uint16_t sensCntMax = 5;
int sensCnt=0;
uint16_t tick=0;
time_t tnow[lengt];
float h[lengt], t[lengt];
float temp[sensCntMax][lengt];
// текущая температура сенсоров
float curTemp[sensCntMax];
// хранит номер сенсора из списка сенсоров
int Numsens[sensCntMax];
float tempC;
float tempF;
bool SensorsOverflow = false;

SensorConfig sensorconfig;

int freeHeap=0;

void handleRoot() {
  String trendstr;
  
  trendstr = F("<html>\
  <head>\
    <script type='text/javascript' src='https://www.gstatic.com/charts/loader.js'></script>\
    <meta http-equiv='refresh' content='1000'/>\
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
    trendstr += "data.addColumn('number', 'Temp"+ String(Numsens[i]) +", C');";
  }
  trendstr += "data.addRows([";  

  uint16_t k, y=0;
  for (int i=1; i <= lengt; i++){
    k = tick-1 + i;
    if (h[k]>0){
      if (y>0) trendstr += ",";
      y ++;
      if (k>lengt-1) k = k - lengt;
      trendstr += "[new Date(";
      trendstr += String(tnow[k]-(4*3600)); //2- chasovoy poyas
      trendstr += "*1000), ";      
      for ( int i = 0; i < cnt ; i++) {  
        trendstr += temp[i][k];  
        if (i < cnt-1)
          trendstr += ", ";
      }
      trendstr += "]";
    }
  }
      trendstr += F("]);\
\
        var options = {width: '100%',\
          title: 'Home temp & thingSpeak',\
          curveType: 'function',\
          legend: { position: 'bottom' },\
          hAxis: {format: 'dd.MM.yyyy HH:mm',\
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
  //trendstr += showTemp();
  trendstr += "<div id='update'><a href='\\update'>update</a></div>";
  trendstr += F("<div id='curve_chart' style='width: 100%; height: 600px'></div>\
  </body>\
</html>");
  server.send ( 200, F("text/html"), trendstr );
}


// string showTemp() {
//   string sout;
//   sout = "<div id='temp'>temp here</div>";
//   return sout;
// }

const long interval = 1000; //interval zapisi danih dlya trenda
unsigned long previousMillis = 0;

void setup(void){
  Serial.begin(115200); 

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  //WiFi.config(ip, gateway, subnet);

  configTime(4*3600, 0, "pool.ntp.org", "time.nist.gov"); //NTP sayti dlia schitivaniya vremeni

  Serial.println("");
  // Wait for connection
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("Connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  curIp= WiFi.localIP().toString();
  Serial.println(curIp);
  Serial.println("HTTP server started");
  DS18B20.begin(); // по умолчанию разрешение датчика – 9-битное;
  delay(2000);
  tochka();
  ThingSpeak.begin(client);  // Initialize ThingSpeak


  httpUpdater.setup(&server);
  server.on("/", handleRoot);
  server.begin();
 
  //Serial.printf("HTTPUpdateServer ready! Open http://%s.local/update in your browser\n", host);

  DS18B20.setResolution( 11);

   // Получение количества свободной памяти
    freeHeap = ESP.getFreeHeap();
    
    Serial.print("Свободная память: ");
    Serial.print(freeHeap);
    Serial.println(" байт");

    for (int i=0; i < sensCntMax; i++)
    {
      Numsens[i] = 0;
    }
  
}


void loop(void){
  server.handleClient();

  
  getTemperature();
  
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    
    // Connect or reconnect to WiFi
    if(WiFi.status() != WL_CONNECTED){
      Serial.print("Attempting to connect");
      while(WiFi.status() != WL_CONNECTED){
        WiFi.begin(ssid, password); 
        delay(5000);     
      } 
      Serial.println("\nConnected.");
    }
    
    tochka();

    // Write to ThingSpeak. There are up to 8 fields in a channel, allowing you to store up to 8 different
    // pieces of information in a channel.  Here, we write to field 1.
    //int x = ThingSpeak.writeField(myChannelNumber, 1, tempC, myWriteAPIKey);
    //uncomment if you want to get temperature in Fahrenheit
    //int x = ThingSpeak.writeField(myChannelNumber, 1, temperatureF, myWriteAPIKey);

    //if(x == 200){
    //  Serial.println("Channel update successful.");
    //}
    //else{
    //  Serial.println("Problem updating channel. HTTP error code " + String(x));
    //}


  }
  delay(5000);
}

void getTemperature() {
 
  do {
    DS18B20.requestTemperatures(); 
    tempC = DS18B20.getTempCByIndex(0);
    delay(100);
  } while (tempC == 85.0 || tempC == (-127.0));

  DeviceAddress tempDeviceAddress;
  sensCnt = DS18B20.getDeviceCount();
    for (int i = 0; i < sensCnt; i++) {
      DS18B20.getAddress(tempDeviceAddress, i);
      int number = sensorconfig.getSensorNumber(tempDeviceAddress);
      if (number != -1) {
        float tempC = DS18B20.getTempC(tempDeviceAddress);
        // индекс сенсора - определить индекс сенсора, чтобы в нужное место записать данные
        int indSens = -1;
        int indEmptySens = -1;
        for (int j = 0 ; j < sensCntMax; j++) 
        {
          if ( Numsens[j] == number)
          {
            indSens = j;
            break;
          }
          else {
            if ( Numsens[j] == 0) {
              Numsens[j] = number;
              indSens = j;
              break;
            }
          }
        }        
        if (indSens == -1) {
          SensorsOverflow = true;
          Serial.printf("Max amount sensors only %s\n", sensCntMax);
        }
        else {
          curTemp[indSens]= tempC;
        }        
        Serial.print("Sensor ");
        Serial.print(number);
        Serial.print(" Temperature: ");
        Serial.print(tempC);
        Serial.print(" Index in array = ");
        Serial.print(indSens);
        Serial.println();
      }
    }
}



void tochka(){
  int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
  for ( int i = 0; i < cnt ; i++) {
    temp[i][tick] = curTemp[i];
  }
  tnow[tick] = time(nullptr);
  Serial.print(String(ctime(&tnow[tick])));
  if (tick<lengt-1) tick ++; else tick = 0;
}