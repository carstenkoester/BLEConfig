// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#include <BLEConfig.h>
#include <Arduino.h>

#include "esp_mac.h"

Preferences BLEConfig::preferences;

#define BLE_NUM_HANDLES    30  // Ref. https://github.com/espressif/arduino-esp32/issues/8060

BLEConfig::BLEConfig()
{
  _active = false;
}

void BLEConfig::addItem(BLEConfigItem& item)
{
  item.addToService(_pService);
}

bool BLEConfig::begin(const char* appName, bool uniqueName)
{
  unsigned char mac[6];

  _appName = appName;
  _uniqueName = uniqueName;

  preferences.begin("BLEConfig", false);

  // Get our own MAC address and construct unique name
  esp_read_mac((uint8_t*) &mac, ESP_MAC_BT);
  _appNameWithMac = bleconfig_unique_name(_appName, mac);

  // Initialize
  BLEDevice::init(_uniqueName ? _appNameWithMac.c_str() : _appName);
  _pServer = BLEDevice::createServer();
  _pServer->setCallbacks(new ServerCallbacks(this));
  _pService = _pServer->createService(BLEUUID(SERVICE_UUID), BLE_NUM_HANDLES);

  _active = true;
  return true;
}

void BLEConfig::loop() {
  // Currently does... nothing.
}

void BLEConfig::end()
{
  preferences.end();
  BLEDevice::deinit();
  _active = false;
}

void BLEConfig::advertise()
{
  _pService->start();

  _pAdvertising = BLEDevice::getAdvertising();
  _pAdvertising->addServiceUUID(SERVICE_UUID);
  _pAdvertising->setScanResponse(true);
  // Below is copied from https://github.com/espressif/arduino-esp32/blob/master/libraries/BLE/examples/Server/Server.ino
  _pAdvertising->setMinPreferred(0x06);
  _pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();
}


BLEConfig::ServerCallbacks::ServerCallbacks(BLEConfig* pBLEConfig)
{
  _pBLEConfig = pBLEConfig;
}

void BLEConfig::ServerCallbacks::onConnect(BLEServer *pServer)
{
  _pBLEConfig->_connected = true;
  _pBLEConfig->_connectionCount++;
  BLEDevice::startAdvertising();
};

void BLEConfig::ServerCallbacks::onDisconnect(BLEServer *pServer) {
  _pBLEConfig->_connected = false;
  pServer->startAdvertising();  // restart advertising
};