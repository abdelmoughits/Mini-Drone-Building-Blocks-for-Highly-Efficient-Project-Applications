#include <PS2X_lib.h>
#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

// === PS2 wiring ===
// DATA -> D4
// CMD  -> D5
// CLK  -> D6
// ATT  -> D10
PS2X ps2x;

// === nRF24 wiring ===
// CE  -> D7
// CSN -> D8
RF24 radio(7, 8);

const byte address[6] = "CTRL1";

struct ControllerData {
  uint16_t buttons;
  int8_t lx, ly, rx, ry;
};

ControllerData data;

void setup() {
  Serial.begin(115200);

  // init PS2 controller
  int error = ps2x.config_gamepad(6, 5, 10, 4, true, true);
  if (error == 0) {
    Serial.println("PS2 controller found.");
  } else {
    Serial.print("PS2 error code: ");
    Serial.println(error);
  }

  // init radio
  if (!radio.begin()) {
    Serial.println("nRF24L01 not responding!");
    while (1);
  }
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(108);
  radio.openWritingPipe(address);
  radio.stopListening();
}

void loop() {
  ps2x.read_gamepad(false, 0);

  data.buttons = ps2x.ButtonDataByte();
  data.lx = map(ps2x.Analog(PSS_LX), 0, 255, -128, 127);
  data.ly = map(ps2x.Analog(PSS_LY), 0, 255, -128, 127);
  data.rx = map(ps2x.Analog(PSS_RX), 0, 255, -128, 127);
  data.ry = map(ps2x.Analog(PSS_RY), 0, 255, -128, 127);

  bool ok = radio.write(&data, sizeof(data));
  if (ok) {
    Serial.println("Packet sent");
  } else {
    Serial.println("Send failed");
  }

  delay(20);
}
