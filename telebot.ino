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

    if (text == "/start") {
      String welcome = "Ну здарова, " + from_name + ", как дела.\n";
      welcome += "I am " + curIp + "\n";
      welcome += "Use the following commands to control your outputs.\n\n";
      welcome += "/kettle_on to turn kettle ON \n";
      welcome += "/kettle_off to turn kettle OFF \n";
      welcome += "/well_on to turn well ON \n";
      welcome += "/well_off to turn well OFF \n";
      welcome += "/state to request current secsors state \n";
      welcome += "/thingspeak \n";
      bot.sendMessage(chat_id, welcome, "");
    }

    if (text == "/well_on") {
      bot.sendMessage(chat_id, "Well set to ON", "");
      well.ON();
    }    
    if (text == "/well_off") {
      bot.sendMessage(chat_id, "Well set to OFF", "");
      well.OFF();      
    }
    if (text == "/kettle_on") bot.sendMessage(chat_id, "Not realized", "");
    if (text == "/kettle_off") bot.sendMessage(chat_id, "Not realized", "");

    if (text == "/reset" + String(curIpInt)) {
      // counterTickStrobe - прибавляет на 5 за 1 сек.
      if ( counterTickStrobe < 1500 ) {
        bot.sendMessage(chat_id, "I can Restart only through 5 minits after start!!!!!", "");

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

