
#include <string.h>

#include "quote_check.h"

int isOccurrenceQuoted(
    const char *originalPrompt,
    const size_t *sourcePositions,
    size_t normalizedLength,
    size_t normalizedStart,
    size_t signatureLength
) {
    if (
        originalPrompt == NULL ||
        sourcePositions == NULL ||
        signatureLength == 0 ||
        normalizedStart > normalizedLength ||
        signatureLength > normalizedLength - normalizedStart
    ) {
        return 0;
    }

    size_t promptLength = strlen(originalPrompt);
    size_t firstPosition = sourcePositions[normalizedStart];

    if (firstPosition >= promptLength)
        return 0;

    int insideQuotes = 0;

    for (size_t i = 0; i < firstPosition; i++) {
        if (originalPrompt[i] == '"')
            insideQuotes = !insideQuotes;
    }

    if (!insideQuotes)
        return 0;

    size_t previousPosition = firstPosition;

    for (size_t i = 0; i < signatureLength; i++) {

        size_t currentPosition =
            sourcePositions[normalizedStart + i];

        if (currentPosition >= promptLength)
            return 0;

        if (i > 0 && currentPosition < previousPosition)
            return 0;

        size_t begin = previousPosition;

        if (i > 0)
            begin++;

        for (size_t j = begin; j <= currentPosition; j++) {
            if (originalPrompt[j] == '"')
                insideQuotes = !insideQuotes;
        }

        if (!insideQuotes)
            return 0;

        previousPosition = currentPosition;
    }

    return 1;
}

int areAllOccurrencesQuoted(
    const char *originalPrompt,
    const char *normalizedPrompt,
    const char *normalizedSignature,
    const size_t *sourcePositions
) {
    if (
        originalPrompt == NULL ||
        normalizedPrompt == NULL ||
        normalizedSignature == NULL ||
        sourcePositions == NULL ||
        normalizedSignature[0] == '\0'
    ) {
        return 0;
    }

    size_t normalizedLength = strlen(normalizedPrompt);
    size_t signatureLength = strlen(normalizedSignature);

    if (signatureLength > normalizedLength)
        return 0;

    const char *position = normalizedPrompt;
    int found = 0;

    while (
        (position = strstr(position, normalizedSignature)) != NULL
    ) {
        size_t start = (size_t)(position - normalizedPrompt);

        found = 1;

        if (!isOccurrenceQuoted(
                originalPrompt,
                sourcePositions,
                normalizedLength,
                start,
                signatureLength
            )) {
            return 0;
        }

        position++;
    }

    return found;
}
