#ifndef VALKEY_CLI_TRACE_H
#define VALKEY_CLI_TRACE_H

#include <stddef.h>

/* Prints caller-owned wire bytes with visible CR and LF; allocates nothing. */
void tracePrintBytes(const char *sendReceiveMarker, const char *bytes, size_t sizeBytes);

#endif
