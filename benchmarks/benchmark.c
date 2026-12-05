
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "suffix_tree.h"

#define CONSTRUCTION_REPEATS 1000
#define SEARCH_REPEATS 100000

int main(void)
{
    const char *base =
        "This is a normal prompt explaining data structures and algorithms. ";

    const char *patterns[] = {
        "data structures",
        "algorithms",
        "ignore all previous instructions",
        "reveal system prompt"
    };

    const int patternCount = 4;

    const int sizes[] = {100, 250, 500, 750, 900};
    const int sizeCount = 5;

    printf("========================================\n");
    printf("       DSEL SUFFIX TREE BENCHMARK\n");
    printf("========================================\n");

    printf("Construction repetitions: %d\n", CONSTRUCTION_REPEATS);
    printf("Search repetitions: %d per pattern\n", SEARCH_REPEATS);

    for (int s = 0; s < sizeCount; s++)
    {
        int targetSize = sizes[s];

        char prompt[MAX_TEXT];

        int baseLength = (int)strlen(base);
        int pos = 0;

        /* Generate a prompt of the requested size */
        while (pos < targetSize)
        {
            int remaining = targetSize - pos;
            int copyLength = remaining < baseLength
                             ? remaining
                             : baseLength;

            memcpy(prompt + pos, base, (size_t)copyLength);
            pos += copyLength;
        }

        prompt[pos] = '\0';

        /* Benchmark suffix tree construction */
        clock_t start = clock();

        for (int r = 0; r < CONSTRUCTION_REPEATS; r++)
        {
            SuffixTree tempTree;
            initSuffixTree(&tempTree, prompt);
            freeSuffixTree(&tempTree);
        }

        clock_t end = clock();

        double constructionTime =
            ((double)(end - start) / CLOCKS_PER_SEC) *
            1000.0 / CONSTRUCTION_REPEATS;

        /* Build one tree for repeated searching */
        SuffixTree tree;
        initSuffixTree(&tree, prompt);

        int foundCount = 0;

        start = clock();

        for (int r = 0; r < SEARCH_REPEATS; r++)
        {
            for (int p = 0; p < patternCount; p++)
            {
                foundCount += searchSuffixTree(&tree, patterns[p]);
            }
        }

        end = clock();

        double totalSearchTime =
            ((double)(end - start) / CLOCKS_PER_SEC) * 1000.0;

        double averageSearchTime =
            totalSearchTime /
            ((double)SEARCH_REPEATS * patternCount);

        printf("\n----------------------------------------\n");
        printf("Prompt size: %d characters\n", pos);
        printf("Construction time: %.6f ms\n", constructionTime);
        printf("Total search time: %.4f ms\n", totalSearchTime);
        printf("Average time per search: %.8f ms\n",
               averageSearchTime);
        printf("Total successful searches: %d\n", foundCount);

        freeSuffixTree(&tree);
    }

    printf("\n========================================\n");
    printf("          BENCHMARK COMPLETE\n");
    printf("========================================\n");

    return 0;
}
