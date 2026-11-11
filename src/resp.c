/* Encodes command arguments and decodes RESP2 simple-string replies.
 * All storage is caller-owned to keep this learning demo small. */
#include "resp.h"

#include <stdio.h>
#include <string.h>

/* ===== Encoding helpers ===== */

/* Writes a RESP count/length header; returns 0 or -1, allocating nothing. */
static int respEncodeHeader(char prefix, size_t value, char *encodedRequest,
                            size_t requestCapacityBytes,
                            size_t *writtenSizeBytes) {
    int headerSizeBytes = snprintf(encodedRequest, requestCapacityBytes,
                                   "%c%zu\r\n", prefix, value);

    /* snprintf needs room for a C terminator, which is not sent on the wire. */
    if (headerSizeBytes < 0 ||
        (size_t)headerSizeBytes >= requestCapacityBytes) {
        fprintf(stderr, "Request buffer is too small for a RESP header\n");
        return -1;
    }
    *writtenSizeBytes = (size_t)headerSizeBytes;
    return 0;
}

/* Writes $<length> CRLF, argument bytes, CRLF; returns 0 or -1, no allocation.
 */
static int respEncodeArgument(const char *argument, char *encodedRequest,
                              size_t requestCapacityBytes,
                              size_t *writtenSizeBytes) {
    size_t argumentSizeBytes = strlen(argument);
    size_t headerSizeBytes;
    if (respEncodeHeader('$', argumentSizeBytes, encodedRequest,
                         requestCapacityBytes, &headerSizeBytes) == -1) {
        return -1;
    }
    size_t remainingSizeBytes = requestCapacityBytes - headerSizeBytes;
    /* Subtract available space before comparing, so size sums cannot overflow.
     */
    if (remainingSizeBytes < 2 ||
        argumentSizeBytes > remainingSizeBytes - 2) {
        fprintf(stderr,
                "Request buffer is too small for argument bytes and CRLF\n");
        return -1;
    }
    memcpy(encodedRequest + headerSizeBytes, argument, argumentSizeBytes);
    size_t terminatorIndex = headerSizeBytes + argumentSizeBytes;
    encodedRequest[terminatorIndex] = '\r';
    encodedRequest[terminatorIndex + 1] = '\n';
    *writtenSizeBytes = terminatorIndex + 2;
    return 0;
}

/* Checks request inputs; returns 0 or -1, allocating nothing. */
static int respValidateRequest(int argc, const char *const argv[],
                               char *encodedRequest, size_t *requestSizeBytes) {
    if (encodedRequest == NULL ||
        requestSizeBytes == NULL) {
        fprintf(stderr, "Request encoding needs a buffer and a size output\n");
        return -1;
    }
    *requestSizeBytes = 0;
    if (argc <= 0 ||
        argv == NULL) {
        fprintf(stderr, "Request encoding needs at least one argument\n");
        return -1;
    }
    for (int argumentIndex = 0; argumentIndex < argc; argumentIndex++) {
        if (argv[argumentIndex] == NULL) {
            fprintf(stderr, "Request arguments must be non-null C strings\n");
            return -1;
        }
    }
    return 0;
}

/* ===== Public RESP operations ===== */

/* Encodes C-string arguments into caller storage; returns 0 or -1, no
 * allocation. */
int respEncodeRequest(int argc, const char *const argv[], char *encodedRequest,
                      size_t requestCapacityBytes, size_t *requestSizeBytes) {
    if (respValidateRequest(argc, argv, encodedRequest, requestSizeBytes) ==
        -1) {
        return -1;
    }
    /* Wire example for PING: *1\r\n$4\r\nPING\r\n (14 bytes). */
    size_t offsetSizeBytes;
    if (respEncodeHeader('*', (size_t)argc, encodedRequest,
                         requestCapacityBytes, &offsetSizeBytes) == -1) {
        return -1;
    }
    for (int argumentIndex = 0; argumentIndex < argc; argumentIndex++) {
        size_t argumentSizeBytes;
        if (respEncodeArgument(argv[argumentIndex],
                               encodedRequest + offsetSizeBytes,
                               requestCapacityBytes - offsetSizeBytes,
                               &argumentSizeBytes) == -1) {
            return -1;
        }
        offsetSizeBytes += argumentSizeBytes;
    }
    *requestSizeBytes = offsetSizeBytes;
    return 0;
}

/* Decodes +PONG\r\n into caller-owned text; returns 0 or -1. */
int respDecodeReply(const char *replyBytes, size_t replySizeBytes,
                    respReply *decodedReply) {
    /* Simple string on the wire: +PONG\r\n.
     * '+' identifies the type; the final CRLF is framing, not text. */
    if (replySizeBytes < 3 ||
        replySizeBytes > RESP_REPLY_SIZE_BYTES ||
        replyBytes[0] != '+' ||
        replyBytes[replySizeBytes - 2] != '\r' ||
        replyBytes[replySizeBytes - 1] != '\n') {
        fprintf(stderr,
                "Expected a RESP simple-string reply such as +PONG\\r\\n\n");
        return -1;
    }
    size_t textSizeBytes = replySizeBytes - 3;
    for (size_t byteIndex = 1; byteIndex <= textSizeBytes; byteIndex++) {
        if (replyBytes[byteIndex] == '\r' ||
            replyBytes[byteIndex] == '\n' ||
            replyBytes[byteIndex] == '\0') {
            fprintf(stderr, "Invalid byte inside a simple-string reply\n");
            return -1;
        }
    }
    memcpy(decodedReply->text, replyBytes + 1, textSizeBytes);
    decodedReply->text[textSizeBytes] = '\0';
    return 0;
}

/* Prints the decoded text without its RESP framing; returns 0 or -1. */
int respPrintReply(const respReply *decodedReply) {
    if (puts(decodedReply->text) == EOF) {
        perror("Cannot print reply");
        return -1;
    }
    return 0;
}
