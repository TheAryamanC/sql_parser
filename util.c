/*util.c*/

/// <sumary>
/// This file provides methods for utility functions used across this parser
/// <summary>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "util.h"

//
// panic
//
void panic(char* msg)
{
  printf("**PANIC: %s\n", msg);
  exit(-1);
}

//
// dupString
//
char* dupString(char* s)
{
  if (s == NULL) return NULL;
  
  char* copy = (char*)malloc(strlen(s) + 1);
  if (copy == NULL) panic("out of memory");
  
  strcpy(copy, s);
  return copy;
}

//
// dupStrings
//
char* dupStrings(char* s1, char* s2)
{
  if (s1 == NULL && s2 == NULL) return NULL;
  if (s1 == NULL) return dupString(s2);
  if (s2 == NULL) return dupString(s1);
  
  char* copy = (char*)malloc(strlen(s1) + strlen(s2) + 1);
  if (copy == NULL) panic("out of memory");
  
  strcpy(copy, s1);
  strcat(copy, s2);
  return copy;
}

//
// dupAndStripEOLN
//
char* dupAndStripEOLN(char* s)
{
  if (s == NULL) return NULL;
  
  char* copy = dupString(s);
  int len = strlen(copy);
  
  while (len > 0 && (copy[len-1] == '\n' || copy[len-1] == '\r'))
  {
    copy[len-1] = '\0';
    len--;
  }
  
  return copy;
}

//
// icmpStrings
//
int icmpStrings(char* s1, char* s2)
{
  if (s1 == NULL && s2 == NULL) return 0;
  if (s1 == NULL) return -1;
  if (s2 == NULL) return 1;
  
  while (*s1 && *s2)
  {
    int c1 = tolower((unsigned char)*s1);
    int c2 = tolower((unsigned char)*s2);
    if (c1 != c2) return c1 - c2;
    s1++;
    s2++;
  }
  
  return tolower((unsigned char)*s1) - tolower((unsigned char)*s2);
}