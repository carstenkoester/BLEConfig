// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#include "BLEConfigItem.h"
#include "BLEConfig.h"

unsigned int BLEConfigItem::itemCount = 0;

BLEConfigItem::BLEConfigItem(const char* name, unsigned int size)
{
  // Store name and UUID
  _name = name;
  _key = bleconfig_nvs_key(name);
  _size = size;
  sprintf(_uuid, BLEConfig::UUID_TEMPLATE, ++itemCount);
}

void BLEConfigItem::CharacteristicCallbacks::onWrite(BLECharacteristic *pCharacteristic)
{
  _pConfigItem->writeHandler(pCharacteristic->getValue());
}

BLEConfigItem::CharacteristicCallbacks::CharacteristicCallbacks(BLEConfigItem* pConfigItem)
{
  _pConfigItem = pConfigItem;
}


void BLEConfigItem::addToService(BLEService* pService)
{
  _pCharacteristic = pService->createCharacteristic(_uuid, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  _pCharacteristic->setCallbacks(new CharacteristicCallbacks(this));

  _pBLE2901 = new BLE2901;
  _pBLE2901->setDescription(_name);
  _pCharacteristic->addDescriptor(_pBLE2901);

  Serial.printf("Added BLE configuration item: UUID %s, Name %s\n", _uuid, _name);
  if (_key != _name) {
    Serial.printf("  (name is longer than %d characters; stored under key \"%s\")\n", BLECONFIG_NVS_KEY_MAX, _key.c_str());
  }

  // Load from preferences and set initial value
  load();
}

/*
 * UInt
 */
BLEUIntConfigItem::BLEUIntConfigItem(const char* name, unsigned int defaultValue, unsigned int minValue, unsigned int maxValue) : BLEConfigItem(name, sizeof(unsigned int))
{
  _defaultValue = defaultValue;
  _value = defaultValue;
  _minValue = minValue;
  _maxValue = maxValue;
}

void BLEUIntConfigItem::_publish()
{
  _pCharacteristic->setValue((uint8_t *)&_value, sizeof(_value));
}

void BLEUIntConfigItem::writeHandler(String value)
{
  uint32_t newValue;

  // Rejected writes keep the old value; _publish() puts it back into the characteristic,
  // so a client reading after its write sees what the item really holds.
  if (!bleconfig_decode_uint((const uint8_t *)value.c_str(), value.length(), &newValue)) {
    Serial.printf("Configuration item \"%s\": ignored write of %u bytes (expected 1 to 4)\n", _name, value.length());
    _publish();
    return;
  }
  if (!bleconfig_in_range(newValue, _minValue, _maxValue)) {
    Serial.printf("Configuration item \"%s\": ignored %u, outside %u..%u\n", _name, newValue, _minValue, _maxValue);
    _publish();
    return;
  }

  _value = newValue;
  BLEConfig::preferences.putUInt(_key.c_str(), _value);
  _publish();
  Serial.printf("Configuration item \"%s\" set to %u\n", _name, _value);
}

void BLEUIntConfigItem::load()
{
  _value = BLEConfig::preferences.getUInt(_key.c_str(), _defaultValue);
  if (!bleconfig_in_range(_value, _minValue, _maxValue)) {
    Serial.printf("Configuration item \"%s\": stored value %u outside %u..%u, using default %u\n", _name, _value, _minValue, _maxValue, _defaultValue);
    _value = _defaultValue;
  }
  BLEConfig::preferences.putUInt(_key.c_str(), _value);

  _pBLE2904 = new BLE2904;
  _pBLE2904->setFormat(BLE2904::FORMAT_UINT32);
  _pCharacteristic->addDescriptor(_pBLE2904);

  _publish();
}


/*
 * String
 */
BLEStringConfigItem::BLEStringConfigItem(const char* name, std::string defaultValue, unsigned int max_length) : BLEConfigItem(name, max_length + 1)
{
  _defaultValue = defaultValue;
  _value = defaultValue;
  _max_length = max_length;
}

void BLEStringConfigItem::writeHandler(String value)
{
  _value = value.c_str();
  BLEConfig::preferences.putString(_key.c_str(), _value.c_str());
  Serial.printf("Configuration item \"%s\" set to \"%s\" (len %d/%d)\n", _name, _value.c_str(), _value.length(), _size);
}

void BLEStringConfigItem::load()
{
  char value[512];
  size_t read;

  read = BLEConfig::preferences.getString(_key.c_str(), (char *) &value, (size_t) sizeof(value));
  if (read != 0) {
    _value = std::string(value, min(read, _max_length-1));
  } else {
    _value = _defaultValue;
  }

  _pBLE2904 = new BLE2904;
  _pBLE2904->setFormat(BLE2904::FORMAT_UTF8);
  _pCharacteristic->addDescriptor(_pBLE2904);

  _pCharacteristic->setValue(_value.c_str());
}