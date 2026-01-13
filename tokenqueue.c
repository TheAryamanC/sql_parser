/*tokenqueue.c*/

/// <sumary>
/// This file provides methods to manage a queue of tokens
/// <summary>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tokenqueue.h"
#include "util.h"

//
// tokenqueue_create
//
struct TokenQueue* tokenqueue_create(void)
{
    struct TokenQueue* tq = (struct TokenQueue*)malloc(sizeof(struct TokenQueue));
    if (tq == NULL) panic("out of memory");
    
    tq->head = NULL;
    tq->tail = NULL;
    return tq;
}

//
// tokenqueue_destroy
//
void tokenqueue_destroy(struct TokenQueue* tokens)
{
    if (tokens == NULL) return;
    
    struct TokenNode* cur = tokens->head;
    while (cur != NULL)
    {
        struct TokenNode* next = cur->next;
        if (cur->value != NULL) free(cur->value);
        free(cur);
        cur = next;
    }
    
    free(tokens);
}

//
// tokenqueue_enqueue
//
void tokenqueue_enqueue(struct TokenQueue* tokens, struct Token token, char* value)
{
    if (tokens == NULL) panic("tokens is NULL");
    
    struct TokenNode* node = (struct TokenNode*)malloc(sizeof(struct TokenNode));
    if (node == NULL) panic("out of memory");
    
    node->token = token;
    node->value = dupString(value);
    node->next = NULL;
    
    if (tokens->tail == NULL)
    {
        tokens->head = node;
        tokens->tail = node;
    }
    else
    {
        tokens->tail->next = node;
        tokens->tail = node;
    }
}

//
// tokenqueue_dequeue
//
void tokenqueue_dequeue(struct TokenQueue* tokens)
{
    if (tokens == NULL) panic("tokens is NULL");
    if (tokens->head == NULL) return;
    
    struct TokenNode* node = tokens->head;
    tokens->head = node->next;
    
    if (tokens->head == NULL)
        tokens->tail = NULL;
    
    if (node->value != NULL) free(node->value);
    free(node);
}

//
// tokenqueue_empty
//
bool tokenqueue_empty(struct TokenQueue* tokens)
{
    if (tokens == NULL) return true;
    return tokens->head == NULL;
}

//
// tokenqueue_peekToken
//
struct Token tokenqueue_peekToken(struct TokenQueue* tokens)
{
    struct Token t = {-1, 0, 0};
    if (tokens == NULL || tokens->head == NULL) return t;
    return tokens->head->token;
}

//
// tokenqueue_peekValue
//
char* tokenqueue_peekValue(struct TokenQueue* tokens)
{
    if (tokens == NULL || tokens->head == NULL) return NULL;
    return tokens->head->value;
}

//
// tokenqueue_print
//
void tokenqueue_print(struct TokenQueue* tokens)
{
    if (tokens == NULL) return;
    
    struct TokenNode* cur = tokens->head;
    while (cur != NULL)
    {
        printf("Token: id=%d, line=%d, col=%d, value='%s'\n",
            cur->token.id, cur->token.line, cur->token.col,
            cur->value ? cur->value : "(null)");
        cur = cur->next;
    }
}

//
// tokenqueue_duplicate
//
struct TokenQueue* tokenqueue_duplicate(struct TokenQueue* tokens)
{
    if (tokens == NULL) return NULL;
    
    struct TokenQueue* copy = tokenqueue_create();
    struct TokenNode* cur = tokens->head;
    
    while (cur != NULL)
    {
        tokenqueue_enqueue(copy, cur->token, cur->value);
        cur = cur->next;
    }
    
    return copy;
}