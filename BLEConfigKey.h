// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

/*
  BLEConfigKey.h - Preferences (NVS) key and characteristic UUID for a BLEConfig item, from its name.
  Kept free of Arduino dependencies so it can be unit tested natively (test/).
*/
#ifndef BLEConfigKey_h
#define BLEConfigKey_h

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>

#define BLECONFIG_NVS_KEY_MAX 15  // NVS key limit (NVS_KEY_NAME_MAX_SIZE - 1)

#define BLECONFIG_UUID_LENGTH 36  // text form, without the terminating NUL

// 32-bit FNV-1a hash of a name
inline uint32_t bleconfig_name_hash(const char* name)
{
  uint32_t h = 2166136261u;
  for (const char* p = (name != nullptr) ? name : ""; *p != '\0'; p++) {
    h ^= (uint8_t)*p;
    h *= 16777619u;
  }
  return h;
}

// An item's characteristic UUID depends only on its name: the hash of the name, then a fixed part.
// The same name has the same UUID in every application and every build.
inline std::string bleconfig_item_uuid(const char* name)
{
  char uuid[BLECONFIG_UUID_LENGTH + 1];
  snprintf(uuid, sizeof(uuid), "%08lx-0001-41e6-adbd-f87ced6f2e5b", (unsigned long)bleconfig_name_hash(name));
  return std::string(uuid);
}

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
  char suffix[10];  // '~' + 8 hex digits + NUL
  snprintf(suffix, sizeof(suffix), "~%08lx", (unsigned long)bleconfig_name_hash(name));
  return std::string(name, 6) + suffix;
}

#endif
