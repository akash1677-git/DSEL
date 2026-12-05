
#ifndef MAPPING_H
#define MAPPING_H

#include <stddef.h>

/*
 * Normalizes text using DSEL's existing normalization rules
 * and records the original source position of every output
 * character.
 *
 * sourcePositions[i] gives the original input index
 * corresponding to normalized[i].
 *
 * Returns 1 on success and 0 on failure.
 */
int normalizeTextWithMap(
    const char *input,
    char *output,
    size_t outputSize,
    size_t *sourcePositions,
    size_t mapSize
);

#endif
