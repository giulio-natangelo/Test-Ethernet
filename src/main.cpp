#include <Arduino.h>
#include "EthernetManager.h"  // unico punto che include transitivamente Ethernet_Generic
#include "MqttManager.h"

// ── Pin SPI ───────────────────────────────────────────────
#define ETH_MOSI  11
#define ETH_MISO  13
#define ETH_SCK   12
#define ETH_CS    10
#define ETH_RST    9

// ── Rete ──────────────────────────────────────────────────
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };

// ── MQTT ──────────────────────────────────────────────────
const char*    MQTT_BROKER    = "192.168.50.36";
const uint16_t MQTT_PORT      = 1883;
const char*    MQTT_CLIENT_ID = "esp32s3-w5500";
const char*    TOPIC_PUB      = "topic1";
const char*    TOPIC_SUB      = "topic2";

const uint32_t PUBLISH_INTERVAL_MS = 1000;

// ── Istanze ───────────────────────────────────────────────
// L'EthernetClient è gestito internamente da EthernetManager.
// mqtt riceve il Client& da eth, senza mai includere Ethernet_Generic.h.
EthernetManager eth(mac, ETH_CS, ETH_RST, ETH_SCK, ETH_MISO, ETH_MOSI);
MqttManager     mqtt(eth.client(), MQTT_BROKER, MQTT_PORT, MQTT_CLIENT_ID);

// ── Callback messaggi in arrivo ───────────────────────────
void onMessage(char* topic, uint8_t* payload, unsigned int length) {
    Serial.print("[MSG] ");
    Serial.print(topic);
    Serial.print(": ");
    for (unsigned int i = 0; i < length; i++) {
        Serial.print((char)payload[i]);
    }
    Serial.println();
}

// ─────────────────────────────────────────────────────────

void setup() {
    Serial.begin(115200);
    while (!Serial) { delay(10); }

    eth.begin();

    mqtt.setMessageCallback(onMessage);
    mqtt.subscribe(TOPIC_SUB);
    mqtt.begin();
}

void loop() {
    eth.update();
    mqtt.update(eth.connected);

    static uint32_t lastPublish = 0;
    if (mqtt.connected && millis() - lastPublish >= PUBLISH_INTERVAL_MS) {
        lastPublish = millis();
        char buf[8];
        itoa(random(0, 10000), buf, 10);
        mqtt.publish(TOPIC_PUB, buf);
        Serial.print("[PUB] "); Serial.println(buf);
    }
}
