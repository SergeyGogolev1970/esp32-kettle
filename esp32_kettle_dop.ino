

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
        kettle.SetWorkSensor( server.arg(i).toInt() );

        //kettle.work_sensor.number= server.arg(i).toInt();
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
    // чтобы выставлять только один параметр:
    // если офф меньше он, значит надо править он и наоборот
    if ( kettle.tempOFF - kettle.tempON <= 0 ) {
      if ( kettle.lasttempOFF != kettle.tempOFF) {
        kettle.tempON = kettle.tempOFF - 1;
      }
      else {
        kettle.tempOFF = kettle.tempON + 1;
      }
      parameterValue = "Температура отключения должна быть выше температуры включения как минимум на 1 градус. Исправляем.";
      IsNeedSave = true;
    }
    kettle.lasttempOFF = kettle.tempOFF;
    kettle.lasttempON = kettle.tempON;
    if ( IsNeedSave )
      kettle.EEPROM_save();
  }

  server.sendHeader("Location", "/");
  server.send(303);
}

/////////////////////////////////////////////////////////////////////////////////////////////////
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
///
/// Делаем запрос, выход
///  с запроса прошло от 1 сек - чтение сенсоров - 1 шт. за раз
// начало - IsNewCycle = true
// делаем запрос датчикам - ожидаем - поочерёдно опрашиваем, закончились - новый цикл

struct SensorRead {
  uint64_t millisRequest = 0;
  int waitRequest = 1000;
  int i_sensor = 0;
  bool IsNewCycle = true;
};

SensorRead sr;

void getTemperature() 
{ 
  if ( sr.IsNewCycle ) {
    DS18B20.requestTemperatures(); 
    sr.millisRequest = millis();
    sr.i_sensor = 0;
    sr.IsNewCycle = false;
    return;
  }
  if ( millis() - sr.millisRequest < sr.waitRequest) 
    return;  
  DeviceAddress tempDeviceAddress;
  if ( Numsens[sr.i_sensor] > 0 && sensorconfig.getSensorID( Numsens[sr.i_sensor], tempDeviceAddress)  )
  {
    float tempC = DS18B20.getTempC(tempDeviceAddress);
    if  (tempC == 85.0 || tempC == (-127.0)){
      Serial.println("ERROR read data for sensor number "+ String(Numsens[sr.i_sensor]));
      parameterValue = "Отвалов сенсора "+ String(++CntFaultSensor);
    }  
    else {
      curTemp[sr.i_sensor]= tempC;
      curTempUpdate[sr.i_sensor] = millis()/1000;
      kettle.tempSave(Numsens[sr.i_sensor], tempC);
      well.tempSave(Numsens[sr.i_sensor], tempC); 
    }
  }
  sr.i_sensor++;
  int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
  sr.IsNewCycle = (sr.i_sensor >= cnt);
  return;
}



////////////////////////////////////////////////////////////////////////
// возвращает false, если ряд закончен
bool GetGrafDate( int start, int amount, String &trendstr) {
  trendstr = "";
  uint16_t y=0;
  int cnt = 0;
  bool result= true;

  //Serial.println( "GetGrafDate ");

  // промежуточный массив индексов
  int a_graf[ wtm_tick + 1];
  int i_graf = 0;
  if ( tick < wtm_tick )
    for (int i = tick + 1 ; i <= wtm_tick; i++ )
      a_graf[i_graf++] = i;
  for (int i = 0; i <= tick; i++)
    a_graf[i_graf++] = i;

  int end = start + amount;
  if ( end >= wtm_tick) {
    result = false;
    end = wtm_tick;
  }
  for (int i = start; i <= end; i++){
        if (y>0 || start > 0) trendstr += ","; else y++;
        trendstr += OutTick(a_graf[i]);
    }
  return result;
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


///////////////////////////////////////////////////////////////////////////////
void tochka(){
  tick = ( tick >= lengt - 1) ? 0 : tick + 1;
  wtm_tick = ( wtm_tick >= lengt - 1 ) ? lengt - 1 : wtm_tick + 1;
  int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
  for ( int i = 0; i < cnt ; i++) {
    temp[i][tick] = curTemp[i];
  }
  tnow[tick] = time(nullptr);
  //Serial.print(String(ctime(&tnow[tick])));
}