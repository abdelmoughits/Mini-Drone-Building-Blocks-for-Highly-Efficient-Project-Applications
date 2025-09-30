#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

// === nRF24 wiring ===
// CE  -> D7
// CSN -> D8
RF24 radio(7, 8);

const byte address[6] = "CTRL1";

struct ControllerData {
  uint16_t buttons;
  uint8_t lx, ly, rx, ry;   // sticks 0–255
};

ControllerData data;
ControllerData lastData;    // store last valid data
unsigned long lastPacketTime = 0;

void setup() {
  Serial.begin(115200);

  if (!radio.begin()) {
    Serial.println("nRF24L01 not responding!");
    while (1);
  }
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(108);
  radio.openReadingPipe(1, address);
  radio.startListening();

  // Start with sticks at neutral (128) and buttons at 0 (not pressed)
  lastData.lx = lastData.ly = lastData.rx = lastData.ry = 128;
  lastData.buttons = 0x0000;

  Serial.println("Receiver ready, waiting for controller data...");
}

void loop() {
  if (radio.available()) {
    radio.read(&data, sizeof(data));
    lastPacketTime = millis();

    // Check for corrupted data (all sticks = 0) → ignore
    if (data.lx == 0 && data.ly == 0 && data.rx == 0 && data.ry == 0) {
      data = lastData; // keep last known
    } else {
      lastData = data; // valid packet
    }
  }

  // Failsafe: if no packets for 500ms, reset sticks to 128 and buttons to 0
  if (millis() - lastPacketTime > 500) {
    lastData.lx = lastData.ly = lastData.rx = lastData.ry = 128;
    lastData.buttons = 0x0000;
  }

  // Print safe values
  Serial.print("Buttons: ");
  Serial.print(lastData.buttons, BIN);
  Serial.print("  | LX: "); Serial.print(lastData.lx);
  Serial.print(" LY: ");   Serial.print(lastData.ly);
  Serial.print(" RX: ");   Serial.print(lastData.rx);
  Serial.print(" RY: ");   Serial.println(lastData.ry);

  delay(50);
}
