#include "hash-map.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void test_assert(const char *name, bool condition) {
  printf("  [Test] %-30s ... %s\n", name, condition ? "PASS" : "FAIL");
}

void test_get(const char *name, HashMap *map, const char *key,
              int expected_value) {
  const int *value = HashMap_get(map, key);
  if (value != NULL) {
    test_assert(name, *value == expected_value);
  } else {
    printf("  [Test] %-30s ... FAIL (got NULL)\n", name);
  }
}

void test_get_null(const char *name, HashMap *map, const char *key) {
  const void *value = HashMap_get(map, key);
  test_assert(name, value == NULL);
}

int main() {
  printf("--- Running Hash Map Tests ---\n\n");

  HashMap map = HashMap_init(sizeof(int));
  test_assert("Initialize Map", map.buckets != NULL && map.capicity == 16);

  printf("\n--- Test 1: Basic Set and Get ---\n");
  int val1 = 100;
  HashMap_set(&map, "apple", &val1);
  test_assert("Set 'apple'", map.len == 1);
  test_get("Get 'apple'", &map, "apple", 100);

  int val2 = 200;
  HashMap_set(&map, "banana", &val2);
  test_assert("Set 'banana'", map.len == 2);
  test_get("Get 'banana'", &map, "banana", 200);

  printf("\n--- Test 2: Update Value ---\n");
  int val3 = 300;
  HashMap_set(&map, "apple", &val3);
  test_assert("Update 'apple'", map.len == 2); // Length should not change
  test_get("Get updated 'apple'", &map, "apple", 300);

  printf("\n--- Test 3: Get Non-Existent Key ---\n");
  test_get_null("Get 'carrot' (non-existent)", &map, "carrot");

  printf("\n--- Test 4: Basic Remove ---\n");
  HashMap_remove(&map, "banana");
  test_assert("Remove 'banana'", map.len == 1);
  test_get_null("Get 'banana' (removed)", &map, "banana");
  test_get("Get 'apple' (should still exist)", &map, "apple", 300);

  printf("\n--- Test 5: Force Rehash (Upsize) ---\n");
  int values[20];
  char keys[20][10];

  for (int i = 0; i < 20; i++) {
    values[i] = i;
    sprintf(keys[i], "key%d", i);
    HashMap_set(&map, keys[i], &values[i]);
  }

  printf("  [Info] Map state after rehash: len=%zu, cap=%zu\n", map.len,
         map.capicity);
  test_assert("Length after rehash", map.len == 21);
  test_assert("Capacity after rehash", map.capicity > 16);

  test_get("Get 'apple' (after rehash)", &map, "apple", 300);
  bool rehash_ok = true;
  for (int i = 0; i < 20; i++) {
    const int *val = HashMap_get(&map, keys[i]);
    if (val == NULL || *val != i) {
      rehash_ok = false;
    }
  }
  test_assert("Verify all rehashed keys", rehash_ok);

  printf("\n--- Test 6: Clear Map ---\n");
  HashMap_clear(&map);
  test_assert("Clear map (len=0)", map.len == 0);
  test_get_null("Get 'apple' (after clear)", &map, "apple");
  test_get_null("Get 'key5' (after clear)", &map, "key5");

  int val4 = 400;
  HashMap_set(&map, "re-add", &val4);
  test_assert("Set 're-add' (after clear)", map.len == 1);
  test_get("Get 're-add'", &map, "re-add", 400);

  printf("\n--- Test 7: (CRITICAL) Test hash = 0 Bug ---\n");
  int val_empty = 999;

  printf("  [Info] Setting empty string \"\"...\n");
  HashMap_set(&map, "", &val_empty);

  test_get("Get empty string \"\"", &map, "", 999);

  int val_empty_update = 111;
  HashMap_set(&map, "", &val_empty_update);
  test_get("Get updated empty string", &map, "", 111);

  HashMap_remove(&map, "");
  test_get_null("Get empty string (removed)", &map, "");
  test_assert("Length after empty remove",
              map.len == 1); // "re-add" should be left

  printf("\n--- Test 8: Free Map ---\n");
  HashMap_free(&map);
  printf("  [Test] Free Map                       ... (Check with Valgrind)\n");

  printf("\n--- All Tests Completed ---\n");
  return 0;
}
