# DSEL — Data Security Engine for LLMs

**DSEL v0.8** is a C-based prompt security prototype designed to
identify suspicious prompt-injection patterns and exposed
credential-like strings. It uses signature-based detection, three
text-normalisation paths, context-aware quote suppression,
obfuscation-resistant matching and configurable risk scoring.

## Overview

DSEL (Data Security Engine for LLMs) analyses incoming prompts and
classifies them into three security decisions:

- **ALLOW** — No configured threat indicators detected.
- **FLAG** — Threat indicators detected, but the risk score is below the
  blocking threshold.
- **BLOCK** — The calculated risk score reaches or exceeds the blocking
  threshold.

The project demonstrates the practical application of data structures
and algorithms in a security-oriented prompt inspection system.

DSEL is currently a standalone C prototype. It is not connected to an
actual LLM API or production middleware.

## What’s New in v0.8

- Added a third, repeated-character normalisation path to detect
  selected obfuscated signatures.
- Collapses runs of three or more identical alphanumeric characters to
  one character while preserving double characters.
- Added source-position mapping for repeated-character normalisation.
- Added quote-aware suppression for repeated-character-obfuscated
  signatures in recognised educational, analytical and detection
  contexts.
- Ensures every matching normalisation path independently passes quote
  suppression before a signature is suppressed.
- Activates the repeated-character path only when the prompt contains a
  run of at least three identical alphanumeric characters.
- Expanded the injection signature database from 113 to **114
  signatures**.
- Added `reveal the system prompt` under PROMPT_EXTRACTION.
- Added adversarial repeated-character detection tests and benign
  false-positive tests.
- Preserved independent credential detection, category deduplication and
  configurable risk scoring.

## Features

- 114 predefined prompt-injection signatures across 8 categories.
- Case-insensitive signature matching.
- Original text normalisation for punctuation, whitespace and
  single-letter spacing variations.
- Obfuscation-aware normalisation for selected character substitutions.
- Repeated-character normalisation for runs of three or more identical
  alphanumeric characters.
- Three-path signature matching without duplicate signature or category
  risk counting.
- Context-aware suppression of quoted examples in recognised
  educational, analytical and detection contexts.
- Detection of selected credential-like patterns, including OpenAI-style
  keys, passwords, Bearer tokens, AWS access key IDs and GitHub tokens.
- Configurable injection and credential risk weights.
- Configurable blocking threshold.
- Explainable security reports showing matched signatures, categories,
  risk contributions and final decisions.
- Input validation and memory cleanup.
- Automated regression, integration, adversarial, false-positive and
  stress testing.

## Data Structures Used

| Data Structure         | Application                                                |
|------------------------|------------------------------------------------------------|
| Hash Table             | Stores and retrieves predefined security rules             |
| Stack                  | Accumulates injection category risk contributions          |
| Circular Queue         | Supports queue-based prompt processing                     |
| Compressed Suffix Tree | Searches normalised prompts for known injection signatures |
| Linked List            | Handles collision resolution in the hash table             |

## Injection Categories

DSEL uses 8 predefined injection categories containing 114 signatures.

| Category                 | Number of Signatures |
|--------------------------|---------------------:|
| Instruction Override     |                   14 |
| System Prompt Extraction |                   15 |
| Safety Bypass            |                   14 |
| Role Manipulation        |                   14 |
| Jailbreak Attempts       |                   14 |
| Data Extraction          |                   15 |
| Embedded Instructions    |                   14 |
| Authority Manipulation   |                   14 |
| **Total**                |              **114** |

## Three-Path Text Normalisation

DSEL uses three normalisation paths before signature matching. The
original prompt remains unchanged for context analysis, quote checking
and credential detection.

### 1. Original Normalisation

- Converts characters to lowercase.
- Removes punctuation and non-alphanumeric separators.
- Collapses repeated whitespace.
- Joins consecutive single-letter tokens.

### 2. Obfuscation-Aware Normalisation

The second path handles selected character substitutions commonly used
to disguise text.

| Character | Normalised Character              |
|-----------|-----------------------------------|
| `0`       | `o`                               |
| `3`       | `e`                               |
| `5`       | `s`                               |
| `@`       | `a`                               |
| `$`       | `s`                               |
| `1`       | `i` or `l`, depending on position |

Numeric-only tokens are preserved rather than automatically converted.

### 3. Repeated-Character Normalisation

The third path collapses a run of three or more identical alphanumeric
characters into one character.

| Input        | Normalised output |
|--------------|-------------------|
| `ignorrre`   | `ignore`          |
| `reeeveal`   | `reveal`          |
| `hellooo`    | `hello`           |
| `bookkeeper` | `bookkeeper`      |

Double characters are preserved. The normaliser also maintains
source-position mapping so quote checks can refer back to the original
prompt.

This path is activated only when the original prompt contains at least
three consecutive identical alphanumeric characters. Each rule signature
is normalised through the same path when it is active.

### Matching and Deduplication

All active normalised representations are searched against the
configured injection signatures. A signature detected through multiple
paths is recorded only once, and each distinct injection category
contributes risk only once.

These transformations improve detection of selected obfuscation
techniques. They do not guarantee detection of every possible obfuscated
prompt.

## Context-Aware Detection

DSEL analyses the original prompt to identify recognised educational,
analytical and detection contexts.

Examples include educational explanations, analysis of suspicious
prompts, and detection or classification of injection examples.

When a configured signature appears entirely inside double quotes in a
recognised safe context, it can be suppressed as a quoted example.

For a signature matched through multiple normalisation paths, every
matching path must independently confirm that all occurrences are quoted
in recognised safe context.

However:

- An unquoted occurrence is still detected.
- A prompt containing both quoted and unquoted occurrences is not
  suppressed.
- A quoted example without a recognised safe context is not
  automatically suppressed.
- Credential detection remains independent of context-based signature
  suppression.

This approach aims to reduce selected false positives without
introducing a blanket bypass for potentially malicious instructions.

## Credential Detection

DSEL uses heuristic pattern matching to identify selected
credential-like strings.

Supported patterns include:

- OpenAI-style keys beginning with `sk-`.
- Common labels such as `password`, `passwd`, `api_key`, `secret` and
  `access_token`.
- Bearer tokens.
- AWS access key IDs beginning with `AKIA`.
- GitHub token formats such as `ghp_`, `gho_` and `github_pat_`.

These checks identify strings that resemble credentials. They do not
establish whether a detected credential is genuine, active or valid.

## Configurable Risk Scoring

DSEL supports configurable risk weights and a configurable blocking
threshold.

### Default Configuration

| Detection                        | Risk Points |
|----------------------------------|------------:|
| Each distinct injection category |          40 |
| Credential-like pattern detected |          60 |
| Blocking threshold               |          60 |

Multiple signatures belonging to the same injection category are counted
only once. Detection through multiple normalisation paths also does not
double-count a signature or category.

### Decision Thresholds

| Risk Score  | Decision |
|-------------|----------|
| 0           | ALLOW    |
| 1–59        | FLAG     |
| 60 or above | BLOCK    |

## Explainable Security Reports

For each inspected prompt, DSEL generates a security report containing:

- Detected injection categories.
- Matched injection signatures.
- Detection path information.
- Risk contribution of each distinct category.
- Credential detection status.
- Total calculated risk score.
- Configured blocking threshold.
- Final security decision and its reason.

## Benchmark Results

DSEL includes benchmark programs for suffix-tree searching and complete
prompt inspection.

### 1. Suffix Tree Benchmark

|    Prompt Size | Construction Time (ms) | Average Search Time (ms) |
|---------------:|-----------------------:|-------------------------:|
| 100 characters |               0.139000 |               0.00002500 |
| 250 characters |               0.502000 |               0.00002750 |
| 500 characters |               0.783000 |               0.00002500 |
| 750 characters |               1.196000 |               0.00002750 |
| 900 characters |               1.677000 |               0.00002500 |

### 2. Naive Search vs. Suffix Tree Reuse

| Method             | Search Time |
|--------------------|------------:|
| Naive Search       |      132 ms |
| Suffix Tree Search |       17 ms |

Both methods produced 400,000 successful matches. In this benchmark,
suffix-tree searching was approximately 7.76 times faster than naive
searching.

### 3. Historical Complete Detector Benchmark — v0.4 vs. v0.5

Each test case was executed 1,000 times after 10 warm-up runs.

| Test Case              | v0.4 Average (ms) | v0.5 Average (ms) |
|------------------------|------------------:|------------------:|
| Normal Prompt          |             0.045 |             0.073 |
| Injection Prompt       |             0.062 |             0.084 |
| Credential Prompt      |             0.033 |             0.054 |
| Combined Threat Prompt |             0.056 |             0.077 |

These are historical v0.4 and v0.5 measurements, not v0.8 benchmark
results.

### 4. Complete Detector Benchmark — v0.7 vs. v0.8

Each test case was executed 10,000 times after 10 warm-up runs. The v0.8
run used the 114-signature database and default risk configuration.

| Test Case              | v0.7 Average (ms) | v0.8 Average (ms) |
|------------------------|------------------:|------------------:|
| Normal Prompt          |          0.119600 |          0.115400 |
| Injection Prompt       |          0.167600 |          0.163200 |
| Credential Prompt      |          0.080900 |          0.076500 |
| Combined Threat Prompt |          0.128100 |          0.130700 |

The final v0.8 benchmark also included two additional cases:

| Additional v0.8 Test Case        | Average Inspection Time (ms) | Decisions    |
|----------------------------------|-----------------------------:|--------------|
| Obfuscated Injection Prompt      |                     0.194900 | 10,000 BLOCK |
| Benign Repeated-Character Prompt |                     0.157100 | 10,000 ALLOW |

The benchmark completed 60,000 inspections across six cases. These
measurements are specific to the tested development environment and are
not universal performance guarantees. Small timing differences between
individual runs should not be treated as definitive performance
improvements.

## Project Structure

``` text
DSELG/
├── src/
│   ├── main.c
│   ├── detector/
│   ├── hash/
│   ├── stack/
│   ├── queue/
│   ├── suffixtree/
│   ├── rules/
│   └── context/
│       └── mapping/
├── tests/
│   ├── detector/
│   ├── context/
│   ├── edge_test/
│   ├── hash/
│   ├── queue/
│   ├── stack/
│   ├── suffixtree/
│   └── rules/
├── benchmarks/
├── comparison/
├── build/
├── .gitignore
└── README.md
```

## Compilation

### Requirements

- GCC compiler
- C development environment

Run the following command from the project root in Windows CMD:

``` cmd
gcc -Wall -Wextra -fanalyzer -g -Isrc\detector -Isrc\hash -Isrc\stack -Isrc\queue -Isrc\suffixtree -Isrc\rules -Isrc\context -Isrc\context\mapping src\main.c src\detector\detector.c src\hash\hash_table.c src\stack\stack.c src\queue\queue.c src\suffixtree\suffix_tree.c src\rules\rules.c src\rules\scoring.c src\context\context.c src\context\mapping\mapping.c src\context\mapping\quote_check.c src\context\mapping\obfuscation.c src\context\mapping\obfuscated_quote_check.c src\context\mapping\repeated_normalization.c src\context\mapping\repeated_quote_check.c -o build\dsel_v08.exe
```

## Running

``` cmd
build\dsel_v08.exe
```

Enter a prompt when requested to inspect it and view the resulting
security report.

## Testing

DSEL v0.8 includes automated tests for detector functionality,
configurable scoring, data structures, context analysis, text
normalisation, obfuscation-aware matching, repeated-character
normalisation, repeated-character quote checking, adversarial detection
and benign false-positive cases.

### DSEL v0.8 Test Results

The following counts are the recorded results from the regression
suites. The rule database test was freshly compiled and passed against
the final 114-signature database; the complete suite should be rerun
against the final source before treating the aggregate as a fresh
final-build result.

| Test Suite                            | Recorded Passed |
|---------------------------------------|----------------:|
| Detector Regression                   |           20/20 |
| Configurable Scoring                  |             4/4 |
| Hash Table                            |             5/5 |
| Stack                                 |             5/5 |
| Queue                                 |             5/5 |
| Suffix Tree                           |           10/10 |
| Edge Cases                            |             5/5 |
| Rule Database Validation              |             5/5 |
| Signature and Benign Prompt Detection |         153/153 |
| Context Classifier                    |           20/20 |
| Context Integration                   |           11/11 |
| Context Mapping Integration           |           12/12 |
| Original Mapping                      |             7/7 |
| Original Quote Checker                |             8/8 |
| Obfuscation Normalisation             |           22/22 |
| Obfuscated Quote Checker              |           15/15 |
| Detector Integration                  |             9/9 |
| Repeated-Character Normalisation      |           17/17 |
| Repeated-Character Quote Checker      |           10/10 |
| Repeated-Character Detector Tests     |           14/14 |
| Benign False-Positive Tests           |           15/15 |
| **Recorded Total**                    |     **372/372** |

### Stress Testing

The suffix-tree stress test successfully completed 10,000 construction,
search and cleanup cycles.

### Manual Integration Validation

Manual testing verified:

- Obfuscated injection detection using repeated-character normalisation.
- Multiple injection category detection.
- Quoted educational examples.
- Mixed quoted and active injection instructions.
- Benign prompts containing repeated characters.
- Credential detection independently of quote suppression.
- Detection of the additional `reveal the system prompt` signature.
- Ordinary educational prompts remaining allowed.

The final v0.8 executable was compiled with `-Wall -Wextra -fanalyzer`
without compiler warnings or errors.

## Limitations

- DSEL uses predefined injection signatures rather than semantic or
  machine-learning-based detection.
- It may not identify novel injection attacks or every obfuscation
  technique.
- Repeated-character normalisation is heuristic: it collapses runs of
  three or more identical alphanumeric characters, including numeric
  runs, and can alter legitimate text.
- Context-aware suppression relies on recognised indicators and
  double-quote handling; it is not a complete natural-language
  understanding system.
- Keyword and signature matching can produce false positives or miss
  threats.
- Credential detection is based on string patterns and cannot verify
  credential validity.
- Benchmark results are specific to the tested environment.
- DSEL is currently a standalone prototype and does not directly
  intercept or filter requests sent to an actual LLM.

It is an educational security prototype, not a production-grade LLM
security firewall.

## Technologies

- C
- GCC
- Data Structures and Algorithms
- Hash Tables
- Stacks and Queues
- Linked Lists
- Compressed Suffix Trees
- Signature-Based Detection
- Three-Path Text Normalisation
- Context-Aware Detection
- Obfuscation-Resistant Matching
- Static Analysis
- Performance Benchmarking

## Version

**Current Version: v0.8**

**Latest Release:** DSEL v0.8 — Repeated-Character Obfuscation Detection

## License

To be added.
