
#include <ctype.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "dsel_ml_classifier.h"
#include "dsel_ml_model.h"

#define DSEL_ML_MAX_TOKENS 2048
#define DSEL_ML_MAX_TOKEN_LENGTH 128
#define DSEL_ML_MAX_PROMPT_LENGTH 8192

typedef struct {
    char text[DSEL_ML_MAX_TOKEN_LENGTH];
} Token;

typedef struct {
    int index;
    double count;
} TermCount;

static int compareFeatureTerm(const char *term, const char *feature) {
    return strcmp(term, feature);
}

static int findFeature(const char *term) {
    size_t low = 0;
    size_t high = DSEL_ML_FEATURE_COUNT;

    while (low < high) {
        size_t mid = low + (high - low) / 2;
        int cmp = compareFeatureTerm(term, DSEL_ML_FEATURES[mid].term);

        if (cmp == 0)
            return (int)mid;
        if (cmp < 0)
            high = mid;
        else
            low = mid + 1;
    }

    return -1;
}

/*
 * Tokenize the prompt.
 * Oversized individual tokens are skipped instead of causing
 * the entire classification operation to fail.
 */
static int tokenize(const char *prompt, Token *tokens, int capacity) {
    int count = 0;
    size_t length = 0;
    int oversized = 0;

    char current[DSEL_ML_MAX_TOKEN_LENGTH];

    for (size_t i = 0; ; i++) {
        unsigned char ch = (unsigned char)prompt[i];

        if (isalnum(ch) || ch == '_') {
            if (!oversized) {
                if (length + 1 < sizeof(current)) {
                    current[length++] = (char)tolower(ch);
                } else {
                    oversized = 1;
                }
            }
        } else {
            if (length > 0 && !oversized) {
                if (count >= capacity)
                    return -1;

                current[length] = '\0';
                strcpy(tokens[count].text, current);
                count++;
            }

            length = 0;
            oversized = 0;

            if (ch == '\0')
                break;
        }
    }

    return count;
}

static int addTermCount(
    TermCount *counts,
    int *count,
    int capacity,
    int index
) {
    if (index < 0)
        return 1;

    for (int i = 0; i < *count; i++) {
        if (counts[i].index == index) {
            counts[i].count += 1.0;
            return 1;
        }
    }

    if (*count >= capacity)
        return 0;

    counts[*count].index = index;
    counts[*count].count = 1.0;
    (*count)++;

    return 1;
}

int dselMLPredict(const char *prompt, double *attack_probability) {
    if (prompt == NULL || attack_probability == NULL || prompt[0] == '\0')
        return 0;

    if (strlen(prompt) > DSEL_ML_MAX_PROMPT_LENGTH)
        return 0;

    Token tokens[DSEL_ML_MAX_TOKENS];
    TermCount counts[DSEL_ML_MAX_TOKENS * 2];

    int count = 0;

    int token_count = tokenize(prompt, tokens, DSEL_ML_MAX_TOKENS);

    if (token_count < 0)
        return 0;

    for (int i = 0; i < token_count; i++) {
        int index = findFeature(tokens[i].text);

        if (!addTermCount(
                counts,
                &count,
                DSEL_ML_MAX_TOKENS * 2,
                index
            ))
            return 0;

        if (i + 1 < token_count) {
            char bigram[DSEL_ML_MAX_TOKEN_LENGTH * 2 + 2];

            int written = snprintf(
                bigram,
                sizeof(bigram),
                "%s %s",
                tokens[i].text,
                tokens[i + 1].text
            );

            if (written < 0 || (size_t)written >= sizeof(bigram))
                return 0;

            index = findFeature(bigram);

            if (!addTermCount(
                    counts,
                    &count,
                    DSEL_ML_MAX_TOKENS * 2,
                    index
                ))
                return 0;
        }
    }

    double squared_norm = 0.0;
    double weighted_sum = DSEL_ML_INTERCEPT;

    for (int i = 0; i < count; i++) {
        int index = counts[i].index;
        double tf = counts[i].count;

        double tfidf =
            (1.0 + log(tf)) * DSEL_ML_FEATURES[index].idf;

        squared_norm += tfidf * tfidf;
        counts[i].count = tfidf;
    }

    if (squared_norm > 0.0) {
        double norm = sqrt(squared_norm);

        for (int i = 0; i < count; i++) {
            int index = counts[i].index;
            double normalized = counts[i].count / norm;

            weighted_sum +=
                normalized * DSEL_ML_FEATURES[index].weight;
        }
    }

    /* Numerically stable logistic sigmoid. */
    if (weighted_sum >= 0.0) {
        double z = exp(-weighted_sum);
        *attack_probability = 1.0 / (1.0 + z);
    } else {
        double z = exp(weighted_sum);
        *attack_probability = z / (1.0 + z);
    }

    return 1;
}
