// Native unit tests: pio test -e native (with PLATFORMIO_TEST_DIR pointing here; see the
// dmx bench's tools/native_tests.py), or any host compiler plus Unity.
#include <string.h>
#include <string>
#include <unity.h>

#include "BLEConfigKey.h"

void setUp() {}
void tearDown() {}

// Names in use today must keep their key, or stored settings would be lost on upgrade.
void test_existing_names_unchanged() {
  const char* names[] = {"DMX Address", "DMX Universe", "Wifi Channel", "Radio ID",
                         "Wifi SSID", "Wifi Passphrase", "Gamma", "LED Groups"};
  for (const char* n : names) {
    TEST_ASSERT_EQUAL_STRING(n, bleconfig_nvs_key(n).c_str());
  }
}

void test_exactly_15_unchanged() {
  TEST_ASSERT_EQUAL_STRING("abcdefghijklmno", bleconfig_nvs_key("abcdefghijklmno").c_str());
}

void test_long_name_fits_nvs() {
  std::string k = bleconfig_nvs_key("abcdefghijklmnop");  // 16 characters
  TEST_ASSERT_EQUAL(15, k.size());
  TEST_ASSERT_EQUAL_STRING_LEN("abcdef~", k.c_str(), 7);
  std::string k2 = bleconfig_nvs_key("Fade Time Milliseconds For Channel A");
  TEST_ASSERT_EQUAL(15, k2.size());
}

void test_long_name_stable_and_distinct() {
  // Same name -> same key every time (FNV-1a 32 of the full name)
  TEST_ASSERT_EQUAL_STRING(bleconfig_nvs_key("Color Temperature A").c_str(),
                           bleconfig_nvs_key("Color Temperature A").c_str());
  // Same 6-character prefix, different names -> different keys
  TEST_ASSERT_TRUE(bleconfig_nvs_key("Color Temperature A") != bleconfig_nvs_key("Color Temperature B"));
  // Known value (FNV-1a 32 computed independently), so a change to the hashing is noticed:
  // it would orphan stored settings
  TEST_ASSERT_EQUAL_STRING("abcdef~068bb1f5", bleconfig_nvs_key("abcdefghijklmnop").c_str());
}

void test_null_and_empty() {
  TEST_ASSERT_EQUAL_STRING("", bleconfig_nvs_key(nullptr).c_str());
  TEST_ASSERT_EQUAL_STRING("", bleconfig_nvs_key("").c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_existing_names_unchanged);
  RUN_TEST(test_exactly_15_unchanged);
  RUN_TEST(test_long_name_fits_nvs);
  RUN_TEST(test_long_name_stable_and_distinct);
  RUN_TEST(test_null_and_empty);
  return UNITY_END();
}
