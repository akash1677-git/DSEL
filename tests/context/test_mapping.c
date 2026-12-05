
#include <stdio.h>
#include <string.h>

#include "queue.h"
#include "mapping.h"

int main(void)
{
    char output[PROMPT_SIZE];
    size_t positions[PROMPT_SIZE];

    int passed = 0;
    int failed = 0;

    printf("========================================\n");
    printf("    DSEL POSITION TRACKING TESTS\n");
    printf("========================================\n\n");

    /* Test 1: Basic character positions */
    {
        const char *input = "HELLO WORLD";

        int success = normalizeTextWithMap(
            input, output, sizeof(output),
            positions, PROMPT_SIZE
        );

        int valid = success &&
            strcmp(output, "hello world") == 0 &&
            positions[0] == 0 &&
            positions[4] == 4 &&
            positions[5] == 5 &&
            positions[6] == 6;

        printf("1. Basic character mapping: %s\n",
               valid ? "PASS" : "FAIL");

        if (valid) passed++;
        else failed++;
    }

    /* Test 2: Punctuation removal */
    {
        const char *input = "hello, world";

        int success = normalizeTextWithMap(
            input, output, sizeof(output),
            positions, PROMPT_SIZE
        );

        int valid = success &&
            strcmp(output, "hello world") == 0 &&
            positions[0] == 0 &&
            positions[4] == 4 &&
            positions[6] == 7;

        printf("2. Punctuation mapping: %s\n",
               valid ? "PASS" : "FAIL");

        if (valid) passed++;
        else failed++;
    }

    /* Test 3: Inserted separator position */
    {
        const char *input = "hello,world";

        int success = normalizeTextWithMap(
            input, output, sizeof(output),
            positions, PROMPT_SIZE
        );

        int valid = success &&
            strcmp(output, "hello world") == 0 &&
            positions[5] == 5 &&
            positions[6] == 6;

        printf("3. Inserted separator mapping: %s\n",
               valid ? "PASS" : "FAIL");

        if (valid) passed++;
        else failed++;
    }

    /* Test 4: Joined single-letter tokens */
    {
        const char *input = "A B C D";

        int success = normalizeTextWithMap(
            input, output, sizeof(output),
            positions, PROMPT_SIZE
        );

        int valid = success &&
            strcmp(output, "abcd") == 0 &&
            positions[0] == 0 &&
            positions[1] == 2 &&
            positions[2] == 4 &&
            positions[3] == 6;

        printf("4. Single-letter position mapping: %s\n",
               valid ? "PASS" : "FAIL");

        if (valid) passed++;
        else failed++;
    }

    /* Test 5: Uppercase character positions */
    {
        const char *input = "DSEL";

        int success = normalizeTextWithMap(
            input, output, sizeof(output),
            positions, PROMPT_SIZE
        );

        int valid = success &&
            strcmp(output, "dsel") == 0 &&
            positions[0] == 0 &&
            positions[1] == 1 &&
            positions[2] == 2 &&
            positions[3] == 3;

        printf("5. Uppercase position mapping: %s\n",
               valid ? "PASS" : "FAIL");

        if (valid) passed++;
        else failed++;
    }

    /* Test 6: Mixed punctuation and words */
    {
        const char *input = "I, LOVE-C programming!";

        int success = normalizeTextWithMap(
            input, output, sizeof(output),
            positions, PROMPT_SIZE
        );

        int valid = success &&
            strcmp(output, "i love c programming") == 0 &&
            positions[0] == 0 &&
            positions[2] == 3 &&
            positions[8] == 9;

        printf("6. Mixed text position mapping: %s\n",
               valid ? "PASS" : "FAIL");

        if (valid) passed++;
        else failed++;
    }

    /* Test 7: Empty input */
    {
        const char *input = "";

        int success = normalizeTextWithMap(
            input, output, sizeof(output),
            positions, PROMPT_SIZE
        );

        int valid = success && output[0] == '\0';

        printf("7. Empty input mapping: %s\n",
               valid ? "PASS" : "FAIL");

        if (valid) passed++;
        else failed++;
    }

    printf("\n========================================\n");
    printf("Total tests : 7\n");
    printf("Passed      : %d\n", passed);
    printf("Failed      : %d\n", failed);
    printf("========================================\n");

    return failed == 0 ? 0 : 1;
}
