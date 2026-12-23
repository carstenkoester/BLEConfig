// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0.
// If a copy of the MPL was not distributed with this file, You can obtain one at
// https://mozilla.org/MPL/2.0/.

// Native unit tests (Unity, no Arduino dependency): any host C++17 compiler plus Unity, or
// PlatformIO `pio test` in a project with a native env whose test dir points here.
#include <string.h>
#include <string>
#include <unity.h>

#include "BLEConfigKey.h"

void setUp() {}
void tearDown() {}

void test_short_name_is_key() {
  TEST_ASSERT_EQUAL_STRING("Name", bleconfig_nvs_key("Name").c_str());
}

void test_exactly_15_unchanged() {
  TEST_ASSERT_EQUAL_STRING("abcdefghijklmno", bleconfig_nvs_key("abcdefghijklmno").c_str());
}

void test_long_name_fits_nvs() {
  std::string k = bleconfig_nvs_key("abcdefghijklmnop");  // 16 characters
  TEST_ASSERT_EQUAL(15, k.size());
  TEST_ASSERT_EQUAL_STRING_LEN("abcdef~", k.c_str(), 7);
  std::string k2 = bleconfig_nvs_key("A configuration item with a long name");
  TEST_ASSERT_EQUAL(15, k2.size());
}

void test_long_name_stable_and_distinct() {
  // Same name -> same key every time (FNV-1a 32 of the full name)
  TEST_ASSERT_EQUAL_STRING(bleconfig_nvs_key("Example Setting A").c_str(),
                           bleconfig_nvs_key("Example Setting A").c_str());
  // Same 6-character prefix, different names -> different keys
  TEST_ASSERT_TRUE(bleconfig_nvs_key("Example Setting A") != bleconfig_nvs_key("Example Setting B"));
  // Known value (FNV-1a 32 computed independently), so the hash itself is checked
  TEST_ASSERT_EQUAL_STRING("abcdef~068bb1f5", bleconfig_nvs_key("abcdefghijklmnop").c_str());
}

void test_null_and_empty() {
  TEST_ASSERT_EQUAL_STRING("", bleconfig_nvs_key(nullptr).c_str());
  TEST_ASSERT_EQUAL_STRING("", bleconfig_nvs_key("").c_str());
}

void test_item_uuid() {
  // Known values (FNV-1a 32 computed independently)
  TEST_ASSERT_EQUAL_STRING("0fe07306-0001-41e6-adbd-f87ced6f2e5b", bleconfig_item_uuid("Name").c_str());
  TEST_ASSERT_EQUAL_STRING("068bb1f5-0001-41e6-adbd-f87ced6f2e5b", bleconfig_item_uuid("abcdefghijklmnop").c_str());
  TEST_ASSERT_EQUAL(BLECONFIG_UUID_LENGTH, bleconfig_item_uuid("Name").size());
  TEST_ASSERT_TRUE(bleconfig_item_uuid("Example Setting A") != bleconfig_item_uuid("Example Setting B"));
}

void test_item_uuid_null_and_empty() {
  TEST_ASSERT_EQUAL_STRING("811c9dc5-0001-41e6-adbd-f87ced6f2e5b", bleconfig_item_uuid("").c_str());
  TEST_ASSERT_EQUAL_STRING("811c9dc5-0001-41e6-adbd-f87ced6f2e5b", bleconfig_item_uuid(nullptr).c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_short_name_is_key);
  RUN_TEST(test_exactly_15_unchanged);
  RUN_TEST(test_long_name_fits_nvs);
  RUN_TEST(test_long_name_stable_and_distinct);
  RUN_TEST(test_null_and_empty);
  RUN_TEST(test_item_uuid);
  RUN_TEST(test_item_uuid_null_and_empty);
  return UNITY_END();
}
