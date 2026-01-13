# SimpleSQL Parser and Query Executor

This is a SQL query parser, analyzer, and executor for a simplified SQL database system. The program reads database metadata, parses SQL SELECT queries, performs semantic analysis, and executes queries against simple database files.

## Overview
The system consists of several components:
- **Scanner**: Tokenizes the input SQL queries
- **Parser**: Performs syntax analysis according to the SimpleSQL grammar (BNF rules)
- **Analyzer**: Performs semantic analysis and builds an Abstract Syntax Tree (AST)
- **Executor**: Executes valid queries and generates result sets
- **Database**: Manages database metadata and table/column information

## Features
- Parses and executes SELECT queries
- Supports aggregate functions (MIN, MAX, SUM, AVG, COUNT)
- Handles WHERE clauses with various comparison operators
- Supports indexed and non-indexed columns
- Works with INT, REAL, and STRING data types
- Validates queries for both syntax and semantic errors

## Database Format
The system expects databases to be organized in directories with:
- **`.meta` files**: Database and table metadata (schema information)
- **`.data` files**: Actual table data

## How to Use
1. Compile the program
2. Run the program with a database sub-directory in the same directory

## Program Flow
1. **Initialization**: Loads the database schema from .meta files
2. **Query Input**: Prompts user for SQL queries
3. **Scanning**: Tokenizes the input query
4. **Parsing**: Checks syntax against BNF grammar
5. **Analysis**: Validates semantics and builds AST
6. **Execution**: Runs the query and generates results
7. **Output**: Displays query results to console

## Error Handling
The system detects and reports:
- **Syntax Errors**: Invalid SQL grammar (reported by parser)
- **Semantic Errors**: Invalid table/column names, type mismatches, etc. (reported by analyzer)
- **Runtime Errors**: File access issues, memory allocation failures

## Notes
- The program reads queries interactively until EOF
- Each query must end with a semicolon
- Query results are output directly to the console
- The system supports a simplified subset of SQL, not full SQL92/SQL99 standards