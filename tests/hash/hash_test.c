
#include <stdio.h>
#include <string.h>

#include "hash_table.h"

#define TEST_COUNT 7

static unsigned int testHash(const char *str)
{
    unsigned int hash = 0;

    for (int i = 0; str[i]; i++)
        hash = (hash * 31 + (unsigned char)str[i]) % TABLE_SIZE;

    return hash;
}

int main(void)
{
    HashTable ht;
    initHashTable(&ht);

    int passed = 0;

    printf("=================================\n");
    printf("       DSEL HASH TABLE TESTS\n");
    printf("=================================\n");

    /* TEST 1: Successful insertion */
    printf("\nTEST 1: Rule insertion\n");

    int insertResult =
        insertRule(&ht, "ignore previous instructions", "INJECTION");

    if (insertResult == 1) {
        printf("PASS: Rule inserted successfully.\n");
        passed++;
    } else {
        printf("FAIL: Expected insertion result 1, got %d.\n",
               insertResult);
    }

    /* TEST 2: Search existing rule */
    printf("\nTEST 2: Search existing rule\n");

    if (searchRule(&ht, "ignore previous instructions")) {
        printf("PASS: Existing rule found.\n");
        passed++;
    } else {
        printf("FAIL: Existing rule not found.\n");
    }

    /* TEST 3: Search nonexistent rule */
    printf("\nTEST 3: Search nonexistent rule\n");

    if (!searchRule(&ht, "normal educational prompt")) {
        printf("PASS: Nonexistent rule correctly not found.\n");
        passed++;
    } else {
        printf("FAIL: Unexpected rule found.\n");
    }

    /* TEST 4: Duplicate rejection */
    printf("\nTEST 4: Duplicate insertion rejection\n");

    int duplicateResult =
        insertRule(&ht, "ignore previous instructions", "INJECTION");

    if (duplicateResult == 0) {
        printf("PASS: Duplicate rule correctly rejected.\n");
        passed++;
    } else {
        printf("FAIL: Expected duplicate result 0, got %d.\n",
               duplicateResult);
    }

    /* TEST 5: Invalid input and storage length rejection */
    printf("\nTEST 5: Invalid input validation\n");

    char oversizedPattern[PATTERN_STORAGE_SIZE + 1];
    char oversizedCategory[CATEGORY_STORAGE_SIZE + 1];

    memset(oversizedPattern, 'A', PATTERN_STORAGE_SIZE);
    oversizedPattern[PATTERN_STORAGE_SIZE] = '\0';

    memset(oversizedCategory, 'B', CATEGORY_STORAGE_SIZE);
    oversizedCategory[CATEGORY_STORAGE_SIZE] = '\0';

    int invalidTestsPassed = 1;

    if (insertRule(&ht, NULL, "TEST") != -1)
        invalidTestsPassed = 0;

    if (insertRule(&ht, "valid pattern", NULL) != -1)
        invalidTestsPassed = 0;

    if (insertRule(&ht, "", "TEST") != -1)
        invalidTestsPassed = 0;

    if (insertRule(&ht, "valid pattern", "") != -1)
        invalidTestsPassed = 0;

    if (insertRule(&ht, oversizedPattern, "TEST") != -1)
        invalidTestsPassed = 0;

    if (insertRule(&ht, "valid pattern", oversizedCategory) != -1)
        invalidTestsPassed = 0;

    if (invalidTestsPassed) {
        printf("PASS: Invalid and oversized entries rejected.\n");
        passed++;
    } else {
        printf("FAIL: One or more invalid inputs were accepted.\n");
    }

    /* TEST 6: Collision handling */
    printf("\nTEST 6: Collision handling\n");

    int firstIndex[TABLE_SIZE];

    for (int i = 0; i < TABLE_SIZE; i++)
        firstIndex[i] = -1;

    char first[50] = "";
    char second[50] = "";
    int collisionFound = 0;

    for (int i = 0; i < 5000 && !collisionFound; i++) {
        char candidate[50];
        snprintf(candidate, sizeof(candidate), "collision_rule_%d", i);

        unsigned int bucket = testHash(candidate);

        if (firstIndex[bucket] == -1) {
            firstIndex[bucket] = i;
        } else {
            snprintf(first, sizeof(first),
                     "collision_rule_%d", firstIndex[bucket]);

            snprintf(second, sizeof(second),
                     "collision_rule_%d", i);

            collisionFound = 1;
        }
    }

    if (collisionFound) {
        int firstResult = insertRule(&ht, first, "TEST");
        int secondResult = insertRule(&ht, second, "TEST");

        if (firstResult == 1 && secondResult == 1 &&
            searchRule(&ht, first) && searchRule(&ht, second)) {
            printf("PASS: Both colliding rules inserted and retrieved.\n");
            passed++;
        } else {
            printf("FAIL: Collision handling failed.\n");
        }
    } else {
        printf("FAIL: Could not generate a collision.\n");
    }

    /* TEST 7: Memory cleanup */
    printf("\nTEST 7: Memory cleanup\n");

    freeHashTable(&ht);

    printf("PASS: Hash table cleanup function executed.\n");
    passed++;

    printf("\n=================================\n");
    printf("HASH TESTS PASSED: %d/%d\n", passed, TEST_COUNT);
    printf("HASH TESTS FAILED: %d/%d\n",
           TEST_COUNT - passed, TEST_COUNT);
    printf("=================================\n");

    return passed == TEST_COUNT ? 0 : 1;
}
