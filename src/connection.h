#ifndef VALKEY_CLI_CONNECTION_H
#define VALKEY_CLI_CONNECTION_H

#include <stddef.h>

/* Opens localhost:6379 into the caller's descriptor; returns 0 or -1. */
int connectionOpen(int *socketDescriptor);
/* Sends all caller-owned bytes, including partial writes; returns 0 or -1. */
int connectionSendAll(int socketDescriptor, const char *buffer, size_t bufferSizeBytes);
/* Reads one byte into caller-owned storage; returns 0 or -1 on error/EOF. */
int connectionReadByte(int socketDescriptor, char *byte);
/* Closes the socket; returns 0 or -1. */
int connectionClose(int socketDescriptor);

#endif
