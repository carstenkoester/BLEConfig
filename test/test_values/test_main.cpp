// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// Native unit tests (Unity, no Arduino dependency) for decoding and checking written values.
#include <limits.h>
#include <stdint.h>
#include <unity.h>

#include "BLEConfigValue.h"

void setUp() {}
void tearDown() {}

void test_uint_widths() {
  uint32_t v = 0;
  const uint8_t one[] = {0xFF};
  const uint8_t four[] = {0x78, 0x56, 0x34, 0x12};
  TEST_ASSERT_TRUE(bleconfig_decode_uint(one, 1, &v));
  TEST_ASSERT_EQUAL_UINT32(255, v);
  TEST_ASSERT_TRUE(bleconfig_decode_uint(four, 4, &v));
  TEST_ASSERT_EQUAL_HEX32(0x12345678, v);
}

void test_uint_bad_length_leaves_value() {
  uint32_t v = 42;
  const uint8_t five[] = {1, 2, 3, 4, 5};
  TEST_ASSERT_FALSE(bleconfig_decode_uint(five, 0, &v));
  TEST_ASSERT_FALSE(bleconfig_decode_uint(five, 5, &v));
  TEST_ASSERT_EQUAL_UINT32(42, v);
}

void test_int_sign_extends_from_width() {
  int32_t v = 0;
  const uint8_t m1_8[] = {0xFF};
  const uint8_t m2_16[] = {0xFE, 0xFF};
  const uint8_t p127_8[] = {0x7F};
  const uint8_t m8388608_24[] = {0x00, 0x00, 0x80};
  const uint8_t min32[] = {0x00, 0x00, 0x00, 0x80};
  const uint8_t p255_16[] = {0xFF, 0x00};
  TEST_ASSERT_TRUE(bleconfig_decode_int(m1_8, 1, &v));
  TEST_ASSERT_EQUAL_INT32(-1, v);
  TEST_ASSERT_TRUE(bleconfig_decode_int(m2_16, 2, &v));
  TEST_ASSERT_EQUAL_INT32(-2, v);
  TEST_ASSERT_TRUE(bleconfig_decode_int(p127_8, 1, &v));
  TEST_ASSERT_EQUAL_INT32(127, v);
  TEST_ASSERT_TRUE(bleconfig_decode_int(m8388608_24, 3, &v));
  TEST_ASSERT_EQUAL_INT32(-8388608, v);
  TEST_ASSERT_TRUE(bleconfig_decode_int(min32, 4, &v));
  TEST_ASSERT_EQUAL_INT32(INT32_MIN, v);
  TEST_ASSERT_TRUE(bleconfig_decode_int(p255_16, 2, &v));   // 0x00FF as int16: +255
  TEST_ASSERT_EQUAL_INT32(255, v);
}

void test_int_bad_length_leaves_value() {
  int32_t v = -7;
  const uint8_t five[] = {1, 2, 3, 4, 5};
  TEST_ASSERT_FALSE(bleconfig_decode_int(five, 0, &v));
  TEST_ASSERT_FALSE(bleconfig_decode_int(five, 5, &v));
  TEST_ASSERT_EQUAL_INT32(-7, v);
}

void test_int_range() {
  TEST_ASSERT_TRUE(bleconfig_in_range_int(-10, -10, 10));
  TEST_ASSERT_TRUE(bleconfig_in_range_int(10, -10, 10));
  TEST_ASSERT_FALSE(bleconfig_in_range_int(-11, -10, 10));
  TEST_ASSERT_FALSE(bleconfig_in_range_int(11, -10, 10));
  TEST_ASSERT_TRUE(bleconfig_in_range_int(INT32_MIN, INT32_MIN, INT32_MAX));
}

void test_bool_accepts_zero_and_one() {
  bool b = true;
  const uint8_t zero[] = {0};
  const uint8_t one16[] = {1, 0};
  TEST_ASSERT_TRUE(bleconfig_decode_bool(zero, 1, &b));
  TEST_ASSERT_FALSE(b);
  TEST_ASSERT_TRUE(bleconfig_decode_bool(one16, 2, &b));
  TEST_ASSERT_TRUE(b);
}

void test_bool_rejects_other_values() {
  bool b = true;
  const uint8_t two[] = {2};
  const uint8_t ff[] = {0xFF};
  const uint8_t high[] = {0, 1};   // 256
  TEST_ASSERT_FALSE(bleconfig_decode_bool(two, 1, &b));
  TEST_ASSERT_FALSE(bleconfig_decode_bool(ff, 1, &b));
  TEST_ASSERT_FALSE(bleconfig_decode_bool(high, 2, &b));
  TEST_ASSERT_FALSE(bleconfig_decode_bool(two, 0, &b));
  TEST_ASSERT_TRUE(b);   // unchanged
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_uint_widths);
  RUN_TEST(test_uint_bad_length_leaves_value);
  RUN_TEST(test_int_sign_extends_from_width);
  RUN_TEST(test_int_bad_length_leaves_value);
  RUN_TEST(test_int_range);
  RUN_TEST(test_bool_accepts_zero_and_one);
  RUN_TEST(test_bool_rejects_other_values);
  return UNITY_END();
}
