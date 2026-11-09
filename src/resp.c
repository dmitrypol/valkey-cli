/* Encodes PING and decodes its RESP2 simple-string reply.
 * All storage is static or caller-owned to keep this first step small. */
#include "resp.h"

#include <stdio.h>
#include <string.h>

/* ===== Public RESP operations ===== */

/* Returns static command bytes, with no allocation or failure. */
const char *respEncodePing(void) {
    /* *1 is an array of one argument. $4 is a four-byte bulk string.
     * Both headers and the bulk-string data end with CRLF.
     * Wire: *1\r\n$4\r\nPING\r\n (14 bytes; no C terminator sent). */
    return "*1\r\n$4\r\nPING\r\n";
}

/* Decodes +PONG\r\n into caller-owned text; returns 0 or -1. */
int respDecodeReply(const char *buffer, size_t bufferSizeBytes, respReply *reply) {
    /* Simple string on the wire: +PONG\r\n.
     * '+' identifies the type; the final CRLF is framing, not text. */
    if (bufferSizeBytes < 3 || bufferSizeBytes > RESP_REPLY_SIZE_BYTES ||
        buffer[0] != '+' || buffer[bufferSizeBytes - 2] != '\r' ||
        buffer[bufferSizeBytes - 1] != '\n') {
        fprintf(stderr, "Expected a RESP simple-string reply such as +PONG\\r\\n\n");
        return -1;
    }
    size_t textSizeBytes = bufferSizeBytes - 3;
    for (size_t byteIndex = 1; byteIndex <= textSizeBytes; byteIndex++) {
        if (buffer[byteIndex] == '\r' || buffer[byteIndex] == '\n' || buffer[byteIndex] == '\0') {
            fprintf(stderr, "Invalid byte inside a simple-string reply\n");
            return -1;
        }
    }
    memcpy(reply->text, buffer + 1, textSizeBytes);
    reply->text[textSizeBytes] = '\0';
    return 0;
}

/* Prints the decoded text without its RESP framing; returns 0 or -1. */
int respPrintReply(const respReply *reply) {
    if (puts(reply->text) == EOF) {
        perror("Cannot print reply");
        return -1;
    }
    return 0;
}
