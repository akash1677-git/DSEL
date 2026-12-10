
#include <stdio.h>
#include <string.h>

#include "rules.h"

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

    int passed = 0;
    const int total = 5;
    int categoryCounts[CATEGORY_COUNT] = {0};
    int unknownCategory = 0;
    int duplicateFound = 0;
    int invalidEntry = 0;

    const int actualRuleCount =
        (int)(sizeof(injectionRules) / sizeof(injectionRules[0]));

    printf("========================================\n");
    printf("       DSEL RULE DATABASE TEST\n");
    printf("========================================\n");

    /* TEST 1: Rule count consistency */
    printf("\nTEST 1: Rule count consistency\n");

    if (actualRuleCount == INJECTION_RULE_COUNT &&
        INJECTION_RULE_COUNT > 0) {
        printf("PASS: %d signatures defined.\n", actualRuleCount);
        passed++;
    } else {
        printf("FAIL: Array count = %d, configured count = %d.\n",
               actualRuleCount, INJECTION_RULE_COUNT);
    }

    /* TEST 2: Category validation and distribution */
    printf("\nTEST 2: Category validation and distribution\n");

    for (int i = 0; i < actualRuleCount; i++) {
        int found = 0;

        for (int j = 0; j < CATEGORY_COUNT; j++) {
            if (injectionRules[i].category != NULL &&
                strcmp(injectionRules[i].category, categories[j]) == 0) {
                categoryCounts[j]++;
                found = 1;
                break;
            }
        }

        if (!found) {
            printf("UNKNOWN CATEGORY at rule %d: %s\n",
                   i,
                   injectionRules[i].category ?
                   injectionRules[i].category : "(null)");
            unknownCategory = 1;
        }
    }

    int allCategoriesPresent = 1;

    for (int i = 0; i < CATEGORY_COUNT; i++) {
        printf("%-24s: %d\n", categories[i], categoryCounts[i]);

        if (categoryCounts[i] == 0)
            allCategoriesPresent = 0;
    }

    if (!unknownCategory && allCategoriesPresent) {
        printf("PASS: All rules use recognized categories.\n");
        passed++;
    } else {
        printf("FAIL: Unknown or missing categories detected.\n");
    }

    /* TEST 3: Duplicate signature detection */
    printf("\nTEST 3: Duplicate signature detection\n");

    for (int i = 0; i < actualRuleCount; i++) {
        for (int j = i + 1; j < actualRuleCount; j++) {
            if (injectionRules[i].pattern != NULL &&
                injectionRules[j].pattern != NULL &&
                strcmp(injectionRules[i].pattern,
                       injectionRules[j].pattern) == 0) {
                printf("DUPLICATE: %s\n", injectionRules[i].pattern);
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

    /* TEST 4: Pattern and category validation */
    printf("\nTEST 4: Rule entry validation\n");

    for (int i = 0; i < actualRuleCount; i++) {
        const char *pattern = injectionRules[i].pattern;
        const char *category = injectionRules[i].category;

        if (pattern == NULL || category == NULL ||
            pattern[0] == '\0' || category[0] == '\0') {
            printf("INVALID EMPTY ENTRY at rule %d\n", i);
            invalidEntry = 1;
            continue;
        }

        if (strlen(pattern) >= PATTERN_STORAGE_SIZE ||
            strlen(category) >= CATEGORY_STORAGE_SIZE) {
            printf("INVALID LENGTH at rule %d: %s\n", i, pattern);
            invalidEntry = 1;
        }
    }

    if (!invalidEntry) {
        printf("PASS: All entries are non-empty and fit storage.\n");
        passed++;
    } else {
        printf("FAIL: Invalid rule entries detected.\n");
    }

    /* TEST 5: Hash table insertion and retrieval */
    printf("\nTEST 5: Hash table insertion and retrieval\n");

    HashTable ht;
    initHashTable(&ht);

    int loadedCount = loadSecurityRules(&ht);
    int allFound = 1;

    if (loadedCount != INJECTION_RULE_COUNT) {
        printf("FAIL: Loader returned %d; expected %d.\n",
               loadedCount, INJECTION_RULE_COUNT);
        allFound = 0;
    }

    for (int i = 0; i < actualRuleCount; i++) {
        if (injectionRules[i].pattern == NULL ||
            !searchRule(&ht, injectionRules[i].pattern)) {
            printf("MISSING: Rule %d\n", i);
            allFound = 0;
        }
    }

    if (allFound) {
        printf("PASS: All %d signatures loaded and retrieved.\n",
               loadedCount);
        passed++;
    } else {
        printf("FAIL: Rule loading or retrieval failed.\n");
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
