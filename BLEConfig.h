// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

#ifndef BLEConfig_h
#define BLEConfig_h

#include <Preferences.h>
#include <string>

#include <NimBLEDevice.h>

#include "BLEConfigItem.h"
#include "BLEConfigName.h"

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
    BLEConfig();

    void addItem(BLEConfigItem& item);

    bool begin(const char* appName, bool uniqueName=true);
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

    static constexpr const char* SERVICE_UUID =  "84fdef37-0000-41e6-adbd-f87ced6f2e5b";
    static constexpr const char* UUID_TEMPLATE = "84fdef37-%04x-41e6-adbd-f87ced6f2e5b";

  private:
    NimBLEServer* _pServer = nullptr;
    NimBLEService* _pService = nullptr;
    NimBLEAdvertising* _pAdvertising = nullptr;
    unsigned int _advMinMs = 500;
    unsigned int _advMaxMs = 1000;
    bool _advertising = false;

    const char* _appName;
    bool _uniqueName;
    std::string _appNameWithMac;

    bool _active = false;
    bool _connected = false;
    unsigned long _connectionCount = 0;
};

#endif