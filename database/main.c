#include <stdio.h>
#include <stdbool.h>

struct InputBuffer
{
    ssize_t size;
} InputBuffer;

void printPrompt();

void main(int argc, char *argv)
{
    InputBuffer *inputBuffer;
    while (true)
    {
        printPrompt();
        getline()
    }
}

void printPrompt()
{
    printf("sqlite > ");
}