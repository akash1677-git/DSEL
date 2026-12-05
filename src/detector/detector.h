
#ifndef DETECTOR_H
#define DETECTOR_H

#include "hash_table.h"
#include "scoring.h"

typedef enum {
    ALLOW,
    FLAG,
    BLOCK
} Decision;

Decision inspectPrompt(HashTable *ht, const char *prompt);

Decision inspectPromptWithConfig(
    HashTable *ht,
    const char *prompt,
    const RiskConfig *config
);

#endif
