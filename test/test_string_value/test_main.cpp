// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// Native unit tests (Unity, no Arduino dependency) for string item values.
#include <unity.h>
#include <string.h>

#include "BLEConfigValue.h"

void setUp() {}
void tearDown() {}

// An NVS read reports the length including the terminating NUL: "abc" -> 4
void test_length_stops_at_nul() {
  TEST_ASSERT_EQUAL_UINT32(3, bleconfig_string_length("abc", 4));
  TEST_ASSERT_EQUAL_UINT32(3, bleconfig_string_length("abc\0def", 7));
  TEST_ASSERT_EQUAL_UINT32(0, bleconfig_string_length("", 1));
}

// A BLE write need not be NUL-terminated: never read past len
void test_length_without_nul() {
  const char data[3] = {'a', 'b', 'c'};
  TEST_ASSERT_EQUAL_UINT32(3, bleconfig_string_length(data, sizeof(data)));
  TEST_ASSERT_EQUAL_UINT32(2, bleconfig_string_length(data, 2));
  TEST_ASSERT_EQUAL_UINT32(0, bleconfig_string_length(data, 0));
  TEST_ASSERT_EQUAL_UINT32(0, bleconfig_string_length(nullptr, 5));
}

// Regression: a value of exactly max_length characters used to load truncated by one
void test_fits_up_to_max_inclusive() {
  TEST_ASSERT_TRUE(bleconfig_string_fits(0, 32));
  TEST_ASSERT_TRUE(bleconfig_string_fits(32, 32));
  TEST_ASSERT_FALSE(bleconfig_string_fits(33, 32));
  TEST_ASSERT_FALSE(bleconfig_string_fits(40, 32));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_length_stops_at_nul);
  RUN_TEST(test_length_without_nul);
  RUN_TEST(test_fits_up_to_max_inclusive);
  return UNITY_END();
}
