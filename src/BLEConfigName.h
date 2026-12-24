// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

/*
  BLEConfigName.h - Unique BLE device name for BLEConfig.
  Kept free of Arduino dependencies so it can be unit tested natively (test/).
*/
#ifndef BLEConfigName_h
#define BLEConfigName_h

#include <stdint.h>
#include <stdio.h>
#include <string>

// "<appName>-xxyyzz", where xxyyzz are the last three bytes of the MAC address in hex.
inline std::string bleconfig_unique_name(const char* appName, const uint8_t mac[6])
{
  char suffix[8];  // '-' + 6 hex digits + NUL
  snprintf(suffix, sizeof(suffix), "-%02x%02x%02x", mac[3], mac[4], mac[5]);
  return std::string(appName ? appName : "") + suffix;
}

#endif
