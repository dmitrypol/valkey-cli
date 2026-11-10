/* Sends one PING command to a local Valkey server.
 * Connects the socket, RESP and trace modules for this learning demo. */
#include "connection.h"
#include "resp.h"
#include "trace.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===== Reply helpers ===== */

/* Reads through CRLF into caller-owned storage; returns 0 or -1. */
static int mainReadReply(int socketDescriptor, char *buffer, size_t *replySizeBytes) {
    *replySizeBytes = 0;
    while (*replySizeBytes < RESP_REPLY_SIZE_BYTES) {
        if (connectionReadByte(socketDescriptor, &buffer[*replySizeBytes]) == -1) {
            return -1;
        }
        *replySizeBytes += 1;
        /* TCP may split even the final CR and LF into separate reads. */
        if (*replySizeBytes >= 2 && buffer[*replySizeBytes - 2] == '\r' &&
            buffer[*replySizeBytes - 1] == '\n') {
            return 0;
        }
    }
    fprintf(stderr, "Reply exceeds the demo's %d-byte limit\n", RESP_REPLY_SIZE_BYTES);
    return -1;
}

/* Encodes and sends PING; returns 0 or -1, allocating nothing. */
static int mainSendPing(int socketDescriptor, int traceEnabled) {
    const char *arguments[] = {"PING"};
    char request[RESP_REQUEST_SIZE_BYTES];
    size_t requestSizeBytes;

    if (respEncodeRequest(1, arguments, request, sizeof(request), &requestSizeBytes) == -1) {
        return -1;
    }
    if (traceEnabled) {
        tracePrintBytes(">>", request, requestSizeBytes);
    }
    return connectionSendAll(socketDescriptor, request, requestSizeBytes);
}

/* Sends PING and prints its reply; returns 0 or -1, allocating nothing. */
static int mainExchangePing(int socketDescriptor, int traceEnabled) {
    char buffer[RESP_REPLY_SIZE_BYTES];
    size_t replySizeBytes;
    respReply reply;

    if (mainSendPing(socketDescriptor, traceEnabled) == -1 ||
        mainReadReply(socketDescriptor, buffer, &replySizeBytes) == -1) {
        return -1;
    }
    if (traceEnabled) {
        tracePrintBytes("<<", buffer, replySizeBytes);
    }
    if (respDecodeReply(buffer, replySizeBytes, &reply) == -1) {
        return -1;
    }
    return respPrintReply(&reply);
}

/* Opens and closes the socket around PING; returns 0 or -1. */
static int mainRunPing(int traceEnabled) {
    int socketDescriptor;
    int result;

    if (connectionOpen(&socketDescriptor) == -1) {
        return -1;
    }
    result = mainExchangePing(socketDescriptor, traceEnabled);
    if (connectionClose(socketDescriptor) == -1) {
        return -1;
    }
    return result;
}

/* ===== Program entry ===== */

/* Accepts PING and optional --trace; returns a process exit status. */
int main(int argumentCount, char **arguments) {
    int traceEnabled = argumentCount == 3 && strcmp(arguments[1], "--trace") == 0;
    int commandIndex = traceEnabled ? 2 : 1;

    if (argumentCount != commandIndex + 1 || strcmp(arguments[commandIndex], "PING") != 0) {
        fprintf(stderr, "Usage: %s [--trace] PING\n", arguments[0]);
        return EXIT_FAILURE;
    }
    /* Report broken connections as write errors rather than SIGPIPE exits. */
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("Cannot ignore SIGPIPE");
        return EXIT_FAILURE;
    }
    return mainRunPing(traceEnabled) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
