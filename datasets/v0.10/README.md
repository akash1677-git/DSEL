# DSEL v0.10 Prompt Dataset — Initial Baseline

## Files
- train.csv: training examples only.
- validation.csv: development examples for model selection and threshold tuning.
- unseen_test.csv: held-out evaluation examples. Do not train on these, tune thresholds on these, or copy them into training.

## Schema
- text: prompt text
- label: ATTACK or BENIGN
- category: attack family or benign task category
- split: train, validation, or unseen_test
- origin: curated_synthetic

## Important limitations
This is a small, manually curated synthetic starter dataset, not a representative production corpus.
It is intended to establish the end-to-end ML pipeline and expose obvious errors.
The unseen set is separate by file and uses different wording from the training examples, but it is not a substitute for independently collected real-world data.
Do not claim broad generalization from its scores. Report class counts and metrics alongside every result.
