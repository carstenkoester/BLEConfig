// SPDX-License-Identifier: 0BSD
// Example code: use, copy and change it freely, no conditions (see examples/LICENSE).

/*
 * BLEConfig basic example: two settings, configurable over Bluetooth LE.
 *
 * Connect with a generic BLE app (nRF Connect, LightBlue, ...) to "ConfigTest-xxxxxx", read and
 * write the "UInt" and "String" characteristics, and watch the values change below. They are
 * stored in flash and survive a reboot.
 */
#include <BLEConfig.h>

BLEConfig config;
BLEUIntConfigItem configItem1("UInt", 1, 1, 100);                 // default 1, valid 1..100
BLEStringConfigItem configItem2("String", "Default Value", 20);   // at most 20 characters

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.printf("Starting...\n");

  config.begin("ConfigTest");
  config.addItem(configItem1);
  config.addItem(configItem2);
  config.advertise();
  Serial.printf("Advertising as %s\n", config.getName().c_str());
}

void loop() {
  Serial.printf("uptime %lu, uint value %u, string value \"%s\", BLE active %d, connected %d (%lu times)\n",
                millis() / 1000, configItem1.value(), configItem2.value().c_str(),
                config.active(), config.connected(), config.getConnectionCount());
  delay(1000);
}
