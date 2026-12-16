// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

/*
  BLEConfigKey.h - Preferences (NVS) key for a BLEConfig item.
  Kept free of Arduino dependencies so it can be unit tested natively (test/).
*/
#ifndef BLEConfigKey_h
#define BLEConfigKey_h

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>

#define BLECONFIG_NVS_KEY_MAX 15  // NVS key limit (NVS_KEY_NAME_MAX_SIZE - 1)

// NVS rejects keys longer than 15 characters, so an item whose name is longer could never be
// stored. Names that fit are used as the key directly (readable in NVS dumps). Longer names map
// to a stable 15-character key: the first 6 characters, '~', and 8 hex digits of a 32-bit
// FNV-1a hash of the full name.
inline std::string bleconfig_nvs_key(const char* name)
{
  if (name == nullptr) {
    name = "";
  }
  size_t len = strlen(name);
  if (len <= BLECONFIG_NVS_KEY_MAX) {
    return std::string(name, len);
  }
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < len; i++) {
    h ^= (uint8_t)name[i];
    h *= 16777619u;
  }
  char suffix[10];  // '~' + 8 hex digits + NUL
  snprintf(suffix, sizeof(suffix), "~%08lx", (unsigned long)h);
  return std::string(name, 6) + suffix;
}

#endif
