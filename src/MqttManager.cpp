#include "MqttManager.h"
// Niente Ethernet_Generic.h qui: usiamo solo Client (base class)

MqttManager::MqttManager(Client& client,
                          const char* broker, uint16_t port,
                          const char* clientId)
    : _client(client), _broker(broker), _port(port), _clientId(clientId),
      _userCallback(nullptr), _subscriptionCount(0),
      _lastAttemptMs(0), connected(false) {}

// ── Configurazione ────────────────────────────────────────────────────────

void MqttManager::setMessageCallback(MessageCallback cb) {
    _userCallback = cb;
    _client.setCallback(cb);
}

void MqttManager::subscribe(const char* topic) {
    if (_subscriptionCount >= MAX_SUBSCRIPTIONS) return;
    _subscriptions[_subscriptionCount++] = topic;
    if (connected) {
        _client.subscribe(topic);
    }
}

void MqttManager::_resubscribeAll() {
    for (uint8_t i = 0; i < _subscriptionCount; i++) {
        _client.subscribe(_subscriptions[i]);
        Serial.print("[MQTT] Iscritto a: ");
        Serial.println(_subscriptions[i]);
    }
}

// ── API pubblica ──────────────────────────────────────────────────────────

void MqttManager::begin() {
    _client.setServer(_broker, _port);
    if (_userCallback) {
        _client.setCallback(_userCallback);
    }
    connected = false;
    _lastAttemptMs = 0;
}

void MqttManager::update(bool ethernetConnected) {
    if (!ethernetConnected) {
        if (connected) {
            connected = false;
            _lastAttemptMs = 0;
        }
        return;
    }

    if (_client.connected()) {
        connected = true;
        _client.loop();
        return;
    }

    connected = false;

    if (_lastAttemptMs != 0 && millis() - _lastAttemptMs < RETRY_MS) return;

    _lastAttemptMs = millis();
    Serial.print("[MQTT] Connessione a "); Serial.print(_broker); Serial.print("...");

    if (_client.connect(_clientId)) {
        Serial.println(" OK");
        connected = true;
        _resubscribeAll();
    } else {
        Serial.print(" ERRORE (rc=");
        Serial.print(_client.state());
        Serial.println("). Riprovo...");
    }
}

bool MqttManager::publish(const char* topic, const char* payload) {
    if (!connected) return false;
    return _client.publish(topic, payload);
}
