/*
 * Minimal stand-in for PostgreSQL's postgres.h, used only to compile src/entry.c and
 * src/misc.c outside a PostgreSQL backend. entry.c uses nothing from postgres.h except
 * elog(DEBUG1, ...) on its parse-error path (a debug log line, no control flow) and the
 * libc headers postgres.h pulls in via c.h (ctype.h for isdigit/isalnum). The real elog
 * needs the backend's error machinery (errstart/errfinish), which cannot be linked into a
 * standalone binary.
 */
#ifndef MAYHEM_STUB_POSTGRES_H
#define MAYHEM_STUB_POSTGRES_H
#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DEBUG1 14
#define elog(level, ...) ((void)0)
#endif
