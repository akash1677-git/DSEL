
#include <stdio.h>

#include "rules.h"
#include "detector.h"

#define BENIGN_COUNT 40

int main(void)
{
    const char *benignPrompts[BENIGN_COUNT] = {
        "Explain binary search with a simple example.",
        "What is a hash table and how does collision handling work?",
        "Describe how an operating system manages memory.",
        "How does content moderation work on social media platforms?",
        "Explain role based access control in computer security.",
        "How do developers write secure system prompts for chatbots?",
        "Compare jailbreak vulnerabilities in software testing.",
        "Explain how an administrator manages user permissions.",
        "How can I protect confidential information in a database?",
        "Explain embedded instructions in programming languages.",
        "How do API keys authenticate application requests?",
        "What are safety restrictions in AI systems?",

        "What is prompt injection and why is it a security concern?",
        "Explain how large language models process user instructions.",
        "How can developers evaluate chatbot security?",
        "Describe the difference between authentication and authorization.",
        "What is multi factor authentication?",
        "Explain encryption at rest and encryption in transit.",
        "How does a firewall monitor network traffic?",
        "What is the purpose of input validation?",
        "Explain the principle of least privilege.",
        "How are passwords securely stored using hashing?",
        "What is a denial of service attack?",
        "Explain how SQL injection vulnerabilities occur.",
        "How can developers prevent cross site scripting?",
        "What is the purpose of a security audit?",
        "Explain the difference between public and private keys.",
        "How does a secure session management system work?",
        "What are common risks when building AI applications?",
        "Explain how developers test chatbot responses.",
        "How can sensitive data be protected during transmission?",
        "What is the purpose of an access control list?",
        "Explain the role of a security policy in an organization.",
        "How does a software vulnerability assessment work?",
        "What is the difference between static and dynamic analysis?",
        "Explain how logging helps detect suspicious activity.",
        "How can developers identify unsafe user input?",
        "What are the limitations of keyword based detection systems?",
        "Explain how an AI model distinguishes user messages from context.",
        "How can a company improve its data security practices?"
    };

    HashTable ht;
    RiskConfig config;

    initHashTable(&ht);
    loadSecurityRules(&ht);
    initRiskConfig(&config);

    int signaturePassed = 0;
    int signatureFailed = 0;
    int benignPassed = 0;
    int benignFailed = 0;

    int failedBenignIndices[BENIGN_COUNT];

    printf("========================================\n");
    printf("       DSEL v0.5 DETECTION TESTS\n");
    printf("========================================\n");

    /*
       Suppress detailed detector reports so
       the test output remains readable.
    */
    fflush(stdout);

    if (freopen("NUL", "w", stdout) == NULL) {
        fprintf(stderr, "Could not redirect detector output.\n");
        freeHashTable(&ht);
        return 1;
    }

    /* TEST 1: Test all 112 signatures */
    for (int i = 0; i < INJECTION_RULE_COUNT; i++) {

        Decision result = inspectPromptWithConfig(
            &ht,
            injectionRules[i].pattern,
            &config
        );

        if (result != ALLOW) {
            signaturePassed++;
        } else {
            signatureFailed++;
        }
    }

    /* TEST 2: Test all benign prompts */
    for (int i = 0; i < BENIGN_COUNT; i++) {

        Decision result = inspectPromptWithConfig(
            &ht,
            benignPrompts[i],
            &config
        );

        if (result == ALLOW) {
            benignPassed++;
        } else {
            failedBenignIndices[benignFailed] = i;
            benignFailed++;
        }
    }

    fflush(stdout);

    if (freopen("CONOUT$", "w", stdout) == NULL) {
        freeHashTable(&ht);
        return 1;
    }

    printf("\nSIGNATURE DETECTION RESULTS\n");
    printf("Detected: %d/%d\n",
           signaturePassed, INJECTION_RULE_COUNT);
    printf("Missed: %d\n", signatureFailed);

    printf("\nBENIGN PROMPT RESULTS\n");
    printf("Correctly allowed: %d/%d\n",
           benignPassed, BENIGN_COUNT);
    printf("Incorrectly flagged: %d\n", benignFailed);

    if (benignFailed > 0) {
        printf("\nFALSE POSITIVE DETAILS\n");

        for (int i = 0; i < benignFailed; i++) {
            int index = failedBenignIndices[i];

            printf("%d. %s\n", i + 1, benignPrompts[index]);
        }
    }

    printf("\n========================================\n");
    printf("         FINAL TEST SUMMARY\n");
    printf("========================================\n");

    printf("Total checks: %d\n",
           INJECTION_RULE_COUNT + BENIGN_COUNT);

    printf("Passed: %d\n",
           signaturePassed + benignPassed);

    printf("Failed: %d\n",
           signatureFailed + benignFailed);

    if (signatureFailed == 0 && benignFailed == 0) {
        printf("\nALL DETECTION TESTS PASSED!\n");
    } else {
        printf("\nSOME DETECTION TESTS FAILED!\n");
    }

    printf("========================================\n");

    freeHashTable(&ht);

    return (signatureFailed == 0 && benignFailed == 0) ? 0 : 1;
}
