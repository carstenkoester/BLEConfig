// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#ifndef BLEConfig_h
#define BLEConfig_h

#include <Preferences.h>
#include <functional>
#include <string>

#include <NimBLEDevice.h>

#include "BLEConfigItem.h"
#include "BLEConfigName.h"
#include "BLEConfigUUID.h"

class BLEConfig
{
  class ServerCallbacks : public NimBLEServerCallbacks {
    public:
      ServerCallbacks(BLEConfig *pBLEConfig);
      void onConnect(NimBLEServer *pServer, NimBLEConnInfo& connInfo) override;
      void onDisconnect(NimBLEServer *pServer, NimBLEConnInfo& connInfo, int reason) override;
    protected:
      BLEConfig* _pBLEConfig;
  };

  public:
    static constexpr const char* SERVICE_UUID = BLECONFIG_SERVICE_UUID;   // default

    BLEConfig();

    // Returns false, and the item keeps its default value, if there already is an item of this name.
    bool addItem(BLEConfigItem& item);

    // appName: the device name; with uniqueName, part of the MAC address is appended. serviceUUID:
    // clients look for devices by it. An application can use one of its own, to be told apart from
    // other applications that use BLEConfig.
    bool begin(const char* appName, bool uniqueName=true, const char* serviceUUID=SERVICE_UUID);

    // Configuration window: end() BLE `seconds` after begin(), but not while a client is
    // connected (then when the last one disconnects). onClose, if given, runs right after the
    // window closes. 0 (the default) keeps BLE on until the application calls end(). Needs
    // loop() to be called. Can be called before or after begin().
    void setTimeout(unsigned int seconds, std::function<void()> onClose = nullptr);

    void loop();
    void advertise();
    // Advertising interval in ms (BLE allows 20 to 10240). Default 500-1000 ms: little airtime,
    // which matters when the radio is shared with WiFi; clients may need up to a second or so to
    // discover the device. (20, 40) is the quickest to discover. Takes effect at the next
    // advertise(), or at once while advertising.
    bool setAdvertisingInterval(unsigned int minMs, unsigned int maxMs);
    void end();

    inline const bool connected() const { return(_connected); };
    inline const bool active() const { return(_active); };
    inline const unsigned long getConnectionCount() const { return(_connectionCount); };
    inline const std::string getName() const { return(_uniqueName ? _appNameWithMac : std::string(_appName)); };

    static Preferences preferences;

  private:
    NimBLEServer* _pServer = nullptr;
    NimBLEService* _pService = nullptr;
    NimBLEAdvertising* _pAdvertising = nullptr;
    unsigned int _advMinMs = 500;
    unsigned int _advMaxMs = 1000;
    bool _advertising = false;

    std::string _serviceUUID;
    const char* _appName;
    bool _uniqueName;
    std::string _appNameWithMac;

    unsigned int _timeoutSeconds = 0;
    std::function<void()> _onClose;
    unsigned long _beginMillis = 0;

    bool _active = false;
    bool _connected = false;
    unsigned long _connectionCount = 0;
};

#endif