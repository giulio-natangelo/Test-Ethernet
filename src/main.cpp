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

  // Ri-imponi i pin SPI dopo Ethernet.init() (la libreria potrebbe averli resettati)
  SPI.begin(ETH_SCK, ETH_MISO, ETH_MOSI, ETH_CS);

  // Test raw SPI dopo Ethernet.init() — verifica se la libreria ha resettato il bus
  {
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    digitalWrite(ETH_CS, LOW);
    SPI.transfer(0x00); SPI.transfer(0x39); SPI.transfer(0x00);
    uint8_t v = SPI.transfer(0x00);
    digitalWrite(ETH_CS, HIGH);
    SPI.endTransaction();
    Serial.print("SPI dopo Ethernet.init(): 0x");
    Serial.print(v, HEX);
    Serial.println(v == 0x04 ? "  -> OK" : "  -> ROTTO (la libreria ha resettato SPI!)");
  }

  // Prova Ethernet.begin() direttamente — alcune versioni di Ethernet_Generic
  // inizializzano il chip dentro begin() e non dentro hardwareStatus()
  Serial.println("Tentativo DHCP diretto...");
  SPI.begin(ETH_SCK, ETH_MISO, ETH_MOSI, ETH_CS);
  int dhcpResult = Ethernet.begin(mac, 10000);  // timeout 10 secondi

  if (dhcpResult == 0) {
    // DHCP fallito: ora distinguiamo hardware assente da assenza di server DHCP
    SPI.begin(ETH_SCK, ETH_MISO, ETH_MOSI, ETH_CS);
    EthernetHardwareStatus hwStatus = Ethernet.hardwareStatus();
    if (hwStatus == EthernetNoHardware) {
      Serial.println("ERRORE: W5500 non trovato dalla libreria.");
      Serial.println("  Potrebbe esserci un conflitto SPI con il board esp32s3usbotg.");
    } else if (Ethernet.linkStatus() == LinkOFF) {
      Serial.println("ERRORE: cavo Ethernet non collegato.");
    } else {
      Serial.println("ERRORE: DHCP fallito (nessun server DHCP raggiungibile?).");
    }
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