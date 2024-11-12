
#define STR(x) #x
#define XSTR(x) STR(x)

const char PAGE_Graf[] PROGMEM =  R"=====(
      <html><head><script type='text/javascript' src='https://www.gstatic.com/charts/loader.js'></script>
      <script type='text/javascript'>
        google.charts.load('current', {'packages':['corechart']});
        google.charts.setOnLoadCallback(drawChart);
        function drawChart() {
          var data = new google.visualization.DataTable();
          data.addColumn('number', 'X');
          data.addColumn('number', 'Y');
          var start = 0;
          var count = 50;
          function loadData() {
            var xhr = new XMLHttpRequest();
            xhr.open('GET', '/graf/data?start=' + start + '&count=' + count, true);
            xhr.onreadystatechange = function() {
              if (xhr.readyState == 4 && xhr.status == 200) {
                var response = JSON.parse(xhr.responseText);
                for (var i = 0; i < response.length; i++) {
                  data.addRow([start + i, response[i]]);
                  }
                start += count;
                if (start < )=====" XSTR(LENGTH_SERIES) R"=====( ) {
                    loadData();
                  } else {
                    var options = {title: 'ESP32 Data', curveType: 'function', legend: {position: 'bottom'}};
                    var chart = new google.visualization.LineChart(document.getElementById('curve_chart'));
                    chart.draw(data, options);
                  }
                }
            };
            xhr.send();
          }
          loadData();
        }
      </script></head><body>
      <div id='curve_chart' style='width: 900px; height: 500px'></div>
      </body></html>
  )=====";


////////////////////////////////////////////////////////////////
  void handleGrafHtml() {
    server.send (200, "text/html", PAGE_Graf); 
  }

/////////////////////////////////////////////////////////////////
void handleGrafData() {
  // Получение параметров запроса
    int start = server.arg("start").toInt();
    int count = server.arg("count").toInt();
    Serial.println("handleDataRequest start " + String(start) + " count " + String(count));

    // Проверка границ
    if (start < 0) start = 0;
    if (start + count > LENGTH_SERIES) count = LENGTH_SERIES - start;

    // Формирование ответа
    String response = "[";
    for (int i = start; i < start + count; i++) {
        response += String(i);
        if (i < start + count - 1) response += ",";
    }
    response += "]";

    // Отправка ответа
    server.send(200, "application/json", response);
}