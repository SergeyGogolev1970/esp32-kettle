// Handle what happens when you receive new messages
void handleNewMessages(int numNewMessages) {
  Serial.println("handleNewMessages");
  Serial.println(String(numNewMessages));

  for (int i=0; i<numNewMessages; i++) {
    // Chat id of the requester
    String chat_id = String(bot.messages[i].chat_id);
    if (chat_id != CHAT_ID){
      bot.sendMessage(chat_id, "Unauthorized user", "");
      continue;
    }
    
    // Print the received message
    String text = bot.messages[i].text;
    Serial.println(text);

    String from_name = bot.messages[i].from_name;    

    if (text == F("/start")) {
      String welcome = "Ну здарова, " + from_name + ", как дела.\n";
      welcome += "I am " + curIp + "\n";
      welcome += F("Use the following commands to control your outputs.\n\n");
      welcome += F("/kettle_on to turn kettle ON \n");
      welcome += F("/kettle_off to turn kettle OFF \n");
      welcome += F("/kettle_temp_set nn/mm - установить температуру включения/отключения котла, где nn - включения, mm - отключения\n");
      welcome += F("/well_on to turn well ON \n");
      welcome += F("/well_off to turn well OFF \n");
      welcome += F("/state to request current sensors state \n");
      welcome += F("/thingspeak \n");
      bot.sendMessage(chat_id, welcome, "");
    }

    if (text == "/well_on") {
      bot.sendMessage(chat_id, F("Well set to ON"), "");
      well.ON();
    }    
    if (text == "/well_off") {
      bot.sendMessage(chat_id, F("Well set to OFF"), "");
      well.OFF();      
    }
    if (text == "/kettle_on") {
      bot.sendMessage(chat_id, F("Kettle set to ON"), "");
      kettle.ON();
    }  
    if (text == "/kettle_off"){
      bot.sendMessage(chat_id, F("Kettle set to OFF"), "");
      kettle.OFF();
    }  

    if (text.startsWith(F("/kettle_temp_set"))){
      int tempOn, tempOff;
      if (extractKettleTemp( text, tempOn, tempOff)) {
        kettle.tempON = tempOn;
        kettle.tempOFF = tempOff;        
        String resCheck = CheckTemp(kettle);
        if ( resCheck.length() > 0 )
          bot.sendMessage(chat_id, resCheck, "");
        bot.sendMessage(chat_id, "Температура включения котла " + String(kettle.tempON), "");
        bot.sendMessage(chat_id, "Температура отключения котла " + String(kettle.tempOFF), "");
      }
      else {        
        bot.sendMessage(chat_id, F("Ошибка в формате команды."), "");
      }
    }
    if (text == "/reset" + String(curIpInt)) {
      // counterTickStrobe - прибавляет на 5 за 1 сек.
      if ( counterTickStrobe < 1500 ) {
        bot.sendMessage(chat_id, F("I can Restart only through 5 minits after start!!!!!"), "");

      }
      else {
        bot.sendMessage(chat_id, "Can Restarted!!!!!", "");
        bot.sendMessage(chat_id, String(millis()) + " millis", "");
        //ESP.restart();
      }
    }
    
    
    if (text == "/state") {
      String state = "";
      unsigned long currentSecond = millis()/1000;
      int cnt = ( sensCntMax > sensCnt) ? sensCnt : sensCntMax;
      for ( int i = 0; i < cnt ; i++) {  
        //sout += "<p>Temp"+ String(Numsens[i]) + ": " + String(curTemp[i]) + "</p>";
        String time_expire = "";
        unsigned long shift = currentSecond - curTempUpdate[i];
        if ( shift > 5 )
          time_expire = "(" + String(shift) + " сек. назад)";
        state += ""+ sensorconfig.getName(Numsens[i]) + ": " + String(curTemp[i]) + " " + time_expire + "\n";
      }
      // char buffer[100];
      // char st[4] = (kettle.readStatus()) ? "ON" : "OFF" );
      // state += sprintf( buffer, "Kettle is: %s", st);
      String st = (kettle.readStatus()) ? "ON" : "OFF";
      state += "Kettle is " + st + "\n";
      st = (well.readStatus()) ? "ON" : "OFF";
      state += "Well is " + st + "\n";
      bot.sendMessage(chat_id, state, "");
    }
  }
}


String CheckTemp(Kettle &kettle) {
  String result = "";
  if ( kettle.tempOFF - kettle.tempON <= 0 ) {
      if ( kettle.lasttempOFF != kettle.tempOFF) {
        kettle.tempON = kettle.tempOFF - 1;
      }
      else {
        kettle.tempOFF = kettle.tempON + 1;
      }
      result = F("Температура отключения должна быть выше температуры включения как минимум на 1 градус. Исправляем.");
    }
    kettle.lasttempOFF = kettle.tempOFF;
    kettle.lasttempON = kettle.tempON;
    kettle.EEPROM_save();
    return result;
}


bool extractKettleTemp(String per, int &temp1, int &temp2) {    
    int spaceIndex = per.indexOf(' ');    
    if (spaceIndex == -1)
      return false;
    String numberStr = per.substring(spaceIndex + 1);
    numberStr.trim();
    int slashIndex = numberStr.indexOf('/');
    if (slashIndex == -1)
      return false;    
    String tempOnStr = numberStr.substring(0, slashIndex);
    String tempOffStr = numberStr.substring(slashIndex + 1);
    if ( TryParseInt( tempOnStr, temp1) && TryParseInt( tempOffStr, temp2)) {
      return true;
    }
    return false;
}

bool TryParseInt( String numberStr, int &result) {
  for (int i = 0; i < numberStr.length(); i++) {
    if (!isDigit(numberStr[i])) {
      Serial.println("❌ Нечисловое значение: " + numberStr);
      return false;
    }
  }  
  result = numberStr.toInt();
  return true;
}


