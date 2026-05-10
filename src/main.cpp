#include <Arduino.h>
#include <SPI.h>
#include <Ethernet_Generic.h>
#include <PubSubClient.h>

// ── Pin SPI ───────────────────────────────────────────────
#define ETH_MOSI  11
#define ETH_MISO  13
#define ETH_SCK   12
#define ETH_CS    10
#define ETH_RST    9

// ── Rete ──────────────────────────────────────────────────
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };

// ── MQTT ──────────────────────────────────────────────────
const char*    MQTT_BROKER   = "192.168.50.36";
const uint16_t MQTT_PORT     = 1883;
const char*    MQTT_CLIENT_ID = "esp32s3-w5500";
const char*    MQTT_TOPIC_PUB = "topic1";
const char*    MQTT_TOPIC_SUB = "topic2";
const uint32_t PUBLISH_INTERVAL_MS = 1000;

// ── Oggetti globali ───────────────────────────────────────
EthernetClient  ethClient;
PubSubClient    mqttClient(ethClient);

// ─────────────────────────────────────────────────────────

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  Serial.print("Ricevuto su "); Serial.print(topic); Serial.print(": ");
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
}

// ─────────────────────────────────────────────────────────

void initEthernet() {
  pinMode(ETH_CS, OUTPUT);
  digitalWrite(ETH_CS, HIGH);
  pinMode(ETH_RST, OUTPUT);
  digitalWrite(ETH_RST, LOW);  delay(20);
  digitalWrite(ETH_RST, HIGH); delay(200);

  // Nota: SPI.begin() va chiamato dopo Ethernet.init() perché
  // la libreria lo reinizializza internamente con i pin di default
  Ethernet.init(ETH_CS);
  SPI.begin(ETH_SCK, ETH_MISO, ETH_MOSI, ETH_CS);

  Serial.println("Richiesta IP via DHCP...");
  if (Ethernet.begin(mac, 10000) == 0) {
    if (Ethernet.linkStatus() == LinkOFF)
      Serial.println("ERRORE: cavo Ethernet non collegato.");
    else
      Serial.println("ERRORE: DHCP fallito.");
    while (true) { delay(1000); }
  }

  Serial.print("IP address : "); Serial.println(Ethernet.localIP());
  Serial.print("Subnet mask: "); Serial.println(Ethernet.subnetMask());
  Serial.print("Gateway    : "); Serial.println(Ethernet.gatewayIP());
}

void connectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Connessione MQTT a ");
    Serial.print(MQTT_BROKER); Serial.print("...");

    if (mqttClient.connect(MQTT_CLIENT_ID)) {
      Serial.println(" OK");
      mqttClient.subscribe(MQTT_TOPIC_SUB);
      Serial.print("Iscritto a "); Serial.println(MQTT_TOPIC_SUB);
    } else {
      Serial.print(" ERRORE (rc=");
      Serial.print(mqttClient.state());
      Serial.println("). Riprovo tra 3s...");
      delay(3000);
    }
  }
}

void publishRandom() {
  int value = random(0, 10000);
  char buf[8];
  itoa(value, buf, 10);
  mqttClient.publish(MQTT_TOPIC_PUB, buf);
  Serial.print("Pubblicato su "); Serial.print(MQTT_TOPIC_PUB);
  Serial.print(": "); Serial.println(buf);
}

// ─────────────────────────────────────────────────────────

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  initEthernet();

  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(onMqttMessage);
  connectMQTT();
}

void loop() {
  Ethernet.maintain();

  if (!mqttClient.connected()) {
    connectMQTT();
  }
  mqttClient.loop();

  static uint32_t lastPublish = 0;
  if (millis() - lastPublish >= PUBLISH_INTERVAL_MS) {
    lastPublish = millis();
    publishRandom();
  }
}
