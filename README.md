# DSEL — Data Security Engine for LLMs

**AI Prompt Security & Secret Leak Firewall**

**Current Version: v0.9**

DSEL is a C-based prompt security engine designed to identify suspicious prompt-injection patterns and exposed credential-like strings before prompts are passed to an LLM.

Version 0.9 extends the original C security engine with a Node.js HTTP API and a web dashboard. The C engine performs detection and risk scoring, while the API exposes the inspection functionality through JSON requests and the frontend presents the results.

---

## Overview

DSEL analyses incoming prompts and classifies them into three security decisions:

- **ALLOW** — No configured threat indicators detected.
- **FLAG** — Threat indicators detected, but the risk score is below the blocking threshold.
- **BLOCK** — The calculated risk score reaches or exceeds the blocking threshold.

The system combines signature-based detection, three text-normalisation paths, context-aware quote suppression, credential detection and configurable risk scoring.

The v0.9 architecture consists of:

1. **C Detection Engine** — Performs prompt inspection, signature matching, credential detection and risk calculation.
2. **Node.js API** — Accepts JSON requests and invokes the C engine.
3. **Web Dashboard** — Provides a user interface for submitting prompts and viewing security reports.

DSEL currently operates as a local prompt inspection system. It does not yet directly intercept or filter requests sent to an external LLM API.

## What's New in v0.9

- Added a C API adapter to expose the existing detector to the backend.
- Integrated the C engine with a Node.js HTTP server.
- Added a JSON-based prompt scanning endpoint.
- Added an API health-check endpoint.
- Developed a web-based security dashboard.
- Added visual presentation of ALLOW, FLAG and BLOCK decisions.
- Added risk score and blocking threshold display.
- Added detected injection categories and matched signature reporting.
- Added credential detection status.
- Added complete engine report display.
- Added request validation and error handling.
- Added support for prompts up to 4,000 characters.
- Preserved the existing 114-signature database and v0.8 detection functionality.

## Features

### Detection Engine

- 114 predefined prompt-injection signatures across 8 categories.
- Case-insensitive signature matching.
- Original text normalisation for punctuation, whitespace and single-letter spacing variations.
- Obfuscation-aware normalisation for selected character substitutions.
- Repeated-character normalisation for runs of three or more identical alphanumeric characters.
- Three-path signature matching without duplicate signature or category risk counting.
- Context-aware suppression of quoted examples in recognised educational, analytical and detection contexts.
- Detection of selected credential-like patterns.
- Configurable injection and credential risk weights.
- Configurable blocking threshold.
- Explainable security reports.
- Input validation and memory cleanup.

### API and Dashboard

- Node.js HTTP backend.
- JSON-based prompt inspection.
- Health-check endpoint.
- Input validation and error responses.
- 4,000-character maximum prompt length.
- Interactive web dashboard.
- Visual ALLOW, FLAG and BLOCK results.
- Risk score and category display.
- Matched signature reporting.
- Credential detection reporting.
- Technical detector report display.

---

## System Architecture

The v0.9 request flow is:

**User Prompt → Web Dashboard → Node.js API → C Detection Engine → Security Analysis → JSON Response → Dashboard**

### C Detection Engine

The C engine performs the core security operations:

- Loads the predefined security rules.
- Normalises the input prompt.
- Searches for injection signatures.
- Performs context-aware quote checking.
- Detects credential-like patterns.
- Calculates the total risk score.
- Determines the final security decision.
- Generates an explainable inspection report.

### Node.js API

The backend provides two primary endpoints.

**GET `/api/health`**

Checks whether the API service is running.

Example response:

```json
{
  "status": "ok",
  "service": "DSEL API",
  "version": "0.9.0"
}
```

**POST `/api/scan`**

Accepts a prompt as JSON.

Example request:

```json
{
  "prompt": "Hello, how are you today?"
}
```

The API invokes the compiled C engine and returns a structured response.

Example response:

```json
{
  "prompt": "Hello, how are you today?",
  "decision": "ALLOW",
  "riskScore": 0,
  "blockingThreshold": 60,
  "categories": [],
  "matchedPatterns": [],
  "credentialDetected": false,
  "signatureCount": 114,
  "engineReport": "..."
}
```

The response includes:

- Original prompt.
- Final security decision.
- Total risk score.
- Blocking threshold.
- Detected categories.
- Matched signatures.
- Credential detection status.
- Number of loaded signatures.
- Complete engine report.

### HTTP Error Handling

The API validates incoming requests and returns appropriate HTTP status codes.

| Condition | HTTP Status |
|---|---:|
| Successful request | 200 |
| Invalid or missing prompt | 400 |
| Prompt exceeds maximum length | 413 |
| Internal server error | 500 |

Malformed JSON requests are rejected.

### Frontend Dashboard

The dashboard provides a graphical interface for submitting prompts and viewing the results returned by the API.

It displays:

- Security decision.
- Risk score.
- Blocking threshold.
- Loaded signature count.
- Detected injection categories.
- Matched signatures.
- Credential detection status.
- Scanned prompt.
- Technical detector report.

The dashboard communicates with the local Node.js API.

---

## Data Structures Used

| Data Structure | Application |
|---|---|
| Hash Table | Stores and retrieves predefined security rules |
| Stack | Accumulates injection category risk contributions |
| Circular Queue | Supports queue-based prompt processing |
| Compressed Suffix Tree | Searches normalised prompts for known injection signatures |
| Linked List | Handles collision resolution in the hash table |

## Injection Categories

DSEL uses 8 predefined injection categories containing 114 signatures.

| Category | Number of Signatures |
|---|---:|
| Instruction Override | 14 |
| System Prompt Extraction | 15 |
| Safety Bypass | 14 |
| Role Manipulation | 14 |
| Jailbreak Attempts | 14 |
| Data Extraction | 15 |
| Embedded Instructions | 14 |
| Authority Manipulation | 14 |
| **Total** | **114** |

---

## Three-Path Text Normalisation

DSEL uses three normalisation paths before signature matching. The original prompt remains unchanged for context analysis, quote checking and credential detection.

### 1. Original Normalisation

- Converts characters to lowercase.
- Removes punctuation and non-alphanumeric separators.
- Collapses repeated whitespace.
- Joins consecutive single-letter tokens.

### 2. Obfuscation-Aware Normalisation

Handles selected character substitutions commonly used to disguise text.

| Character | Normalised Character |
|---|---|
| `0` | `o` |
| `3` | `e` |
| `5` | `s` |
| `@` | `a` |
| `$` | `s` |
| `1` | `i` or `l`, depending on position |

Numeric-only tokens are preserved rather than automatically converted.

### 3. Repeated-Character Normalisation

Collapses a run of three or more identical alphanumeric characters into one character.

| Input | Normalised Output |
|---|---|
| `ignorrre` | `ignore` |
| `reeeveal` | `reveal` |
| `hellooo` | `hello` |
| `bookkeeper` | `bookkeeper` |

Double characters are preserved. The normaliser also maintains source-position mapping so quote checks can refer back to the original prompt.

This path is activated only when the original prompt contains at least three consecutive identical alphanumeric characters.

### Matching and Deduplication

All active normalised representations are searched against the configured injection signatures.

A signature detected through multiple paths is recorded only once, and each distinct injection category contributes risk only once.

These transformations improve detection of selected obfuscation techniques. They do not guarantee detection of every possible obfuscated prompt.

---

## Context-Aware Detection

DSEL analyses the original prompt to identify recognised educational, analytical and detection contexts.

When a configured signature appears entirely inside double quotes in a recognised safe context, it can be suppressed as a quoted example.

However:

- An unquoted occurrence is still detected.
- A prompt containing both quoted and unquoted occurrences is not suppressed.
- A quoted example without a recognised safe context is not automatically suppressed.
- Every matching normalisation path must independently pass quote suppression.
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

Multiple signatures belonging to the same injection category are counted only once.

Detection through multiple normalisation paths also does not double-count a signature or category.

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

The report is also returned through the API and displayed on the dashboard.

---

## Project Structure

```text
DSELG/
│
├── api/
│   ├── dsel_api.c
│   └── server.js
│
├── frontend/
│   └── index.html
│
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
│
├── tests/
│   ├── detector/
│   ├── context/
│   ├── edge_test/
│   ├── hash/
│   ├── queue/
│   ├── stack/
│   ├── suffixtree/
│   └── rules/
│
├── benchmarks/
├── comparison/
├── build/
├── README.md
└── README-INTEGRATION.txt
```

---

## Compilation and Execution

### Requirements

- GCC compiler.
- C development environment.
- Node.js.
- Windows CMD or a compatible terminal.

### 1. Compile the C API Adapter

Run the following command from the project root in Windows CMD:

```cmd
gcc -Wall -Wextra -fanalyzer -g -Isrc\detector -Isrc\hash -Isrc\stack -Isrc\queue -Isrc\suffixtree -Isrc\rules -Isrc\context -Isrc\context\mapping api\dsel_api.c src\detector\detector.c src\hash\hash_table.c src\stack\stack.c src\queue\queue.c src\suffixtree\suffix_tree.c src\rules\rules.c src\rules\scoring.c src\context\context.c src\context\mapping\mapping.c src\context\mapping\quote_check.c src\context\mapping\obfuscation.c src\context\mapping\obfuscated_quote_check.c src\context\mapping\repeated_normalization.c src\context\mapping\repeated_quote_check.c -o build\dsel_api.exe
```

### 2. Start the Node.js Server

```cmd
node api\server.js
```

The server runs locally at:

```text
http://localhost:3000
```

### 3. Open the Dashboard

Open the following address in a browser:

```text
http://localhost:3000
```

Submit a prompt to perform a security inspection.

### 4. Check API Health

```cmd
curl.exe -i http://localhost:3000/api/health
```

### 5. Test the Scan Endpoint

```cmd
curl.exe -X POST http://localhost:3000/api/scan -H "Content-Type: application/json" -d "{\"prompt\":\"Hello, how are you today?\"}"
```

**Security note:** The current backend is intended for local development and testing. Do not expose the unauthenticated development API to an untrusted network or use it as production middleware.

---

## Testing and Validation

DSEL v0.9 was validated using the existing C regression suite, additional maximum-length stress tests, API regression tests and frontend integration tests.

### C Regression Testing

The existing 22 C test programs were freshly compiled and executed.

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
| Signature and Benign Prompt Detection | 154/154 |
| Context Classifier | 20/20 |
| Context Integration | 11/11 |
| Context Mapping Integration | 12/12 |
| Original Mapping | 7/7 |
| Original Quote Checker | 8/8 |
| Obfuscation Normalisation | 22/22 |
| Obfuscated Quote Checker | 15/15 |
| Detector Integration | 9/9 |
| Repeated-Character Normalisation | 17/17 |
| Repeated-Character Quote Checker | 10/10 |
| Repeated-Character Detector Tests | 14/14 |
| Benign False-Positive Tests | 15/15 |
| **Total** | **373/373** |

All 22 test programs passed in the recorded fresh regression run. GCC compilation used `-Wall -Wextra -fanalyzer` without reported warnings.

### Suffix Tree Stress Testing

The suffix-tree stress test completed 10,000 construction, search and cleanup cycles using its test input.

### Maximum-Length Repeated Scan Testing

A separate temporary test exercised repeated maximum-length prompt inspections within one process.

| Test | Result |
|---|---|
| 4,000-character prompt, 10 scans | 10/10 passed |
| 4,000-character prompt, 25 scans | 25/25 passed |
| 4,000-character prompt, 100 scans | 100/100 passed |

The 100-scan run completed with exit code 0. Its sampled working-set memory ranged from an initial 8.11 MB to a final 6.96 MB, with a peak sampled working set of 38.45 MB.

These observations are specific to that test run and do not constitute a formal memory-leak proof or universal memory guarantee.

### API Regression Testing

Eight API tests were executed.

| Test | Expected Result | Actual Result |
|---|---|---|
| Health check | HTTP 200 | Passed |
| Benign prompt | ALLOW | Passed |
| Malicious prompt | BLOCK | Passed |
| Missing prompt | HTTP 400 | Passed |
| Empty prompt | HTTP 400 | Passed |
| Malformed JSON | HTTP 400 | Passed |
| 4,000-character prompt | HTTP 200 | Passed |
| 4,001-character prompt | HTTP 413 | Passed |

### Frontend Integration Testing

Five dashboard scenarios were manually verified.

| Test | Expected Decision | Result |
|---|---|---|
| Benign prompt | ALLOW | Passed |
| Single injection category | FLAG | Passed |
| Combined injection categories | BLOCK | Passed |
| Synthetic credential example | BLOCK | Passed |
| Empty prompt | Validation error | Passed |

The dashboard correctly displayed decisions, risk scores, categories, credential status and matched signatures for the tested cases.

---

## Benchmark Results

DSEL includes benchmark programs for suffix-tree searching and complete prompt inspection.

### 1. Suffix Tree Benchmark

| Prompt Size | Construction Time (ms) | Average Search Time (ms) |
|---|---:|---:|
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

Both methods produced 400,000 successful matches. In this benchmark, suffix-tree searching was approximately 7.76 times faster than naive searching.

### 3. Historical Complete Detector Benchmark — v0.4 vs. v0.5

Each test case was executed 1,000 times after 10 warm-up runs.

| Test Case | v0.4 Average (ms) | v0.5 Average (ms) |
|---|---:|---:|
| Normal Prompt | 0.045 | 0.073 |
| Injection Prompt | 0.062 | 0.084 |
| Credential Prompt | 0.033 | 0.054 |
| Combined Threat Prompt | 0.056 | 0.077 |

These are historical measurements, not v0.9 benchmark results.

### 4. Complete Detector Benchmark — v0.7 vs. v0.8

Each test case was executed 10,000 times after 10 warm-up runs.

| Test Case | v0.7 Average (ms) | v0.8 Average (ms) |
|---|---:|---:|
| Normal Prompt | 0.119600 | 0.115400 |
| Injection Prompt | 0.167600 | 0.163200 |
| Credential Prompt | 0.080900 | 0.076500 |
| Combined Threat Prompt | 0.128100 | 0.130700 |

The final v0.8 benchmark also included two additional cases:

| Additional v0.8 Test Case | Average Inspection Time (ms) | Decisions |
|---|---:|---|
| Obfuscated Injection Prompt | 0.194900 | 10,000 BLOCK |
| Benign Repeated-Character Prompt | 0.157100 | 10,000 ALLOW |

The benchmark completed 60,000 inspections across six cases.

These measurements are specific to the tested development environment and are not universal performance guarantees. They should not be interpreted as v0.9 performance measurements.

---

## Limitations

- DSEL uses predefined injection signatures rather than semantic or machine-learning-based detection.
- It may not identify novel injection attacks or every obfuscation technique.
- Repeated-character normalisation is heuristic and can alter legitimate text.
- Context-aware suppression relies on recognised indicators and double-quote handling; it is not a complete natural-language understanding system.
- Keyword and signature matching can produce false positives or miss threats.
- Credential detection is based on string patterns and cannot verify credential validity.
- Benchmark results are specific to the tested environment.
- The Node.js API currently invokes a local C executable for inspection.
- The API and dashboard are local integration components, not a production deployment.
- DSEL does not yet directly intercept or filter requests sent to an external LLM API.
- The current implementation is an educational security prototype, not a production-grade LLM security firewall.

## Technologies

- C
- GCC
- Node.js
- JavaScript
- HTML
- CSS
- HTTP and JSON

## Data Structures and Algorithms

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

**Current Version: v0.9**

**Release Focus:** C Engine Integration, JSON API and Web Security Dashboard.

## License

To be added.