// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#ifndef BLEConfigItem_h
#define BLEConfigItem_h

#include <limits.h>
#include <string>

#include <NimBLEDevice.h>

#include "BLEConfigKey.h"
#include "BLEConfigValue.h"

// Every type of item has setValue(), with which the application changes the value itself. Like a write by
// a client, it stores the new value, and clients see it from then on. It returns false and changes
// nothing if the value is not valid for the item, or if Bluetooth configuration is not running: use it
// after BLEConfig::addItem() and before BLEConfig::end().
class BLEConfigItem
{
  public:
    BLEConfigItem(const char* name, unsigned int size);
    void addToService(NimBLEService* pService);

    inline const NimBLECharacteristic* getCharacteristic() const { return _pCharacteristic; };
    inline const char* getName() const { return _name; };
    inline const char* getKey() const { return _key.c_str(); };  // Preferences (NVS) key
    inline const char* getUUID() const { return _uuid.c_str(); };  // characteristic UUID, from the name

    // A write-only item can be set but not read back over BLE (e.g. a passphrase): its
    // characteristic has no read property. Call before BLEConfig::addItem().
    inline void setWriteOnly(bool writeOnly = true) { _writeOnly = writeOnly; };
    inline bool writeOnly() const { return _writeOnly; };

  protected:
    NimBLECharacteristic* _pCharacteristic = nullptr;
    NimBLEDescriptor* _pBLE2901;  // User Description

    const char* _name;
    std::string _key;
    unsigned int _size;
    bool _writeOnly = false;

    virtual void writeHandler(const uint8_t* data, size_t length) = 0;
    virtual void load() = 0;
    bool _canSet() const;   // for setValue(): between addItem() and end()

    std::string _uuid;

    class CharacteristicCallbacks : public NimBLECharacteristicCallbacks {
      public:
        CharacteristicCallbacks(BLEConfigItem* pConfigItem);
        void onWrite(NimBLECharacteristic *pCharacteristic, NimBLEConnInfo& connInfo) override;

      protected:
        BLEConfigItem* _pConfigItem;
    };

  friend class BLEConfig;
};

/*
 * Unsigned Integer
 */
class BLEUIntConfigItem : public BLEConfigItem
{
  public:
    // Writes outside [minValue, maxValue] are rejected (the item keeps its value), and a
    // stored value outside the range is replaced by defaultValue on load.
    BLEUIntConfigItem(const char* name, unsigned int defaultValue,
                      unsigned int minValue = 0, unsigned int maxValue = UINT_MAX);
    inline const unsigned int value() const { return(_value); };
    bool setValue(unsigned int newValue);
    inline const unsigned int minValue() const { return(_minValue); };
    inline const unsigned int maxValue() const { return(_maxValue); };

  private:
    unsigned int _value;
    unsigned int _defaultValue;
    unsigned int _minValue;
    unsigned int _maxValue;

    void _publish();  // Show the current value to BLE clients

  protected:
    void writeHandler(const uint8_t* data, size_t length);
    void load();

    NimBLE2904* _pBLE2904;
};

/*
 * Signed integer
 */
class BLEIntConfigItem : public BLEConfigItem
{
  public:
    // Writes outside [minValue, maxValue] are rejected (the item keeps its value), and a
    // stored value outside the range is replaced by defaultValue on load.
    BLEIntConfigItem(const char* name, int defaultValue,
                     int minValue = INT_MIN, int maxValue = INT_MAX);
    inline const int value() const { return(_value); };
    bool setValue(int newValue);
    inline const int minValue() const { return(_minValue); };
    inline const int maxValue() const { return(_maxValue); };

  private:
    int _value;
    int _defaultValue;
    int _minValue;
    int _maxValue;

    void _publish();  // Show the current value to BLE clients

  protected:
    void writeHandler(const uint8_t* data, size_t length);
    void load();

    NimBLE2904* _pBLE2904;
};

/*
 * Boolean
 */
class BLEBoolConfigItem : public BLEConfigItem
{
  public:
    // Written and read as one byte, 0 or 1; other values are rejected.
    BLEBoolConfigItem(const char* name, bool defaultValue);
    inline const bool value() const { return(_value); };
    bool setValue(bool newValue);

  private:
    bool _value;
    bool _defaultValue;

    void _publish();  // Show the current value to BLE clients

  protected:
    void writeHandler(const uint8_t* data, size_t length);
    void load();

    NimBLE2904* _pBLE2904;
};

/*
 * String
 */
class BLEStringConfigItem : public BLEConfigItem
{
  public:
    BLEStringConfigItem(const char* name, std::string defaultValue, unsigned int max_length);
    inline const std::string value() const { return(_value); };
    bool setValue(const std::string& newValue);

  private:
    std::string _value;
    std::string _defaultValue;
    unsigned int _max_length;

    void _publish();  // Show the current value to BLE clients

  protected:
    void writeHandler(const uint8_t* data, size_t length);
    void load();

    NimBLE2904* _pBLE2904;
};
#endif