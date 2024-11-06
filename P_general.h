//
//  HTML PAGE
//

const char PAGE_AdminGeneralSettings[] PROGMEM =  R"=====(
<meta name="viewport" content="width=device-width, initial-scale=1" />
<meta http-equiv="Content-Type" content="text/html; charset=utf-8" />
<title>Термостат на ESP-01 ver.4 (By IvanZah)</title>
<a href="/"  class="btn btn--s"><</a>&nbsp;&nbsp;<strong>Настройка термостата</strong>
<hr>
<form action="" method="get">
<table border="0"  cellspacing="0" cellpadding="3" style="width:310px" >
<tr><td align="right">Температура ON:</td><td><input type="text" id="tON" name="tON" value=""></td></tr>
<tr><td align="right">Температура OFF:</td><td><input type="text" id="tOFF" name="tOFF" value=""></td></tr>
<tr><td colspan="2" align="center"><input type="submit" style="width:150px" class="btn btn--m btn--blue" value="Сохранить"></td></tr>
</table>
</form>
<form action="" method="get">
<table border="0"  cellspacing="0" cellpadding="3" style="width:310px" >
<tr><td>ON-OFF подогрев</td><td>
<select  id="hot" name="hot">
<option value="0">(OFF)</option>
<option value="1">(ON)</option>
</select>
<tr><td align="right">Для сбросу - (default):</td><td><input type="text" id="res" name="res" value=""></td></tr>
<tr><td colspan="2" align="center"><input type="submit" style="width:150px" class="btn btn--m btn--blue" value="Сохранить"></td></tr>
</table>
</form>
<tr><td align="right">Температура: </td><td><span id="temp"></span></td></tr>

<script>
window.onload = function (){
  load("style.css","css", function(){
    load("microajax.js","js", function(){
        setValues("/admin/generalvalues");
    });
  });
}
function load(e,t,n){if("js"==t){var a=document.createElement("script");a.src=e,a.type="text/javascript",a.async=!1,a.onload=function(){n()},document.getElementsByTagName("head")[0].appendChild(a)}else if("css"==t){var a=document.createElement("link");a.href=e,a.rel="stylesheet",a.type="text/css",a.async=!1,a.onload=function(){n()},document.getElementsByTagName("head")[0].appendChild(a)}}
</script>
)=====";

//==========================================================================================
void send_general_html(){
  if(server.args() > 0){
    for(uint8_t i = 0; i < server.args(); i++ ){
      if(server.argName(i) == "tON"){                                                       
        config.tempOn = server.arg(i).toFloat();                                            
        EEPROMWriteFloat(244, config.tempOn);                                               
        EEPROM.commit();                                                                    
      }                                                                                     
      if(server.argName(i) == "tOFF"){                                                      
        config.tempOff = server.arg(i).toFloat();                                           
        EEPROMWriteFloat(249, config.tempOff);                                              
        EEPROM.commit();                                                                    
      }                                                                                     
      if(server.argName(i) == "hot"){                                                       
        if(server.arg(i).toInt() == 1){                                                     
          //digitalWrite(RELEY_PIN, LOW);                                                     
          //statusReley = 1;                                                                  
        }                                                                                   
        if(server.arg(i).toInt() == 0){                                                     
          //digitalWrite(RELEY_PIN, HIGH);                                                    
          //statusReley = 0;                                                                  
        }                                                                                   
        //if(WiFi.status() == WL_CONNECTED) sendTopic = 1;                                    
      }                                                                                     
      if(server.argName(i) == "res"){                                                       
        if(urldecode(server.arg(i)) == "default"){                                          
          Serial.println("LOAD Default Configuration!!!");                                  
          WriteConfigDefault();                                                             
          ReadConfig();                                                                     
          //ESP.reset();                                                                      
        }                                                                                   
      }                                                                                     
      if(server.argName(i) == "res"){                                                       
        if(urldecode(server.arg(i)) == "clear"){                                            
          Serial.println("CLEAR EEPROM!!!");                                                
          ResetAll();                                                                       
        }                                                                                   
      }                                                                                     
    }                                                                                       
  }                                                                                         
  server.send_P (200, "text/html", PAGE_AdminGeneralSettings);                              
}                                                                                           
//==========================================================================================
void send_general_configuration_values_html(){                                              
  String values = "";                                                                       
  values += "tON|" + (String) config.tempOn + "|input\n";                                   
  values += "tOFF|" + (String) config.tempOff + "|input\n";                                 
  values += "hot|" + (String) wtm_tick + "|input\n";                                     
  values += "temp|" + (String(tick)) + "|div\n";                                         
  server.send (200, "text/plain", values);                                                  
}                                                                                           
//==========================================================================================
