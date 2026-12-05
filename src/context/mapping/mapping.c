
#include <string.h>
#include <ctype.h>

#include "queue.h"
#include "mapping.h"

static int appendMappedToken(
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

int normalizeTextWithMap(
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

    if (inputLength >= PROMPT_SIZE)
        return 0;

    char token[PROMPT_SIZE];
    size_t tokenPositions[PROMPT_SIZE];

    char singleLetters[PROMPT_SIZE];
    size_t singlePositions[PROMPT_SIZE];

    size_t tokenLength = 0;
    size_t singleLength = 0;
    size_t outputLength = 0;

    size_t lastBoundary = 0;
    size_t singleLeadingBoundary = 0;

    output[0] = '\0';

    for (size_t i = 0; ; i++) {

        unsigned char ch = (unsigned char)input[i];

        if (isalnum(ch)) {

            if (tokenLength >= PROMPT_SIZE - 1)
                return 0;

            token[tokenLength] =
                (char)tolower(ch);

            tokenPositions[tokenLength] = i;

            tokenLength++;
        }
        else {

            if (tokenLength > 0) {

                if (tokenLength == 1) {

                    if (singleLength == 0)
                        singleLeadingBoundary = lastBoundary;

                    if (singleLength >= PROMPT_SIZE - 1)
                        return 0;

                    singleLetters[singleLength] = token[0];

                    singlePositions[singleLength] =
                        tokenPositions[0];

                    singleLength++;
                }
                else {

                    if (singleLength > 0) {

                        if (!appendMappedToken(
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

                    if (!appendMappedToken(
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

        if (!appendMappedToken(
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
