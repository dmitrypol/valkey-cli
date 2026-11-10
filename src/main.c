/* Sends one command and its arguments to a local Valkey server.
 * Connects the socket, RESP and trace modules for this learning demo. */
#include "connection.h"
#include "resp.h"
#include "trace.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===== Reply helpers ===== */

/* Receives and optionally traces through CRLF; returns 0 or -1, no allocation. */
static int mainReceiveReply(int socketDescriptor, char *replyBytes, size_t *replySizeBytes,
                            int traceEnabled) {
    *replySizeBytes = 0;
    while (*replySizeBytes < RESP_REPLY_SIZE_BYTES) {
        if (connectionReadByte(socketDescriptor, &replyBytes[*replySizeBytes]) == -1) {
            return -1;
        }
        *replySizeBytes += 1;
        /* TCP may split even the final CR and LF into separate reads. */
        if (*replySizeBytes >= 2 &&
            replyBytes[*replySizeBytes - 2] == '\r' &&
            replyBytes[*replySizeBytes - 1] == '\n') {
            if (traceEnabled) {
                tracePrintBytes("<<", replyBytes, *replySizeBytes);
            }
            return 0;
        }
    }
    fprintf(stderr, "Reply exceeds the demo's %d-byte limit\n", RESP_REPLY_SIZE_BYTES);
    return -1;
}

/* Encodes and sends caller-owned arguments; returns 0 or -1, no allocation. */
static int mainSendRequest(int socketDescriptor, int argc, const char *const argv[],
                           int traceEnabled) {
    char encodedRequest[RESP_REQUEST_SIZE_BYTES];
    size_t requestSizeBytes;

    if (respEncodeRequest(argc, argv, encodedRequest, sizeof(encodedRequest), &requestSizeBytes) ==
        -1) {
        return -1;
    }
    if (traceEnabled) {
        tracePrintBytes(">>", encodedRequest, requestSizeBytes);
    }
    return connectionSendAll(socketDescriptor, encodedRequest, requestSizeBytes);
}

/* Sends a request and prints its decoded reply; returns 0 or -1, no allocation.
 */
static int mainExchangeMessages(int socketDescriptor, int argc, const char *const argv[],
                                int traceEnabled) {
    char replyBytes[RESP_REPLY_SIZE_BYTES];
    size_t replySizeBytes;
    respReply decodedReply;

    if (mainSendRequest(socketDescriptor, argc, argv, traceEnabled) == -1) {
        return -1;
    }
    if (mainReceiveReply(socketDescriptor, replyBytes, &replySizeBytes, traceEnabled) == -1) {
        return -1;
    }
    if (respDecodeReply(replyBytes, replySizeBytes, &decodedReply) == -1) {
        return -1;
    }
    return respPrintReply(&decodedReply);
}

/* Opens and closes the socket around one request; returns 0 or -1, no
 * allocation. */
static int mainRunCommand(int argc, const char *const argv[], int traceEnabled) {
    int socketDescriptor;
    int result;

    if (connectionOpen(&socketDescriptor) == -1) {
        return -1;
    }
    result = mainExchangeMessages(socketDescriptor, argc, argv, traceEnabled);
    if (connectionClose(socketDescriptor) == -1) {
        return -1;
    }
    return result;
}

/* ===== Program entry ===== */

/* Accepts command arguments and optional --trace; returns a process exit
 * status. */
int main(int argc, char **argv) {
    int traceEnabled = argc > 1 && strcmp(argv[1], "--trace") == 0;
    int commandIndex = traceEnabled ? 2 : 1;

    if (argc <= commandIndex) {
        fprintf(stderr, "Usage: %s [--trace] command [argument ...]\n", argv[0]);
        return EXIT_FAILURE;
    }
    /* Report broken connections as write errors rather than SIGPIPE exits. */
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("Cannot ignore SIGPIPE");
        return EXIT_FAILURE;
    }
    /* The request path borrows argv as read-only strings, just like the
     * encoder. */
    int result =
        mainRunCommand(argc - commandIndex, (const char *const *)&argv[commandIndex], traceEnabled);
    if (result == 0) {
        return EXIT_SUCCESS;
    }
    return EXIT_FAILURE;
}
