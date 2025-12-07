
#include <Wire.h>

#include <SparkFun_VL53L5CX_Library.h>

SparkFun_VL53L5CX myImager;
VL53L5CX_ResultsData measurementData;
#include <WiFi.h>
#include <PubSubClient.h>

// WiFi
const char *ssid = "TP-Link_102";
const char *password = "HhxxTtxs123@";

// MQTT Broker
const char *mqtt_broker = "broker.emqx.io";
const char *topic = "brubotics/interview";
const char *mqtt_username = "emqx";
const char *mqtt_password = "public";
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

int imageResolution = 0;  //Used to pretty print output
int imageWidth = 0;       //Used to pretty print output


#define I2C_SDA 21
#define I2C_SCL 22
#define RST_PIN 12
#define INT_PIN 23  

void setup() {
  Serial.begin(115200);

  Serial.println("Starting...");
  // Connecting to a WiFi network
  WiFi.begin(ssid, password);
  wl_status_t status = WiFi.status();
  while (status != WL_CONNECTED) {
    Serial.println("Connecting to WiFi..");
    delay(500);
    status = WiFi.status();
  }
  Serial.println("Connected to the Wi-Fi network");
  //connecting to a mqtt broker
  client.setServer(mqtt_broker, mqtt_port);
  // If using PubSubClient
  client.setBufferSize(1024);  // Increase buffer to 1KB, default is 256 bytes
  client.setCallback(callback);
  while (!client.connected()) {
    String client_id = "esp32-client-";
    client_id += String(WiFi.macAddress());
    Serial.printf("The client %s connects to the public MQTT broker\n", client_id.c_str());
    if (client.connect(client_id.c_str(), mqtt_username, mqtt_password)) {
      Serial.println("Public EMQX MQTT broker connected");
    } else {
      Serial.print("failed with state ");
      Serial.print(client.state());
      delay(2000);
    }
  }
  // Publish and subscribe
  client.publish(topic, "ESP32 connected");
  client.subscribe(topic);

  pinMode(INT_PIN, INPUT_PULLUP);
  pinMode(RST_PIN, OUTPUT);
  Serial.println("Resetting sensor...");
  digitalWrite(RST_PIN, HIGH); // Turn sensor OFF
  delay(100);                 // Wait
  digitalWrite(RST_PIN, LOW); // Turn sensor ON
  delay(1000);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);  //sends a big file on booth

  Serial.println("Initializing sensor board. This can take up to 10s. Please wait.");
  if (myImager.begin() == false) {
    Serial.println(F("Sensor not found - check your wiring. Freezing"));
    while (1);
  }
  Serial.println("Sensor initialised");

  //Using 4x4, min frequency is 1Hz and max is 60Hz
  //Using 8x8, min frequency is 1Hz and max is 15Hz
  myImager.setResolution(8 * 8);  //Enable all 64 pads

  imageResolution = myImager.getResolution();  //Query sensor for current resolution - either 4x4 or 8x8
  imageWidth = sqrt(imageResolution);          //Calculate printing width
  bool response = myImager.setRangingFrequency(15);
  if (response == true)
  {
    int frequency = myImager.getRangingFrequency();
    if (frequency > 0)
    {
      Serial.print("Ranging frequency set to ");
      Serial.print(frequency);
      Serial.println(" Hz.");
    }
    else
      Serial.println(F("Error recovering ranging frequency."));
  }
  else
  {
    Serial.println(F("Cannot set ranging frequency requested. Freezing..."));
    while (1) ;
  }
  myImager.startRanging();
  Serial.println("ESP32 ready to transmit data");
    client.publish(topic, "ESP32 ready to transmit data");
}

void callback(char *topic, byte *payload, unsigned int length) {
  Serial.print("Message arrived in topic: ");
  Serial.println(topic);
  Serial.print("Message:");
  for (int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
  Serial.println("-----------------------");
}

void transmit_data() {
  if (myImager.getRangingData(&measurementData)) {


    String outputString = "";

    outputString.reserve(512);

    for (int y = 0; y <= imageWidth * (imageWidth - 1); y += imageWidth) {
      for (int x = imageWidth - 1; x >= 0; x--) {
        outputString += "\t";
        outputString += String(measurementData.distance_mm[x + y]);
      }
      outputString += "\n";
    }
    outputString += "\n";


    Serial.print(outputString);
    client.publish(topic, outputString.c_str());
  }
}

void loop() {
  client.loop();
  //Poll sensor for new data
  if (digitalRead(INT_PIN) == LOW) {
    transmit_data();
  }
}