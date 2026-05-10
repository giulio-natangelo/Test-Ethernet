#include <Arduino.h>
#include <SPI.h>
#include <Ethernet_Generic.h>

// -------------------------------------------------------
// Pin SPI — adatta in base al tuo cablaggio
// -------------------------------------------------------
#define ETH_MOSI  11
#define ETH_MISO  13
#define ETH_SCK   12
#define ETH_CS    10
#define ETH_RST   9

// MAC address univoco nella rete locale
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };

// -------------------------------------------------------
void setup() {
  Serial.begin(115200);
  // Attendi che la porta USB CDC sia pronta (ESP32-S3)
  while (!Serial) { delay(10); }

  delay(2000);

  Serial.println("\n=== Test W5500 Ethernet ===");

  // Porta CS HIGH prima di tutto, evita glitch sul bus SPI
  pinMode(ETH_CS, OUTPUT);
  digitalWrite(ETH_CS, HIGH);
  delay(100);

  // Reset hardware
  if (ETH_RST >= 0) {
    pinMode(ETH_RST, OUTPUT);
    digitalWrite(ETH_RST, LOW);  delay(20);
    digitalWrite(ETH_RST, HIGH); delay(200);
  }

  // Inizializza bus SPI con i pin definiti sopra
  SPI.begin(ETH_SCK, ETH_MISO, ETH_MOSI, ETH_CS);
  delay(200);

  // --- Test SPI grezzo: leggi il registro versione del W5500 ---
  // Il W5500 deve rispondere 0x04. Qualsiasi altro valore = SPI rotto.
  Serial.println("Test SPI diretto sul registro versione W5500...");
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(ETH_CS, LOW);
  SPI.transfer(0x00);  // indirizzo alto
  SPI.transfer(0x39);  // indirizzo basso (VERSIONR = 0x0039)
  SPI.transfer(0x00);  // control byte: read, common register block
  uint8_t chipVersion = SPI.transfer(0x00);  // byte letto
  digitalWrite(ETH_CS, HIGH);
  SPI.endTransaction();

  Serial.print("  Risposta raw: 0x");
  Serial.print(chipVersion, HEX);
  if (chipVersion == 0x04) {
    Serial.println("  -> OK! W5500 risponde correttamente.");
  } else if (chipVersion == 0xFF) {
    Serial.println("  -> MISO bloccato HIGH: MISO non connesso o pin sbagliato.");
  } else if (chipVersion == 0x00) {
    Serial.println("  -> MISO bloccato LOW: possibile corto o pin sbagliato.");
  } else {
    Serial.println("  -> Valore inatteso: SPI parzialmente funzionante.");
  }
  // -----------------------------------------------------------

  // Comunica alla libreria quale pin usare come CS
  Ethernet.init(ETH_CS);

  // Verifica presenza hardware — riprova fino a 10 volte
  Serial.print("Ricerca W5500 via libreria");
  EthernetHardwareStatus hwStatus = EthernetNoHardware;
  for (int i = 0; i < 10; i++) {
    hwStatus = Ethernet.hardwareStatus();
    if (hwStatus != EthernetNoHardware) break;
    Serial.print(".");
    delay(500);
  }
  Serial.println();

  if (hwStatus == EthernetNoHardware) {
    Serial.println("ERRORE: modulo W5500 non trovato!");
    Serial.println("  -> Verifica il cablaggio SPI");
    Serial.println("  -> Verifica i numeri GPIO in cima al file");
    Serial.println("  -> Verifica alimentazione 3.3V sul modulo");
    while (true) { delay(1000); }
  }
  Serial.println("W5500 trovato!");

  // Verifica link fisico
  if (Ethernet.linkStatus() == LinkOFF) {
    Serial.println("AVVISO: cavo Ethernet non collegato.");
    Serial.println("  Collega il cavo e riavvia.");
    while (Ethernet.linkStatus() == LinkOFF) { delay(500); }
    Serial.println("  Link rilevato, continuo...");
  }

  // Richiesta IP via DHCP
  Serial.println("Richiesta IP via DHCP...");
  if (Ethernet.begin(mac) == 0) {
    Serial.println("ERRORE: DHCP fallito! Nessun indirizzo assegnato.");
    while (true) { delay(1000); }
  }

  // Stampa le informazioni di rete ottenute
  Serial.println("----------------------------------------");
  Serial.print  ("IP address : "); Serial.println(Ethernet.localIP());
  Serial.print  ("Subnet mask: "); Serial.println(Ethernet.subnetMask());
  Serial.print  ("Gateway    : "); Serial.println(Ethernet.gatewayIP());
  Serial.print  ("DNS server : "); Serial.println(Ethernet.dnsServerIP());
  Serial.println("----------------------------------------");
}

// -------------------------------------------------------
void loop() {
  // Rinnova il lease DHCP automaticamente
  Ethernet.maintain();
}