#ifndef STRUTL_H
#define STRUTL_H

#include <stdio.h>
#include <string>

int Strcmp(const char *s1, const char *s2);
int abbrev(const char *s1, const char *s2, unsigned int len);
char *strapp(char *s1, const char *s2);
int contains(const char *str, const char *ch);
char *Strdup(const char *);
char *trim(char *s);
char *strtolower(char *s);

// printf into a string of whatever length is needed.
std::string Format(const char *fmt, ...);

// Read a line of any length, without its newline.  Returns 0 at end of file.
int ReadLine(FILE *fp, std::string &line);

// Is there a line equal to text (or, if prefix is set, starting with it)?
int FileHasLine(const std::string &filename, const std::string &text, int prefix=0);

#endif
