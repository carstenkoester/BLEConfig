// SPDX-License-Identifier: 0BSD
// Example code: use, copy and change it freely, no conditions (see examples/LICENSE).

/*
 * BLEConfig configuration window: Bluetooth is on for the first minute after power-up (and for
 * as long as a client stays connected), then switched off completely for normal operation.
 *
 * The setting here is a blink interval for the built-in LED.
 */
#include <BLEConfig.h>

#define CONFIG_WINDOW_SECONDS  60

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

BLEConfig config;
BLEUIntConfigItem blinkMs("Blink ms", 500, 50, 5000);

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);

  config.begin("Blinker");
  config.addItem(blinkMs);
  config.setTimeout(CONFIG_WINDOW_SECONDS, []() {
    Serial.printf("Configuration window closed, blinking every %u ms\n", blinkMs.value());
  });
  config.advertise();
  Serial.printf("Configurable as %s for %d s\n", config.getName().c_str(), CONFIG_WINDOW_SECONDS);
}

void loop() {
  config.loop();   // closes the window when the time is up

  digitalWrite(LED_BUILTIN, (millis() / blinkMs.value()) % 2);
  delay(10);
}
