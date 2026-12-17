// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// Native unit tests (Unity, no Arduino dependency): any host C++17 compiler plus Unity, or
// PlatformIO `pio test` in a project with a native env whose test dir points here.
#include <unity.h>

#include "BLEConfigValue.h"

void setUp() {}
void tearDown() {}

static uint32_t decode_ok(const char* bytes, size_t len) {
  uint32_t v = 0xDEADBEEF;
  TEST_ASSERT_TRUE(bleconfig_decode_uint((const uint8_t*)bytes, len, &v));
  return v;
}

// Regression: the old code built the value from (possibly signed) char, so
// on hosts where char is signed one byte 0xC8 decoded as 4294967240 instead of 200.
void test_high_bit_bytes_are_unsigned() {
  TEST_ASSERT_EQUAL_UINT32(200, decode_ok("\xc8", 1));
  TEST_ASSERT_EQUAL_UINT32(255, decode_ok("\xff", 1));
  TEST_ASSERT_EQUAL_UINT32(128, decode_ok("\x80\x00", 2));
  TEST_ASSERT_EQUAL_UINT32(0x8000, decode_ok("\x00\x80", 2));
  TEST_ASSERT_EQUAL_UINT32(0xFF0000, decode_ok("\x00\x00\xff", 3));
  TEST_ASSERT_EQUAL_UINT32(0xFF00003C, decode_ok("\x3c\x00\x00\xff", 4));
}

void test_little_endian_widths() {
  TEST_ASSERT_EQUAL_UINT32(60, decode_ok("\x3c", 1));
  TEST_ASSERT_EQUAL_UINT32(300, decode_ok("\x2c\x01", 2));
  TEST_ASSERT_EQUAL_UINT32(0x030201, decode_ok("\x01\x02\x03", 3));
  TEST_ASSERT_EQUAL_UINT32(60, decode_ok("\x3c\x00\x00\x00", 4));
  TEST_ASSERT_EQUAL_UINT32(0xFFFFFFFF, decode_ok("\xff\xff\xff\xff", 4));
}

void test_bad_lengths_rejected_and_output_untouched() {
  uint32_t v = 1234;
  const uint8_t five[5] = {0x3c, 0, 0, 0, 1};
  TEST_ASSERT_FALSE(bleconfig_decode_uint(five, 0, &v));
  TEST_ASSERT_FALSE(bleconfig_decode_uint(five, 5, &v));
  TEST_ASSERT_FALSE(bleconfig_decode_uint(five, 64, &v));
  TEST_ASSERT_EQUAL_UINT32(1234, v);
}

void test_range() {
  TEST_ASSERT_TRUE(bleconfig_in_range(10, 10, 20));
  TEST_ASSERT_TRUE(bleconfig_in_range(20, 10, 20));
  TEST_ASSERT_FALSE(bleconfig_in_range(9, 10, 20));
  TEST_ASSERT_FALSE(bleconfig_in_range(21, 10, 20));
  TEST_ASSERT_TRUE(bleconfig_in_range(0xFFFFFFFF, 0, 0xFFFFFFFF));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_high_bit_bytes_are_unsigned);
  RUN_TEST(test_little_endian_widths);
  RUN_TEST(test_bad_lengths_rejected_and_output_untouched);
  RUN_TEST(test_range);
  return UNITY_END();
}
