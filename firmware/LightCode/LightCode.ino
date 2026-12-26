//ESP8266 Bulb Controller
//ESP-NOW Dual Channel + IR Remote Control

#include <ESP8266WiFi.h>
#include <espnow.h>
#include <IRremote.h>

// Pin definitions
const int relayPin = D1; // GPIO pin to control the relay (GPIO2)
const int IR_PIN = D2;   // Pin where the IR receiver is connected (GPIO4)

// State variables
boolean bulbState = false;   // Current bulb state (false = OFF, true = ON)
boolean irPre = false;       // IR sequence detection
unsigned long lastEspNowReceive = 0;
unsigned long lastIrReceive = 0;
unsigned long lastChannelSwitch = 0;

// Channel switching variables
const int CHANNEL_1 = 1;
const int CHANNEL_11 = 11;
int currentChannel = CHANNEL_11;  // Start with channel 11
const unsigned long CHANNEL_SWITCH_INTERVAL = 100; // Switch every 100ms

// ESP-NOW structure - must match sender
typedef struct struct_message {
  int value;
} struct_message;

struct_message receivedData;
IRrecv irrecv(IR_PIN);

// Function to switch WiFi channel
void switchChannel(int channel) {
  if (currentChannel != channel) {
    wifi_promiscuous_enable(1);
    wifi_set_channel(channel);
    wifi_promiscuous_enable(0);
    currentChannel = channel;
    
  }
}

// Function to control bulb relay
void setBulb(boolean state) {
  bulbState = state;
  digitalWrite(relayPin, bulbState ? LOW : HIGH); // LOW = Relay ON (common for most modules)
  
  Serial.print("BULB: ");
  Serial.print(bulbState ? "ON" : "OFF");
  Serial.print(" (Channel ");
  Serial.print(currentChannel);
  Serial.println(")");
  
  // Visual feedback with built-in LED
  digitalWrite(LED_BUILTIN, bulbState ? LOW : HIGH); // LED ON when bulb is ON
}

// Function to toggle bulb
void toggleBulb() {
  setBulb(!bulbState);
  Serial.println("BULB TOGGLED by IR");
}

// ESP-NOW receive callback
void onDataRecv(uint8_t *senderMac, uint8_t *incomingData, uint8_t len) {
  // Copy received data
  memcpy(&receivedData, incomingData, sizeof(receivedData));
  lastEspNowReceive = millis();
  
  for (int i = 0; i < 6; i++) {
    Serial.printf("%02X", senderMac[i]);
    if (i < 5) Serial.print(":");
  }
  Serial.print(" | Code: ");
  Serial.println(receivedData.value);
  
  // Process bulb commands
  if (receivedData.value == 3 || receivedData.value == 35) { // Bulb OFF
    setBulb(true);
    Serial.println("Command: Bulb OFF");
  } else if (receivedData.value == 2 || receivedData.value == 124) { // Bulb ON
    setBulb(false);
    Serial.println("Command: Bulb ON");
  } else if (receivedData.value == 99) {
    Serial.println("Test message received - ESP-NOW working!");
  } else {
    Serial.println("Unknown command - ignoring");
  }
  
  Serial.println("------------------------");
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n========================================");
  Serial.println("ESP8266 BULB Controller");
  Serial.println("ESP-NOW Dual Channel (1 & 11) + IR");
  Serial.println("Commands: 2=ON, 3=OFF, 99=Test");
  Serial.println("========================================");
  
  // Initialize pins
  pinMode(relayPin, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(IR_PIN, INPUT);
  
  // Initialize bulb to OFF state
  setBulb(false);
  
  // Print MAC address early for debugging
  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());
  
  // Configure WiFi for ESP-NOW
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  
  // Start with channel 11
  switchChannel(CHANNEL_11);
  Serial.print("Starting on WiFi Channel: ");
  Serial.println(currentChannel);
  
  // Initialize ESP-NOW
  if (esp_now_init() != 0) {
    Serial.println("❌ ESP-NOW initialization failed!");
    return;
  }
  
  // Set ESP-NOW role and register callback
  esp_now_set_self_role(ESP_NOW_ROLE_SLAVE);
  esp_now_register_recv_cb(onDataRecv);
  
  // Initialize IR receiver
  irrecv.enableIRIn();
  
  Serial.println("✅ Setup complete!");
  Serial.println("Listening on channels 1 and 11");
  Serial.println("Channel switch interval: " + String(CHANNEL_SWITCH_INTERVAL) + "ms");
  Serial.println("Relay Pin: D1 (GPIO2)");
  Serial.println("IR Pin: D2 (GPIO4)");
  Serial.println("");
  
  // Initialize data structure
  receivedData.value = -1;
  
  lastChannelSwitch = millis();
}

void loop() {
  // Channel switching logic
  if (millis() - lastChannelSwitch >= CHANNEL_SWITCH_INTERVAL) {
    // Alternate between channels 1 and 11
    int nextChannel = (currentChannel == CHANNEL_1) ? CHANNEL_11 : CHANNEL_1;
    switchChannel(nextChannel);
    lastChannelSwitch = millis();
  }
  
  // Handle IR remote signals
  if (irrecv.decode()) {
    lastIrReceive = millis();
    
    // Get IR code (compatible with different IRremote library versions)
    String ir_code;
    #ifdef DECODE_NEC
      ir_code = String(irrecv.decodedIRData.decodedRawData, HEX);
    #else
      ir_code = String(irrecv.results.value, HEX);
    #endif
    
    Serial.print("IR Code: ");
    Serial.println(ir_code);
    
    // Handle IR codes for bulb toggle
    if (ir_code == "f807ff00" || ir_code == "ba45ff00") {
      if (irPre == true) {
        toggleBulb();
        irPre = false;
      }
    } else {
      irPre = true;
    }
    
    irrecv.resume(); // Prepare for next IR signal
  }
  
  delay(5); // Small delay for stability
}
