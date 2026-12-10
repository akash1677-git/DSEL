
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hash_table.h"

/* Polynomial hash function */
static unsigned int hashFunction(const char *pattern)
{
    unsigned long hash = 0;

    for (size_t i = 0; pattern[i] != '\0'; i++) {
        hash = (hash * 31 + (unsigned char)pattern[i]) % TABLE_SIZE;
    }

    return (unsigned int)hash;
}

/* Initialize every bucket */
void initHashTable(HashTable *ht)
{
    if (ht == NULL)
        return;

    for (int i = 0; i < TABLE_SIZE; i++) {
        ht->table[i] = NULL;
    }
}

/* Insert a security rule */
int insertRule(HashTable *ht,
               const char *pattern,
               const char *category)
{
    if (ht == NULL ||
        pattern == NULL ||
        category == NULL ||
        pattern[0] == '\0' ||
        category[0] == '\0') {
        return -1;
    }

    /* Reject entries that would be truncated */
    if (strlen(pattern) >= PATTERN_STORAGE_SIZE ||
        strlen(category) >= CATEGORY_STORAGE_SIZE) {
        return -1;
    }

    unsigned int index = hashFunction(pattern);

    /* Prevent duplicate patterns */
    Node *current = ht->table[index];

    while (current != NULL) {
        if (strcmp(current->pattern, pattern) == 0) {
            return 0;
        }

        current = current->next;
    }

    Node *newNode = malloc(sizeof(Node));

    if (newNode == NULL) {
        return -1;
    }

    strcpy(newNode->pattern, pattern);
    strcpy(newNode->category, category);

    newNode->next = ht->table[index];
    ht->table[index] = newNode;

    return 1;
}

/* Search for a rule */
int searchRule(HashTable *ht, const char *pattern)
{
    if (ht == NULL || pattern == NULL || pattern[0] == '\0')
        return 0;

    unsigned int index = hashFunction(pattern);

    Node *current = ht->table[index];

    while (current != NULL) {
        if (strcmp(current->pattern, pattern) == 0) {
            return 1;
        }

        current = current->next;
    }

    return 0;
}

/* Display all security rules */
void displayRules(HashTable *ht)
{
    if (ht == NULL)
        return;

    printf("\n--- SECURITY RULES ---\n");

    for (int i = 0; i < TABLE_SIZE; i++) {
        Node *current = ht->table[i];

        while (current != NULL) {
            printf("[%s] %s\n",
                   current->category,
                   current->pattern);

            current = current->next;
        }
    }
}

/* Release all allocated nodes */
void freeHashTable(HashTable *ht)
{
    if (ht == NULL)
        return;

    for (int i = 0; i < TABLE_SIZE; i++) {
        Node *current = ht->table[i];

        while (current != NULL) {
            Node *next = current->next;
            free(current);
            current = next;
        }

        ht->table[i] = NULL;
    }
}
