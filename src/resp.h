#ifndef VALKEY_CLI_RESP_H
#define VALKEY_CLI_RESP_H

#include <stddef.h>

#define RESP_REQUEST_SIZE_BYTES 1024
#define RESP_REPLY_SIZE_BYTES 1024

/* Caller-owned storage for a decoded RESP2 simple-string reply. */
typedef struct respReply {
    char text[RESP_REPLY_SIZE_BYTES];
} respReply;

/* Encodes NUL-terminated arguments into caller storage; returns 0/-1, size is
 * wire bytes. */
int respEncodeRequest(int argc, const char *const argv[], char *encodedRequest,
                      size_t requestCapacityBytes, size_t *requestSizeBytes);
/* Decodes one complete simple string into caller storage; returns 0 or -1. */
int respDecodeReply(const char *replyBytes, size_t replySizeBytes, respReply *decodedReply);
/* Prints the caller-owned simple string; returns 0 or -1. */
int respPrintReply(const respReply *decodedReply);

#endif
