#include "EthernetManager.h"
#include <SPI.h>
#include <Ethernet_Generic.h>  // incluso UNA SOLA VOLTA in tutto il progetto

// EthernetClient vive qui come static: è l'unica istanza, accessibile
// tramite EthernetManager::client(). Non va in main.cpp o altrove.
static EthernetClient _ethClientInstance;

// ── Costruttore ───────────────────────────────────────────────────────────

EthernetManager::EthernetManager(byte* mac,
                                  uint8_t cs, uint8_t rst,
                                  uint8_t sck, uint8_t miso, uint8_t mosi)
    : _mac(mac), _cs(cs), _rst(rst), _sck(sck), _miso(miso), _mosi(mosi),
      _state(S_LINK_DOWN), _lastAttemptMs(0), connected(false) {}

// ── Hardware ──────────────────────────────────────────────────────────────

void EthernetManager::_initHardware() {
    pinMode(_cs, OUTPUT);
    digitalWrite(_cs, HIGH);

    pinMode(_rst, OUTPUT);
    digitalWrite(_rst, LOW);  delay(20);
    digitalWrite(_rst, HIGH); delay(200);

    // Nota: SPI.begin() va chiamato dopo Ethernet.init() perché
    // Ethernet_Generic reinizializza il bus con i pin di default.
    Ethernet.init(_cs);
    SPI.begin(_sck, _miso, _mosi, _cs);
}

bool EthernetManager::_acquireIP() {
    Serial.println("[ETH] Richiesta IP via DHCP...");
    return Ethernet.begin(_mac, DHCP_TIMEOUT_MS) != 0;
}

void EthernetManager::_enterConnecting() {
    _state = S_CONNECTING;
    _lastAttemptMs = 0;  // forza tentativo immediato
}

// ── API pubblica ──────────────────────────────────────────────────────────

Client& EthernetManager::client() {
    return _ethClientInstance;
}

void EthernetManager::begin() {
    _initHardware();
    connected = false;
    _state = S_LINK_DOWN;
    _lastAttemptMs = millis();
    Serial.println("[ETH] Hardware inizializzato.");
}

void EthernetManager::update() {
    switch (_state) {

        case S_LINK_DOWN:
            if (millis() - _lastAttemptMs >= LINK_POLL_MS) {
                _lastAttemptMs = millis();
                if (Ethernet.linkStatus() == LinkON) {
                    Serial.println("[ETH] Link rilevato.");
                    _enterConnecting();
                }
            }
            break;

        case S_CONNECTING:
            if (Ethernet.linkStatus() == LinkOFF) {
                Serial.println("[ETH] Link perso durante connessione.");
                _state = S_LINK_DOWN;
                _lastAttemptMs = millis();
                break;
            }
            if (_lastAttemptMs == 0 || millis() - _lastAttemptMs >= RETRY_MS) {
                _lastAttemptMs = millis();
                if (_acquireIP()) {
                    Serial.print("[ETH] IP: "); Serial.println(Ethernet.localIP());
                    Serial.print("[ETH] GW: "); Serial.println(Ethernet.gatewayIP());
                    connected = true;
                    _state = S_CONNECTED;
                } else {
                    Serial.println("[ETH] DHCP fallito, riprovo...");
                }
            }
            break;

        case S_CONNECTED:
            if (Ethernet.linkStatus() == LinkOFF) {
                Serial.println("[ETH] Link perso.");
                connected = false;
                _state = S_LINK_DOWN;
                _lastAttemptMs = millis();
                break;
            }
            switch (Ethernet.maintain()) {
                case DHCP_CHECK_RENEW_FAIL:
                case DHCP_CHECK_REBIND_FAIL:
                    Serial.println("[ETH] DHCP renewal fallito.");
                    connected = false;
                    _enterConnecting();
                    break;
                case DHCP_CHECK_RENEW_OK:
                    Serial.print("[ETH] IP rinnovato: ");
                    Serial.println(Ethernet.localIP());
                    break;
                case DHCP_CHECK_REBIND_OK:
                    Serial.print("[ETH] IP riassegnato: ");
                    Serial.println(Ethernet.localIP());
                    break;
                default:
                    break;
            }
            break;
    }
}
