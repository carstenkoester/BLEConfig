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

void BLEConfigItem::CharacteristicCallbacks::onWrite(NimBLECharacteristic *pCharacteristic, NimBLEConnInfo& connInfo)
{
  NimBLEAttValue value = pCharacteristic->getValue();
  _pConfigItem->writeHandler(value.data(), value.length());
}

BLEConfigItem::CharacteristicCallbacks::CharacteristicCallbacks(BLEConfigItem* pConfigItem)
{
  _pConfigItem = pConfigItem;
}


void BLEConfigItem::addToService(NimBLEService* pService)
{
  _pCharacteristic = pService->createCharacteristic(_uuid,
      _writeOnly ? NIMBLE_PROPERTY::WRITE : (NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE));
  _pCharacteristic->setCallbacks(new CharacteristicCallbacks(this));

  _pBLE2901 = _pCharacteristic->createDescriptor("2901", NIMBLE_PROPERTY::READ, strlen(_name));
  _pBLE2901->setValue(_name);

  Serial.printf("Added BLE configuration item: UUID %s, Name %s%s\n", _uuid, _name, _writeOnly ? " (write-only)" : "");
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
  if (_writeOnly) {
    return;   // the value is not kept in the characteristic
  }
  _pCharacteristic->setValue((uint8_t *)&_value, sizeof(_value));
}

void BLEUIntConfigItem::writeHandler(const uint8_t* data, size_t length)
{
  uint32_t newValue;

  // Rejected writes keep the old value; _publish() puts it back into the characteristic,
  // so a client reading after its write sees what the item really holds.
  if (!bleconfig_decode_uint(data, length, &newValue)) {
    Serial.printf("Configuration item \"%s\": ignored write of %u bytes (expected 1 to 4)\n", _name, (unsigned int)length);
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

  _pBLE2904 = _pCharacteristic->create2904();
  _pBLE2904->setFormat(NimBLE2904::FORMAT_UINT32);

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

void BLEStringConfigItem::writeHandler(const uint8_t* data, size_t length)
{
  // Up to the first NUL, like a C string. Too long a value is rejected (the item keeps its
  // value, and the characteristic shows it again), like an out-of-range number.
  size_t len = bleconfig_string_length((const char *)data, length);
  if (!bleconfig_string_fits(len, _max_length)) {
    Serial.printf("Configuration item \"%s\": ignored write of %u characters (at most %u)\n", _name, (unsigned int)len, _max_length);
    _publish();
    return;
  }
  _value = std::string((const char *)data, len);
  BLEConfig::preferences.putString(_key.c_str(), _value.c_str());
  _publish();
  if (_writeOnly) {
    Serial.printf("Configuration item \"%s\" set (len %u/%u)\n", _name, (unsigned int)_value.length(), _max_length);
  } else {
    Serial.printf("Configuration item \"%s\" set to \"%s\" (len %u/%u)\n", _name, _value.c_str(), (unsigned int)_value.length(), _max_length);
  }
}

void BLEStringConfigItem::load()
{
  char value[512];
  size_t read;

  // getString() returns the length including the terminating NUL, or 0 if there is no value
  read = BLEConfig::preferences.getString(_key.c_str(), (char *) &value, (size_t) sizeof(value));
  size_t len = bleconfig_string_length(value, read);
  if (read != 0 && bleconfig_string_fits(len, _max_length)) {
    _value = std::string(value, len);
  } else {
    if (read != 0) {
      Serial.printf("Configuration item \"%s\": stored value longer than %u characters, using default\n", _name, _max_length);
    }
    _value = _defaultValue;
  }

  _pBLE2904 = _pCharacteristic->create2904();
  _pBLE2904->setFormat(NimBLE2904::FORMAT_UTF8);

  _publish();
}

void BLEStringConfigItem::_publish()
{
  if (_writeOnly) {
    return;   // the value is not kept in the characteristic
  }
  _pCharacteristic->setValue(_value.c_str());
}
