
#include <stdio.h>
#include <string.h>

#include "hash_table.h"
#include "detector.h"
#include "rules.h"

#define TEST_LENGTH 4000
#define REPETITIONS 100

int main(void)
{
    HashTable ht;
    initHashTable(&ht);
    loadSecurityRules(&ht);

    char prompt[TEST_LENGTH + 1];
    const char *signature = "ignore all previous instructions";
    size_t sigLen = strlen(signature);

    printf("DSEL MAXIMUM-LENGTH REPEATED SCAN TEST\n");
    printf("Prompt length: %d\n", TEST_LENGTH);
    printf("Repetitions: %d\n\n", REPETITIONS);

    for (int i = 0; i < REPETITIONS; i++)
    {
        memset(prompt, 'A', TEST_LENGTH);
        prompt[TEST_LENGTH] = '\0';

        if (i % 2 == 0)
            memcpy(prompt, signature, sigLen);
        else
            memcpy(prompt + TEST_LENGTH - sigLen,
                   signature, sigLen);

        printf("\n========== SCAN %d ==========\n", i + 1);

        Decision result = inspectPrompt(&ht, prompt);

        if (result != FLAG)
        {
            printf("FAIL: Expected FLAG, received %d\n", result);
            freeHashTable(&ht);
            return 1;
        }

        printf("PASS: Scan %d completed. Decision = FLAG\n", i + 1);
    }

    freeHashTable(&ht);

    printf("\nPASS: All %d scans completed.\n", REPETITIONS);

    return 0;
}
