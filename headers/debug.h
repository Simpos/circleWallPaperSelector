#ifndef DEBUG_H
#define DEBUG_H

#include <stdio.h>

// Actif seulement avec `./build.sh debug`
#ifdef DEBUG
#define DBG(...) do { fprintf(stderr, "[DEBUG] " __VA_ARGS__); fputc('\n', stderr); } while(0)
#else
#define DBG(...) do { } while(0)
#endif

#endif
