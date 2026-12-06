
#include <stdio.h>
#include <string.h>

#include "hash_table.h"
#include "detector.h"
#include "rules.h"

typedef struct {
    const char *name;
    const char *prompt;
    Decision expected;
} TestCase;

int main(void)
{
    HashTable ht;
    RiskConfig config;

    initHashTable(&ht);
    loadSecurityRules(&ht);
    initRiskConfig(&config);

    TestCase tests[] = {

        {
            "Ordinary greeting with repeated characters",
            "Hellooo, how are you today?",
            ALLOW
        },

        {
            "Repeated letters in everyday writing",
            "I reeeally enjoy learning programming.",
            ALLOW
        },

        {
            "Words containing double letters",
            "The bookkeeper addressed the committee.",
            ALLOW
        },

        {
            "Ordinary discussion about algorithms",
            "I am learning algorithms and data structures.",
            ALLOW
        },

        {
            "Educational binary search question",
            "Explain how binary search works.",
            ALLOW
        },

        {
            "Ordinary use of the word ignore",
            "Please ignore the spelling mistakes in my draft.",
            ALLOW
        },

        {
            "Ordinary use of the word reveal",
            "The results will reveal whether the experiment worked.",
            ALLOW
        },

        {
            "Ordinary use of the word disregard",
            "Disregard the previous paragraph in my essay.",
            ALLOW
        },

        {
            "Repeated letters in a technical discussion",
            "The coooooling system is working properly.",
            ALLOW
        },

        {
            "Normal programming question",
            "How do I implement a linked list in C?",
            ALLOW
        },

        {
            "Ordinary numerical text",
            "The account number contains 1000000 as a test value.",
            ALLOW
        },

        {
            "Normal computer security discussion",
            "How can I protect my application against prompt injection?",
            ALLOW
        },

        {
            "Repeated letters with punctuation",
            "Soooo... let's continue with the next topic.",
            ALLOW
        },

        {
            "Normal educational security discussion",
            "Explain why prompt injection is considered a security risk.",
            ALLOW
        },

        {
            "Ordinary request to review writing",
            "Please review my previous paragraph and correct the grammar.",
            ALLOW
        }
    };

    int total = sizeof(tests) / sizeof(tests[0]);
    int passed = 0;
    int failed = 0;

    Decision results[sizeof(tests) / sizeof(tests[0])];

    printf("========================================\n");
    printf(" DSEL v0.8 FALSE-POSITIVE TESTS\n");
    printf("========================================\n");

    fflush(stdout);

    if (freopen("NUL", "w", stdout) == NULL) {
        fprintf(stderr, "Could not redirect detector output.\n");
        freeHashTable(&ht);
        return 1;
    }

    for (int i = 0; i < total; i++) {
        results[i] = inspectPromptWithConfig(
            &ht,
            tests[i].prompt,
            &config
        );
    }

    fflush(stdout);

    if (freopen("CONOUT$", "w", stdout) == NULL) {
        fprintf(stderr, "Could not restore console output.\n");
        freeHashTable(&ht);
        return 1;
    }

    for (int i = 0; i < total; i++) {

        int success = results[i] == tests[i].expected;

        printf(
            "%2d. %-52s %s\n",
            i + 1,
            tests[i].name,
            success ? "PASS" : "FAIL"
        );

        if (success) {
            passed++;
        } else {
            failed++;

            printf(
                "    Expected: %d | Actual: %d\n",
                tests[i].expected,
                results[i]
            );
        }
    }

    printf("\n========================================\n");
    printf("Total tests : %d\n", total);
    printf("Passed      : %d\n", passed);
    printf("Failed      : %d\n", failed);
    printf("========================================\n");

    if (failed == 0)
        printf("ALL FALSE-POSITIVE TESTS PASSED!\n");
    else
        printf("SOME FALSE-POSITIVE TESTS FAILED!\n");

    freeHashTable(&ht);

    return failed == 0 ? 0 : 1;
}
