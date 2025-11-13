#ifndef API_GEMINAI_H
#define API_GEMINAI_H

#include <stddef.h>

int geminai_api_call(const char *prompt, char *response, size_t maxlen);

#endif