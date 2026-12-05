
#ifndef SCORING_H
#define SCORING_H

typedef struct {
    int injectionWeight;
    int credentialWeight;
    int blockThreshold;
} RiskConfig;

void initRiskConfig(RiskConfig *config);

int validateRiskConfig(const RiskConfig *config);

#endif
