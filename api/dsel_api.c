
#include <stdio.h>
#include <string.h>

#include "hash_table.h"
#include "detector.h"
#include "queue.h"
#include "rules.h"

int main(int argc, char **argv)
{
    if (argc != 2 || argv[1] == NULL || argv[1][0] == '\0') {
        fprintf(stderr, "Usage: dsel_api.exe \"prompt text\"\n");
        return 2;
    }

    if (strlen(argv[1]) > PROMPT_SIZE - 1) {
        fprintf(stderr, "Prompt exceeds maximum input length.\n");
        return 2;
    }

    HashTable ht;
    initHashTable(&ht);

    /* Load and verify the complete rule database. */
    int loadedRules = loadSecurityRules(&ht);

    if (loadedRules != INJECTION_RULE_COUNT) {
        fprintf(stderr,
                "Rule database loading failed. Expected %d rules, loaded %d.\n",
                INJECTION_RULE_COUNT,
                loadedRules);

        freeHashTable(&ht);
        return 1;
    }

    /* Machine-readable metadata for the Node.js API. */
    printf("SIGNATURE COUNT: %d\n", loadedRules);

    Decision result = inspectPrompt(&ht, argv[1]);

    freeHashTable(&ht);

    return (result == ALLOW || result == FLAG || result == BLOCK) ? 0 : 1;
}
