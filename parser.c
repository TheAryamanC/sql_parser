/*parser.c*/

/// <sumary>
/// This file provides methods to parse SQL queries into token queues
/// <summary>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "scanner.h"
#include "tokenqueue.h"
#include "util.h"
static int hitEOF = 0;

//
// parser_init
//
void parser_init(void)
{
    hitEOF = 0;
}

//
// parser_eof
//
bool parser_eof(void)
{
    return hitEOF != 0;
}

//
// Helper: check if token matches expected
//
static int match(struct TokenQueue* tokens, int expectedId)
{
    if (tokenqueue_empty(tokens)) return 0;
    return tokenqueue_peekToken(tokens).id == expectedId;
}

//
// Helper: consume token if it matches
//
static int consume(struct TokenQueue* tokens, int expectedId)
{
    if (!match(tokens, expectedId)) return 0;
    tokenqueue_dequeue(tokens);
    return 1;
}

//
// parser_parse
//
// Parses a SQL query from input. Returns a TokenQueue on success, NULL on error.
//
struct TokenQueue* parser_parse(FILE* input)
{
    if (input == NULL) return NULL;
    
    // Initialize scanner
    int lineNumber, colNumber;
    char value[512];
    scanner_init(&lineNumber, &colNumber, value);
    
    // Create token queue
    struct TokenQueue* tokens = tokenqueue_create();
    
    // Scan all tokens until semicolon or EOF
    while (1)
    {
        struct Token token = scanner_nextToken(input, &lineNumber, &colNumber, value);
        
        if (token.id == SQL_EOS)
        {
        hitEOF = 1;
        if (tokenqueue_empty(tokens))
        {
            tokenqueue_destroy(tokens);
            return NULL;
        }
        break;
        }
        
        if (token.id == SQL_UNKNOWN)
        {
        printf("**Syntax error: unknown character '%s' at line %d, col %d\n",
                value, token.line, token.col);
        tokenqueue_destroy(tokens);
        return NULL;
        }
        
        tokenqueue_enqueue(tokens, token, value);
        
        if (token.id == SQL_SEMI_COLON)
        {
        break;
        }
    }
    
    // Basic syntax validation - check for SELECT
    if (tokenqueue_empty(tokens))
    {
        tokenqueue_destroy(tokens);
        return NULL;
    }
    
    struct Token first = tokenqueue_peekToken(tokens);
    if (first.id != SQL_KEYW_SELECT && first.id != SQL_KEYW_INSERT &&
        first.id != SQL_KEYW_UPDATE && first.id != SQL_KEYW_DELETE)
    {
        printf("**Syntax error: expected SELECT, INSERT, UPDATE, or DELETE at line %d, col %d\n",
            first.line, first.col);
        tokenqueue_destroy(tokens);
        return NULL;
    }
    
    return tokens;
}