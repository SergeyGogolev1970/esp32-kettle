
// Пример данных для формы
String sensorValue = "42";
String statusValue = "ON";

const char PAGE_Control[] PROGMEM =  R"=====(
<html><head><script>
function getParams() {
  var xhr = new XMLHttpRequest();
  xhr.open('GET', '/control/getParams', true);
  xhr.onreadystatechange = function() {
    if (xhr.readyState == 4 && xhr.status == 200) {
      var params = JSON.parse(xhr.responseText);
      document.getElementById('sensorValue').value = params.sensorValue;
      document.getElementById('statusValue').value = params.statusValue;
    }
  };
  xhr.send();
}
function setParams() {
  var xhr = new XMLHttpRequest();
  xhr.open('POST', '/control/setParams', true);
  xhr.setRequestHeader('Content-Type', 'application/json');
  xhr.onreadystatechange = function() {
    if (xhr.readyState == 4 && xhr.status == 200) {
      //alert('Params updated successfully');
      }
    };
  var params = {
    sensorValue: document.getElementById('sensorValue').value,
    statusValue: document.getElementById('statusValue').value
    };
  xhr.send(JSON.stringify(params));
}
</script></head><body onload='getParams();'>
<form>
<label for='sensorValue'>Sensor Value:</label>
<input type='text' id='sensorValue' name='sensorValue'><br>
<label for='statusValue'>Status:</label>
<input type='text' id='statusValue' name='statusValue'><br>
<button type='button' onclick='setParams();'>Set Params</button>
</form>
<a href='/'>main page</a></br>
<a href='/control'>control</a></br>
<a href='/get_temp'>get_temp</a></br>
<a href='/reboot'>reboot</a></br>
<a href='/sensorsInit'>sensorsInit</a></br>
</body></html>
)=====";


void send_control_html() {
    server.send(200, "text/html", PAGE_Control);
}

void handleGetParams() {
    StaticJsonDocument<200> jsonDoc;
    jsonDoc["sensorValue"] = sensorValue;
    jsonDoc["statusValue"] = statusValue;

    String jsonResponse;
    serializeJson(jsonDoc, jsonResponse);

    server.send(200, "application/json", jsonResponse);
}

void handleSensorsInit() {
  String sout = "";
  sout = F("<!doctype html><html><head><meta charset='UTF-8'><title>Sensors List</title></head><body>");
  sout += F("<div style='width: 100%; '>");

  SensorsInit();
  for (int i=0; i < sensCntMax; i++) {
    if (Numsens[i] > 0)
      sout += sensorconfig.getName(Numsens[i]) + "</br>";
  }  
  sout += F("</div></body></html>");
  server.send(200, "text/html", sout);
}

void handleSetParams() {
    if (server.hasArg("plain")) {
        String jsonBody = server.arg("plain");
        StaticJsonDocument<200> jsonDoc;
        DeserializationError error = deserializeJson(jsonDoc, jsonBody);

        if (error) {
            server.send(400, "text/plain", "Invalid JSON");
            return;
        }

        sensorValue = jsonDoc["sensorValue"].as<String>();
        statusValue = jsonDoc["statusValue"].as<String>();

        server.send(200, "text/plain", "Params updated");
    } else {
        server.send(400, "text/plain", "No JSON body");
    }
}