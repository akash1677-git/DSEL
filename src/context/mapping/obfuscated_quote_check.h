
#ifndef OBFUSCATED_QUOTE_CHECK_H
#define OBFUSCATED_QUOTE_CHECK_H

/*
 * Returns 1 only if:
 * - The prompt has educational, analytical or detection context.
 * - The obfuscated signature is present.
 * - Every occurrence is inside double quotation marks.
 *
 * Returns 0 otherwise.
 */
int isObfuscatedSignatureQuotedInContext(
    const char *prompt,
    const char *signature
);

#endif
