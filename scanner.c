/*scanner.c*/

/// <sumary>
/// This file provides methods to scan SQL input and produce tokens
/// <summary>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "scanner.h"
#include "token.h"

// Keywords table
static struct {
    const char* keyword;
    int tokenId;
} 

keywords[] = {
    {"ASC", SQL_KEYW_ASC},
    {"AVG", SQL_KEYW_AVG},
    {"BY", SQL_KEYW_BY},
    {"COUNT", SQL_KEYW_COUNT},
    {"DELETE", SQL_KEYW_DELETE},
    {"DESC", SQL_KEYW_DESC},
    {"FROM", SQL_KEYW_FROM},
    {"INNER", SQL_KEYW_INNER},
    {"INSERT", SQL_KEYW_INSERT},
    {"INTERSECT", SQL_KEYW_INTERSECT},
    {"INTO", SQL_KEYW_INTO},
    {"JOIN", SQL_KEYW_JOIN},
    {"LIKE", SQL_KEYW_LIKE},
    {"LIMIT", SQL_KEYW_LIMIT},
    {"MAX", SQL_KEYW_MAX},
    {"MIN", SQL_KEYW_MIN},
    {"ON", SQL_KEYW_ON},
    {"ORDER", SQL_KEYW_ORDER},
    {"SELECT", SQL_KEYW_SELECT},
    {"SET", SQL_KEYW_SET},
    {"SUM", SQL_KEYW_SUM},
    {"UNION", SQL_KEYW_UNION},
    {"UPDATE", SQL_KEYW_UPDATE},
    {"VALUES", SQL_KEYW_VALUES},
    {"WHERE", SQL_KEYW_WHERE},
    {NULL, 0}
};

//
// Check if identifier is a keyword
//
static int checkKeyword(const char* s)
{
    for (int i = 0; keywords[i].keyword != NULL; i++)
    {
        // Case-insensitive comparison
        const char* k = keywords[i].keyword;
        const char* p = s;
        int match = 1;
        while (*k && *p)
        {
        if (toupper((unsigned char)*p) != *k)
        {
            match = 0;
            break;
        }
        k++;
        p++;
        }
        if (match && *k == '\0' && *p == '\0')
        return keywords[i].tokenId;
    }
    return SQL_IDENTIFIER;
}

//
// scanner_init
//
void scanner_init(int* lineNumber, int* colNumber, char* value)
{
    *lineNumber = 1;
    *colNumber = 1;
    value[0] = '\0';
}

//
// scanner_nextToken
//
struct Token scanner_nextToken(FILE* input, int* lineNumber, int* colNumber, char* value)
{
    struct Token token;
    token.id = SQL_UNKNOWN;
    token.line = *lineNumber;
    token.col = *colNumber;
    value[0] = '\0';
    
    int c;
    
    // Skip whitespace
    while ((c = fgetc(input)) != EOF)
    {
        if (c == '\n')
        {
        (*lineNumber)++;
        *colNumber = 1;
        }
        else if (c == ' ' || c == '\t' || c == '\r')
        {
        (*colNumber)++;
        }
        else
        {
        break;
        }
    }
    
    if (c == EOF)
    {
        token.id = SQL_EOS;
        token.line = *lineNumber;
        token.col = *colNumber;
        return token;
    }
    
    token.line = *lineNumber;
    token.col = *colNumber;
    
    // Check for single character tokens
    switch (c)
    {
        case '$':
        token.id = SQL_EOS;
        (*colNumber)++;
        return token;
        case ';':
        token.id = SQL_SEMI_COLON;
        value[0] = ';'; value[1] = '\0';
        (*colNumber)++;
        return token;
        case '(':
        token.id = SQL_LEFT_PAREN;
        value[0] = '('; value[1] = '\0';
        (*colNumber)++;
        return token;
        case ')':
        token.id = SQL_RIGHT_PAREN;
        value[0] = ')'; value[1] = '\0';
        (*colNumber)++;
        return token;
        case '*':
        token.id = SQL_ASTERISK;
        value[0] = '*'; value[1] = '\0';
        (*colNumber)++;
        return token;
        case '.':
        token.id = SQL_DOT;
        value[0] = '.'; value[1] = '\0';
        (*colNumber)++;
        return token;
        case '#':
        token.id = SQL_HASH;
        value[0] = '#'; value[1] = '\0';
        (*colNumber)++;
        return token;
        case ',':
        token.id = SQL_COMMA;
        value[0] = ','; value[1] = '\0';
        (*colNumber)++;
        return token;
        case '=':
        token.id = SQL_EQUAL;
        value[0] = '='; value[1] = '\0';
        (*colNumber)++;
        return token;
    }
    
    // Check for two-character operators
    if (c == '>')
    {
        int next = fgetc(input);
        if (next == '=')
        {
        token.id = SQL_GTE;
        value[0] = '>'; value[1] = '='; value[2] = '\0';
        (*colNumber) += 2;
        }
        else
        {
        ungetc(next, input);
        token.id = SQL_GT;
        value[0] = '>'; value[1] = '\0';
        (*colNumber)++;
        }
        return token;
    }
    
    if (c == '<')
    {
        int next = fgetc(input);
        if (next == '=')
        {
        token.id = SQL_LTE;
        value[0] = '<'; value[1] = '='; value[2] = '\0';
        (*colNumber) += 2;
        }
        else if (next == '>')
        {
        token.id = SQL_NOT_EQUAL;
        value[0] = '<'; value[1] = '>'; value[2] = '\0';
        (*colNumber) += 2;
        }
        else
        {
        ungetc(next, input);
        token.id = SQL_LT;
        value[0] = '<'; value[1] = '\0';
        (*colNumber)++;
        }
        return token;
    }
    
    // Check for string literals
    if (c == '"' || c == '\'')
    {
        char quote = c;
        int i = 0;
        (*colNumber)++;
        
        while ((c = fgetc(input)) != EOF && c != quote && c != '\n')
        {
        value[i++] = c;
        (*colNumber)++;
        }
        value[i] = '\0';
        
        if (c == quote)
        (*colNumber)++;
        
        token.id = SQL_STR_LITERAL;
        return token;
    }
    
    // Check for numbers
    if (isdigit(c) || (c == '-' && isdigit(fgetc(input))))
    {
        if (c == '-')
        {
        ungetc(c, input);
        c = fgetc(input);
        }
        
        int i = 0;
        int hasDecimal = 0;
        value[i++] = c;
        (*colNumber)++;
        
        while ((c = fgetc(input)) != EOF)
        {
        if (isdigit(c))
        {
            value[i++] = c;
            (*colNumber)++;
        }
        else if (c == '.' && !hasDecimal)
        {
            value[i++] = c;
            (*colNumber)++;
            hasDecimal = 1;
        }
        else
        {
            ungetc(c, input);
            break;
        }
        }
        value[i] = '\0';
        
        token.id = hasDecimal ? SQL_REAL_LITERAL : SQL_INT_LITERAL;
        return token;
    }
    
    // Check for identifiers/keywords
    if (isalpha(c) || c == '_')
    {
        int i = 0;
        value[i++] = c;
        (*colNumber)++;
        
        while ((c = fgetc(input)) != EOF)
        {
        if (isalnum(c) || c == '_')
        {
            value[i++] = c;
            (*colNumber)++;
        }
        else
        {
            ungetc(c, input);
            break;
        }
        }
        value[i] = '\0';
        
        token.id = checkKeyword(value);
        return token;
    }
    
    // Unknown character
    value[0] = c;
    value[1] = '\0';
    (*colNumber)++;
    return token;
}