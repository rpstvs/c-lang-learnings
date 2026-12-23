#include <stdio.h>
#include <stdbool.h>

typedef struct
{
    char *buffer;
    size_t buffer_length;
    ssize_t input_length;
} InputBuffer;

void printPrompt();
InputBuffer *newInputBuffer();
void close_input_buffer(InputBuffer *input);
void readInput(InputBuffer *input);

void main(int argc, char *argv)
{
    InputBuffer *inputBuffer = newInputBuffer();
    while (true)
    {
        printPrompt();
        readInput();

        if (inputBuffer->buffer == ".exit")
        {
            close_input_buffer(inputBuffer);
            break;
        }
        else
        {
            printf("unknown command %s \n", inputBuffer->buffer);
        }
    };
}

InputBuffer *newInputBuffer()
{
    InputBuffer *input_buffer = malloc(sizeof(InputBuffer));

    input_buffer->buffer = NULL;
    input_buffer->buffer_length = 0;
    input_buffer->input_length = 0;

    return input_buffer;
}

void close_input_buffer(InputBuffer *input)
{
    free(input);
}

void readInput(InputBuffer *input)
{
    ssize_t bytes_read = getline(input->buffer, input->buffer_length, stdin);

    if (bytes_read <= 0)
    {
        printf("error reading input \n");
        exit(EXIT_FAILURE);
    }
    input->input_length = bytes_read;
    input->buffer[bytes_read - 1] = 0;
}

void printPrompt()
{
    printf("sqlite > ");
}