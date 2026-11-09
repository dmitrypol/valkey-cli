/* Opens a TCP connection to the local Valkey server.
 * Keeps socket operations separate from RESP encoding and decoding. */
#include "connection.h"

#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/* ===== Constants ===== */

#define DEFAULT_PORT 6379
#define DEFAULT_HOST "127.0.0.1"

/* ===== Error helpers ===== */

/* Prints the saved socket error and returns -1; allocates nothing. */
static int connectionReportError(const char *operation, int errorNumber) {
    fprintf(stderr, "%s: %s\n", operation, strerror(errorNumber));
    return -1;
}

/* ===== Public socket operations ===== */

/* Opens the default endpoint; caller closes the descriptor on success. */
int connectionOpen(int *socketDescriptor) {
    struct sockaddr_in address = {0};

    address.sin_family = AF_INET;
    address.sin_port = htons(DEFAULT_PORT);
    if (inet_pton(AF_INET, DEFAULT_HOST, &address.sin_addr) != 1) {
        return connectionReportError("Invalid default address", EINVAL);
    }
    *socketDescriptor = socket(AF_INET, SOCK_STREAM, 0);
    if (*socketDescriptor == -1) {
        return connectionReportError("socket", errno);
    }
    if (connect(*socketDescriptor, (struct sockaddr *)&address, sizeof(address)) == -1) {
        int errorNumber = errno;
        connectionClose(*socketDescriptor);
        return connectionReportError("connect to " DEFAULT_HOST ":6379", errorNumber);
    }
    return 0;
}

/* Repeats writes until every caller-owned byte is sent; returns 0 or -1. */
int connectionSendAll(int socketDescriptor, const char *buffer, size_t bufferSizeBytes) {
    size_t sentSizeBytes = 0;

    while (sentSizeBytes < bufferSizeBytes) {
        ssize_t writtenSizeBytes = write(socketDescriptor, buffer + sentSizeBytes,
                                         bufferSizeBytes - sentSizeBytes);
        if (writtenSizeBytes == -1 && errno == EINTR) {
            continue;
        }
        if (writtenSizeBytes <= 0) {
            int errorNumber = writtenSizeBytes == 0 ? EIO : errno;
            return connectionReportError("write", errorNumber);
        }
        sentSizeBytes += (size_t)writtenSizeBytes;
    }
    return 0;
}

/* Reads a byte for the framing loop; returns 0 or -1, allocating nothing. */
int connectionReadByte(int socketDescriptor, char *byte) {
    ssize_t receivedSizeBytes;

    do {
        receivedSizeBytes = read(socketDescriptor, byte, 1);
    } while (receivedSizeBytes == -1 && errno == EINTR);
    if (receivedSizeBytes == -1) {
        return connectionReportError("read", errno);
    }
    if (receivedSizeBytes == 0) {
        fprintf(stderr, "Server closed the connection before a full reply arrived\n");
        return -1;
    }
    return 0;
}

/* Releases the socket; returns 0 or -1, allocating nothing. */
int connectionClose(int socketDescriptor) {
    if (close(socketDescriptor) == -1) {
        return connectionReportError("close", errno);
    }
    return 0;
}
