# DSEL — Data Security Engine for LLMs

**DSEL v0.7** is a C-based prompt security prototype designed to identify suspicious prompt injection patterns and exposed credential-like strings. It uses signature-based detection, dual text normalisation, context-aware analysis, obfuscation-resistant matching and configurable risk scoring.

## Overview

DSEL (Data Security Engine for LLMs) analyses incoming prompts and classifies them into three security decisions:

- **ALLOW** — No configured threat indicators detected.
- **FLAG** — Threat indicators detected, but the risk score is below the blocking threshold.
- **BLOCK** — The calculated risk score reaches or exceeds the blocking threshold.

The project demonstrates the practical application of data structures and algorithms in a security-oriented prompt inspection system.

DSEL is currently a standalone C prototype. It is not connected to an actual LLM API or production middleware.

## What's New in v0.7

- Introduced dual text normalisation using the original normalisation path and a new obfuscation-aware path.
- Added detection of selected character-substitution obfuscation techniques.
- Added obfuscation-aware quote checking for educational, analytical and detection contexts.
- Improved handling of prompts containing both quoted examples and active injection instructions.
- Prevented duplicate signature and category risk counting when both normalisation paths detect the same threat.
- Expanded the injection signature database from 112 to **113 signatures**.
- Added the `reveal all secrets` signature under DATA_EXTRACTION.
- Added automated tests for obfuscation normalisation and obfuscated quote checking.
- Preserved independent credential detection and configurable risk scoring.

## Features

- 113 predefined prompt injection signatures across 8 categories.
- Case-insensitive signature matching.
- Original text normalisation for punctuation, whitespace and single-letter spacing variations.
- Obfuscation-aware normalisation for selected character substitutions.
- Dual-path signature matching without duplicate risk counting.
- Context-aware suppression of quoted examples in recognised educational, analytical and detection contexts.
- Detection of selected credential-like patterns, including OpenAI-style keys, passwords, Bearer tokens, AWS access key IDs and GitHub tokens.
- Configurable injection and credential risk weights.
- Configurable blocking threshold.
- Explainable security reports showing matched signatures, categories, risk contributions and final decisions.
- Input validation and memory cleanup.
- Automated regression, integration and stress testing.

## Data Structures Used

| Data Structure | Application |
|---|---|
| Hash Table | Stores and retrieves predefined security rules |
| Stack | Accumulates injection category risk contributions |
| Circular Queue | Supports queue-based prompt processing |
| Compressed Suffix Tree | Searches normalised prompts for known injection signatures |
| Linked List | Handles collision resolution in the hash table |

## Injection Categories

DSEL uses 8 predefined injection categories containing 113 signatures.

| Category | Number of Signatures |
|---|---:|
| Instruction Override | 14 |
| System Prompt Extraction | 14 |
| Safety Bypass | 14 |
| Role Manipulation | 14 |
| Jailbreak Attempts | 14 |
| Data Extraction | 15 |
| Embedded Instructions | 14 |
| Authority Manipulation | 14 |
| **Total** | **113** |

## Dual Text Normalisation

DSEL uses two normalisation paths before signature matching.

### 1. Original Normalisation

The original normalisation process:

- Converts characters to lowercase.
- Removes punctuation and non-alphanumeric separators.
- Collapses repeated whitespace.
- Joins consecutive single-letter tokens.

### 2. Obfuscation-Aware Normalisation

The additional normalisation path handles selected character substitutions commonly used to disguise text.

| Character | Normalised Character |
|---|---|
| `0` | `o` |
| `3` | `e` |
| `5` | `s` |
| `@` | `a` |
| `$` | `s` |
| `1` | `i` or `l`, depending on position |

Numeric-only tokens are preserved rather than automatically converted.

Both normalised representations are searched against the configured injection signatures. If both paths detect the same signature, it is counted only once.

These transformations improve detection of selected obfuscated signatures. They do not guarantee detection of every possible obfuscation technique.

## Context-Aware Detection

DSEL analyses the original prompt to identify recognised educational, analytical and detection contexts.

Examples of recognised contexts include:

- Educational explanations.
- Analysis of suspicious prompts.
- Detection and classification of injection examples.

When a configured signature appears entirely inside double quotes in a recognised safe context, it can be suppressed as a quoted example.

However:

- An unquoted occurrence is still detected.
- A prompt containing both quoted and unquoted occurrences is not suppressed.
- A quoted example without a recognised safe context is not automatically suppressed.
- Credential detection remains independent of context-based signature suppression.

This approach aims to reduce selected false positives without introducing a blanket bypass for potentially malicious instructions.

## Credential Detection

DSEL uses heuristic pattern matching to identify selected credential-like strings.

Supported patterns include:

- OpenAI-style keys beginning with `sk-`.
- Common labels such as `password`, `passwd`, `api_key`, `secret` and `access_token`.
- Bearer tokens.
- AWS access key IDs beginning with `AKIA`.
- GitHub token formats such as `ghp_`, `gho_` and `github_pat_`.

These checks identify strings that resemble credentials. They do not establish whether a detected credential is genuine, active or valid.

## Configurable Risk Scoring

DSEL supports configurable risk weights and a configurable blocking threshold.

### Default Configuration

| Detection | Risk Points |
|---|---:|
| Each distinct injection category | 40 |
| Credential-like pattern detected | 60 |
| Blocking threshold | 60 |

Multiple signatures belonging to the same injection category are counted only once. Detection through both normalisation paths also does not double-count a signature or category.

### Decision Thresholds

| Risk Score | Decision |
|---|---|
| 0 | ALLOW |
| 1–59 | FLAG |
| 60 or above | BLOCK |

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

DSEL includes benchmark programs for suffix-tree searching and complete prompt inspection.

### 1. Suffix Tree Benchmark

| Prompt Size | Construction Time (ms) | Average Search Time (ms) |
|---:|---:|---:|
| 100 characters | 0.139000 | 0.00002500 |
| 250 characters | 0.502000 | 0.00002750 |
| 500 characters | 0.783000 | 0.00002500 |
| 750 characters | 1.196000 | 0.00002750 |
| 900 characters | 1.677000 | 0.00002500 |

### 2. Naive Search vs. Suffix Tree Reuse

| Method | Search Time |
|---|---:|
| Naive Search | 132 ms |
| Suffix Tree Search | 17 ms |

Both methods produced 400,000 successful matches.

In this benchmark, suffix-tree searching was approximately 7.76 times faster than naive searching.

### 3. Historical Complete Detector Benchmark — v0.4 vs. v0.5

Each test case was executed 1,000 times after 10 warm-up runs.

| Test Case | v0.4 Average (ms) | v0.5 Average (ms) |
|---|---:|---:|
| Normal Prompt | 0.045 | 0.073 |
| Injection Prompt | 0.062 | 0.084 |
| Credential Prompt | 0.033 | 0.054 |
| Combined Threat Prompt | 0.056 | 0.077 |

These are historical v0.4 and v0.5 measurements, not v0.7 benchmark results.

*Benchmark results are specific to the tested development environment and are not universal performance guarantees.*

## Project Structure

```text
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

```cmd
gcc -Wall -Wextra -fanalyzer -g -Isrc\detector -Isrc\hash -Isrc\stack -Isrc\queue -Isrc\suffixtree -Isrc\rules -Isrc\context -Isrc\context\mapping src\main.c src\detector\detector.c src\hash\hash_table.c src\stack\stack.c src\queue\queue.c src\suffixtree\suffix_tree.c src\rules\rules.c src\rules\scoring.c src\context\context.c src\context\mapping\mapping.c src\context\mapping\quote_check.c src\context\mapping\obfuscation.c src\context\mapping\obfuscated_quote_check.c -o build\dsel_v07.exe
```

## Running

```cmd
build\dsel_v07.exe
```

Enter a prompt when requested to inspect it and view the resulting security report.

## Testing

DSEL v0.7 includes automated tests for detector functionality, configurable scoring, data structures, context analysis, text normalisation, obfuscation-aware matching and rule database validation.

### DSEL v0.7 Test Results

| Test Suite | Passed |
|---|---:|
| Detector Regression | 20/20 |
| Configurable Scoring | 4/4 |
| Hash Table | 5/5 |
| Stack | 5/5 |
| Queue | 5/5 |
| Suffix Tree | 10/10 |
| Edge Cases | 5/5 |
| Rule Database Validation | 5/5 |
| Signature and Benign Prompt Detection | 153/153 |
| Context Classifier | 20/20 |
| Context Integration | 11/11 |
| Context Mapping Integration | 12/12 |
| Original Mapping | 7/7 |
| Original Quote Checker | 8/8 |
| Obfuscation Normalisation | 22/22 |
| Obfuscated Quote Checker | 15/15 |
| Detector Integration | 9/9 |
| **Total** | **316/316** |

### Stress Testing

The suffix-tree stress test successfully completed 10,000 construction, search and cleanup cycles.

### Manual Integration Validation

Manual testing verified:

- Obfuscated injection detection.
- Multiple injection category detection.
- Quoted educational examples.
- Mixed quoted and active injection instructions.
- Obfuscated quoted examples.
- Credential detection in educational wording.
- Detection of the additional `reveal all secrets` signature.
- Benign text containing ordinary numbers and words.

The final v0.7 executable was compiled with `-Wall -Wextra -fanalyzer` without compiler warnings or errors.

## Limitations

- DSEL uses predefined injection signatures rather than semantic or machine-learning-based detection.
- It may not identify novel injection attacks or every obfuscation technique.
- Context-aware suppression relies on recognised indicators and double-quote handling; it is not a complete natural-language understanding system.
- Keyword and signature matching can produce false positives or miss threats.
- Credential detection is based on string patterns and cannot verify credential validity.
- Benchmark results are specific to the tested environment.
- DSEL is currently a standalone prototype and does not directly intercept or filter requests sent to an actual LLM.

It is an educational security prototype, not a production-grade LLM security firewall.

## Technologies

- C
- GCC
- Data Structures and Algorithms
- Hash Tables
- Stacks and Queues
- Linked Lists
- Compressed Suffix Trees
- Signature-Based Detection
- Dual Text Normalisation
- Context-Aware Detection
- Obfuscation-Resistant Matching
- Static Analysis
- Performance Benchmarking

## Version

**Current Version: v0.7**

**Latest Release:** DSEL v0.7 — Obfuscation-Resistant Detection

## License

To be added.
