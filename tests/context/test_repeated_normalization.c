
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "repeated_normalization.h"

static int passed = 0;
static int failed = 0;

void testNormalization(
    const char *input,
    const char *expected,
    const char *testName
) {
    char output[4096];
    size_t positions[4096];

    int result = normalizeTextWithRepeatedCharactersMap(
        input,
        output,
        sizeof(output),
        positions,
        4096
    );

    if (result && strcmp(output, expected) == 0) {
        printf("[PASS] %s\n", testName);
        passed++;
    }
    else {
        printf("[FAIL] %s | Expected: \"%s\" | Got: \"%s\"\n",
               testName,
               expected,
               result ? output : "NORMALIZATION FAILED");
        failed++;
    }
}

void testSourceMapping(void) {
    char output[4096];
    size_t positions[4096];

    int result = normalizeTextWithRepeatedCharactersMap(
        "ignooore",
        output,
        sizeof(output),
        positions,
        4096
    );

    int correct =
        result &&
        strcmp(output, "ignore") == 0 &&
        positions[0] == 0 &&
        positions[1] == 1 &&
        positions[2] == 2 &&
        positions[3] == 3 &&
        positions[4] == 6 &&
        positions[5] == 7;

    if (correct) {
        printf("[PASS] Source position mapping\n");
        passed++;
    }
    else {
        printf("[FAIL] Source position mapping\n");
        failed++;
    }
}

void testEmptyInput(void) {
    char output[4096];
    size_t positions[4096];

    int result = normalizeTextWithRepeatedCharactersMap(
        "",
        output,
        sizeof(output),
        positions,
        4096
    );

    if (result && strcmp(output, "") == 0) {
        printf("[PASS] Empty input\n");
        passed++;
    }
    else {
        printf("[FAIL] Empty input\n");
        failed++;
    }
}

void testNullInput(void) {
    char output[4096];
    size_t positions[4096];

    int result = normalizeTextWithRepeatedCharactersMap(
        NULL,
        output,
        sizeof(output),
        positions,
        4096
    );

    if (!result) {
        printf("[PASS] NULL input handling\n");
        passed++;
    }
    else {
        printf("[FAIL] NULL input handling\n");
        failed++;
    }
}

void testSmallBuffer(void) {
    char output[2];
    size_t positions[2];

    int result = normalizeTextWithRepeatedCharactersMap(
        "hello",
        output,
        sizeof(output),
        positions,
        2
    );

    if (!result) {
        printf("[PASS] Insufficient buffer handling\n");
        passed++;
    }
    else {
        printf("[FAIL] Insufficient buffer handling\n");
        failed++;
    }
}

int main(void) {
    printf("\n");
    printf("========================================\n");
    printf(" DSEL v0.8 REPEATED NORMALIZATION TESTS\n");
    printf("========================================\n\n");

    testNormalization(
        "ignooore",
        "ignore",
        "Collapse three repeated characters"
    );

    testNormalization(
        "reveeeal",
        "reveal",
        "Collapse repeated characters in middle"
    );

    testNormalization(
        "ignorrre",
        "ignore",
        "Collapse repeated r characters"
    );

    testNormalization(
        "reeeeveal",
        "reveal",
        "Collapse a longer repeated sequence"
    );

    testNormalization(
        "hello",
        "hello",
        "Preserve normal words"
    );

    testNormalization(
        "letter",
        "letter",
        "Preserve double characters"
    );

    testNormalization(
        "bookkeeper",
        "bookkeeper",
        "Preserve multiple double characters"
    );

    testNormalization(
        "hellooo",
        "hello",
        "Collapse repeated characters in a benign word"
    );

    testNormalization(
        "ABC",
        "abc",
        "Convert uppercase characters to lowercase"
    );

    testNormalization(
        "ignore!!!previous",
        "ignore previous",
        "Handle punctuation between words"
    );

    testNormalization(
        "12333345",
        "12345",
        "Collapse repeated numeric characters"
    );

    testNormalization(
        "normal text 123",
        "normal text 123",
        "Preserve ordinary text and numbers"
    );

    testNormalization(
        "i.g.n.o.r.e",
        "ignore",
        "Join punctuation-separated single letters"
    );

    testSourceMapping();
    testEmptyInput();
    testNullInput();
    testSmallBuffer();

    printf("\n========================================\n");
    printf(" RESULTS: %d/%d PASSED\n", passed, passed + failed);
    printf("========================================\n");

    return failed == 0 ? 0 : 1;
}
