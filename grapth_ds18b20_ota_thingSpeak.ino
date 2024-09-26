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
char temperatureCString[6];
char temperatureFString[6];

const char* host = "esp8266-webupdate";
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


const uint16_t lengt=48; //max kol tochek trenda
uint16_t tick=0;
time_t tnow[lengt];
float h[lengt], t[lengt];
float tempC;
float tempF;

SensorConfig sensorconfig;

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
      data.addColumn('datetime', 'Time');\
      data.addColumn('number', 'Temp1, C');\
      data.addColumn('number', 'Temp2, C');\
\
      data.addRows([");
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
      trendstr += t[k];
      trendstr += ", ";
      trendstr += h[k];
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

const long interval = 10000; //interval zapisi danih dlya trenda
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
 
  Serial.printf("HTTPUpdateServer ready! Open http://%s.local/update in your browser\n", host);

  DS18B20.setResolution( 11);
  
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
    

    Serial.print("Temperature (ºC): ");
    Serial.println(tempC);
    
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
    dtostrf(tempC, 2, 2, temperatureCString);
    tempF = DS18B20.getTempFByIndex(0);
    dtostrf(tempF, 3, 2, temperatureFString);
    delay(100);
  } while (tempC == 85.0 || tempC == (-127.0));

  DeviceAddress tempDeviceAddress;
    for (int i = 0; i < DS18B20.getDeviceCount(); i++) {
      DS18B20.getAddress(tempDeviceAddress, i);
      int number = sensorconfig.getSensorNumber(tempDeviceAddress);
      if (number != -1) {
        float tempC = DS18B20.getTempC(tempDeviceAddress);
        Serial.print("Sensor ");
        Serial.print(number);
        Serial.print(" Temperature: ");
        Serial.println(tempC);
        Serial.print(DS18B20.getResolution(tempDeviceAddress), DEC);
        Serial.println();
      }
    }

}



void tochka(){
  h[tick] = tempC;
  t[tick] = tempF;
  tnow[tick] = time(nullptr);
  Serial.print(String(ctime(&tnow[tick])));
  if (tick<lengt-1) tick ++; else tick = 0;
}