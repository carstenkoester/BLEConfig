// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#include "BLEConfigItem.h"
#include "BLEConfig.h"

BLEConfigItem::BLEConfigItem(const char* name, unsigned int size)
{
  // Store name and UUID
  _name = name;
  _key = bleconfig_nvs_key(name);
  _size = size;
  _uuid = bleconfig_item_uuid(name);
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
  _pCharacteristic = pService->createCharacteristic(_uuid.c_str(),
      _writeOnly ? NIMBLE_PROPERTY::WRITE : (NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE));
  _pCharacteristic->setCallbacks(new CharacteristicCallbacks(this));

  _pBLE2901 = _pCharacteristic->createDescriptor("2901", NIMBLE_PROPERTY::READ, strlen(_name));
  _pBLE2901->setValue(_name);

  Serial.printf("Added BLE configuration item: UUID %s, Name %s%s\n", _uuid.c_str(), _name, _writeOnly ? " (write-only)" : "");
  if (_key != _name) {
    Serial.printf("  (name is longer than %d characters; stored under key \"%s\")\n", BLECONFIG_NVS_KEY_MAX, _key.c_str());
  }

  // Load from preferences and set initial value
  load();
}

bool BLEConfigItem::_canSet() const
{
  return _pCharacteristic != nullptr && NimBLEDevice::isInitialized();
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

  setValue(newValue);
  Serial.printf("Configuration item \"%s\" set to %u\n", _name, _value);
}

bool BLEUIntConfigItem::setValue(unsigned int newValue)
{
  if (!_canSet() || !bleconfig_in_range(newValue, _minValue, _maxValue)) {
    return false;
  }
  _value = newValue;
  BLEConfig::preferences.putUInt(_key.c_str(), _value);
  _publish();
  return true;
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
 * Signed integer
 */
BLEIntConfigItem::BLEIntConfigItem(const char* name, int defaultValue, int minValue, int maxValue) : BLEConfigItem(name, sizeof(int))
{
  _defaultValue = defaultValue;
  _value = defaultValue;
  _minValue = minValue;
  _maxValue = maxValue;
}

void BLEIntConfigItem::_publish()
{
  if (_writeOnly) {
    return;   // the value is not kept in the characteristic
  }
  int32_t v = _value;
  _pCharacteristic->setValue((uint8_t *)&v, sizeof(v));
}

void BLEIntConfigItem::writeHandler(const uint8_t* data, size_t length)
{
  int32_t newValue;

  if (!bleconfig_decode_int(data, length, &newValue)) {
    Serial.printf("Configuration item \"%s\": ignored write of %u bytes (expected 1 to 4)\n", _name, (unsigned int)length);
    _publish();
    return;
  }
  if (!bleconfig_in_range_int(newValue, _minValue, _maxValue)) {
    Serial.printf("Configuration item \"%s\": ignored %d, outside %d..%d\n", _name, (int)newValue, _minValue, _maxValue);
    _publish();
    return;
  }

  setValue(newValue);
  Serial.printf("Configuration item \"%s\" set to %d\n", _name, _value);
}

bool BLEIntConfigItem::setValue(int newValue)
{
  if (!_canSet() || !bleconfig_in_range_int(newValue, _minValue, _maxValue)) {
    return false;
  }
  _value = newValue;
  BLEConfig::preferences.putInt(_key.c_str(), _value);
  _publish();
  return true;
}

void BLEIntConfigItem::load()
{
  _value = BLEConfig::preferences.getInt(_key.c_str(), _defaultValue);
  if (!bleconfig_in_range_int(_value, _minValue, _maxValue)) {
    Serial.printf("Configuration item \"%s\": stored value %d outside %d..%d, using default %d\n", _name, _value, _minValue, _maxValue, _defaultValue);
    _value = _defaultValue;
  }
  BLEConfig::preferences.putInt(_key.c_str(), _value);

  _pBLE2904 = _pCharacteristic->create2904();
  _pBLE2904->setFormat(NimBLE2904::FORMAT_SINT32);

  _publish();
}


/*
 * Boolean
 */
BLEBoolConfigItem::BLEBoolConfigItem(const char* name, bool defaultValue) : BLEConfigItem(name, 1)
{
  _defaultValue = defaultValue;
  _value = defaultValue;
}

void BLEBoolConfigItem::_publish()
{
  if (_writeOnly) {
    return;   // the value is not kept in the characteristic
  }
  uint8_t v = _value ? 1 : 0;
  _pCharacteristic->setValue(&v, 1);
}

void BLEBoolConfigItem::writeHandler(const uint8_t* data, size_t length)
{
  bool newValue;

  if (!bleconfig_decode_bool(data, length, &newValue)) {
    Serial.printf("Configuration item \"%s\": ignored write (expected 0 or 1)\n", _name);
    _publish();
    return;
  }

  setValue(newValue);
  Serial.printf("Configuration item \"%s\" set to %d\n", _name, _value ? 1 : 0);
}

bool BLEBoolConfigItem::setValue(bool newValue)
{
  if (!_canSet()) {
    return false;
  }
  _value = newValue;
  BLEConfig::preferences.putBool(_key.c_str(), _value);
  _publish();
  return true;
}

void BLEBoolConfigItem::load()
{
  _value = BLEConfig::preferences.getBool(_key.c_str(), _defaultValue);
  BLEConfig::preferences.putBool(_key.c_str(), _value);

  _pBLE2904 = _pCharacteristic->create2904();
  _pBLE2904->setFormat(NimBLE2904::FORMAT_BOOLEAN);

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
  setValue(std::string((const char *)data, len));
  if (_writeOnly) {
    Serial.printf("Configuration item \"%s\" set (len %u/%u)\n", _name, (unsigned int)_value.length(), _max_length);
  } else {
    Serial.printf("Configuration item \"%s\" set to \"%s\" (len %u/%u)\n", _name, _value.c_str(), (unsigned int)_value.length(), _max_length);
  }
}

bool BLEStringConfigItem::setValue(const std::string& newValue)
{
  // Up to the first NUL, as it is stored
  size_t len = bleconfig_string_length(newValue.data(), newValue.length());
  if (!_canSet() || !bleconfig_string_fits(len, _max_length)) {
    return false;
  }
  _value = newValue.substr(0, len);
  BLEConfig::preferences.putString(_key.c_str(), _value.c_str());
  _publish();
  return true;
}

void BLEStringConfigItem::load()
{
  char value[512];
  size_t read;

  // getString() returns the length including the terminating NUL, or 0 if there is no value.
  // Check for the key first: getString() logs a missing key at error level (first boot).
  read = 0;
  if (BLEConfig::preferences.isKey(_key.c_str())) {
    read = BLEConfig::preferences.getString(_key.c_str(), (char *) &value, (size_t) sizeof(value));
  }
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
