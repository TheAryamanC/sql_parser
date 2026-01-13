/*execute.c*/

/// <sumary>
/// This file provides methods to execute SQL queries
/// <summary>

#include <assert.h>
#include <stdbool.h> // true, false
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "ast.h"
#include "database.h"
#include "resultset.h"
#include "util.h"

//
// execute_query
//
// execute a select query, which for now means print the resulting parts of a
// database reference in the query
//
void execute_query(struct Database *db, struct QUERY *query, struct ResultSet *rSet) {
  if (db == NULL)
    panic("db is NULL (execute)");
  if (query == NULL)
    panic("query is NULL (execute)");

  // only SELECT queries are supported for now
  if (query->queryType != SELECT_QUERY) {
    printf("**INTERNAL ERROR: execute() only supports SELECT queries.\n");
    return;
  }

  struct SELECT *select = query->q.select;

  // pointer to the table meta data
  struct TableMeta *tablemeta = NULL;
  for (int t = 0; t < db->numTables; t++) {
    if (icmpStrings(db->tables[t].name, select->table) == 0)
    {
      tablemeta = &db->tables[t];
      break;
    }
  }
  assert(tablemeta != NULL);

  // build the result set
  for (int i = 0; i < tablemeta->numColumns; i++) {
    resultset_insertColumn(rSet, i + 1, tablemeta->name, (tablemeta->columns[i]).name, NO_FUNCTION, (tablemeta->columns[i]).colType);
  }

  // open the table's data file
  char path[(2 * DATABASE_MAX_ID_LENGTH) + 10];
  strcpy(path, db->name);
  strcat(path, "/");
  strcat(path, tablemeta->name);
  strcat(path, ".data");

  FILE *datafile = fopen(path, "r");
  if (datafile == NULL) // unable to open:
  {
    printf("**INTERNAL ERROR: table's data file '%s' not found.\n", path);
    panic("execution halted");
    exit(-1);
  }

  // buffer to read each row
  int dataBufferSize =
      tablemeta->recordSize + 3; // ends with $\n + null terminator
  char *dataBuffer = (char *)malloc(sizeof(char) * dataBufferSize);
  if (dataBuffer == NULL)
    panic("out of memory");

  while (true) {
    fgets(dataBuffer, dataBufferSize, datafile);
    if (feof(datafile)) {
      break;
    }
    char *cp = dataBuffer;
    char *end = NULL;
    int rowNumber = resultset_addRow(rSet);
    for (int i = 0; i < tablemeta->numColumns; i++) {
      int colNumber = i + 1;
      if ((tablemeta->columns[i]).colType == COL_TYPE_INT) {
        end = strchr(cp, ' ');
        *end = '\0';
        int value = atoi(cp);
        resultset_putInt(rSet, rowNumber, colNumber, value);
        cp = end + 1;
      } else if (tablemeta->columns[i].colType == COL_TYPE_REAL) {
        end = strchr(cp, ' ');
        assert(end != NULL);
        *end = '\0';
        double value = atof(cp);
        resultset_putReal(rSet, rowNumber, colNumber, value);
        cp = end + 1;
      } else {
        char quote = *cp;
        end = cp;
        end++;
        while (*end != quote) {
          end++;
        }
        *end = '\0';
        resultset_putString(rSet, rowNumber, colNumber, cp + 1);
        cp = end + 2;
      }
    }
  }
  // free resources
  free(dataBuffer);

  if (select->where != NULL) {
    int index = 0;
    for (int i = 0; i < tablemeta->numColumns; i++) {
      if (strcasecmp(tablemeta->columns[i].name,
                     select->where->expr->column->name) == 0) {
        index = i;
      }
    }
    if (tablemeta->columns[index].colType == COL_TYPE_INT) {
      int rh_val = atoi(select->where->expr->value);

      for (int i = rSet->numRows; i > 0; i--) {
        int lh_val = resultset_getInt(rSet, i, index + 1);
        bool result = NULL;
        switch (select->where->expr->operator) {
        case EXPR_LT:
          result = lh_val < rh_val;
          break;
        case EXPR_LTE:
          result = lh_val <= rh_val;
          break;
        case EXPR_GT:
          result = lh_val > rh_val;
          break;
        case EXPR_GTE:
          result = lh_val >= rh_val;
          break;
        case EXPR_EQUAL:
          result = lh_val == rh_val;
          break;
        case EXPR_NOT_EQUAL:
          result = lh_val != rh_val;
          break;
        }

        if (result == false) {
          resultset_deleteRow(rSet, i);
        }
      }
    } else if (tablemeta->columns[index].colType == COL_TYPE_REAL) {
      double rh_val = atof(select->where->expr->value);

      for (int i = rSet->numRows; i > 0; i--) {
        double lh_val = resultset_getReal(rSet, i, index + 1);
        bool result = NULL;
        switch (select->where->expr->operator) {
        case EXPR_LT:
          result = lh_val < rh_val;
          break;
        case EXPR_LTE:
          result = lh_val <= rh_val;
          break;
        case EXPR_GT:
          result = lh_val > rh_val;
          break;
        case EXPR_GTE:
          result = lh_val >= rh_val;
          break;
        case EXPR_EQUAL:
          result = lh_val == rh_val;
          break;
        case EXPR_NOT_EQUAL:
          result = lh_val != rh_val;
          break;
        }

        if (result == false) {
          resultset_deleteRow(rSet, i);
        }
      }
    } else {
      char *rh_val = select->where->expr->value;
      int result = 0;

      for (int i = rSet->numRows; i > 0; i--) {
        char *lh_val = resultset_getString(rSet, i, index + 1);
        bool result = NULL;
        switch (select->where->expr->operator) {
        case EXPR_LT:
          result = (strcasecmp(lh_val, rh_val) < 0);
          break;
        case EXPR_LTE:
          result = (strcasecmp(lh_val, rh_val) <= 0);
          break;
        case EXPR_GT:
          result = (strcasecmp(lh_val, rh_val) > 0);
          break;
        case EXPR_GTE:
          result = (strcasecmp(lh_val, rh_val) >= 0);
          break;
        case EXPR_EQUAL:
          result = (strcasecmp(lh_val, rh_val) == 0);
          break;
        case EXPR_NOT_EQUAL:
          result = (strcasecmp(lh_val, rh_val) != 0);
          break;
        }

        if (result == false) {
          resultset_deleteRow(rSet, i);
        }
        free(lh_val);
      }
    }
  }

  bool inAST = false;
  for (int i = tablemeta->numColumns; i > 0; i--) {
    struct COLUMN *column = query->q.select->columns;
    while (column != NULL) {
      if (strcasecmp(column->name, tablemeta->columns[i - 1].name) == 0) {
        inAST = true;
      }
      column = column->next;
    }
    if (inAST == false) {
      resultset_deleteColumn(rSet, i);
    }
    inAST = false;
  }

  struct COLUMN *column_pos = query->q.select->columns;
  int index_col_pos = 1;
  int col_pos = 0;
  while (column_pos != NULL) {
    col_pos = resultset_findColumn(rSet, index_col_pos, tablemeta->name,
                                   column_pos->name);
    resultset_moveColumn(rSet, col_pos, index_col_pos);
    index_col_pos++;
    column_pos = column_pos->next;
  }

  struct COLUMN *agg_function = query->q.select->columns;
  int agg_func_pos = 1;
  while (agg_function != NULL) {
    if (agg_function->function != NO_FUNCTION) {
      resultset_applyFunction(rSet, agg_function->function, agg_func_pos);
    }
    agg_func_pos++;
    agg_function = agg_function->next;
  }

  if (select->limit != NULL) {
    for (int i = rSet->numRows; i > select->limit->N; i--) {
      resultset_deleteRow(rSet, i);
    }
  }

  resultset_print(rSet);
  fclose(datafile);
}