/*database.c*/

/// <sumary>
/// This file provides methods to manage databases
/// <summary>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "database.h"
#include "util.h"

//
// database_open
//
struct Database* database_open(char* database)
{
    if (database == NULL) return NULL;
    
    // Build path to database meta file
    char path[256];
    snprintf(path, sizeof(path), "%s/%s.meta", database, database);
    
    FILE* fp = fopen(path, "r");
    if (fp == NULL) return NULL;
    
    // Create database structure
    struct Database* db = (struct Database*)malloc(sizeof(struct Database));
    if (db == NULL) panic("out of memory");
    
    db->name = dupString(database);
    
    // Read number of tables
    char line[256];
    if (fgets(line, sizeof(line), fp) == NULL)
    {
        free(db->name);
        free(db);
        fclose(fp);
        return NULL;
    }
    db->numTables = atoi(line);
    
    // Allocate table array
    db->tables = (struct TableMeta*)malloc(sizeof(struct TableMeta) * db->numTables);
    if (db->tables == NULL) panic("out of memory");
    
    // Read table names
    for (int t = 0; t < db->numTables; t++)
    {
        if (fgets(line, sizeof(line), fp) == NULL) break;
        db->tables[t].name = dupAndStripEOLN(line);
        db->tables[t].columns = NULL;
        db->tables[t].numColumns = 0;
        db->tables[t].recordSize = 0;
    }
    
    fclose(fp);
    
    // Now read each table's meta file
    for (int t = 0; t < db->numTables; t++)
    {
        snprintf(path, sizeof(path), "%s/%s.meta", database, db->tables[t].name);
        
        fp = fopen(path, "r");
        if (fp == NULL) continue;
        
        // Read record size
        if (fgets(line, sizeof(line), fp) != NULL)
        db->tables[t].recordSize = atoi(line);
        
        // Read number of columns
        if (fgets(line, sizeof(line), fp) != NULL)
        db->tables[t].numColumns = atoi(line);
        
        // Allocate columns
        db->tables[t].columns = (struct ColumnMeta*)malloc(
        sizeof(struct ColumnMeta) * db->tables[t].numColumns);
        if (db->tables[t].columns == NULL) panic("out of memory");
        
        // Read each column
        for (int c = 0; c < db->tables[t].numColumns; c++)
        {
        if (fgets(line, sizeof(line), fp) == NULL) break;
        
        // Parse: name type index-type
        char name[64], type[64], indexType[64];
        if (sscanf(line, "%s %s %s", name, type, indexType) >= 2)
        {
            db->tables[t].columns[c].name = dupString(name);
            
            // Parse type
            if (strcmp(type, "int") == 0)
            db->tables[t].columns[c].colType = COL_TYPE_INT;
            else if (strcmp(type, "real") == 0)
            db->tables[t].columns[c].colType = COL_TYPE_REAL;
            else
            db->tables[t].columns[c].colType = COL_TYPE_STRING;
            
            // Parse index type
            if (strcmp(indexType, "unique-indexed") == 0)
            db->tables[t].columns[c].indexType = COL_UNIQUE_INDEXED;
            else if (strcmp(indexType, "indexed") == 0)
            db->tables[t].columns[c].indexType = COL_INDEXED;
            else
            db->tables[t].columns[c].indexType = COL_NON_INDEXED;
        }
        }
        
        fclose(fp);
    }
    return db;
}

//
// database_close
//
void database_close(struct Database* db)
{
    if (db == NULL) return;
    
    for (int t = 0; t < db->numTables; t++)
    {
        if (db->tables[t].name != NULL)
        free(db->tables[t].name);
        
        if (db->tables[t].columns != NULL)
        {
        for (int c = 0; c < db->tables[t].numColumns; c++)
        {
            if (db->tables[t].columns[c].name != NULL)
            free(db->tables[t].columns[c].name);
        }
        free(db->tables[t].columns);
        }
    }
    
    if (db->tables != NULL) free(db->tables);
    if (db->name != NULL) free(db->name);
    free(db);
}