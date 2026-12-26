#include <esp_now.h>
#include <WiFi.h>
#include <BluetoothSerial.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <DNSServer.h>

// ========== Globals ==========
BluetoothSerial SerialBT;
Preferences preferences;
AsyncWebServer server(80);
DNSServer dnsServer;

int modeValue;
const byte DNS_PORT = 53;
const char* defaultSSID = "Center Controller";
const char* defaultPassword = "12345678";

// ESP-NOW Data Structure
typedef struct struct_message {
  int value;
} struct_message;

struct_message myData;

// Receiver MAC addresses
uint8_t receiverMAC1[] = {0xCC, 0x50, 0xE3, 0x26, 0x14, 0xEE};
uint8_t receiverMAC2[] = {0xF4, 0xCF, 0xA2, 0x64, 0x19, 0xDC};
uint8_t receiverMAC3[] = {0x68, 0xC6, 0x3A, 0xF6, 0xF5, 0xDE};

// ========== Setup ==========
void setup() {
  Serial.begin(115200);
  pinMode(13, INPUT);
  delay(100);
  modeValue = digitalRead(13);
  
  Serial.printf("Mode: %d\n", modeValue);

  WiFi.mode(WIFI_STA);  // Required for ESP-NOW and WiFi connection

  initEspNow();  // ✅ Always initialize ESP-NOW

  if (modeValue == 0) {
    initBluetooth();
  } else {
    initWiFiMode();
  }
}

// ========== ESP-NOW Setup ==========
void initEspNow() {
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_peer_info_t peerInfo;
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  memcpy(peerInfo.peer_addr, receiverMAC1, 6);
  esp_now_add_peer(&peerInfo);

  memcpy(peerInfo.peer_addr, receiverMAC2, 6);
  esp_now_add_peer(&peerInfo);

  memcpy(peerInfo.peer_addr, receiverMAC3, 6);
  esp_now_add_peer(&peerInfo);

  Serial.println("ESP-NOW Initialized");
}

// ========== Bluetooth Mode ==========
void initBluetooth() {
  Serial.println("Running in Bluetooth + ESP-NOW mode");
  SerialBT.begin("ESP32test");
}

// ========== WiFi Mode ==========
void initWiFiMode() {
  Serial.println("Running in WiFi + Captive Portal mode");
  if (!connectToSavedWiFi()) {
    startCaptivePortal();
  }
}

bool connectToSavedWiFi() {
  preferences.begin("wifiCreds", true);
  String ssid = preferences.getString("ssid", "");
  String password = preferences.getString("password", "");
  preferences.end();

  if (ssid == "") return false;

  WiFi.begin(ssid.c_str(), password.c_str());
  Serial.print("Connecting to ");
  Serial.println(ssid);

  for (int i = 0; i < 20; i++) {
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("Connected!");
      Serial.println(WiFi.localIP());
      return true;
    }
    delay(500);
    Serial.print(".");
  }

  Serial.println("Failed to connect.");
  return false;
}

void startCaptivePortal() {
  IPAddress apIP(192, 168, 4, 1);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(defaultSSID, defaultPassword);
  dnsServer.start(DNS_PORT, "*", apIP);

  Serial.println("Access Point Started");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    String html = "<html><head><style>";
    html += "body { font-family: Arial; background-color: #f2f2f2; display: flex; justify-content: center; align-items: center; height: 100vh; }";
    html += "form { background: white; padding: 30px; border-radius: 10px; box-shadow: 0 0 10px rgba(0,0,0,0.1); }";
    html += "input[type='text'], input[type='password'] { width: 100%; padding: 10px; margin: 10px 0; border: 1px solid #ccc; border-radius: 5px; }";
    html += "input[type='submit'] { background-color: #4CAF50; color: white; padding: 10px 15px; border: none; border-radius: 5px; cursor: pointer; }";
    html += "input[type='submit']:hover { background-color: #45a049; }";
    html += "</style></head><body>";
    html += "<form action=\"/save\" method=\"post\">";
    html += "<h2>WiFi Setup</h2>";
    html += "<label>SSID:</label><br>";
    html += "<input type=\"text\" name=\"ssid\" required><br>";
    html += "<label>Password:</label><br>";
    html += "<input type=\"password\" name=\"password\" required><br>";
    html += "<input type=\"submit\" value=\"Connect\">";
    html += "</form></body></html>";
    request->send(200, "text/html", html);
  });

  server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request){
    if (request->hasParam("ssid", true) && request->hasParam("password", true)) {
      String ssid = request->getParam("ssid", true)->value();
      String pass = request->getParam("password", true)->value();
      preferences.begin("wifiCreds", false);
      preferences.putString("ssid", ssid);
      preferences.putString("password", pass);
      preferences.end();
      request->send(200, "text/html", "<h2>Credentials Saved. Restarting...</h2>");
      delay(3000);
      ESP.restart();
    } else {
      request->send(400, "text/html", "Missing parameters");
    }
  });

  // Optional: send test ESP-NOW from web
  server.on("/send", HTTP_GET, [](AsyncWebServerRequest *request){
    if (request->hasParam("val")) {
      String val = request->getParam("val")->value();
      myData.value = val.toInt();
      sendEspNowData();
      request->send(200, "text/plain", "Sent value via ESP-NOW");
    } else {
      request->send(400, "text/plain", "Missing 'val' parameter");
    }
  });

  server.begin();
}

// ========== Main Loop ==========
void loop() {
  if (modeValue == 0) {
    // Bluetooth input
    if (SerialBT.hasClient()) {
      Serial.println("BT Connected");
    }

    if (SerialBT.available() > 0) {
      char val = SerialBT.read();
      if (isdigit(val)) {
        myData.value = val - '0';
        sendEspNowData();
      }
    }

    delay(100);
  } else {
    dnsServer.processNextRequest();  // For captive portal redirect
  }
}

// ========== ESP-NOW Send ==========
void sendEspNowData() {
  esp_err_t result;

  result = esp_now_send(receiverMAC1, (uint8_t*)&myData, sizeof(myData));
  Serial.print("Receiver 1: ");
  Serial.println(result == ESP_OK ? "Success" : "Fail");

  result = esp_now_send(receiverMAC2, (uint8_t*)&myData, sizeof(myData));
  Serial.print("Receiver 2: ");
  Serial.println(result == ESP_OK ? "Success" : "Fail");

  result = esp_now_send(receiverMAC3, (uint8_t*)&myData, sizeof(myData));
  Serial.print("Receiver 3: ");
  Serial.println(result == ESP_OK ? "Success" : "Fail");
}
