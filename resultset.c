/*resultset.c*/

/// <sumary>
/// This file provides methods to manage result sets for SQL queries
/// <summary>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "resultset.h"
#include "util.h"
#define INITIAL_CAPACITY 16

//
// Helper to get column at position (1-based)
//
static struct RSColumn* getColumn(struct ResultSet* rs, int pos)
{
    if (rs == NULL || pos < 1 || pos > rs->numCols) return NULL;
    
    struct RSColumn* col = rs->columns;
    for (int i = 1; i < pos && col != NULL; i++)
        col = col->next;
    
    return col;
}

//
// resultset_create
//
struct ResultSet* resultset_create(void)
{
    struct ResultSet* rs = (struct ResultSet*)malloc(sizeof(struct ResultSet));
    if (rs == NULL) panic("out of memory");
    
    rs->columns = NULL;
    rs->numRows = 0;
    rs->numCols = 0;
    return rs;
}

//
// resultset_destroy
//
void resultset_destroy(struct ResultSet* rs)
{
    if (rs == NULL) return;
    
    struct RSColumn* col = rs->columns;
    while (col != NULL)
    {
        struct RSColumn* next = col->next;
        
        // Free column name and table name
        if (col->tableName != NULL) free(col->tableName);
        if (col->colName != NULL) free(col->colName);
        
        // Free string values in data
        if (col->data != NULL)
        {
        for (int i = 0; i < col->N; i++)
        {
            if (col->coltype == COL_TYPE_STRING && col->data[i].value.s != NULL)
            free(col->data[i].value.s);
        }
        free(col->data);
        }
        
        free(col);
        col = next;
    }
    
    free(rs);
}

//
// resultset_insertColumn
//
int resultset_insertColumn(struct ResultSet* rs, int position, char* tableName, char* columnName, int function, int colType)
{
    if (rs == NULL) panic("rs is NULL");
    
    // Create new column
    struct RSColumn* newCol = (struct RSColumn*)malloc(sizeof(struct RSColumn));
    if (newCol == NULL) panic("out of memory");
    
    newCol->tableName = dupString(tableName);
    newCol->colName = dupString(columnName);
    newCol->function = function;
    newCol->coltype = colType;
    newCol->next = NULL;
    newCol->N = 0;
    newCol->cursor = 0;
    newCol->size = INITIAL_CAPACITY;
    newCol->data = (struct RSValue*)malloc(sizeof(struct RSValue) * INITIAL_CAPACITY);
    if (newCol->data == NULL) panic("out of memory");
    
    // Insert at position
    if (position <= 1 || rs->columns == NULL)
    {
        newCol->next = rs->columns;
        rs->columns = newCol;
    }
    else
    {
        struct RSColumn* prev = rs->columns;
        for (int i = 1; i < position - 1 && prev->next != NULL; i++)
        prev = prev->next;
        newCol->next = prev->next;
        prev->next = newCol;
    }
    
    rs->numCols++;
    return position;
}

//
// resultset_findColumn
//
int resultset_findColumn(struct ResultSet* rs, int startPos, char* tableName, char* columnName)
{
    if (rs == NULL) return -1;
    
    struct RSColumn* col = rs->columns;
    int pos = 1;
    
    // Skip to startPos
    while (col != NULL && pos < startPos)
    {
        col = col->next;
        pos++;
    }
    
    // Search from startPos
    while (col != NULL)
    {
        if (icmpStrings(col->tableName, tableName) == 0 &&
            icmpStrings(col->colName, columnName) == 0)
        return pos;
        col = col->next;
        pos++;
    }
    
    return -1;
}

//
// resultset_deleteColumn
//
void resultset_deleteColumn(struct ResultSet* rs, int position)
{
    if (rs == NULL || position < 1 || position > rs->numCols) return;
    
    struct RSColumn* toDelete;
    
    if (position == 1)
    {
        toDelete = rs->columns;
        rs->columns = toDelete->next;
    }
    else
    {
        struct RSColumn* prev = rs->columns;
        for (int i = 1; i < position - 1; i++)
        prev = prev->next;
        toDelete = prev->next;
        prev->next = toDelete->next;
    }
    
    // Free the column
    if (toDelete->tableName != NULL) free(toDelete->tableName);
    if (toDelete->colName != NULL) free(toDelete->colName);
    if (toDelete->data != NULL)
    {
        for (int i = 0; i < toDelete->N; i++)
        {
        if (toDelete->coltype == COL_TYPE_STRING && toDelete->data[i].value.s != NULL)
            free(toDelete->data[i].value.s);
        }
        free(toDelete->data);
    }
    free(toDelete);
    
    rs->numCols--;
}

//
// resultset_moveColumn
//
void resultset_moveColumn(struct ResultSet* rs, int fromPos, int toPos)
{
    if (rs == NULL || fromPos < 1 || fromPos > rs->numCols) return;
    if (toPos < 1 || toPos > rs->numCols + 1) return;
    if (fromPos == toPos || fromPos == toPos - 1) return;
    
    // Remove from current position
    struct RSColumn* col;
    if (fromPos == 1)
    {
        col = rs->columns;
        rs->columns = col->next;
    }
    else
    {
        struct RSColumn* prev = rs->columns;
        for (int i = 1; i < fromPos - 1; i++)
        prev = prev->next;
        col = prev->next;
        prev->next = col->next;
    }
    
    // Insert at new position
    if (toPos <= 1)
    {
        col->next = rs->columns;
        rs->columns = col;
    }
    else
    {
        int adjustedPos = (toPos > fromPos) ? toPos - 1 : toPos;
        struct RSColumn* prev = rs->columns;
        for (int i = 1; i < adjustedPos - 1 && prev->next != NULL; i++)
        prev = prev->next;
        col->next = prev->next;
        prev->next = col;
    }
}

//
// resultset_addRow
//
int resultset_addRow(struct ResultSet* rs)
{
    if (rs == NULL) panic("rs is NULL");
    
    rs->numRows++;
    
    struct RSColumn* col = rs->columns;
    while (col != NULL)
    {
        // Grow array if needed
        if (col->N >= col->size)
        {
        col->size *= 2;
        col->data = (struct RSValue*)realloc(col->data, sizeof(struct RSValue) * col->size);
        if (col->data == NULL) panic("out of memory");
        }
        
        // Initialize with default value
        col->data[col->N].valueType = col->coltype;
        if (col->coltype == COL_TYPE_INT)
        col->data[col->N].value.i = 0;
        else if (col->coltype == COL_TYPE_REAL)
        col->data[col->N].value.r = 0.0;
        else
        col->data[col->N].value.s = dupString("");
        
        col->N++;
        col = col->next;
    }
    
    return rs->numRows;
}

//
// resultset_deleteRow
//
void resultset_deleteRow(struct ResultSet* rs, int rowNum)
{
    if (rs == NULL || rowNum < 1 || rowNum > rs->numRows) return;
    
    struct RSColumn* col = rs->columns;
    while (col != NULL)
    {
        int idx = rowNum - 1;
        
        // Free string if needed
        if (col->coltype == COL_TYPE_STRING && col->data[idx].value.s != NULL)
        free(col->data[idx].value.s);
        
        // Shift remaining elements
        for (int i = idx; i < col->N - 1; i++)
        col->data[i] = col->data[i + 1];
        
        col->N--;
        col = col->next;
    }
    
    rs->numRows--;
}

//
// resultset_applyFunction
//
void resultset_applyFunction(struct ResultSet* rs, int function, int colNum)
{
    if (rs == NULL) panic("rs is NULL");
    if (function == NO_FUNCTION) panic("cannot apply NO_FUNCTION");
    
    struct RSColumn* col = getColumn(rs, colNum);
    if (col == NULL) return;
    
    col->function = function;
    
    if (col->N == 0)
    {
        rs->numRows = 0;
        return;
    }
    
    double result = 0;
    
    switch (function)
    {
        case MIN_FUNCTION:
        if (col->coltype == COL_TYPE_INT)
        {
            int minVal = col->data[0].value.i;
            for (int i = 1; i < col->N; i++)
            if (col->data[i].value.i < minVal) minVal = col->data[i].value.i;
            col->data[0].value.i = minVal;
        }
        else if (col->coltype == COL_TYPE_REAL)
        {
            double minVal = col->data[0].value.r;
            for (int i = 1; i < col->N; i++)
            if (col->data[i].value.r < minVal) minVal = col->data[i].value.r;
            col->data[0].value.r = minVal;
        }
        break;
        
        case MAX_FUNCTION:
        if (col->coltype == COL_TYPE_INT)
        {
            int maxVal = col->data[0].value.i;
            for (int i = 1; i < col->N; i++)
            if (col->data[i].value.i > maxVal) maxVal = col->data[i].value.i;
            col->data[0].value.i = maxVal;
        }
        else if (col->coltype == COL_TYPE_REAL)
        {
            double maxVal = col->data[0].value.r;
            for (int i = 1; i < col->N; i++)
            if (col->data[i].value.r > maxVal) maxVal = col->data[i].value.r;
            col->data[0].value.r = maxVal;
        }
        break;
        
        case SUM_FUNCTION:
        if (col->coltype == COL_TYPE_INT)
        {
            int sum = 0;
            for (int i = 0; i < col->N; i++)
            sum += col->data[i].value.i;
            col->data[0].value.i = sum;
        }
        else if (col->coltype == COL_TYPE_REAL)
        {
            double sum = 0.0;
            for (int i = 0; i < col->N; i++)
            sum += col->data[i].value.r;
            col->data[0].value.r = sum;
        }
        break;
        
        case AVG_FUNCTION:
        if (col->coltype == COL_TYPE_INT)
        {
            int sum = 0;
            for (int i = 0; i < col->N; i++)
            sum += col->data[i].value.i;
            // Store as real for average
            col->coltype = COL_TYPE_REAL;
            col->data[0].value.r = (double)sum / col->N;
        }
        else if (col->coltype == COL_TYPE_REAL)
        {
            double sum = 0.0;
            for (int i = 0; i < col->N; i++)
            sum += col->data[i].value.r;
            col->data[0].value.r = sum / col->N;
        }
        break;
        
        case COUNT_FUNCTION:
        col->coltype = COL_TYPE_INT;
        col->data[0].value.i = col->N;
        break;
    }
    
    col->N = 1;
    rs->numRows = 1;
}

//
// resultset_putInt
//
void resultset_putInt(struct ResultSet* rs, int row, int col, int value)
{
    struct RSColumn* column = getColumn(rs, col);
    if (column == NULL || row < 1 || row > column->N) return;
    column->data[row - 1].value.i = value;
}

//
// resultset_putReal
//
void resultset_putReal(struct ResultSet* rs, int row, int col, double value)
{
    struct RSColumn* column = getColumn(rs, col);
    if (column == NULL || row < 1 || row > column->N) return;
    column->data[row - 1].value.r = value;
}

//
// resultset_putString
//
void resultset_putString(struct ResultSet* rs, int row, int col, char* value)
{
    struct RSColumn* column = getColumn(rs, col);
    if (column == NULL || row < 1 || row > column->N) return;
    
    // Free old string
    if (column->data[row - 1].value.s != NULL)
        free(column->data[row - 1].value.s);
    
    column->data[row - 1].value.s = dupString(value);
}

//
// resultset_getInt
//
int resultset_getInt(struct ResultSet* rs, int row, int col)
{
    struct RSColumn* column = getColumn(rs, col);
    if (column == NULL || row < 1 || row > column->N) return 0;
    return column->data[row - 1].value.i;
}

//
// resultset_getReal
//
double resultset_getReal(struct ResultSet* rs, int row, int col)
{
    struct RSColumn* column = getColumn(rs, col);
    if (column == NULL || row < 1 || row > column->N) return 0.0;
    return column->data[row - 1].value.r;
}

//
// resultset_getString
//
char* resultset_getString(struct ResultSet* rs, int row, int col)
{
    struct RSColumn* column = getColumn(rs, col);
    if (column == NULL || row < 1 || row > column->N) return NULL;
    return dupString(column->data[row - 1].value.s);
}

//
// resultset_print
//
void resultset_print(struct ResultSet* rs)
{
    if (rs == NULL)
    {
        printf("(null result set)\n");
        return;
    }
    
    // Print header
    struct RSColumn* col = rs->columns;
    while (col != NULL)
    {
        if (col->function != NO_FUNCTION)
        {
        const char* funcName = "";
        switch (col->function)
        {
            case MIN_FUNCTION: funcName = "MIN"; break;
            case MAX_FUNCTION: funcName = "MAX"; break;
            case SUM_FUNCTION: funcName = "SUM"; break;
            case AVG_FUNCTION: funcName = "AVG"; break;
            case COUNT_FUNCTION: funcName = "COUNT"; break;
        }
        printf("%s(%s.%s)", funcName, col->tableName, col->colName);
        }
        else
        {
        printf("%s.%s", col->tableName, col->colName);
        }
        
        if (col->next != NULL) printf(" ");
        col = col->next;
    }
    printf("\n");
    
    // Print rows
    for (int row = 1; row <= rs->numRows; row++)
    {
        col = rs->columns;
        while (col != NULL)
        {
        int idx = row - 1;
        if (idx < col->N)
        {
            if (col->coltype == COL_TYPE_INT)
            printf("%d", col->data[idx].value.i);
            else if (col->coltype == COL_TYPE_REAL)
            printf("%f", col->data[idx].value.r);
            else
            printf("%s", col->data[idx].value.s ? col->data[idx].value.s : "(null)");
        }
        
        if (col->next != NULL) printf(" ");
        col = col->next;
        }
        printf("\n");
    }
}