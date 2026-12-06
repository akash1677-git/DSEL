
#ifndef REPEATED_NORMALIZATION_H
#define REPEATED_NORMALIZATION_H

#include <stddef.h>

/*
 * Repeated-character normalization.
 * Collapses runs of three or more identical alphanumeric
 * characters into one character.
 * Preserves double characters and source-position mapping.
 *
 * Returns 1 on success and 0 on failure.
 */
int normalizeTextWithRepeatedCharactersMap(
    const char *input,
    char *output,
    size_t outputSize,
    size_t *sourcePositions,
    size_t mapSize
);

#endif
