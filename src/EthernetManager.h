#pragma once
#include <Arduino.h>
#include <Client.h>  // Classe base Arduino — non richiede Ethernet_Generic.h

class EthernetManager {
public:
    EthernetManager(byte* mac,
                    uint8_t cs, uint8_t rst,
                    uint8_t sck, uint8_t miso, uint8_t mosi);

    void begin();   // inizializza hardware, chiama una volta in setup()
    void update();  // chiama ogni ciclo in loop()

    bool connected;  // true quando link attivo e IP valido

    // Restituisce l'EthernetClient gestito internamente (come Client base),
    // da passare a MqttManager o altre librerie TCP.
    Client& client();

private:
    // Nota: Ethernet_Generic.h è incluso SOLO in EthernetManager.cpp
    // per evitare "multiple definition" del linker.

    byte*    _mac;
    uint8_t  _cs, _rst, _sck, _miso, _mosi;

    // Macchina a stati (uint8_t evita di esporre tipi di Ethernet nell'header)
    // Nota: S_LINK_DOWN non esiste — linkStatus() non è affidabile prima di begin().
    // Il chip viene rilevato solo dopo la prima chiamata a Ethernet.begin().
    uint8_t  _state;
    static constexpr uint8_t S_CONNECTING = 0;
    static constexpr uint8_t S_CONNECTED  = 1;

    uint32_t _lastAttemptMs;
    bool     _retryNow;  // true = tentativo immediato senza aspettare RETRY_MS
    static constexpr uint32_t DHCP_TIMEOUT_MS = 6000;
    static constexpr uint32_t RETRY_MS        = 5000;

    void _initHardware();
    bool _acquireIP();
};
