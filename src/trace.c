/* Shows the bytes exchanged with Valkey.
 * Makes carriage returns and newlines visible instead of moving the cursor. */
#include "trace.h"

#include <stdio.h>

/* ===== Public trace operations ===== */

/* Prints a labelled wire buffer; returns nothing and allocates nothing. */
void tracePrintBytes(const char *direction, const char *buffer, size_t bufferSizeBytes) {
    printf("%s ", direction);
    for (size_t byteIndex = 0; byteIndex < bufferSizeBytes; byteIndex++) {
        if (buffer[byteIndex] == '\r') {
            fputs("\\r", stdout);
        } else if (buffer[byteIndex] == '\n') {
            fputs("\\n", stdout);
        } else {
            putchar((unsigned char)buffer[byteIndex]);
        }
    }
    putchar('\n');
}
