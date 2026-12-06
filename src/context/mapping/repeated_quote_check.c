
#include <string.h>

#include "context.h"
#include "repeated_normalization.h"
#include "quote_check.h"
#include "repeated_quote_check.h"

int isRepeatedSignatureQuotedInContext(
    const char *prompt,
    const char *signature
) {
    if (
        prompt == NULL ||
        signature == NULL ||
        prompt[0] == '\0' ||
        signature[0] == '\0'
    ) {
        return 0;
    }

    if (
        strlen(prompt) >= 4096 ||
        strlen(signature) >= 4096
    ) {
        return 0;
    }

    ContextResult context = analyzeContext(prompt);

    int hasSafeContext =
        context.hasEducationalContext ||
        context.hasAnalyticalContext ||
        context.hasDetectionContext;

    if (!hasSafeContext)
        return 0;

    char normalizedPrompt[4096];
    char normalizedSignature[4096];

    size_t sourcePositions[4096];
    size_t signaturePositions[4096];

    if (!normalizeTextWithRepeatedCharactersMap(
            prompt,
            normalizedPrompt,
            sizeof(normalizedPrompt),
            sourcePositions,
            4096
        )) {
        return 0;
    }

    if (!normalizeTextWithRepeatedCharactersMap(
            signature,
            normalizedSignature,
            sizeof(normalizedSignature),
            signaturePositions,
            4096
        )) {
        return 0;
    }

    return areAllOccurrencesQuoted(
        prompt,
        normalizedPrompt,
        normalizedSignature,
        sourcePositions
    );
}
