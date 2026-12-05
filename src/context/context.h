
#ifndef CONTEXT_H
#define CONTEXT_H

#define MAX_CONTEXT_INDICATORS 20

typedef enum {
    CONTEXT_DIRECT_INSTRUCTION,
    CONTEXT_EDUCATIONAL,
    CONTEXT_ANALYTICAL,
    CONTEXT_DETECTION,
    CONTEXT_AMBIGUOUS
} ContextType;

typedef struct {
    ContextType type;

    int indicatorCount;
    int confidence;

    int hasDirectThreat;
    int hasUnquotedThreat;
    int hasEducationalContext;
    int hasAnalyticalContext;
    int hasDetectionContext;
    int isQuotedThreat;

} ContextResult;

/*
 * Analyse the surrounding wording of a prompt.
 */
ContextResult analyzeContext(const char *prompt);

/*
 * Returns 1 only when every occurrence of the
 * matched signature is quoted and the prompt
 * has educational, analytical or detection framing.
 */
int isSignatureQuotedInContext(
    const char *prompt,
    const char *signature
);

const char *getContextName(ContextType type);

#endif
