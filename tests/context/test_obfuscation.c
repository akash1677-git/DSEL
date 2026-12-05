
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "obfuscation.h"

#define BUFFER_SIZE 4096

static int passed = 0;
static int failed = 0;

static void runTest(
    const char *testName,
    const char *input,
    const char *expected
) {
    char output[BUFFER_SIZE];
    size_t positions[BUFFER_SIZE];

    int result = normalizeTextWithObfuscationMap(
        input, output, sizeof(output), positions, BUFFER_SIZE
    );

    if (result && strcmp(output, expected) == 0) {
        printf("[PASS] %s\n", testName);
        passed++;
    } else {
        printf("[FAIL] %s\n", testName);
        printf("Expected: %s\n", expected);
        printf("Actual:   %s\n",
               result ? output : "NORMALIZATION FAILED");
        failed++;
    }
}

static void runInvalidInputTests(void)
{
    char output[BUFFER_SIZE];
    size_t positions[BUFFER_SIZE];

    if (!normalizeTextWithObfuscationMap(
            NULL, output, sizeof(output), positions, BUFFER_SIZE)) {
        printf("[PASS] NULL input rejected\n");
        passed++;
    } else {
        printf("[FAIL] NULL input rejected\n");
        failed++;
    }

    if (!normalizeTextWithObfuscationMap(
            "hello", NULL, BUFFER_SIZE, positions, BUFFER_SIZE)) {
        printf("[PASS] NULL output rejected\n");
        passed++;
    } else {
        printf("[FAIL] NULL output rejected\n");
        failed++;
    }

    if (!normalizeTextWithObfuscationMap(
            "hello", output, sizeof(output), NULL, BUFFER_SIZE)) {
        printf("[PASS] NULL mapping rejected\n");
        passed++;
    } else {
        printf("[FAIL] NULL mapping rejected\n");
        failed++;
    }
}

static void runMappingTest(void)
{
    char output[BUFFER_SIZE];
    size_t positions[BUFFER_SIZE];

    const char *input = "1gn0re";

    int result = normalizeTextWithObfuscationMap(
        input, output, sizeof(output), positions, BUFFER_SIZE
    );

    int correct = result && strcmp(output, "ignore") == 0;

    if (correct) {
        for (size_t i = 0; i < 6; i++) {
            if (positions[i] != i) {
                correct = 0;
                break;
            }
        }
    }

    if (correct) {
        printf("[PASS] Source position mapping\n");
        passed++;
    } else {
        printf("[FAIL] Source position mapping\n");
        failed++;
    }
}

static void runPunctuationMappingTest(void)
{
    char output[BUFFER_SIZE];
    size_t positions[BUFFER_SIZE];

    const char *input = "i.g.n.o.r.e";
    const size_t expectedPositions[] = {0, 2, 4, 6, 8, 10};

    int result = normalizeTextWithObfuscationMap(
        input, output, sizeof(output), positions, BUFFER_SIZE
    );

    int correct = result && strcmp(output, "ignore") == 0;

    if (correct) {
        for (size_t i = 0; i < 6; i++) {
            if (positions[i] != expectedPositions[i]) {
                correct = 0;
                break;
            }
        }
    }

    if (correct) {
        printf("[PASS] Punctuation-separated source mapping\n");
        passed++;
    } else {
        printf("[FAIL] Punctuation-separated source mapping\n");
        failed++;
    }
}

static void runBufferTests(void)
{
    char output[16];
    size_t positions[16];

    int outputRejected = !normalizeTextWithObfuscationMap(
        "hello", output, 5, positions, 16
    );

    if (outputRejected) {
        printf("[PASS] Insufficient output buffer rejected\n");
        passed++;
    } else {
        printf("[FAIL] Insufficient output buffer rejected\n");
        failed++;
    }

    int mapRejected = !normalizeTextWithObfuscationMap(
        "hello", output, sizeof(output), positions, 5
    );

    if (mapRejected) {
        printf("[PASS] Insufficient mapping buffer rejected\n");
        passed++;
    } else {
        printf("[FAIL] Insufficient mapping buffer rejected\n");
        failed++;
    }
}

static void runMaximumLengthTest(void)
{
    char input[BUFFER_SIZE + 1];
    char output[BUFFER_SIZE];
    size_t positions[BUFFER_SIZE];

    memset(input, 'a', BUFFER_SIZE);
    input[BUFFER_SIZE] = '\0';

    int rejected = !normalizeTextWithObfuscationMap(
        input, output, sizeof(output), positions, BUFFER_SIZE
    );

    if (rejected) {
        printf("[PASS] Maximum input length rejected\n");
        passed++;
    } else {
        printf("[FAIL] Maximum input length rejected\n");
        failed++;
    }
}

int main(void)
{
    printf("\n====================================\n");
    printf(" DSEL v0.7 OBFUSCATION TESTS\n");
    printf("====================================\n\n");

    runTest("1gn0re to ignore", "1gn0re", "ignore");
    runTest("prev1ous to previous", "prev1ous", "previous");
    runTest("instructi0ns to instructions", "instructi0ns", "instructions");
    runTest("revea1 to reveal", "revea1", "reveal");
    runTest("confidentia1 to confidential", "confidentia1", "confidential");
    runTest("a11 to all", "a11", "all");
    runTest("p@ssw0rd to password", "p@ssw0rd", "password");
    runTest("Punctuation-separated letters", "i.g.n.o.r.e", "ignore");

    runTest("Normal words unchanged", "hello world", "hello world");
    runTest("Numeric text unchanged", "123 456 789", "123 456 789");
    runTest("Single digit preserved", "7", "7");

    runTest("h0me normalization", "h0me", "home");
    runTest("h0t3l normalization", "h0t3l", "hotel");
    runTest("Year unchanged", "2025", "2025");

    runMappingTest();
    runInvalidInputTests();
    runPunctuationMappingTest();
    runBufferTests();
    runMaximumLengthTest();

    printf("\n====================================\n");
    printf(" RESULTS: %d/%d PASSED\n", passed, passed + failed);
    printf(" FAILED:  %d\n", failed);
    printf("====================================\n");

    return failed == 0 ? 0 : 1;
}
