#pragma once
#include <Arduino.h>
#include <Client.h>      // classe base Arduino, non richiede Ethernet_Generic.h
#include <PubSubClient.h>

class MqttManager {
public:
    using MessageCallback = void (*)(char* topic, uint8_t* payload, unsigned int length);

    // Accetta Client& (base class) — compatibile con EthernetClient senza includerlo
    MqttManager(Client& client,
                const char* broker, uint16_t port,
                const char* clientId);

    void setMessageCallback(MessageCallback cb);
    void subscribe(const char* topic);  // registra un topic; ri-sottoscritto ad ogni riconnessione

    void begin();                        // chiama una volta in setup()
    void update(bool ethernetConnected); // chiama ogni ciclo in loop()

    bool publish(const char* topic, const char* payload);

    bool connected;

private:
    PubSubClient    _client;
    const char*     _broker;
    uint16_t        _port;
    const char*     _clientId;
    MessageCallback _userCallback;

    static constexpr uint8_t  MAX_SUBSCRIPTIONS = 8;
    const char* _subscriptions[MAX_SUBSCRIPTIONS];
    uint8_t     _subscriptionCount;

    uint32_t _lastAttemptMs;
    static constexpr uint32_t RETRY_MS = 3000;

    void _resubscribeAll();
};
