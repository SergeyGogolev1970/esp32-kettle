
String parameterValue = "default_value";  // Переменная для хранения параметра


const char* htmlForm PROGMEM = R"( 
    <style>
        body {
            font-family: Arial, sans-serif;
            margin: 20px;
        }
        .form-group {
            margin-bottom: 5px;
        }
        label {
            display: block;
            margin-bottom: 5px;
            font-weight: bold;
        }
        select {
            width: 200px;
            margin-bottom: 1px;
            padding: 1px;
            box-sizing: border-box;
        }
        input[type="text"], input[type="number"] {
            width: 100px;
            margin-bottom: 1px;
            padding: 1px;
            box-sizing: border-box;
        }
        .checkbox-group {
            display: flex;
            align-items: center;
        }
        .checkbox-group label {
            margin-right: 10px;
        }
    </style>

    <table style="margin-top:20px"><tr><td>
    <h3>Параметры котла:</h3>
    <form action="/set_kettle" method="get">    
    <div class="form-group">
      <table>
      <tr>
        <td>Рабочий сенсор:</td><td><select id="working-sensor" name="working-sensor">
          %Kettle_listSensor_working-sensor% </select>
        </td></tr>
      <tr><td>Температура включения:</td><td><input type="text" id="tempON" name="tempON" value="%Kettle_tempON%"></td></tr>
      <tr><td>Температура отключения:</td><td><input type="text" id="tempOFF" name="tempOFF" value="%Kettle_tempOFF%"></td></tr>
      </table>
    </div>

    <div class="form-group">
        <label for="manual-mode">Ручное переключение:</label>
        <div class="checkbox-group">
            <label><input type="radio" name="status" value="on" %Kettle_Status_ON%> ON</label>
            <label><input type="radio" name="status" value="off" %Kettle_Status_OFF%> OFF</label>
        </div>        
    </div>

    <div class="form-group">
        <label for="emergency-on">Пример чек-бокса:</label>
        <div class="checkbox-group">
            <label><input type="checkbox" id="emergency-on" name="emergency-on"> Включить</label>
        </div>
    </div>

    <input type="submit" value="Установить">
    </form>
    </td>

    
    <td style="padding-left:50px">
    <h3>Параметры скважины:</h3>
    <form action="/set_well" method="get">
    <div class="form-group">
      <table>
      <tr>
        <td>Рабочий сенсор:</td><td><select id="working-sensor" name="working-sensor">
          %Well_listSensor_working-sensor% </select>
        </td></tr>
      <tr><td>Температура включения:</td><td><input type="text" id="tempON" name="tempON" value="%Well_tempON%"></td></tr>
      <tr><td>Температура отключения:</td><td><input type="text" id="tempOFF" name="tempOFF" value="%Well_tempOFF%"></td></tr>
      </table>
    </div>

    <div class="form-group">
        <label for="manual-mode">Ручное переключение:</label>
        <div class="checkbox-group">
            <label><input type="radio" name="status" value="on" %Well_Status_ON%> ON</label>
            <label><input type="radio" name="status" value="off" %Well_Status_OFF%> OFF</label>
        </div>        
    </div>

    <div class="form-group">
        <label for="emergency-on">Пример чек-бокса:</label>
        <div class="checkbox-group">
            <label><input type="checkbox" id="emergency-on" name="emergency-on"> Включить</label>
        </div>
    </div>

      <input type="submit" value="Установить">
    </form>
    </td></tr>
    </table>
    Текущее значение параметра: %s

)";


String ListSensors( int selectedSensor = 0) 
{
  String sout = "";
  int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
  for ( int i = 0; i < cnt; i++) {
    String selected =  ( Numsens[i] == selectedSensor) ? " selected" : "";
    sout += "<option value='" + String(Numsens[i]) + "'" + selected + ">" + sensorconfig.getName(Numsens[i]) + "</option>";
  }
  if (selectedSensor == 0)
    sout += "<option value='0' selected>Выбери сенсор</option>";
  return sout;
}

String Print_html() {
  String html = String(htmlForm);
  html.replace("%s", parameterValue);
  html = Fill_params(html, kettle);
  html = Fill_params(html, well);
  return html;
}


String Fill_params( String html, Kettle kettle) {  
  String prefix = kettle.prefix;
  html.replace("%" + prefix + "_listSensor_working-sensor%", ListSensors(kettle.work_sensor.number));
  html.replace("%" + prefix + "_tempON%", String(kettle.tempON));
  html.replace("%" + prefix + "_tempOFF%", String(kettle.tempOFF));
  bool rele_kettle = kettle.readStatus();
  if ( rele_kettle ) {
    html.replace("%" + prefix + "_Status_ON%", "checked");  
    html.replace("%" + prefix + "_Status_OFF%", "");
  }
  else {
    html.replace("%" + prefix + "_Status_ON%", "");  
    html.replace("%" + prefix + "_Status_OFF%", "checked");
  }
  return html;
}

void send_control_html() {
  String sout = "Not realized";
  server.send (200, "text/html", sout);  
}


void handleSetParameterKettle() {
  Serial.println("Kettle");
  handleSetParameter(kettle);
}

void handleSetParameterWell() {
  Serial.println("Well");
  handleSetParameter(well);
}

// обработка запроса от формы  для котла
void handleSetParameter(Kettle &kettle) {
  Serial.println(kettle.prefix);
  Serial.println("server.args() " + String(server.args()));
  if(server.args() > 0){
    bool IsNeedSave = false;
    for(uint8_t i = 0; i < server.args(); i++ ){
      if(server.argName(i) == "tempON"){  
        kettle.tempON= server.arg(i).toInt();
        Serial.println("tempON" + String(kettle.tempON));
        IsNeedSave = true;
      }
      if(server.argName(i) == "tempOFF"){  
        kettle.tempOFF= server.arg(i).toInt();
        Serial.println("tempOFF" + String(kettle.tempOFF));
        IsNeedSave = true;
      }      
      if(server.argName(i) == "working-sensor"){  
        kettle.work_sensor.number= server.arg(i).toInt();
        Serial.println("working-sensor" + String(kettle.work_sensor.number));
        IsNeedSave = true;
      }    
      if(server.argName(i) == "status"){  
        if(urldecode(server.arg(i)) == "on"){ 
          kettle.ON();
        } 
        if(urldecode(server.arg(i)) == "off"){ 
          kettle.OFF();
        }
        IsNeedSave = true;
      }
    }
    if ( kettle.tempOFF - kettle.tempON < 2) {
      parameterValue = "Температура отключения должна быть выше температуры включения как минимум на 2 градуса. Исправляем.";
      kettle.tempOFF = kettle.tempON + 2;
    }
    if ( IsNeedSave )
      kettle.EEPROM_save();
  }

  server.sendHeader("Location", "/");
  server.send(303);
}

// вывести по запросу информацию о сенсоре / сенсорах
void send_current_sensor_information()
{
  Serial.println("Get sensor info");
  Serial.println("server.args() " + String(server.args()));
  String sout = "";
  if(server.args() > 0){
    for(uint8_t i = 0; i < server.args(); i++ ){
      if(server.argName(i) == "sensNum"){  
        Serial.println("query for sensNum " + server.arg(i));
      }     
    }
  }
  else {
    // обо всех
    String htmlpage = F("<html><head><meta http-equiv='refresh' content='1000'/><meta charset='UTF-8'>\
    <title>Sensors info</title><body>");

    unsigned long currentSecond = millis()/1000;
    sout = htmlpage;
    int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
      for ( int i = 0; i < cnt ; i++) {  
        //sout += "<p>Temp"+ String(Numsens[i]) + ": " + String(curTemp[i]) + "</p>";
        String time_expire = "";
        unsigned long shift = currentSecond - curTempUpdate[i];
        if ( shift > 5 )
          time_expire = "(" + String(shift) + " сек. назад)";
        sout += "</br>"+ sensorconfig.getName(Numsens[i]) + ": " + String(curTemp[i]) + " " + time_expire;
      }
    sout += "</body></html>";

  }
  server.send (200, "text/html", sout);  
}

///////////////////////////////////////////////////////////////////////////
void getTemperature() 
{ 
  unsigned long timerStart = millis();

  DS18B20.requestTemperatures(); 
  tempC = DS18B20.getTempCByIndex(0);
  //delay(1000); 

  // номера сенсоров в текущем сеансе получения данных с датчиков
  int tmpNumSens[sensCntMax];
  DeviceAddress tempDeviceAddress;
  int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
  bool SensAdd = false;

    for (int i = 0; i < cnt; i++) {
      DS18B20.getAddress(tempDeviceAddress, i);
      int number = sensorconfig.getSensorNumber(tempDeviceAddress);
      if (number != -1) {   

        // Serial.print("Sensor ");
        // Serial.print(number);

        float tempC = DS18B20.getTempC(tempDeviceAddress);
        if  (tempC == 85.0 || tempC == (-127.0)){
          Serial.println(" ERROR read data");
          continue;
        }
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
          Serial.printf("Max amount sensors only %d\n", sensCntMax);
        }
        else {
          curTemp[indSens]= tempC;
          curTempUpdate[indSens] = millis()/1000;
          kettle.tempSave(Numsens[indSens], tempC);
          well.tempSave(Numsens[indSens], tempC);
        }    
        // Serial.print(" Temperature: ");
        // Serial.print(tempC);
        // Serial.print(" Index in array = ");
        // Serial.print(indSens);
        // Serial.println();
        tmpNumSens[i]= number;
        if (indSens >= cnt)
          SensAdd = true;
      }
      else {
        Serial.println();  
        printAddress(tempDeviceAddress);
        Serial.println();  
      }
    }
  Serial.print("-");  
  //Serial.println();

  // Проверка на отвал сенсора
  // если сенсор отвалился, то какой-то из оставшихся будет в выборке повторяться
  bool SensDrop= false;
  for (int i = 0; i < cnt; i++) {
    for (int k = i+1; k < cnt; k++) {
      if ( tmpNumSens[i] == tmpNumSens[k]) {
        SensDrop = true;
        CntFaultSensor++;
        parameterValue = "Отвалов сенсора "+ String(CntFaultSensor);
        break;
      }
    } 
  }
  if ( SensDrop ) {
    Serial.println("Sensor break, reinit.");
    //SensorsInit();
    //return;
  }

  // Проверка на добавление сенсора
  // Масимальный номер индекса для таблицы сенсоров может превышать количество сенсоров
  if ( SensAdd ) {
    Serial.println("Sensor added, reinit.");
    //SensorsInit();
    //return;
  }  

  unsigned long elapsedTime = millis() - timerStart;


  //Serial.println("getTemperature work " + String(elapsedTime));




}

////////////////////////////////////////////////////////////////////////
String GetGrafDate() {
  String trendstr = "";
  uint16_t y=0;
  if ( wtm_tick < lengt - 1 ) {
    for (int i = 0; i <= wtm_tick; i++){
        if (y>0) trendstr += ","; else y++;
        trendstr += OutTick(i);
    }
  } else {
    y=0;
    if ( tick < lengt - 1 )
      for (int i = tick + 1 ; i <= lengt - 1; i++ ){
          if (y>0) trendstr += ","; else y++;
        trendstr += OutTick(i);
      }
    for (int i = 0; i <= tick; i++){
        if (y>0) trendstr += ","; else y++;
        trendstr += OutTick(i);
    }
  }
  return trendstr;
}

////////////////////////////////////////////////////////////////////////////
String OutTick( int k)
{
  String trendstr="";
  trendstr += "[new Date(";
  trendstr += String(tnow[k]); //-(4*3600)); //2- chasovoy poyas
  trendstr += "*1000), ";
  int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
  for ( int i = 0; i < cnt ; i++) {  
    trendstr += temp[i][k];  
    if (i < cnt-1)
      trendstr += ", ";
  }
  trendstr += "]";      
  return trendstr;
}


void tochka(){
  tick = ( tick >= lengt - 1) ? 0 : tick + 1;
  wtm_tick = ( wtm_tick >= lengt - 1 ) ? lengt - 1 : wtm_tick + 1;
  int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
  for ( int i = 0; i < cnt ; i++) {
    temp[i][tick] = curTemp[i];
  }
  tnow[tick] = time(nullptr);
  Serial.print(String(ctime(&tnow[tick])));
}



