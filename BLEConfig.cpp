// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#include <BLEConfig.h>
#include <Arduino.h>

#include "esp_mac.h"

Preferences BLEConfig::preferences;

BLEConfig::BLEConfig()
{
  _active = false;
}

bool BLEConfig::addItem(BLEConfigItem& item)
{
  // The UUID and the storage key come from the name
  if (_pService->getCharacteristic(item.getUUID()) != nullptr) {
    Serial.printf("Configuration item \"%s\" not added: there already is an item with this name\n", item.getName());
    return false;
  }
  item.addToService(_pService);
  return true;
}

bool BLEConfig::begin(const char* appName, bool uniqueName, const char* serviceUUID)
{
  unsigned char mac[6];

  _appName = appName;
  _uniqueName = uniqueName;
  _serviceUUID = serviceUUID;

  preferences.begin("BLEConfig", false);

  // Get our own MAC address and construct unique name
  esp_read_mac((uint8_t*) &mac, ESP_MAC_BT);
  _appNameWithMac = bleconfig_unique_name(_appName, mac);

  // Initialize
  NimBLEDevice::init(getName());
  _pServer = NimBLEDevice::createServer();
  _pServer->setCallbacks(new ServerCallbacks(this));
  _pService = _pServer->createService(_serviceUUID.c_str());

  _active = true;
  _beginMillis = millis();
  return true;
}

void BLEConfig::setTimeout(unsigned int seconds, std::function<void()> onClose)
{
  _timeoutSeconds = seconds;
  _onClose = onClose;
}

void BLEConfig::loop() {
  if (_active && _timeoutSeconds > 0 && !_connected &&
      millis() - _beginMillis >= _timeoutSeconds * 1000UL) {
    end();
    if (_onClose) {
      _onClose();
    }
  }
}

void BLEConfig::end()
{
  preferences.end();
  NimBLEDevice::deinit();
  _active = false;
  _advertising = false;
}

void BLEConfig::advertise()
{
  // (NimBLE starts the service together with the server when advertising starts)
  _pAdvertising = NimBLEDevice::getAdvertising();
  _pAdvertising->addServiceUUID(_serviceUUID.c_str());
  // The 128-bit service UUID fills most of the advertising packet: the name goes into the
  // scan response.
  _pAdvertising->enableScanResponse(true);
  _pAdvertising->setName(getName());
  // Preferred connection interval 7.5-22.5 ms (helps some phones connect quickly)
  _pAdvertising->setPreferredParams(0x06, 0x12);
  _pAdvertising->setMinInterval(_advMinMs * 1000 / 625);  // units of 0.625 ms
  _pAdvertising->setMaxInterval(_advMaxMs * 1000 / 625);
  _advertising = NimBLEDevice::startAdvertising();
}

bool BLEConfig::setAdvertisingInterval(unsigned int minMs, unsigned int maxMs)
{
  if (minMs < 20 || maxMs < minMs || maxMs > 10240) {
    return false;
  }
  _advMinMs = minMs;
  _advMaxMs = maxMs;
  if (_active && _advertising) {
    _pAdvertising->stop();
    _pAdvertising->setMinInterval(_advMinMs * 1000 / 625);
    _pAdvertising->setMaxInterval(_advMaxMs * 1000 / 625);
    _advertising = _pAdvertising->start();
  }
  return true;
}


BLEConfig::ServerCallbacks::ServerCallbacks(BLEConfig* pBLEConfig)
{
  _pBLEConfig = pBLEConfig;
}

void BLEConfig::ServerCallbacks::onConnect(NimBLEServer *pServer, NimBLEConnInfo& connInfo)
{
  _pBLEConfig->_connected = true;
  _pBLEConfig->_connectionCount++;
  NimBLEDevice::startAdvertising();  // keep advertising: more clients may connect
};

void BLEConfig::ServerCallbacks::onDisconnect(NimBLEServer *pServer, NimBLEConnInfo& connInfo, int reason) {
  _pBLEConfig->_connected = (pServer->getConnectedCount() > 0);
  NimBLEDevice::startAdvertising();  // restart advertising
};