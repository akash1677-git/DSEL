
#include <string.h>
#include <ctype.h>

#include "repeated_normalization.h"

#define MAX_REPEATED_LENGTH 4096

static int appendToken(
    char *output,
    size_t outputSize,
    size_t *outputLength,
    size_t *sourcePositions,
    size_t mapSize,
    const char *token,
    const size_t *tokenPositions,
    size_t tokenLength,
    size_t separatorPosition
) {
    if (tokenLength == 0)
        return 1;

    size_t required = tokenLength;

    if (*outputLength > 0)
        required++;

    if (
        *outputLength + required >= outputSize ||
        *outputLength + required >= mapSize
    ) {
        return 0;
    }

    if (*outputLength > 0) {
        output[*outputLength] = ' ';
        sourcePositions[*outputLength] = separatorPosition;
        (*outputLength)++;
    }

    for (size_t i = 0; i < tokenLength; i++) {
        output[*outputLength] = token[i];
        sourcePositions[*outputLength] = tokenPositions[i];
        (*outputLength)++;
    }

    output[*outputLength] = '\0';

    return 1;
}

int normalizeTextWithRepeatedCharactersMap(
    const char *input,
    char *output,
    size_t outputSize,
    size_t *sourcePositions,
    size_t mapSize
) {
    if (
        input == NULL ||
        output == NULL ||
        sourcePositions == NULL ||
        outputSize == 0 ||
        mapSize == 0
    ) {
        return 0;
    }

    size_t inputLength = strlen(input);

    if (inputLength >= MAX_REPEATED_LENGTH)
        return 0;

    char token[MAX_REPEATED_LENGTH];
    size_t tokenPositions[MAX_REPEATED_LENGTH];

    char singleLetters[MAX_REPEATED_LENGTH];
    size_t singlePositions[MAX_REPEATED_LENGTH];

    size_t tokenLength = 0;
    size_t singleLength = 0;
    size_t outputLength = 0;

    size_t lastBoundary = 0;
    size_t singleLeadingBoundary = 0;

    output[0] = '\0';

    for (size_t i = 0; ; i++) {
        unsigned char ch = (unsigned char)input[i];

        if (isalnum(ch)) {
            if (tokenLength >= MAX_REPEATED_LENGTH - 1)
                return 0;

            token[tokenLength] = (char)tolower(ch);
            tokenPositions[tokenLength] = i;
            tokenLength++;
        }
        else {
            if (tokenLength > 0) {

                size_t normalizedLength = 0;

                for (size_t j = 0; j < tokenLength; ) {
                    size_t runLength = 1;

                    while (
                        j + runLength < tokenLength &&
                        token[j + runLength] == token[j]
                    ) {
                        runLength++;
                    }

                    if (runLength >= 3) {
                        token[normalizedLength] = token[j];
                        tokenPositions[normalizedLength] =
                            tokenPositions[j];

                        normalizedLength++;
                    }
                    else {
                        for (size_t k = 0; k < runLength; k++) {
                            token[normalizedLength] = token[j + k];
                            tokenPositions[normalizedLength] =
                                tokenPositions[j + k];

                            normalizedLength++;
                        }
                    }

                    j += runLength;
                }

                tokenLength = normalizedLength;

                if (
                    tokenLength == 1 &&
                    isalpha((unsigned char)token[0])
                ) {
                    if (singleLength == 0)
                        singleLeadingBoundary = lastBoundary;

                    if (singleLength >= MAX_REPEATED_LENGTH - 1)
                        return 0;

                    singleLetters[singleLength] = token[0];
                    singlePositions[singleLength] = tokenPositions[0];
                    singleLength++;
                }
                else {
                    if (singleLength > 0) {
                        if (!appendToken(
                                output,
                                outputSize,
                                &outputLength,
                                sourcePositions,
                                mapSize,
                                singleLetters,
                                singlePositions,
                                singleLength,
                                singleLeadingBoundary
                            )) {
                            return 0;
                        }

                        singleLength = 0;
                    }

                    if (!appendToken(
                            output,
                            outputSize,
                            &outputLength,
                            sourcePositions,
                            mapSize,
                            token,
                            tokenPositions,
                            tokenLength,
                            lastBoundary
                        )) {
                        return 0;
                    }
                }

                tokenLength = 0;
                lastBoundary = i;
            }

            if (ch == '\0')
                break;
        }
    }

    if (singleLength > 0) {
        if (!appendToken(
                output,
                outputSize,
                &outputLength,
                sourcePositions,
                mapSize,
                singleLetters,
                singlePositions,
                singleLength,
                singleLeadingBoundary
            )) {
            return 0;
        }
    }

    return 1;
}
