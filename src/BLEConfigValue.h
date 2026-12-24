// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

/*
  BLEConfigValue.h - Decoding and checking values written to BLEConfig items.
  Kept free of Arduino dependencies so it can be unit tested natively (test/).
*/
#ifndef BLEConfigValue_h
#define BLEConfigValue_h

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Decode an unsigned integer written as 1 to 4 little-endian bytes (a client may send a
// uint8, uint16 or uint32). Bytes are read as uint8_t, so the result does not depend on
// whether char is signed on the platform. Returns false (and leaves *out alone) for an
// empty write or more than 4 bytes.
inline bool bleconfig_decode_uint(const uint8_t* data, size_t len, uint32_t* out)
{
  if (len < 1 || len > 4) {
    return false;
  }
  uint32_t v = 0;
  for (size_t i = 0; i < len; i++) {
    v |= (uint32_t)data[i] << (8 * i);
  }
  *out = v;
  return true;
}

inline bool bleconfig_in_range(uint32_t value, uint32_t minValue, uint32_t maxValue)
{
  return (value >= minValue) && (value <= maxValue);
}

// Decode a signed integer written as 1 to 4 little-endian bytes, sign-extended from the width
// written (a client may send an int8, int16 or int32: 0xFF alone is -1). Returns false (and
// leaves *out alone) for an empty write or more than 4 bytes.
inline bool bleconfig_decode_int(const uint8_t* data, size_t len, int32_t* out)
{
  uint32_t u;
  if (!bleconfig_decode_uint(data, len, &u)) {
    return false;
  }
  unsigned int bits = 8 * (unsigned int)len;
  if (bits < 32 && (u & (1u << (bits - 1)))) {
    u |= ~0u << bits;
  }
  *out = (int32_t)u;
  return true;
}

inline bool bleconfig_in_range_int(int32_t value, int32_t minValue, int32_t maxValue)
{
  return (value >= minValue) && (value <= maxValue);
}

// Decode a boolean written as 1 to 4 little-endian bytes holding 0 or 1. Returns false (and
// leaves *out alone) for an empty write, more than 4 bytes, or any other value.
inline bool bleconfig_decode_bool(const uint8_t* data, size_t len, bool* out)
{
  uint32_t u;
  if (!bleconfig_decode_uint(data, len, &u) || u > 1) {
    return false;
  }
  *out = (u == 1);
  return true;
}

// Length of a string value of a BLE write or an NVS read: up to the first NUL, at most len
// bytes (an NVS read reports its length including the terminating NUL; a BLE client may or
// may not send one).
inline size_t bleconfig_string_length(const char* data, size_t len)
{
  return data ? strnlen(data, len) : 0;
}

// A string item accepts values of up to maxLength characters (bytes).
inline bool bleconfig_string_fits(size_t length, size_t maxLength)
{
  return length <= maxLength;
}

#endif
