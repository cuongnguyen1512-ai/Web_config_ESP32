#include<WiFi.h>
#include<ESPAsyncWebServer.h>
#include<SPIFFS.h>
#include<ArduinoJson.h>
#include<AsyncTCP.h>
#include<DHT.h>
#include<SHT31.h>
#include<Wire.h>
#include<IRremoteESP8266.h>
#include "DHT12.h"

const char* ssid = "VULETECH";
const char* password = "vuletech123";

const int gpioList[] = {
    2, 4, 5,
    12, 13, 14, 15,
    16, 17, 18, 19,
    21, 22, 23,
    25, 26, 27,
    32, 33
    
};
const int GPIO_COUNT = sizeof(gpioList)/sizeof(gpioList[0]);

AsyncWebServer server(80);

struct Config{
    int gpioMode[GPIO_COUNT];
    int shtSDA;
    int shtSCL;
    int dht11Pin;
    int dht12SDA;
    int dht12SCL;
    int amPin;
};
Config config;

void saveConfig(String json) {
  StaticJsonDocument<2048> doc;
  DeserializationError error = deserializeJson(doc, json);
  if (error) {
    Serial.println("Lỗi parse JSON!");
    return;
  }

  File file = SPIFFS.open("/config.json", FILE_WRITE);
  if (!file) {
    Serial.println("Không mở được file để ghi!");
    return;
  }

  serializeJsonPretty(doc, file); // ghi JSON đẹp, dễ đọc
  file.close();

  Serial.println("Đã lưu cấu hình vào /config.json");
}

/*void loadConfig() {
  File file = SPIFFS.open("/config.json");
  if (!file) {
    Serial.println("Không tìm thấy file config!");
    return;
  }

  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, file);
  file.close();
  if (error) {
    Serial.println("Lỗi đọc JSON!");
    return;
  }

  // Áp dụng digital pins
  for (JsonObject obj : doc["digital"].as<JsonArray>()) {
    int pin = obj["pin"];
    String mode = obj["mode"];
    pinMode(pin, mode == "OUTPUT" ? OUTPUT : INPUT);
  }

  // Áp dụng SHT3x
  int sda = doc["sht3x"]["sda"];
  int scl = doc["sht3x"]["scl"];
  Wire.begin(sda, scl);

  // Áp dụng DHT
  int dhtPin = doc["dht"]["pin"];
  DHT dht(dhtPin, DHT11);
  dht.begin();
}*/

// Hàm đọc JSON và lưu vào biến toàn cục config
void loadConfig() {
  File file = SPIFFS.open("/config.json");
  if (!file) {
    Serial.println("Không tìm thấy file config!");
    return;
  }

  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, file);
  file.close();
  if (error) {
    Serial.println("Lỗi đọc JSON!");
    return;
  }

  // Lưu vào struct config
  int i = 0;
  for (JsonObject obj : doc["digital"].as<JsonArray>()) {
    config.gpioMode[i++] = (obj["mode"] == "OUTPUT") ? OUTPUT : INPUT;
  }
  config.shtSDA = doc["sht3x"]["sda"];
  config.shtSCL = doc["sht3x"]["scl"];
  config.dht11Pin = doc["dht"]["pin"];
  config.dht12SDA = doc["dht12"]["sda_dht12"];
  config.dht12SCL = doc["dht12"]["scl_dht12"];
  config.amPin = doc["am2303"]["pin"];

}

void initGPIO() {
  for (int i = 0; i < GPIO_COUNT; i++) {
    pinMode(gpioList[i], config.gpioMode[i]);
  }
}

SHT31 sht31 = SHT31();
void initSHT() {
  if (config.shtSDA > 0 && config.shtSCL > 0 && config.shtSDA != config.shtSCL) {
    Wire.begin(config.shtSDA, config.shtSCL);
    Serial.println("Khởi tạo SHT3x thành công");
  } else {
    Serial.println("Bỏ qua SHT3x vì chưa cấu hình SDA/SCL hợp lệ");
  }
}

DHT dht11(config.dht11Pin, DHT11);
void initDHT11() {
  if (config.dht11Pin > 0) {
    pinMode(config.dht11Pin, INPUT);
    dht11.begin();
    Serial.println("Khởi tạo DHT11 tại GPIO" + String(config.dht11Pin));
  } else {
    Serial.println("Bỏ qua DHT11 vì chưa cấu hình chân data");
  }
}

/*DHT12 dht12(&Wire1);
void initDHT12() {
  Wire1.begin(config.dht12SDA, config.dht12SCL);
  if (dht12.begin()) {
    Serial.println("Khởi tạo DHT12 thành công!");
  } else {
    Serial.println("Không kết nối được DHT12!");
  }
}*/

DHT dhtAM(config.amPin, DHT22); 
void initAM2303() {
  if (config.amPin > 0) {
    // giả sử dùng thư viện DHT cho AM2303
    //DHT am(config.amPin, DHT22); // AM2303 tương tự DHT22
    pinMode(config.amPin, INPUT);
    dhtAM.begin();
    Serial.println("Khởi tạo AM2303 tại GPIO" + String(config.amPin));
  } else {
    Serial.println("Bỏ qua AM2303 vì chưa cấu hình chân data");
  }
}


void initAll() {
  initGPIO();
  initSHT();
  initDHT11();
  //initDHT12();
  initAM2303();
}

void SHT3x_sensor(){
  if (sht31.read()) {
    float temp = sht31.getTemperature();
    float hum  = sht31.getHumidity();

    Serial.print("Nhiệt độ: ");
    Serial.print(temp);
    Serial.print(" °C\t");

    Serial.print("Độ ẩm: ");
    Serial.print(hum);
    Serial.println(" %");
  } 
  else {
    Serial.println("Lỗi đọc dữ liệu từ cảm biến!");
  }   
}

void DHT11_sensor() {
  float h = dht11.readHumidity();
  float t = dht11.readTemperature();
  if (isnan(h) || isnan(t)) {
    Serial.println("Lỗi đọc DHT11!");
  } else {
    Serial.println("DHT11 -> Nhiệt độ: " + String(t) + "°C, Độ ẩm: " + String(h) + "%");
  }
}

/*void DHT12_sensor() {
  if (dht12.read() == DHT12_OK) {
    float t = dht12.getTemperature();
    float h = dht12.getHumidity();
    Serial.println("DHT12 -> Nhiệt độ: " + String(t) + "°C, Độ ẩm: " + String(h) + "%");
  } else {
    Serial.println("Lỗi đọc DHT12!");
  }
}*/

void AM2303_sensor() {
  float h = dhtAM.readHumidity();
  float t = dhtAM.readTemperature();
  if (isnan(h) || isnan(t)) {
    Serial.println("Lỗi đọc AM2303!");
  } else {
    Serial.println("AM2303 -> Nhiệt độ: " + String(t) + "°C, Độ ẩm: " + String(h) + "%");
  }
}

String getConfigPage() {
  return R"rawliteral(
<!DOCTYPE html>
<html>
<head>
 <meta charset="UTF-8">
 <title>GPIO Config</title>
 <style>
    body {
      font-family: 'Segoe UI', Tahoma, sans-serif;
      margin: 0;
      background: #f4f6f9;
      color: #333;
    }
    header {
      background: #4a90e2;
      color: white;
      padding: 15px 20px;
      font-size: 20px;
      font-weight: bold;
      box-shadow: 0 2px 5px rgba(0,0,0,0.2);
    }
    .tabs {
      display: flex;
      justify-content: center;
      background: #fff;
      border-bottom: 1px solid #ddd;
    }
    .tabs button {
      flex: 1;
      padding: 12px;
      border: none;
      background: #fff;
      cursor: pointer;
      font-weight: 600;
      transition: all 0.3s ease;
    }
    .tabs button:hover {
      background: #f0f0f0;
    }
    .tabs button.active {
      border-bottom: 3px solid #4a90e2;
      color: #4a90e2;
      background: #fafafa;
    }
    .container {
      max-width: 800px;
      margin: 20px auto;
      background: #fff;
      padding: 20px;
      border-radius: 8px;
      box-shadow: 0 2px 8px rgba(0,0,0,0.1);
    }
    .tab {
      display: none;
      margin-top: 20px;
    }
    label {
      display: inline-block;
      width: 120px;
      font-weight: 500;
      margin-bottom: 8px;
    }
    select {
      padding: 6px 10px;
      border: 1px solid #ccc;
      border-radius: 4px;
      margin-bottom: 12px;
    }
    button.save {
      display: block;
      margin: 20px auto;
      padding: 12px 24px;
      background: #4a90e2;
      color: white;
      border: none;
      border-radius: 6px;
      font-size: 16px;
      cursor: pointer;
      transition: background 0.3s ease;
    }
    button.save:hover {
      background: #357ABD;
    }
 </style>
</head>
<body>
  <header>ESP GPIO Configuration</header>
  <div class="tabs">
    <button onclick="showTab('inout')" id="btn_inout">IN/OUT</button>
    <button onclick="showTab('sht3x')" id="btn_sht3x">SHT3x</button>
    <button onclick="showTab('dht11')" id="btn_dht11">DHT11</button>
    <button onclick="showTab('dht12')" id="btn_dht12">DHT12</button>
    <button onclick="showTab('am2303')" id="btn_am2303">AM2303</button>
    <button onclick="showTab('ir')" id="btn_ir">IR CONTROLLER</button>
  </div>

  <div class="container">
    <div id="inout" class="tab">
      <h3>IN/OUT Configuration</h3>
      <div id="gpioList"></div>
    </div>

    <div id="sht3x" class="tab">
      <h3>SHT3x Configuration</h3>
      <label>SCL:</label>
      <select id="scl">
        <option value="-1">N/A</option>
      </select><br>
      <label>SDA:</label>
      <select id="sda">
        <option value="-1">N/A</option>
      </select>
    </div>

    <div id="dht11" class="tab">
      <h3>DHT11 Configuration</h3>
      <label>Data Pin:</label>
      <select id="dhtPin">
      </select>
    </div>

    <div id="dht12" class="tab">
      <h3>DHT12 Configuration</h3>
      <label>SCL:</label>
      <select id="scl_dht12">
      </select><br>
      <label>SDA:</label>
      <select id="sda_dht12">
      </select>
    </div>

    <div id="am2303" class="tab">
      <h3>AM2303 Configuration</h3>
      <label>Data Pin:</label>
      <select id="amPin">
      </select>
    </div>  

    <div id="ir" class="tab">
        <h3>IR CONTROLLER Configuration</h3>

        <label>Chế độ:</label>
        <select id="irMode" onchange="toggleIrMode()">
            <option value="NONE">None</option>
            <option value="IN">IN (Receiver)</option>
            <option value="OUT">OUT (Transmitter)</option>
        </select><br>

        <div id="irInConfig" style="display:none;">
            <label>GPIO cho IN:</label>
            <select id="irInPin"></select>
        </div>

        <div id="irOutConfig" style="display:none;">
            <label>GPIO cho OUT:</label>
            <select id="irOutPin"></select>
        </div>
    </div>


    <button class="save" onclick="saveConfig()">💾 Save Configuration</button>
  </div>

  <script>
    const gpioList = [2,4,5,12,13,14,15,16,17,18,19,21,22,23,25,26,27,32,33];

    function showTab(tabId) {
      document.querySelectorAll('.tab').forEach(t => t.style.display = 'none');
      document.querySelectorAll('.tabs button').forEach(b => b.classList.remove('active'));
      document.getElementById(tabId).style.display = 'block';
      document.getElementById('btn_' + tabId).classList.add('active');
    }

    function populateSelect(id) {
      const sel = document.getElementById(id);
      const optNone = document.createElement('option');
      optNone.value = -1;
      optNone.textContent = "N/A";
      sel.appendChild(optNone);

      gpioList.forEach(pin => {
        const opt = document.createElement('option');
        opt.value = pin;
        opt.textContent = "GPIO" + pin;
        sel.appendChild(opt);
      });
    }
    
    function toggleIrMode() {
  const mode = document.getElementById('irMode').value;
  document.getElementById('irInConfig').style.display = (mode === 'IN') ? 'block' : 'none';
  document.getElementById('irOutConfig').style.display = (mode === 'OUT') ? 'block' : 'none';
}

function populateIrSelects() {
  populateSelect('irInPin');
  populateSelect('irOutPin');
}

function loadIrConfig(cfg) {
  document.getElementById('irMode').value = cfg.ir.mode;
  document.getElementById('irInPin').value = cfg.ir.inPin;
  document.getElementById('irOutPin').value = cfg.ir.outPin;
  toggleIrMode();
}

function saveIrConfig() {
  return {
    mode: document.getElementById('irMode').value,
    inPin: parseInt(document.getElementById('irInPin').value),
    outPin: parseInt(document.getElementById('irOutPin').value)
  };
}


    function initPage() {
      const div = document.getElementById('gpioList');
      gpioList.forEach(pin => {
        div.innerHTML += `
          <label>GPIO${pin}</label>
          <select id="mode${pin}">
            <option value="INPUT">INPUT</option>
            <option value="OUTPUT">OUTPUT</option>
          </select><br>`;
      });
      populateSelect('scl');
      populateSelect('sda');
      populateSelect('dhtPin');
      populateSelect('scl_dht12');
      populateSelect('sda_dht12');
      populateSelect('amPin');
      populateIrSelects();
      showTab('inout');

      fetch('/load')
        .then(r => r.json())
        .then(cfg => {
          cfg.digital.forEach(obj => {
            document.getElementById('mode' + obj.pin).value = obj.mode;
          });
          document.getElementById('scl').value = cfg.sht3x.scl;
          document.getElementById('sda').value = cfg.sht3x.sda;
          document.getElementById('dhtPin').value = cfg.dht.pin;
          document.getElementById('scl_dht12').value = cfg.dht12.scl;
          document.getElementById('sda_dht12').value = cfg.dht12.sda;
          document.getElementById('amPin').value = cfg.am2303.pin;

          loadIrConfig(cfg);
        })
        .catch(err => console.log("Không có config mặc định"));
    }

    function saveConfig() {
      const config = {
        digital: gpioList.map(pin => ({
          pin: pin,
          mode: document.getElementById('mode' + pin).value
        })),
        sht3x: {
          sda: parseInt(document.getElementById('sda').value),
          scl: parseInt(document.getElementById('scl').value)
        },
        dht: {
          pin: parseInt(document.getElementById('dhtPin').value)
        },
        dht12: {
          sda: parseInt(document.getElementById('sda_dht12').value),
          scl: parseInt(document.getElementById('scl_dht12').value)
        },
        am2303: {
          pin: parseInt(document.getElementById('amPin').value)
        },
        ir: saveIrConfig()
      };

      fetch('/save', {
        method: 'POST',
        headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: 'body=' + JSON.stringify(config)
      }).then(r => r.json()).then(data => alert("Đã lưu cấu hình!"));
    }

    window.onload = initPage;
  </script>
</body>
</html>
)rawliteral";
}

void setup() {
  Serial.begin(115200);

  // Khởi động SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("Không thể khởi động SPIFFS!");
    return;
  }

  // Kết nối WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi đã kết nối!");
  Serial.println(WiFi.localIP());

  // Đọc file config.json và lưu vào struct config
  loadConfig();

  // Áp dụng cấu hình bằng các hàm init nhỏ lẻ
  initAll();

  // Route trả về trang cấu hình
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", getConfigPage());
  });

  // Route nhận JSON cấu hình từ client
  server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request){
    String json;
    if (request->hasParam("body", true)) {
      json = request->getParam("body", true)->value();
      saveConfig(json);

      // Sau khi lưu, đọc lại và áp dụng ngay
      loadConfig();
      initAll();

      request->send(200, "application/json", "{\"status\":\"ok\"}");
    } else {
      request->send(400, "application/json", "{\"error\":\"missing body\"}");
    }
  });

  // Route load config để web hiển thị lại trạng thái
  server.on("/load", HTTP_GET, [](AsyncWebServerRequest *request){
    File file = SPIFFS.open("/config.json");
    if (!file) {
      request->send(404, "application/json", "{\"error\":\"no config\"}");
      return;
    }
    String json = file.readString();
    file.close();
    request->send(200, "application/json", json);
  });

  // Khởi động server
  server.begin();
}

void loop(){
   SHT3x_sensor();
   delay(2000); // Đọc mỗi 2 giây
}