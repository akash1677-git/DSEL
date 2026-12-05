# DSEL — Data Security Engine for LLMs

**DSEL v0.4** is a C-based prompt security prototype designed to identify suspicious prompt injection patterns and exposed credential-like strings using signature-based detection, text normalisation and configurable risk scoring.

## Overview

DSEL (Data Security Engine for LLMs) analyses incoming prompts and classifies them into three security decisions:

- **ALLOW** — No configured threat indicators detected.
- **FLAG** — Threat indicators detected, but the risk score is below the blocking threshold.
- **BLOCK** — The calculated risk score reaches or exceeds the blocking threshold.

The project demonstrates the practical application of data structures and algorithms in a security-oriented prompt inspection system.

DSEL is currently a standalone C prototype and is not connected to an actual LLM API or production middleware.

## Features

- 48 predefined prompt injection signatures across 8 categories.
- Case-insensitive signature matching.
- Prompt normalisation to handle punctuation and whitespace obfuscation.
- Detection of selected single-letter spacing obfuscation.
- Credential-pattern detection for OpenAI-style keys, passwords, Bearer tokens, AWS access key IDs and GitHub tokens.
- Configurable injection and credential risk weights.
- Configurable blocking threshold.
- Explainable security reports showing matched signatures, categories, risk contributions and final decisions.
- Input validation and memory cleanup.
- Performance benchmarks for suffix-tree searching and complete prompt inspection.

## Data Structures Used

| Data Structure | Application |
|---|---|
| Hash Table | Stores and retrieves predefined security rules |
| Stack | Accumulates injection category risk contributions |
| Circular Queue | Supports queue-based prompt processing |
| Compressed Suffix Tree | Searches normalised prompts for known injection signatures |

## Injection Categories

DSEL uses 8 predefined injection categories:

1. Instruction Override
2. System Prompt Extraction
3. Safety Bypass
4. Role Manipulation
5. Jailbreak Attempts
6. Data Extraction
7. Embedded Instructions
8. Authority Manipulation

## Prompt Normalisation

Before signature matching, DSEL normalises prompt text by:

- Converting characters to lowercase.
- Removing punctuation and non-alphanumeric separators.
- Collapsing repeated whitespace.
- Joining consecutive single-letter tokens.

Security signatures are normalised using the same process before matching.

This helps detect selected obfuscated versions of known signatures. It does not guarantee detection of every possible obfuscation technique.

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

DSEL v0.4 supports configurable risk weights and a configurable blocking threshold.

### Default Configuration

| Detection | Risk Points |
|---|---:|
| Each distinct injection category | 40 |
| Credential-like pattern detected | 60 |
| Blocking threshold | 60 |

Multiple signatures belonging to the same injection category are counted only once.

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
- Risk contribution of each distinct category.
- Credential detection status.
- Total calculated risk score.
- Configured blocking threshold.
- Final security decision and its reason.

## Benchmark Results

DSEL v0.4 includes three benchmark programs.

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

### 3. Complete Detector Benchmark

| Test Case | Average Inspection Time |
|---|---:|
| Normal Prompt | 0.045 ms |
| Injection Prompt | 0.062 ms |
| Credential Prompt | 0.033 ms |
| Combined Threat Prompt | 0.056 ms |

Each test case was executed 1,000 times after 10 warm-up runs.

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
│   └── rules/
├── tests/
│   ├── detector/
│   ├── edge_test/
│   ├── hash/
│   ├── queue/
│   ├── stack/
│   └── suffixtree/
├── benchmarks/
│   ├── benchmark.c
│   ├── reuse_benchmark.c
│   └── detector_benchmark.c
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
gcc -Wall -Wextra -fanalyzer -g src\main.c src\detector\detector.c src\hash\hash_table.c src\stack\stack.c src\queue\queue.c src\suffixtree\suffix_tree.c src\rules\rules.c src\rules\scoring.c -Isrc\detector -Isrc\hash -Isrc\stack -Isrc\queue -Isrc\suffixtree -Isrc\rules -o build\dsel.exe
```

## Running

```cmd
build\dsel.exe
```

## Testing

The project contains separate test suites for detector functionality, configurable scoring, hash table operations, stack operations, queue operations, suffix tree operations and edge-case handling.

### DSEL v0.4 Test Results

| Test Suite | Passed |
|---|---:|
| Detector Regression | 20/20 |
| Configurable Scoring | 4/4 |
| Hash Table | 5/5 |
| Stack | 5/5 |
| Queue | 5/5 |
| Suffix Tree | 10/10 |
| Edge Cases | 5/5 |
| **Total** | **54/54** |

### Stress Testing

The suffix-tree stress test successfully completed 10,000 construction, search and cleanup cycles.

## Limitations

- DSEL uses predefined injection signatures rather than semantic or machine-learning-based detection.
- It may not identify novel injection attacks or every obfuscation technique.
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
- Compressed Suffix Trees
- Signature-Based Detection
- Text Normalisation
- Static Analysis
- Performance Benchmarking

## Version

**Current Version: v0.4**

## License

To be added.
