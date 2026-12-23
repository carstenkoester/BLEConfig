// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

/*
  BLEConfigUUID.h - The Bluetooth UUIDs that BLEConfig uses, in one place.
  Kept free of Arduino dependencies so it can be unit tested natively (test/).
*/
#ifndef BLEConfigUUID_h
#define BLEConfigUUID_h

// The service. An application can use one of its own: BLEConfig::begin().
#define BLECONFIG_SERVICE_UUID     "84fdef37-0000-41e6-adbd-f87ced6f2e5b"

// The characteristics, one per item: printf format for the hash of the item's name (an unsigned
// long, see bleconfig_item_uuid()).
#define BLECONFIG_ITEM_UUID_FORMAT "%08lx-0001-41e6-adbd-f87ced6f2e5b"

#define BLECONFIG_UUID_LENGTH 36  // text form, without the terminating NUL

#endif
