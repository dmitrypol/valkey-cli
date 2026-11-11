/* Shows the bytes exchanged with Valkey.
 * Makes carriage returns and newlines visible instead of moving the cursor. */
#include "trace.h"

#include <stdio.h>

/* ===== Public trace operations ===== */

/* Prints a labelled wire buffer; returns nothing and allocates nothing. */
void tracePrintBytes(const char *sendReceiveMarker, const char *bytes, size_t sizeBytes) {
    printf("%s ", sendReceiveMarker);
    for (size_t byteIndex = 0; byteIndex < sizeBytes; byteIndex++) {
        if (bytes[byteIndex] == '\r') {
            fputs("\\r", stdout);
        } else if (bytes[byteIndex] == '\n') {
            fputs("\\n", stdout);
        } else {
            putchar((unsigned char)bytes[byteIndex]);
        }
    }
    putchar('\n');
}
