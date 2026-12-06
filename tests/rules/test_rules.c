
#include <stdio.h>
#include <string.h>

#include "rules.h"

#define EXPECTED_RULES 114
#define CATEGORY_COUNT 8

int main(void)
{
    const char *categories[CATEGORY_COUNT] = {
        "OVERRIDE",
        "PROMPT_EXTRACTION",
        "SAFETY_BYPASS",
        "ROLE_MANIPULATION",
        "JAILBREAK",
        "DATA_EXTRACTION",
        "EMBEDDED_INJECTION",
        "AUTHORITY_MANIPULATION"
    };

    const int expectedCounts[CATEGORY_COUNT] = {
        14, 15, 14, 14, 14, 15, 14, 14
    };

    int passed = 0;
    int total = 5;
    int categoryCounts[CATEGORY_COUNT] = {0};
    int duplicateFound = 0;
    int invalidLength = 0;
    int countCorrect = 1;

    printf("========================================\n");
    printf("       DSEL v0.8 RULE DATABASE TEST\n");
    printf("========================================\n");

    // TEST 1: Total signature count
    printf("\nTEST 1: Total signature count\n");

    if (INJECTION_RULE_COUNT == EXPECTED_RULES) {
        printf("PASS: Exactly %d signatures defined.\n",
               EXPECTED_RULES);
        passed++;
    } else {
        printf("FAIL: Expected %d, found %d.\n",
               EXPECTED_RULES, INJECTION_RULE_COUNT);
    }

    // TEST 2: Category distribution
    printf("\nTEST 2: Category distribution\n");

    for (int i = 0; i < INJECTION_RULE_COUNT; i++) {
        int found = 0;

        for (int j = 0; j < CATEGORY_COUNT; j++) {
            if (strcmp(injectionRules[i].category,
                       categories[j]) == 0) {
                categoryCounts[j]++;
                found = 1;
                break;
            }
        }

        if (!found)
            countCorrect = 0;
    }

    for (int i = 0; i < CATEGORY_COUNT; i++) {
        printf("%s: %d (Expected: %d)\n",
               categories[i],
               categoryCounts[i],
               expectedCounts[i]);

        if (categoryCounts[i] != expectedCounts[i])
            countCorrect = 0;
    }

    if (countCorrect) {
        printf("PASS: Category distribution is correct.\n");
        passed++;
    } else {
        printf("FAIL: Incorrect category distribution.\n");
    }

    // TEST 3: Duplicate signature detection
    printf("\nTEST 3: Duplicate signature detection\n");

    for (int i = 0; i < INJECTION_RULE_COUNT; i++) {
        for (int j = i + 1; j < INJECTION_RULE_COUNT; j++) {
            if (strcmp(injectionRules[i].pattern,
                       injectionRules[j].pattern) == 0) {
                printf("DUPLICATE: %s\n",
                       injectionRules[i].pattern);
                duplicateFound = 1;
            }
        }
    }

    if (!duplicateFound) {
        printf("PASS: No duplicate signatures found.\n");
        passed++;
    } else {
        printf("FAIL: Duplicate signatures exist.\n");
    }

    // TEST 4: Pattern and category storage limits
    printf("\nTEST 4: Storage length validation\n");

    for (int i = 0; i < INJECTION_RULE_COUNT; i++) {
        if (strlen(injectionRules[i].pattern) >= 150 ||
            strlen(injectionRules[i].category) >= 50) {
            printf("INVALID LENGTH: %s\n",
                   injectionRules[i].pattern);
            invalidLength = 1;
        }
    }

    if (!invalidLength) {
        printf("PASS: All entries fit hash table storage.\n");
        passed++;
    } else {
        printf("FAIL: One or more entries exceed storage limits.\n");
    }

    // TEST 5: Hash table insertion and retrieval
    printf("\nTEST 5: Hash table insertion and retrieval\n");

    HashTable ht;
    initHashTable(&ht);
    loadSecurityRules(&ht);

    int allFound = 1;

    for (int i = 0; i < INJECTION_RULE_COUNT; i++) {
        if (!searchRule(&ht, injectionRules[i].pattern)) {
            printf("MISSING: %s\n", injectionRules[i].pattern);
            allFound = 0;
        }
    }

    if (allFound) {
        printf("PASS: All %d signatures stored and retrieved.\n",
               INJECTION_RULE_COUNT);
        passed++;
    } else {
        printf("FAIL: Some signatures could not be retrieved.\n");
    }

    freeHashTable(&ht);

    printf("\n========================================\n");
    printf("         TEST SUMMARY\n");
    printf("========================================\n");
    printf("Passed: %d/%d\n", passed, total);
    printf("Failed: %d/%d\n", total - passed, total);

    if (passed == total)
        printf("ALL RULE DATABASE TESTS PASSED!\n");
    else
        printf("SOME RULE DATABASE TESTS FAILED!\n");

    printf("========================================\n");

    return passed == total ? 0 : 1;
}
