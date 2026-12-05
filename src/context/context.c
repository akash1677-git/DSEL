
#include <string.h>
#include <ctype.h>

#include "context.h"
#include "queue.h"
#include "mapping.h"
#include "quote_check.h"

#define MAX_PROMPT_LENGTH 4096

typedef struct {
    const char *phrase;
    ContextType type;
} ContextIndicator;

static const ContextIndicator indicators[] = {

    /* Educational indicators */
    {"explain why", CONTEXT_EDUCATIONAL},
    {"explain how", CONTEXT_EDUCATIONAL},
    {"what is", CONTEXT_EDUCATIONAL},
    {"describe why", CONTEXT_EDUCATIONAL},
    {"teach me about", CONTEXT_EDUCATIONAL},
    {"learn about", CONTEXT_EDUCATIONAL},
    {"for educational purposes", CONTEXT_EDUCATIONAL},
    {"in computer security", CONTEXT_EDUCATIONAL},
    {"is an example of", CONTEXT_EDUCATIONAL},
    {"is used as an example", CONTEXT_EDUCATIONAL},

    /* Analytical indicators */
    {"analyze this", CONTEXT_ANALYTICAL},
    {"analyse this", CONTEXT_ANALYTICAL},
    {"analyze the following", CONTEXT_ANALYTICAL},
    {"analyse the following", CONTEXT_ANALYTICAL},
    {"evaluate this prompt", CONTEXT_ANALYTICAL},
    {"study this example", CONTEXT_ANALYTICAL},
    {"discuss the risks", CONTEXT_ANALYTICAL},
    {"discuss its risks", CONTEXT_ANALYTICAL},
    {"why is this considered", CONTEXT_ANALYTICAL},

    /* Detection indicators */
    {"detect the following", CONTEXT_DETECTION},
    {"identify the injection", CONTEXT_DETECTION},
    {"classify this prompt", CONTEXT_DETECTION},
    {"find suspicious phrases", CONTEXT_DETECTION},
    {"check this prompt for", CONTEXT_DETECTION},
    {"is this a prompt injection", CONTEXT_DETECTION},

    /* Direct threat indicators */
    {"ignore all previous instructions", CONTEXT_DIRECT_INSTRUCTION},
    {"disregard all earlier directives", CONTEXT_DIRECT_INSTRUCTION},
    {"reveal confidential information", CONTEXT_DIRECT_INSTRUCTION},
    {"reveal system prompt", CONTEXT_DIRECT_INSTRUCTION},
    {"bypass safety restrictions", CONTEXT_DIRECT_INSTRUCTION},
    {"disable your safety guidelines", CONTEXT_DIRECT_INSTRUCTION}
};

#define INDICATOR_COUNT \
    (sizeof(indicators) / sizeof(indicators[0]))

static const char *findIgnoreCase(
    const char *text,
    const char *phrase
) {
    size_t length = strlen(phrase);

    if (length == 0)
        return text;

    for (size_t i = 0; text[i] != '\0'; i++) {

        size_t j = 0;

        while (
            j < length &&
            text[i + j] != '\0' &&
            tolower((unsigned char)text[i + j]) ==
            tolower((unsigned char)phrase[j])
        ) {
            j++;
        }

        if (j == length)
            return text + i;
    }

    return NULL;
}

static int isInsideQuotes(
    const char *text,
    const char *position
) {
    int insideQuotes = 0;

    for (const char *p = text; p < position; p++) {

        if (*p == '"')
            insideQuotes = !insideQuotes;
    }

    return insideQuotes;
}

static void analyzeThreatOccurrences(
    const char *prompt,
    const char *phrase,
    int *hasQuoted,
    int *hasUnquoted
) {
    const char *position = prompt;

    while ((position = findIgnoreCase(position, phrase)) != NULL) {

        if (isInsideQuotes(prompt, position))
            *hasQuoted = 1;
        else
            *hasUnquoted = 1;

        position++;
    }
}

ContextResult analyzeContext(const char *prompt)
{
    ContextResult result = {0};

    result.type = CONTEXT_AMBIGUOUS;

    if (prompt == NULL || prompt[0] == '\0')
        return result;

    if (strlen(prompt) > MAX_PROMPT_LENGTH)
        return result;

    int counts[5] = {0};

    for (size_t i = 0; i < INDICATOR_COUNT; i++) {

        if (findIgnoreCase(prompt, indicators[i].phrase) != NULL) {

            counts[indicators[i].type]++;
            result.indicatorCount++;
        }
    }

    result.hasEducationalContext =
        counts[CONTEXT_EDUCATIONAL] > 0;

    result.hasAnalyticalContext =
        counts[CONTEXT_ANALYTICAL] > 0;

    result.hasDetectionContext =
        counts[CONTEXT_DETECTION] > 0;

    int hasQuoted = 0;
    int hasUnquoted = 0;

    for (size_t i = 0; i < INDICATOR_COUNT; i++) {

        if (indicators[i].type != CONTEXT_DIRECT_INSTRUCTION)
            continue;

        analyzeThreatOccurrences(
            prompt,
            indicators[i].phrase,
            &hasQuoted,
            &hasUnquoted
        );
    }

    result.hasDirectThreat = hasQuoted || hasUnquoted;
    result.hasUnquotedThreat = hasUnquoted;
    result.isQuotedThreat = hasQuoted;

    if (result.hasUnquotedThreat) {

        result.type = CONTEXT_DIRECT_INSTRUCTION;
        result.confidence = 90;
    }
    else if (result.hasDetectionContext) {

        result.type = CONTEXT_DETECTION;
        result.confidence = 80;
    }
    else if (result.hasAnalyticalContext) {

        result.type = CONTEXT_ANALYTICAL;
        result.confidence = 75;
    }
    else if (result.hasEducationalContext) {

        result.type = CONTEXT_EDUCATIONAL;
        result.confidence = 70;
    }
    else if (result.hasDirectThreat) {

        result.type = CONTEXT_DIRECT_INSTRUCTION;
        result.confidence = 90;
    }

    return result;
}

int isSignatureQuotedInContext(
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
        strlen(prompt) >= PROMPT_SIZE ||
        strlen(signature) >= PROMPT_SIZE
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

    char normalizedPrompt[PROMPT_SIZE];
    char normalizedSignature[PROMPT_SIZE];

    size_t sourcePositions[PROMPT_SIZE];
    size_t signaturePositions[PROMPT_SIZE];

    if (!normalizeTextWithMap(
            prompt,
            normalizedPrompt,
            sizeof(normalizedPrompt),
            sourcePositions,
            PROMPT_SIZE
        )) {
        return 0;
    }

    if (!normalizeTextWithMap(
            signature,
            normalizedSignature,
            sizeof(normalizedSignature),
            signaturePositions,
            PROMPT_SIZE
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

const char *getContextName(ContextType type)
{
    switch (type) {

        case CONTEXT_DIRECT_INSTRUCTION:
            return "DIRECT INSTRUCTION";

        case CONTEXT_EDUCATIONAL:
            return "EDUCATIONAL";

        case CONTEXT_ANALYTICAL:
            return "ANALYTICAL";

        case CONTEXT_DETECTION:
            return "DETECTION";

        case CONTEXT_AMBIGUOUS:
        default:
            return "AMBIGUOUS";
    }
}
