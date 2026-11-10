/* Encodes command arguments and decodes RESP2 simple-string replies.
 * All storage is caller-owned to keep this learning demo small. */
#include "resp.h"

#include <stdio.h>
#include <string.h>

/* ===== Encoding helpers ===== */

/* Writes a RESP count/length header; returns 0 or -1, allocating nothing. */
static int respEncodeHeader(char prefix, size_t value, char *buffer,
                            size_t bufferSizeBytes, size_t *writtenSizeBytes) {
    int headerSizeBytes = snprintf(buffer, bufferSizeBytes, "%c%zu\r\n", prefix, value);

    /* snprintf needs room for a C terminator, which is not sent on the wire. */
    if (headerSizeBytes < 0 || (size_t)headerSizeBytes >= bufferSizeBytes) {
        fprintf(stderr, "Request buffer is too small for a RESP header\n");
        return -1;
    }
    *writtenSizeBytes = (size_t)headerSizeBytes;
    return 0;
}

/* Writes $<length> CRLF, argument bytes, CRLF; returns 0 or -1, no allocation. */
static int respEncodeArgument(const char *argument, char *buffer,
                              size_t bufferSizeBytes, size_t *writtenSizeBytes) {
    size_t argumentSizeBytes = strlen(argument);
    size_t headerSizeBytes;

    if (respEncodeHeader('$', argumentSizeBytes, buffer, bufferSizeBytes,
                         &headerSizeBytes) == -1) {
        return -1;
    }
    size_t remainingSizeBytes = bufferSizeBytes - headerSizeBytes;
    /* Subtract available space before comparing, so size sums cannot overflow. */
    if (remainingSizeBytes < 2 || argumentSizeBytes > remainingSizeBytes - 2) {
        fprintf(stderr, "Request buffer is too small for argument bytes and CRLF\n");
        return -1;
    }
    memcpy(buffer + headerSizeBytes, argument, argumentSizeBytes);
    size_t terminatorIndex = headerSizeBytes + argumentSizeBytes;
    buffer[terminatorIndex] = '\r';
    buffer[terminatorIndex + 1] = '\n';
    *writtenSizeBytes = terminatorIndex + 2;
    return 0;
}

/* Checks request inputs; returns 0 or -1, allocating nothing. */
static int respValidateRequest(size_t argumentCount, const char *const arguments[],
                               char *buffer, size_t *requestSizeBytes) {
    if (buffer == NULL || requestSizeBytes == NULL) {
        fprintf(stderr, "Request encoding needs a buffer and a size output\n");
        return -1;
    }
    *requestSizeBytes = 0;
    if (argumentCount == 0 || arguments == NULL) {
        fprintf(stderr, "Request encoding needs at least one argument\n");
        return -1;
    }
    for (size_t argumentIndex = 0; argumentIndex < argumentCount; argumentIndex++) {
        if (arguments[argumentIndex] == NULL) {
            fprintf(stderr, "Request arguments must be non-null C strings\n");
            return -1;
        }
    }
    return 0;
}

/* ===== Public RESP operations ===== */

/* Encodes C-string arguments into caller storage; returns 0 or -1, no allocation. */
int respEncodeRequest(size_t argumentCount, const char *const arguments[], char *buffer,
                      size_t bufferSizeBytes, size_t *requestSizeBytes) {
    if (respValidateRequest(argumentCount, arguments, buffer, requestSizeBytes) == -1) {
        return -1;
    }
    /* Wire example for PING: *1\r\n$4\r\nPING\r\n (14 bytes). */
    size_t offsetSizeBytes;
    if (respEncodeHeader('*', argumentCount, buffer, bufferSizeBytes, &offsetSizeBytes) == -1) {
        return -1;
    }
    for (size_t argumentIndex = 0; argumentIndex < argumentCount; argumentIndex++) {
        size_t argumentSizeBytes;
        if (respEncodeArgument(arguments[argumentIndex], buffer + offsetSizeBytes,
                               bufferSizeBytes - offsetSizeBytes, &argumentSizeBytes) == -1) {
            return -1;
        }
        offsetSizeBytes += argumentSizeBytes;
    }
    *requestSizeBytes = offsetSizeBytes;
    return 0;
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
