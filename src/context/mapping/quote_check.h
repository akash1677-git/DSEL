
#ifndef QUOTE_CHECK_H
#define QUOTE_CHECK_H

#include <stddef.h>

int isOccurrenceQuoted(
    const char *originalPrompt,
    const size_t *sourcePositions,
    size_t normalizedLength,
    size_t normalizedStart,
    size_t signatureLength
);

int areAllOccurrencesQuoted(
    const char *originalPrompt,
    const char *normalizedPrompt,
    const char *normalizedSignature,
    const size_t *sourcePositions
);

#endif
