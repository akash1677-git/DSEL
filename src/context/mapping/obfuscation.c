
#include <string.h>
#include <ctype.h>

#include "obfuscation.h"

#define MAX_OBFUSCATION_LENGTH 4096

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

static int isTokenCharacter(unsigned char ch)
{
    return isalnum(ch) || ch == '@' || ch == '$';
}

static char substituteCharacter(
    const char *token,
    size_t position,
    size_t tokenLength,
    int hasLetters
) {
    char ch = token[position];

    if (!hasLetters)
        return ch;

    switch (ch) {

        case '0':
            return 'o';

        case '3':
            return 'e';

        case '5':
            return 's';

        case '@':
            return 'a';

        case '$':
            return 's';

        case '1':

            /*
             * A trailing 1 commonly represents lowercase l.
             * A 1 inside a word commonly represents lowercase i.
             *
             * Examples:
             * revea1  -> reveal
             * prev1ous -> previous
             * 1gn0re  -> ignore
             */

            if (
                position == tokenLength - 1 ||
                (
                    position > 0 &&
                    token[position - 1] == 'a' &&
                    position + 1 < tokenLength &&
                    token[position + 1] == '1'
                )
            ) {
                return 'l';
            }

            return 'i';

        default:
            return ch;
    }
}

int normalizeTextWithObfuscationMap(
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

    if (inputLength >= MAX_OBFUSCATION_LENGTH)
        return 0;

    char token[MAX_OBFUSCATION_LENGTH];
    size_t tokenPositions[MAX_OBFUSCATION_LENGTH];

    char singleLetters[MAX_OBFUSCATION_LENGTH];
    size_t singlePositions[MAX_OBFUSCATION_LENGTH];

    size_t tokenLength = 0;
    size_t singleLength = 0;
    size_t outputLength = 0;

    size_t lastBoundary = 0;
    size_t singleLeadingBoundary = 0;

    output[0] = '\0';

    for (size_t i = 0; ; i++) {

        unsigned char ch = (unsigned char)input[i];

        if (isTokenCharacter(ch)) {

            if (tokenLength >= MAX_OBFUSCATION_LENGTH - 1)
                return 0;

            token[tokenLength] = (char)tolower(ch);
            tokenPositions[tokenLength] = i;

            tokenLength++;
        }
        else {

            if (tokenLength > 0) {

                int hasLetters = 0;

                for (size_t j = 0; j < tokenLength; j++) {
                    if (isalpha((unsigned char)token[j])) {
                        hasLetters = 1;
                        break;
                    }
                }

                for (size_t j = 0; j < tokenLength; j++) {
                    token[j] = substituteCharacter(
                        token,
                        j,
                        tokenLength,
                        hasLetters
                    );
                }

                if (tokenLength == 1 && isalpha((unsigned char)token[0])) {

                    if (singleLength == 0)
                        singleLeadingBoundary = lastBoundary;

                    if (singleLength >= MAX_OBFUSCATION_LENGTH - 1)
                        return 0;

                    singleLetters[singleLength] = token[0];
                    singlePositions[singleLength] = tokenPositions[0];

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

                    /*
                     * Standalone @ and $ are treated as separators.
                     * They are only substitutions inside words.
                     */

                    if (
                        tokenLength == 1 &&
                        !isalnum((unsigned char)token[0])
                    ) {
                        tokenLength = 0;
                        lastBoundary = i;

                        if (ch == '\0')
                            break;

                        continue;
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
