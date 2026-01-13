/*analyzer.c*/

/// <sumary>
/// This file provides methods to analyze SQL queries and build an AST
/// <summary>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "analyzer.h"
#include "ast.h"
#include "database.h"
#include "tokenqueue.h"
#include "util.h"

//
// Helper: find table in database
//
static struct TableMeta* findTable(struct Database* db, const char* tableName)
{
    for (int i = 0; i < db->numTables; i++)
    {
        if (icmpStrings(db->tables[i].name, (char*)tableName) == 0)
        return &db->tables[i];
    }
    return NULL;
}

//
// Helper: find column in table
//
static struct ColumnMeta* findColumn(struct TableMeta* table, const char* colName)
{
    for (int i = 0; i < table->numColumns; i++)
    {
        if (icmpStrings(table->columns[i].name, (char*)colName) == 0)
        return &table->columns[i];
    }
    return NULL;
}

//
// Helper: parse function name
//
static int parseFunction(const char* name)
{
    if (icmpStrings((char*)name, "MIN") == 0) return MIN_FUNCTION;
    if (icmpStrings((char*)name, "MAX") == 0) return MAX_FUNCTION;
    if (icmpStrings((char*)name, "SUM") == 0) return SUM_FUNCTION;
    if (icmpStrings((char*)name, "AVG") == 0) return AVG_FUNCTION;
    if (icmpStrings((char*)name, "COUNT") == 0) return COUNT_FUNCTION;
    return NO_FUNCTION;
}

//
// Helper: parse expression operator
//
static int parseOperator(int tokenId)
{
    switch (tokenId)
    {
        case SQL_LT: return EXPR_LT;
        case SQL_LTE: return EXPR_LTE;
        case SQL_GT: return EXPR_GT;
        case SQL_GTE: return EXPR_GTE;
        case SQL_EQUAL: return EXPR_EQUAL;
        case SQL_NOT_EQUAL: return EXPR_NOT_EQUAL;
        case SQL_KEYW_LIKE: return EXPR_LIKE;
        default: return -1;
    }
}

//
// analyzer_build
//
struct QUERY* analyzer_build(struct Database* db, struct TokenQueue* tokens)
{
    if (db == NULL || tokens == NULL) return NULL;
    if (tokenqueue_empty(tokens)) return NULL;
    
    // Make a copy of tokens so we can consume them
    struct TokenQueue* tq = tokenqueue_duplicate(tokens);
    
    // Check for SELECT
    if (tokenqueue_peekToken(tq).id != SQL_KEYW_SELECT)
    {
        printf("**Semantic error: only SELECT queries are supported\n");
        tokenqueue_destroy(tq);
        return NULL;
    }
    tokenqueue_dequeue(tq);  // consume SELECT
    
    // Create query structure
    struct QUERY* query = (struct QUERY*)malloc(sizeof(struct QUERY));
    if (query == NULL) panic("out of memory");
    
    query->queryType = SELECT_QUERY;
    query->q.select = (struct SELECT*)malloc(sizeof(struct SELECT));
    if (query->q.select == NULL) panic("out of memory");
    
    struct SELECT* sel = query->q.select;
    sel->table = NULL;
    sel->columns = NULL;
    sel->join = NULL;
    sel->where = NULL;
    sel->orderby = NULL;
    sel->limit = NULL;
    sel->into = NULL;
    
    // Parse columns (handle *, column list, or function calls)
    struct COLUMN* lastCol = NULL;
    
    while (!tokenqueue_empty(tq))
    {
        struct Token t = tokenqueue_peekToken(tq);
        
        // Check for FROM
        if (t.id == SQL_KEYW_FROM)
        {
        break;
        }
        
        // Skip commas
        if (t.id == SQL_COMMA)
        {
        tokenqueue_dequeue(tq);
        continue;
        }
        
        // Handle *
        if (t.id == SQL_ASTERISK)
        {
        struct COLUMN* col = (struct COLUMN*)malloc(sizeof(struct COLUMN));
        if (col == NULL) panic("out of memory");
        col->table = dupString("*");
        col->name = dupString("*");
        col->function = NO_FUNCTION;
        col->next = NULL;
        
        if (lastCol == NULL)
            sel->columns = col;
        else
            lastCol->next = col;
        lastCol = col;
        
        tokenqueue_dequeue(tq);
        continue;
        }
        
        // Handle function calls: MIN(col), MAX(col), etc.
        if (t.id == SQL_KEYW_MIN || t.id == SQL_KEYW_MAX || t.id == SQL_KEYW_SUM ||
            t.id == SQL_KEYW_AVG || t.id == SQL_KEYW_COUNT)
        {
        int func = NO_FUNCTION;
        switch (t.id)
        {
            case SQL_KEYW_MIN: func = MIN_FUNCTION; break;
            case SQL_KEYW_MAX: func = MAX_FUNCTION; break;
            case SQL_KEYW_SUM: func = SUM_FUNCTION; break;
            case SQL_KEYW_AVG: func = AVG_FUNCTION; break;
            case SQL_KEYW_COUNT: func = COUNT_FUNCTION; break;
        }
        tokenqueue_dequeue(tq);  // consume function name
        
        // Expect (
        if (tokenqueue_empty(tq) || tokenqueue_peekToken(tq).id != SQL_LEFT_PAREN)
        {
            printf("**Semantic error: expected '(' after function\n");
            analyzer_destroy(query);
            tokenqueue_destroy(tq);
            return NULL;
        }
        tokenqueue_dequeue(tq);  // consume (
        
        // Handle COUNT(*)
        if (func == COUNT_FUNCTION && !tokenqueue_empty(tq) && 
            tokenqueue_peekToken(tq).id == SQL_ASTERISK)
        {
            struct COLUMN* col = (struct COLUMN*)malloc(sizeof(struct COLUMN));
            if (col == NULL) panic("out of memory");
            col->table = dupString("*");
            col->name = dupString("*");
            col->function = func;
            col->next = NULL;
            
            if (lastCol == NULL)
            sel->columns = col;
            else
            lastCol->next = col;
            lastCol = col;
            
            tokenqueue_dequeue(tq);  // consume *
        }
        else
        {
            // Parse column name
            if (tokenqueue_empty(tq) || tokenqueue_peekToken(tq).id != SQL_IDENTIFIER)
            {
            printf("**Semantic error: expected column name in function\n");
            analyzer_destroy(query);
            tokenqueue_destroy(tq);
            return NULL;
            }
            
            char* colName = dupString(tokenqueue_peekValue(tq));
            tokenqueue_dequeue(tq);
            
            char* tableName = NULL;
            
            // Check for table.column
            if (!tokenqueue_empty(tq) && tokenqueue_peekToken(tq).id == SQL_DOT)
            {
            tokenqueue_dequeue(tq);  // consume .
            tableName = colName;
            colName = dupString(tokenqueue_peekValue(tq));
            tokenqueue_dequeue(tq);
            }
            
            struct COLUMN* col = (struct COLUMN*)malloc(sizeof(struct COLUMN));
            if (col == NULL) panic("out of memory");
            col->table = tableName;
            col->name = colName;
            col->function = func;
            col->next = NULL;
            
            if (lastCol == NULL)
            sel->columns = col;
            else
            lastCol->next = col;
            lastCol = col;
        }
        
        // Expect )
        if (tokenqueue_empty(tq) || tokenqueue_peekToken(tq).id != SQL_RIGHT_PAREN)
        {
            printf("**Semantic error: expected ')' after function argument\n");
            analyzer_destroy(query);
            tokenqueue_destroy(tq);
            return NULL;
        }
        tokenqueue_dequeue(tq);  // consume )
        
        continue;
        }
        
        // Handle identifier (column name or table.column)
        if (t.id == SQL_IDENTIFIER)
        {
        char* name1 = dupString(tokenqueue_peekValue(tq));
        tokenqueue_dequeue(tq);
        
        char* tableName = NULL;
        char* colName = name1;
        
        // Check for table.column
        if (!tokenqueue_empty(tq) && tokenqueue_peekToken(tq).id == SQL_DOT)
        {
            tokenqueue_dequeue(tq);  // consume .
            tableName = name1;
            colName = dupString(tokenqueue_peekValue(tq));
            tokenqueue_dequeue(tq);
        }
        
        struct COLUMN* col = (struct COLUMN*)malloc(sizeof(struct COLUMN));
        if (col == NULL) panic("out of memory");
        col->table = tableName;
        col->name = colName;
        col->function = NO_FUNCTION;
        col->next = NULL;
        
        if (lastCol == NULL)
            sel->columns = col;
        else
            lastCol->next = col;
        lastCol = col;
        
        continue;
        }
        
        // Unknown token in column list
        break;
    }
    
    // Parse FROM clause
    if (tokenqueue_empty(tq) || tokenqueue_peekToken(tq).id != SQL_KEYW_FROM)
    {
        printf("**Semantic error: expected FROM clause\n");
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
    }
    tokenqueue_dequeue(tq);  // consume FROM
    
    // Get table name
    if (tokenqueue_empty(tq) || tokenqueue_peekToken(tq).id != SQL_IDENTIFIER)
    {
        printf("**Semantic error: expected table name after FROM\n");
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
    }
    
    sel->table = dupString(tokenqueue_peekValue(tq));
    tokenqueue_dequeue(tq);
    
    // Validate table exists
    struct TableMeta* tableMeta = findTable(db, sel->table);
    if (tableMeta == NULL)
    {
        printf("**Semantic error: table '%s' not found\n", sel->table);
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
    }
    
    // Expand * to all columns in the table
    struct COLUMN* col = sel->columns;
    struct COLUMN* prevCol = NULL;
    while (col != NULL)
    {
        if (strcmp(col->name, "*") == 0 && (col->table == NULL || strcmp(col->table, "*") == 0))
        {
        // This is a SELECT * - expand to all columns
        struct COLUMN* firstNewCol = NULL;
        struct COLUMN* lastNewCol = NULL;
        
        for (int i = 0; i < tableMeta->numColumns; i++)
        {
            struct COLUMN* newCol = (struct COLUMN*)malloc(sizeof(struct COLUMN));
            if (newCol == NULL) panic("out of memory");
            newCol->table = dupString(sel->table);
            newCol->name = dupString(tableMeta->columns[i].name);
            newCol->function = NO_FUNCTION;
            newCol->next = NULL;
            
            if (firstNewCol == NULL)
            firstNewCol = newCol;
            else
            lastNewCol->next = newCol;
            lastNewCol = newCol;
        }
        
        // Link the expanded columns into the list
        if (prevCol == NULL)
            sel->columns = firstNewCol;
        else
            prevCol->next = firstNewCol;
        
        if (lastNewCol != NULL)
            lastNewCol->next = col->next;
        
        // Free the old * column
        struct COLUMN* oldCol = col;
        col = (firstNewCol != NULL) ? firstNewCol : col->next;
        if (oldCol->table != NULL) free(oldCol->table);
        if (oldCol->name != NULL) free(oldCol->name);
        free(oldCol);
        
        // Update prevCol to point to the last expanded column
        prevCol = lastNewCol;
        continue;
        }
        
        prevCol = col;
        col = col->next;
    }
    
    // Fill in table names for columns that don't have them
    col = sel->columns;
    while (col != NULL)
    {
        if (col->table == NULL)
        {
        col->table = dupString(sel->table);
        }
        col = col->next;
    }
    
    // Parse optional WHERE clause
    if (!tokenqueue_empty(tq) && tokenqueue_peekToken(tq).id == SQL_KEYW_WHERE)
    {
        tokenqueue_dequeue(tq);  // consume WHERE
        
        sel->where = (struct WHERE*)malloc(sizeof(struct WHERE));
        if (sel->where == NULL) panic("out of memory");
        
        sel->where->expr = (struct EXPR*)malloc(sizeof(struct EXPR));
        if (sel->where->expr == NULL) panic("out of memory");
        
        // Parse column
        if (tokenqueue_empty(tq) || tokenqueue_peekToken(tq).id != SQL_IDENTIFIER)
        {
        printf("**Semantic error: expected column name in WHERE clause\n");
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
        }
        
        char* name1 = dupString(tokenqueue_peekValue(tq));
        tokenqueue_dequeue(tq);
        
        char* tblName = NULL;
        char* cName = name1;
        
        if (!tokenqueue_empty(tq) && tokenqueue_peekToken(tq).id == SQL_DOT)
        {
        tokenqueue_dequeue(tq);
        tblName = name1;
        cName = dupString(tokenqueue_peekValue(tq));
        tokenqueue_dequeue(tq);
        }
        
        sel->where->expr->column = (struct COLUMN*)malloc(sizeof(struct COLUMN));
        if (sel->where->expr->column == NULL) panic("out of memory");
        sel->where->expr->column->table = tblName ? tblName : dupString(sel->table);
        sel->where->expr->column->name = cName;
        sel->where->expr->column->function = NO_FUNCTION;
        sel->where->expr->column->next = NULL;
        
        // Parse operator
        if (tokenqueue_empty(tq))
        {
        printf("**Semantic error: expected operator in WHERE clause\n");
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
        }
        
        int op = parseOperator(tokenqueue_peekToken(tq).id);
        if (op < 0)
        {
        printf("**Semantic error: invalid operator in WHERE clause\n");
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
        }
        sel->where->expr->operator = op;
        tokenqueue_dequeue(tq);
        
        // Parse literal value
        if (tokenqueue_empty(tq))
        {
        printf("**Semantic error: expected value in WHERE clause\n");
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
        }
        
        struct Token valToken = tokenqueue_peekToken(tq);
        if (valToken.id == SQL_INT_LITERAL)
        {
        sel->where->expr->litType = INTEGER_LITERAL;
        sel->where->expr->value = dupString(tokenqueue_peekValue(tq));
        }
        else if (valToken.id == SQL_REAL_LITERAL)
        {
        sel->where->expr->litType = REAL_LITERAL;
        sel->where->expr->value = dupString(tokenqueue_peekValue(tq));
        }
        else if (valToken.id == SQL_STR_LITERAL)
        {
        sel->where->expr->litType = STRING_LITERAL;
        sel->where->expr->value = dupString(tokenqueue_peekValue(tq));
        }
        else
        {
        printf("**Semantic error: expected literal value in WHERE clause\n");
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
        }
        tokenqueue_dequeue(tq);
    }
    
    // Parse optional ORDER BY clause
    if (!tokenqueue_empty(tq) && tokenqueue_peekToken(tq).id == SQL_KEYW_ORDER)
    {
        tokenqueue_dequeue(tq);  // consume ORDER
        
        if (tokenqueue_empty(tq) || tokenqueue_peekToken(tq).id != SQL_KEYW_BY)
        {
        printf("**Semantic error: expected BY after ORDER\n");
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
        }
        tokenqueue_dequeue(tq);  // consume BY
        
        sel->orderby = (struct ORDERBY*)malloc(sizeof(struct ORDERBY));
        if (sel->orderby == NULL) panic("out of memory");
        sel->orderby->ascending = true;
        
        // Parse column
        if (tokenqueue_empty(tq) || tokenqueue_peekToken(tq).id != SQL_IDENTIFIER)
        {
        printf("**Semantic error: expected column name in ORDER BY\n");
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
        }
        
        char* name1 = dupString(tokenqueue_peekValue(tq));
        tokenqueue_dequeue(tq);
        
        char* tblName = NULL;
        char* cName = name1;
        
        if (!tokenqueue_empty(tq) && tokenqueue_peekToken(tq).id == SQL_DOT)
        {
        tokenqueue_dequeue(tq);
        tblName = name1;
        cName = dupString(tokenqueue_peekValue(tq));
        tokenqueue_dequeue(tq);
        }
        
        sel->orderby->column = (struct COLUMN*)malloc(sizeof(struct COLUMN));
        if (sel->orderby->column == NULL) panic("out of memory");
        sel->orderby->column->table = tblName ? tblName : dupString(sel->table);
        sel->orderby->column->name = cName;
        sel->orderby->column->function = NO_FUNCTION;
        sel->orderby->column->next = NULL;
        
        // Check for ASC/DESC
        if (!tokenqueue_empty(tq))
        {
        if (tokenqueue_peekToken(tq).id == SQL_KEYW_ASC)
        {
            sel->orderby->ascending = true;
            tokenqueue_dequeue(tq);
        }
        else if (tokenqueue_peekToken(tq).id == SQL_KEYW_DESC)
        {
            sel->orderby->ascending = false;
            tokenqueue_dequeue(tq);
        }
        }
    }
    
    // Parse optional LIMIT clause
    if (!tokenqueue_empty(tq) && tokenqueue_peekToken(tq).id == SQL_KEYW_LIMIT)
    {
        tokenqueue_dequeue(tq);  // consume LIMIT
        
        if (tokenqueue_empty(tq) || tokenqueue_peekToken(tq).id != SQL_INT_LITERAL)
        {
        printf("**Semantic error: expected integer after LIMIT\n");
        analyzer_destroy(query);
        tokenqueue_destroy(tq);
        return NULL;
        }
        
        sel->limit = (struct LIMIT*)malloc(sizeof(struct LIMIT));
        if (sel->limit == NULL) panic("out of memory");
        sel->limit->N = atoi(tokenqueue_peekValue(tq));
        tokenqueue_dequeue(tq);
    }
    
    tokenqueue_destroy(tq);
    return query;
}

//
// Helper: free column list
//
static void freeColumns(struct COLUMN* col)
{
    while (col != NULL)
    {
        struct COLUMN* next = col->next;
        if (col->table != NULL) free(col->table);
        if (col->name != NULL) free(col->name);
        free(col);
        col = next;
    }
}

//
// analyzer_destroy
//
void analyzer_destroy(struct QUERY* query)
{
    if (query == NULL) return;
    
    if (query->queryType == SELECT_QUERY && query->q.select != NULL)
    {
        struct SELECT* sel = query->q.select;
        
        if (sel->table != NULL) free(sel->table);
        
        freeColumns(sel->columns);
        
        if (sel->join != NULL)
        {
        if (sel->join->table != NULL) free(sel->join->table);
        freeColumns(sel->join->left);
        freeColumns(sel->join->right);
        free(sel->join);
        }
        
        if (sel->where != NULL)
        {
        if (sel->where->expr != NULL)
        {
            freeColumns(sel->where->expr->column);
            if (sel->where->expr->value != NULL) free(sel->where->expr->value);
            free(sel->where->expr);
        }
        free(sel->where);
        }
        
        if (sel->orderby != NULL)
        {
        freeColumns(sel->orderby->column);
        free(sel->orderby);
        }
        
        if (sel->limit != NULL) free(sel->limit);
        if (sel->into != NULL)
        {
        if (sel->into->table != NULL) free(sel->into->table);
        free(sel->into);
        }
        
        free(sel);
    }
    
    free(query);
}