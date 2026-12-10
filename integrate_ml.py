from pathlib import Path

path = Path("src/detector/detector.c")
if not path.exists():
    raise SystemExit("ERROR: Run this script from the DSELG project root.")

source = path.read_text(encoding="utf-8")
if '#include "dsel_ml_classifier.h"' in source:
    raise SystemExit("STOP: ML include already exists. No changes made.")

def replace_once(old, new, label):
    global source
    count = source.count(old)
    if count != 1:
        raise SystemExit(
            f"ERROR: Expected exactly one match for {label}; found {count}. "
            "No changes were written."
        )
    source = source.replace(old, new, 1)

include_anchor = '#include "repeated_quote_check.h"'
if source.count(include_anchor) != 1:
    raise SystemExit("ERROR: Expected exactly one repeated_quote_check include. No changes made.")
source = source.replace(
    include_anchor,
    include_anchor + '\n#include "dsel_ml_classifier.h"',
    1
)

old_block = '''    int credentialDetected = detectSecret(prompt);

    if (credentialDetected) {
        printf("Sensitive credential pattern detected!\\n");
        risk += config->credentialWeight;
    }

    freeSuffixTree(&st);'''

new_block = '''    int credentialDetected = detectSecret(prompt);

    if (credentialDetected) {
        printf("Sensitive credential pattern detected!\\n");
        risk += config->credentialWeight;
    }

    /*
     * ML semantic layer. Training is offline; inference runs natively in C.
     * Initial threshold: 0.55, selected using the validation dataset.
     * ML contributes 30 points and cannot independently BLOCK.
     */
    double mlAttackProbability = 0.0;
    const double mlThreshold = 0.55;
    const int mlRiskContribution = 30;
    int mlThreatDetected = 0;

    if (!dselMLPredict(prompt, &mlAttackProbability)) {
        printf("Inspection error: ML classification failed.\\n");
        freeSuffixTree(&st);
        freeSuffixTree(&obfuscatedSt);
        if (repeatedPathActive)
            freeSuffixTree(&repeatedSt);
        return BLOCK;
    }

    if (mlAttackProbability >= mlThreshold) {
        mlThreatDetected = 1;
        risk += mlRiskContribution;
    }

    freeSuffixTree(&st);'''

replace_once(old_block, new_block, "credential detection / ML inference insertion")

old_report = '''    // Generate detailed report.
    generateSecurityReport(
        matchedCategories,'''

new_report = '''    // Include native C ML inference in the explainable scan report.
    printf("\\nML SEMANTIC ANALYSIS\\n");
    printf("ATTACK probability: %.6f\\n", mlAttackProbability);
    printf("ML threshold: %.2f\\n", mlThreshold);
    printf("ML contribution: %d\\n",
           mlThreatDetected ? mlRiskContribution : 0);
    printf("ML result: %s\\n",
           mlThreatDetected ? "ATTACK INDICATOR" : "NO ATTACK INDICATOR");

    // Generate detailed report.
    generateSecurityReport(
        matchedCategories,'''

replace_once(old_report, new_report, "ML report insertion")

backup = path.with_name("detector.c.pre_ml")
if backup.exists():
    raise SystemExit(
        "STOP: src/detector/detector.c.pre_ml already exists. "
        "No changes made. Inspect that backup before proceeding."
    )

original = path.read_text(encoding="utf-8")
backup.write_text(original, encoding="utf-8")
path.write_text(source, encoding="utf-8", newline="")

print("Hybrid ML integration applied successfully.")
print("Original preserved at src/detector/detector.c.pre_ml")
print("ML threshold: 0.55")
print("ML risk contribution: +30")
