#ifndef VALKEY_CLI_RESP_H
#define VALKEY_CLI_RESP_H

#include <stddef.h>

#define RESP_REPLY_SIZE_BYTES 1024

/* Caller-owned storage: this PING-only demo needs no heap objects. */
typedef struct respReply {
    char text[RESP_REPLY_SIZE_BYTES];
} respReply;

/* Returns borrowed, static bytes for a PING command; do not free them. */
const char *respEncodePing(void);
/* Decodes one complete simple string into caller storage; returns 0 or -1. */
int respDecodeReply(const char *buffer, size_t bufferSizeBytes, respReply *reply);
/* Prints the caller-owned simple string; returns 0 or -1. */
int respPrintReply(const respReply *reply);

#endif
