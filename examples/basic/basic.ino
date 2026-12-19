// SPDX-License-Identifier: 0BSD
// Example code: use, copy and change it freely, no conditions (see examples/LICENSE).

/*
 * BLEConfig basic example: one setting of each type, configurable over Bluetooth LE.
 *
 * Connect with a generic BLE app (nRF Connect, LightBlue, ...) to "ConfigTest-xxxxxx", read and
 * write the characteristics, and watch the values change below. They are stored in flash and
 * survive a reboot. "Secret" is write-only: it can be set, but not read back over BLE.
 */
#include <BLEConfig.h>

BLEConfig config;
BLEUIntConfigItem configItem1("UInt", 1, 1, 100);                 // default 1, valid 1..100
BLEStringConfigItem configItem2("String", "Default Value", 20);   // at most 20 characters
BLEIntConfigItem configItem3("Int", 0, -50, 50);                  // default 0, valid -50..50
BLEBoolConfigItem configItem4("Bool", false);                     // 0 or 1
BLEStringConfigItem secret("Secret", "", 20);                     // write-only (see setup())

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.printf("Starting...\n");

  config.begin("ConfigTest");
  config.addItem(configItem1);
  config.addItem(configItem2);
  config.addItem(configItem3);
  config.addItem(configItem4);
  secret.setWriteOnly();
  config.addItem(secret);
  config.advertise();
  Serial.printf("Advertising as %s\n", config.getName().c_str());
}

void loop() {
  Serial.printf("uptime %lu, uint %u, string \"%s\", int %d, bool %d, secret set %d, BLE active %d, connected %d (%lu times)\n",
                millis() / 1000, configItem1.value(), configItem2.value().c_str(),
                configItem3.value(), configItem4.value() ? 1 : 0, !secret.value().empty(),
                config.active(), config.connected(), config.getConnectionCount());
  delay(1000);
}
