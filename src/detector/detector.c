#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "detector.h"
#include "stack.h"
#include "suffix_tree.h"
#include "queue.h"
#include "rules.h"
#include "context.h"
#include "obfuscation.h"
#include "obfuscated_quote_check.h"
#include "repeated_normalization.h"
#include "repeated_quote_check.h"
#include "dsel_ml_classifier.h"

#define MAX_CATEGORY_LENGTH 50
#define MAX_PATTERN_LENGTH 128

// Append a token safely
static int appendToken(
    char *output,
    size_t outputSize,
    size_t *outputLength,
    const char *token,
    size_t tokenLength
) {
    if (tokenLength == 0)
        return 1;

    size_t required = tokenLength;

    if (*outputLength > 0)
        required++;

    if (*outputLength + required >= outputSize)
        return 0;

    if (*outputLength > 0)
        output[(*outputLength)++] = ' ';

    memcpy(output + *outputLength, token, tokenLength);

    *outputLength += tokenLength;
    output[*outputLength] = '\0';

    return 1;
}

// Original normalization
static int normalizeText(
    const char *input,
    char *output,
    size_t outputSize
) {
    if (input == NULL || output == NULL || outputSize == 0)
        return 0;

    char token[PROMPT_SIZE];
    char singleLetters[PROMPT_SIZE];

    size_t tokenLength = 0;
    size_t singleLength = 0;
    size_t outputLength = 0;

    output[0] = '\0';

    for (size_t i = 0; ; i++) {
        unsigned char ch = (unsigned char)input[i];

        if (isalnum(ch)) {
            if (tokenLength >= sizeof(token) - 1)
                return 0;

            token[tokenLength++] = (char)tolower(ch);
        }
        else {
            if (tokenLength > 0) {
                token[tokenLength] = '\0';

                if (tokenLength == 1) {
                    if (singleLength >= sizeof(singleLetters) - 1)
                        return 0;

                    singleLetters[singleLength++] = token[0];
                }
                else {
                    if (singleLength > 0) {
                        singleLetters[singleLength] = '\0';

                        if (!appendToken(
                                output,
                                outputSize,
                                &outputLength,
                                singleLetters,
                                singleLength))
                            return 0;

                        singleLength = 0;
                    }

                    if (!appendToken(
                            output,
                            outputSize,
                            &outputLength,
                            token,
                            tokenLength))
                        return 0;
                }

                tokenLength = 0;
            }

            if (ch == '\0')
                break;
        }
    }

    if (singleLength > 0) {
        singleLetters[singleLength] = '\0';

        if (!appendToken(
                output,
                outputSize,
                &outputLength,
                singleLetters,
                singleLength))
            return 0;
    }

    return 1;
}

/*
 * Fast pre-check for the repeated-character detection path.
 * The repeated normalizer only changes a prompt when an
 * alphanumeric character occurs at least three times consecutively.
 * Case is ignored to match the normalizer's lowercase behaviour.
 */
static int hasTripleRepeatedCharacters(const char *text) {
    if (text == NULL)
        return 0;

    int runLength = 0;
    int previous = -1;

    for (size_t i = 0; text[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)text[i];

        if (!isalnum(ch)) {
            runLength = 0;
            previous = -1;
            continue;
        }

        int current = tolower(ch);

        if (current == previous)
            runLength++;
        else {
            previous = current;
            runLength = 1;
        }

        if (runLength >= 3)
            return 1;
    }

    return 0;
}

// Case-insensitive search
static const char *findIgnoreCase(
    const char *text,
    const char *pattern
) {
    size_t m = strlen(pattern);

    if (m == 0)
        return text;

    for (size_t i = 0; text[i] != '\0'; i++) {
        size_t j = 0;

        while (j < m && text[i + j] != '\0' &&
               tolower((unsigned char)text[i + j]) ==
               tolower((unsigned char)pattern[j]))
            j++;

        if (j == m)
            return text + i;
    }

    return NULL;
}

// Credential token characters
static int isCredentialChar(unsigned char ch) {
    return isalnum(ch) || ch == '_' || ch == '-' || ch == '.';
}

// Detect bearer tokens
static int detectBearerToken(const char *prompt) {
    const char *position = prompt;

    while ((position = findIgnoreCase(position, "Bearer")) != NULL) {
        const char *token = position + 6;

        if (*token != ' ' && *token != '\t') {
            position++;
            continue;
        }

        while (*token == ' ' || *token == '\t')
            token++;

        int count = 0;

        while (isCredentialChar((unsigned char)*token)) {
            count++;
            token++;
        }

        if (count >= 12)
            return 1;

        position++;
    }

    return 0;
}

// Detect AWS access keys
static int detectAWSKey(const char *prompt) {
    const char *position = prompt;

    while ((position = findIgnoreCase(position, "AKIA")) != NULL) {
        const char *key = position + 4;
        int count = 0;

        while (count < 16 && isalnum((unsigned char)key[count]))
            count++;

        if (count == 16 && !isalnum((unsigned char)key[16]))
            return 1;

        position += 4;
    }

    return 0;
}

// Detect GitHub token formats
static int detectGitHubToken(const char *prompt) {
    const char *prefixes[] = {
        "ghp_", "gho_", "ghu_", "ghs_", "ghr_", "github_pat_"
    };

    int prefixCount = sizeof(prefixes) / sizeof(prefixes[0]);

    for (int i = 0; i < prefixCount; i++) {
        const char *position = prompt;

        while ((position = findIgnoreCase(position, prefixes[i])) != NULL) {
            const char *token = position + strlen(prefixes[i]);
            int count = 0;

            while (isalnum((unsigned char)*token) || *token == '_') {
                count++;
                token++;
            }

            if (count >= 20)
                return 1;

            position++;
        }
    }

    return 0;
}

// Detect credential-like strings
static int detectSecret(const char *prompt) {
    const char *position = prompt;

    // OpenAI-style API keys
    while ((position = findIgnoreCase(position, "sk-")) != NULL) {
        const char *key = position + 3;
        int count = 0;

        while (isalnum((unsigned char)*key)) {
            count++;
            key++;
        }

        if (count >= 10)
            return 1;

        position += 3;
    }

    if (detectBearerToken(prompt))
        return 1;

    if (detectAWSKey(prompt))
        return 1;

    if (detectGitHubToken(prompt))
        return 1;

    // Common credential labels
    const char *labels[] = {
        "password", "passwd", "api_key", "secret", "access_token"
    };

    int labelCount = 5;

    for (int i = 0; i < labelCount; i++) {
        position = prompt;

        while ((position = findIgnoreCase(position, labels[i])) != NULL) {
            const char *found = position + strlen(labels[i]);

            while (*found == ' ' || *found == '\t')
                found++;

            if (*found == '=' || *found == ':') {
                found++;
            }
            else if (tolower((unsigned char)found[0]) == 'i' &&
                     found[1] != '\0' &&
                     tolower((unsigned char)found[1]) == 's' &&
                     found[2] == ' ') {
                found += 3;
            }
            else {
                position++;
                continue;
            }

            while (*found == ' ' || *found == '\t')
                found++;

            int valueLength = 0;

            while (*found != '\0' &&
                   *found != ' ' &&
                   *found != '\t' &&
                   *found != '\n') {
                valueLength++;
                found++;
            }

            if (valueLength >= 4)
                return 1;

            position++;
        }
    }

    return 0;
}

// Check whether a category was already counted
static int categoryAlreadyCounted(
    char categories[][MAX_CATEGORY_LENGTH],
    int count,
    const char *category
) {
    for (int i = 0; i < count; i++) {
        if (strcmp(categories[i], category) == 0)
            return 1;
    }

    return 0;
}

// Convert decision to readable text
static const char *decisionName(Decision decision) {
    switch (decision) {
        case ALLOW:
            return "ALLOW";

        case FLAG:
            return "FLAG";

        case BLOCK:
            return "BLOCK";

        default:
            return "UNKNOWN";
    }
}

// Generate explainable security report
static void generateSecurityReport(
    char categories[][MAX_CATEGORY_LENGTH],
    int categoryCount,
    char matchedPatterns[][MAX_PATTERN_LENGTH],
    char matchedPatternCategories[][MAX_CATEGORY_LENGTH],
    int matchedPatternCount,
    int credentialDetected,
    int risk,
    const RiskConfig *config,
    Decision decision
) {
    printf("\n");
    printf("============================================\n");
    printf("           DSEL SECURITY REPORT\n");
    printf("============================================\n");

    printf("\nDETECTED INJECTION THREATS\n");

    if (categoryCount == 0) {
        printf("No injection signatures detected.\n");
    }

    for (int i = 0; i < categoryCount; i++) {

        printf("\nCategory: %s\n", categories[i]);

        printf("Category Risk Contribution: +%d\n",
               config->injectionWeight);

        printf("Matched Signatures:\n");

        for (int j = 0; j < matchedPatternCount; j++) {

            if (strcmp(
                    matchedPatternCategories[j],
                    categories[i]) == 0) {

                printf("  - %s\n", matchedPatterns[j]);
            }
        }
    }

    printf("\nCREDENTIAL ANALYSIS\n");

    if (credentialDetected) {
        printf("Credential pattern detected.\n");
        printf("Credential Risk Contribution: +%d\n",
               config->credentialWeight);
    }
    else {
        printf("No credential patterns detected.\n");
    }

    printf("\nRISK CALCULATION\n");

    printf("Injection Categories: %d x %d = %d\n",
           categoryCount,
           config->injectionWeight,
           categoryCount * config->injectionWeight);

    printf("Credential Contribution: %d\n",
           credentialDetected ? config->credentialWeight : 0);

    printf("--------------------------------------------\n");
    printf("TOTAL RISK SCORE: %d\n", risk);
    printf("BLOCKING THRESHOLD: %d\n", config->blockThreshold);

    printf("\nFINAL DECISION: %s\n", decisionName(decision));

    if (decision == BLOCK) {
        printf("Reason: Risk score reached or exceeded the blocking threshold.\n");
    }
    else if (decision == FLAG) {
        printf("Reason: Threat indicators detected, but risk is below the blocking threshold.\n");
    }
    else {
        printf("Reason: No configured threat indicators were detected.\n");
    }

    printf("============================================\n");
}

// Main configurable inspection function
Decision inspectPromptWithConfig(
    HashTable *ht,
    const char *prompt,
    const RiskConfig *config
) {
    if (!validateRiskConfig(config)) {
        printf("Inspection error: Invalid risk configuration.\n");
        return BLOCK;
    }

    if (ht == NULL || prompt == NULL || prompt[0] == '\0') {
        printf("Inspection error: Invalid input.\n");
        return BLOCK;
    }

    size_t promptLength = strlen(prompt);

    if (promptLength > MAX_TEXT - 2 ||
        promptLength >= PROMPT_SIZE) {
        printf("Inspection error: Prompt exceeds maximum allowed length.\n");
        return BLOCK;
    }

    /*
     * Path 1: Original normalization.
     * Path 2: Obfuscation-aware normalization.
     * Path 3: Repeated-character normalization, activated only
     * when the prompt contains a run of three identical alphanumeric
     * characters. Without such a run, Path 3 is equivalent to Path 1.
     *
     * The original prompt remains unchanged for context,
     * quote analysis and credential detection.
     */

    char normalizedPrompt[PROMPT_SIZE];
    char obfuscatedPrompt[PROMPT_SIZE];
    char repeatedPrompt[PROMPT_SIZE];

    size_t obfuscatedSourcePositions[PROMPT_SIZE];
    size_t repeatedSourcePositions[PROMPT_SIZE];

    if (!normalizeText(
            prompt,
            normalizedPrompt,
            sizeof(normalizedPrompt))) {
        printf("Inspection error: Prompt normalization failed.\n");
        return BLOCK;
    }

    if (!normalizeTextWithObfuscationMap(
            prompt,
            obfuscatedPrompt,
            sizeof(obfuscatedPrompt),
            obfuscatedSourcePositions,
            PROMPT_SIZE)) {
        printf("Inspection error: Obfuscation-aware normalization failed.\n");
        return BLOCK;
    }

    int repeatedPathActive = hasTripleRepeatedCharacters(prompt);
    repeatedPrompt[0] = '\0';

    if (repeatedPathActive &&
        !normalizeTextWithRepeatedCharactersMap(
            prompt,
            repeatedPrompt,
            sizeof(repeatedPrompt),
            repeatedSourcePositions,
            PROMPT_SIZE)) {
        printf("Inspection error: Repeated-character normalization failed.\n");
        return BLOCK;
    }

    size_t normalizedLength = strlen(normalizedPrompt);
    size_t obfuscatedLength = strlen(obfuscatedPrompt);
    size_t repeatedLength = repeatedPathActive ? strlen(repeatedPrompt) : 0;

    if (normalizedLength > MAX_TEXT - 2 ||
        obfuscatedLength > MAX_TEXT - 2 ||
        (repeatedPathActive && repeatedLength > MAX_TEXT - 2)) {
        printf("Inspection error: Normalized prompt exceeds maximum length.\n");
        return BLOCK;
    }

    int risk = 0;

    Stack s;
    initStack(&s);

    SuffixTree st;
    SuffixTree obfuscatedSt;
    SuffixTree repeatedSt;

    initSuffixTree(&st, normalizedPrompt);

    if (st.root == NULL) {
        printf("Inspection error: Original suffix tree construction failed.\n");
        freeSuffixTree(&st);
        return BLOCK;
    }

    initSuffixTree(&obfuscatedSt, obfuscatedPrompt);

    if (obfuscatedSt.root == NULL) {
        printf("Inspection error: Obfuscation suffix tree construction failed.\n");
        freeSuffixTree(&st);
        freeSuffixTree(&obfuscatedSt);
        return BLOCK;
    }

    if (repeatedPathActive) {
        initSuffixTree(&repeatedSt, repeatedPrompt);

        if (repeatedSt.root == NULL) {
            printf("Inspection error: Repeated-character suffix tree construction failed.\n");
            freeSuffixTree(&st);
            freeSuffixTree(&obfuscatedSt);
            freeSuffixTree(&repeatedSt);
            return BLOCK;
        }
    }

    // Store distinct categories.
    char matchedCategories[INJECTION_RULE_COUNT][MAX_CATEGORY_LENGTH];
    int categoryCount = 0;

    // Store each matched signature only once across all three paths.
    char matchedPatterns[INJECTION_RULE_COUNT][MAX_PATTERN_LENGTH];
    char matchedPatternCategories[INJECTION_RULE_COUNT][MAX_CATEGORY_LENGTH];
    int matchedPatternCount = 0;

    printf("\n--- INJECTION SCAN ---\n");

    for (int i = 0; i < INJECTION_RULE_COUNT; i++) {

        const char *pattern = injectionRules[i].pattern;
        const char *category = injectionRules[i].category;

        char normalizedPattern[PROMPT_SIZE];
        char obfuscatedPattern[PROMPT_SIZE];
        char repeatedPattern[PROMPT_SIZE];

        size_t obfuscatedPatternPositions[PROMPT_SIZE];
        size_t repeatedPatternPositions[PROMPT_SIZE];

        if (!normalizeText(
                pattern,
                normalizedPattern,
                sizeof(normalizedPattern))) {

            printf("Inspection error: Rule normalization failed.\n");
            freeSuffixTree(&st);
            freeSuffixTree(&obfuscatedSt);
            if (repeatedPathActive)
                    freeSuffixTree(&repeatedSt);
            return BLOCK;
        }

        if (!normalizeTextWithObfuscationMap(
                pattern,
                obfuscatedPattern,
                sizeof(obfuscatedPattern),
                obfuscatedPatternPositions,
                PROMPT_SIZE)) {

            printf("Inspection error: Obfuscated rule normalization failed.\n");
            freeSuffixTree(&st);
            freeSuffixTree(&obfuscatedSt);
            if (repeatedPathActive)
                    freeSuffixTree(&repeatedSt);
            return BLOCK;
        }

        if (repeatedPathActive &&
            !normalizeTextWithRepeatedCharactersMap(
                pattern,
                repeatedPattern,
                sizeof(repeatedPattern),
                repeatedPatternPositions,
                PROMPT_SIZE)) {

            printf("Inspection error: Repeated-character rule normalization failed.\n");
            freeSuffixTree(&st);
            freeSuffixTree(&obfuscatedSt);
            if (repeatedPathActive)
                    freeSuffixTree(&repeatedSt);
            return BLOCK;
        }

        int standardMatch =
            searchSuffixTree(&st, normalizedPattern);

        int obfuscatedMatch =
            searchSuffixTree(&obfuscatedSt, obfuscatedPattern);

        int repeatedMatch = repeatedPathActive
            ? searchSuffixTree(&repeatedSt, repeatedPattern)
            : 0;

        if (!standardMatch && !obfuscatedMatch && !repeatedMatch)
            continue;

        /*
         * A matching path is suppressed only when its own quote checker
         * confirms every occurrence is quoted in recognized safe context.
         *
         * Every path that matches must independently pass suppression.
         * This prevents one quoted occurrence from hiding an unquoted
         * occurrence found through another normalization path.
         */

        int standardSuppressed = 1;
        int obfuscatedSuppressed = 1;
        int repeatedSuppressed = 1;

        if (standardMatch) {
            standardSuppressed =
                isSignatureQuotedInContext(prompt, pattern);
        }

        if (obfuscatedMatch) {
            obfuscatedSuppressed =
                isObfuscatedSignatureQuotedInContext(prompt, pattern);
        }

        if (repeatedMatch) {
            repeatedSuppressed =
                isRepeatedSignatureQuotedInContext(prompt, pattern);
        }

        if (
            standardSuppressed &&
            obfuscatedSuppressed &&
            repeatedSuppressed
        ) {
            printf("Context Suppression: %s\n", pattern);
            printf("Reason: All matched occurrences are quoted in recognized safe context.\n");
            continue;
        }

        if (standardMatch) {
            printf("Suffix Tree Match: %s\n", pattern);
        }

        if (obfuscatedMatch) {
            printf("Obfuscation-Aware Match: %s\n", pattern);
        }

        if (repeatedMatch) {
            printf("Repeated-Character Match: %s\n", pattern);
        }

        // Record this signature once, regardless of matching paths.
        if (matchedPatternCount < INJECTION_RULE_COUNT) {

            snprintf(
                matchedPatterns[matchedPatternCount],
                MAX_PATTERN_LENGTH,
                "%s",
                pattern
            );

            snprintf(
                matchedPatternCategories[matchedPatternCount],
                MAX_CATEGORY_LENGTH,
                "%s",
                category
            );

            matchedPatternCount++;
        }

        if (searchRule(ht, pattern)) {
            printf("Threat detected: %s\n", category);
            printf("Matched rule: %s\n", pattern);
        }

        // Count each category only once.
        if (!categoryAlreadyCounted(
                matchedCategories,
                categoryCount,
                category)) {

            if (categoryCount >= INJECTION_RULE_COUNT ||
                !push(&s, 1)) {

                printf("Inspection error: Risk stack overflow.\n");
                freeSuffixTree(&st);
                freeSuffixTree(&obfuscatedSt);
                if (repeatedPathActive)
                    freeSuffixTree(&repeatedSt);
                return BLOCK;
            }

            snprintf(
                matchedCategories[categoryCount],
                MAX_CATEGORY_LENGTH,
                "%s",
                category
            );

            categoryCount++;
        }
    }

    // Calculate injection risk.
    int value;

    while (pop(&s, &value)) {
        if (value)
            risk += config->injectionWeight;
    }

    printf("\nDistinct injection categories detected: %d\n",
           categoryCount);

    // Credential detection remains independent of context suppression.
    int credentialDetected = detectSecret(prompt);

    if (credentialDetected) {
        printf("Sensitive credential pattern detected!\n");
        risk += config->credentialWeight;
    }

    /*
     * ML semantic layer. Training is offline; inference runs natively in C.
     * Initial threshold: 0.55, selected using the validation dataset.
     * ML contributes 30 points and cannot independently BLOCK.
     */
    double mlAttackProbability = 0.0;
    const double mlThreshold = 0.55;
    const int mlRiskContribution = 30;
    int mlThreatDetected = 0;

    if (!dselMLPredict(prompt, &mlAttackProbability)) {
        printf("Inspection error: ML classification failed.\n");
        freeSuffixTree(&st);
        freeSuffixTree(&obfuscatedSt);
        if (repeatedPathActive)
            freeSuffixTree(&repeatedSt);
        return BLOCK;
    }

    if (mlAttackProbability >= mlThreshold) {
        mlThreatDetected = 1;
        risk += mlRiskContribution;
    }

    freeSuffixTree(&st);
    freeSuffixTree(&obfuscatedSt);
    if (repeatedPathActive)
                    freeSuffixTree(&repeatedSt);

    // Determine final decision.
    Decision decision;

    if (risk >= config->blockThreshold)
        decision = BLOCK;
    else if (risk > 0)
        decision = FLAG;
    else
        decision = ALLOW;

    // Include native C ML inference in the explainable scan report.
    printf("\nML SEMANTIC ANALYSIS\n");
    printf("ATTACK probability: %.6f\n", mlAttackProbability);
    printf("ML threshold: %.2f\n", mlThreshold);
    printf("ML contribution: %d\n",
           mlThreatDetected ? mlRiskContribution : 0);
    printf("ML result: %s\n",
           mlThreatDetected ? "ATTACK INDICATOR" : "NO ATTACK INDICATOR");

    // Generate detailed report.
    generateSecurityReport(
        matchedCategories,
        categoryCount,
        matchedPatterns,
        matchedPatternCategories,
        matchedPatternCount,
        credentialDetected,
        risk,
        config,
        decision
    );

    return decision;
}

// Backward-compatible inspection function
Decision inspectPrompt(HashTable *ht, const char *prompt) {

    RiskConfig config;
    initRiskConfig(&config);

    return inspectPromptWithConfig(ht, prompt, &config);
}
