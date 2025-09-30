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
  uint8_t lx, ly, rx, ry;   // now raw values 0–255
};

ControllerData data;

void setup() {
  Serial.begin(115200);

  int error = ps2x.config_gamepad(6, 5, 10, 4, true, true);
  if (error == 0) {
    Serial.println("PS2 controller found.");
  } else {
    Serial.print("PS2 error code: ");
    Serial.println(error);
  }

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

  // Pack data
  data.buttons = ps2x.ButtonDataByte();
  data.lx = ps2x.Analog(PSS_LX); // 0–255
  data.ly = ps2x.Analog(PSS_LY);
  data.rx = ps2x.Analog(PSS_RX);
  data.ry = ps2x.Analog(PSS_RY);

  // Send over radio
  bool ok = radio.write(&data, sizeof(data));

  /*// Debug print
  Serial.print("Buttons: ");
  Serial.print(data.buttons, BIN);
  Serial.print("  | LX: "); Serial.print(data.lx);
  Serial.print(" LY: ");   Serial.print(data.ly);
  Serial.print(" RX: ");   Serial.print(data.rx);
  Serial.print(" RY: ");   Serial.print(data.ry);
  if (ok) Serial.println("  -> Sent OK");
  else    Serial.println("  -> Send FAIL");
*/
  delay(100);
}
