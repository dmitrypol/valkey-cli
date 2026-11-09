#ifndef VALKEY_CLI_TRACE_H
#define VALKEY_CLI_TRACE_H

#include <stddef.h>

/* Prints caller-owned wire bytes with visible CR and LF; allocates nothing. */
void tracePrintBytes(const char *direction, const char *buffer, size_t bufferSizeBytes);

#endif
