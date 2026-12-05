
#include <stddef.h>
#include "scoring.h"

void initRiskConfig(RiskConfig *config) {

    if (config == NULL)
        return;

    config->injectionWeight = 40;
    config->credentialWeight = 60;
    config->blockThreshold = 60;
}

int validateRiskConfig(const RiskConfig *config) {

    if (config == NULL)
        return 0;

    if (config->injectionWeight < 0 ||
        config->credentialWeight < 0 ||
        config->blockThreshold <= 0) {
        return 0;
    }

    return 1;
}
