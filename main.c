/*main.c*/

/// <sumary>
/// This file provides methods to prompt the user for database and SQL queries
/// <summary>

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "execute.h"

//
// main
//
int main() {
  struct Database *db = NULL;

  // get database name from user
  char database[DATABASE_MAX_ID_LENGTH + 1]; // +1 for null terminator
  printf("Enter database name: ");
  scanf("%s", database);
  db = database_open(database);

  if (db == NULL)
  {
    printf("**Error: unable to open database '%s'\n", database);
    exit(-1);
  }

  // parse & analyze queries from user until EOF
  parser_init();

  while (true) {
    printf("Enter query: ");
    struct TokenQueue *tokens = NULL;

    // syntax errors / EOF:
    tokens = parser_parse(stdin);
    if (tokens == NULL) {
      // EOF, or syntax error (error msg already output by parser if so)
      if (parser_eof())
        break;
      else // syntax error, loop around and try another query;
        continue;
    } else // successful parse:
    {
      // analyze the query for semantic errors, and build AST if successful
      struct QUERY *query = NULL;
      query = analyzer_build(db, tokens);
      tokenqueue_destroy(tokens);

      if (query == NULL)
      {
        continue;
      } else {
        // Creating a resultset struct
        struct ResultSet *rSet;
        rSet = resultset_create();

        // Executing the query
        execute_query(db, query, rSet);

        // Freeing memory associated with the query
        analyzer_destroy(query);

        // Freeing memory associated with the Resultset
        resultset_destroy(rSet);
      }
    }
  }

  // Freeing memory associated with the database
  database_close(db);

  return 0;
}