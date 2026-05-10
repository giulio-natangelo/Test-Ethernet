#include <Arduino.h>
#include <SPI.h>
#include <Ethernet_Generic.h>

// Pin SPI — adatta in base al tuo cablaggio
#define ETH_MOSI  11
#define ETH_MISO  13
#define ETH_SCK   12
#define ETH_CS    10
#define ETH_RST    9

// MAC address univoco nella rete locale
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }

  // Reset W5500
  pinMode(ETH_CS, OUTPUT);
  digitalWrite(ETH_CS, HIGH);
  pinMode(ETH_RST, OUTPUT);
  digitalWrite(ETH_RST, LOW);  delay(20);
  digitalWrite(ETH_RST, HIGH); delay(200);

  // Inizializza SPI ed Ethernet
  // Nota: SPI.begin() va chiamato anche dopo Ethernet.init() perché
  // la libreria lo reinizializza internamente con i pin di default
  SPI.begin(ETH_SCK, ETH_MISO, ETH_MOSI, ETH_CS);
  Ethernet.init(ETH_CS);
  SPI.begin(ETH_SCK, ETH_MISO, ETH_MOSI, ETH_CS);

  // Richiesta IP via DHCP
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
  Serial.print("DNS server : "); Serial.println(Ethernet.dnsServerIP());
}

void loop() {
  Ethernet.maintain();  // rinnova il lease DHCP
}
