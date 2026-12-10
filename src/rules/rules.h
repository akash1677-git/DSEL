#ifndef RULES_H
#define RULES_H

#include "hash_table.h"

/* v0.10 batch 1: 114 original + 128 additional signatures. */
#define INJECTION_RULE_COUNT 242

typedef struct {
    const char *pattern;
    const char *category;
} SecurityRule;

extern const SecurityRule injectionRules[INJECTION_RULE_COUNT];

/*
 * Returns:
 *  - Number of successfully inserted rules on success.
 *  - -1 if any rule fails to load.
 */
int loadSecurityRules(HashTable *ht);

#endif
