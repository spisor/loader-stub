#include <stdio.h>

/**
 * @file
 * The editor of a test, which says what it was started with and ends with a code of its own.
 */

#define EXIT_CODE 7

int main(int count, char **arguments) {
    for (int index = 1; index < count; index++) {
        printf("[%s]", arguments[index]);
    }
    printf("\n");
    return EXIT_CODE;
}
