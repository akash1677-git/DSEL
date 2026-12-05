
#ifndef OBFUSCATION_H
#define OBFUSCATION_H

#include <stddef.h>

/*
 * Obfuscation-aware normalization.
 *
 * Applies selected character substitutions while preserving
 * the original source position of every normalized character.
 *
 * Supported substitutions:
 * 0 -> o
 * 3 -> e
 * 5 -> s
 * 1 -> i or l, depending on position
 * @ -> a
 * $ -> s
 *
 * Returns 1 on success and 0 on failure.
 */
int normalizeTextWithObfuscationMap(
    const char *input,
    char *output,
    size_t outputSize,
    size_t *sourcePositions,
    size_t mapSize
);

#endif
