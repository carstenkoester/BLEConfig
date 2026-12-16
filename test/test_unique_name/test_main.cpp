// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// Native unit tests (Unity, no Arduino dependency): any host C++17 compiler plus Unity, or
// PlatformIO `pio test` in a project with a native env whose test dir points here.
#include <string.h>
#include <string>
#include <unity.h>

#include "BLEConfigName.h"

void setUp() {}
void tearDown() {}

static const uint8_t MAC[6] = {0x2c, 0xbc, 0xbb, 0xda, 0xc7, 0x9e};

void test_short_name() {
  TEST_ASSERT_EQUAL_STRING("Diag-dac79e", bleconfig_unique_name("Diag", MAC).c_str());
}

// Regression: the old code allocated sizeof(char*) + 9 bytes (17 on a 64-bit host, 13 on
// ESP32), so on ESP32 any name longer than 5 characters (e.g. "Device") overflowed it.
void test_long_name_is_complete() {
  std::string app(100, 'x');
  std::string n = bleconfig_unique_name(app.c_str(), MAC);
  TEST_ASSERT_EQUAL(100 + 7, n.size());
  TEST_ASSERT_EQUAL_STRING("-dac79e", n.c_str() + 100);
}

void test_empty_and_null_name() {
  TEST_ASSERT_EQUAL_STRING("-dac79e", bleconfig_unique_name("", MAC).c_str());
  TEST_ASSERT_EQUAL_STRING("-dac79e", bleconfig_unique_name(nullptr, MAC).c_str());
}

void test_hex_is_zero_padded_lowercase() {
  const uint8_t mac[6] = {0, 0, 0, 0x01, 0xAB, 0x00};
  TEST_ASSERT_EQUAL_STRING("Device-01ab00", bleconfig_unique_name("Device", mac).c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_short_name);
  RUN_TEST(test_long_name_is_complete);
  RUN_TEST(test_empty_and_null_name);
  RUN_TEST(test_hex_is_zero_padded_lowercase);
  return UNITY_END();
}
