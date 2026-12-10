
#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#define TABLE_SIZE 1009
#define PATTERN_STORAGE_SIZE 150
#define CATEGORY_STORAGE_SIZE 50

typedef struct Node {
    char pattern[PATTERN_STORAGE_SIZE];
    char category[CATEGORY_STORAGE_SIZE];
    struct Node *next;
} Node;

typedef struct {
    Node *table[TABLE_SIZE];
} HashTable;

void initHashTable(HashTable *ht);

/*
 * Returns:
 *  1  = successfully inserted
 *  0  = duplicate pattern
 * -1  = invalid input or memory allocation failure
 */
int insertRule(HashTable *ht, const char *pattern, const char *category);

int searchRule(HashTable *ht, const char *pattern);
void displayRules(HashTable *ht);
void freeHashTable(HashTable *ht);

#endif
