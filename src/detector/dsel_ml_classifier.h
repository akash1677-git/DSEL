#ifndef DSEL_ML_CLASSIFIER_H
#define DSEL_ML_CLASSIFIER_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Returns 1 on successful classification, 0 on invalid input.
 * attack_probability is in [0, 1].
 * The model is trained offline in Python; inference is performed in C.
 */
int dselMLPredict(const char *prompt, double *attack_probability);

#ifdef __cplusplus
}
#endif

#endif
