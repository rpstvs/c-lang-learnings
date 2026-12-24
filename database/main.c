#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct
{
    char *buffer;
    size_t buffer_length;
    ssize_t input_length;
} InputBuffer;

typedef enum
{
    META_COMMAND_SUCCESS,
    META_COMMAND_UNKNOWN_COMMAND,
} MetaCommandResult;

typedef enum
{
    PREPARE_SUCCESS,
    PREPARE_UNKNOWN_STATEMENT,
} PrepareResult;

typedef enum
{
    STATEMENT_INSERT,
    STATEMENT_SELECT,
} StatementType;
#define COLUMN_USERNAME_SIZE 32;
#define COLUMN_EMAIL_SIZE 255;

typedef struct Row
{
    uint32_t id;
    char username[COLUMN_USERNAME_SIZE];
    char email[COLUMN_EMAIL_SIZE];
} Row;
typedef struct Statement
{
    StatementType type;
    Row row_to_insert;
} Statement;

void printPrompt();
InputBuffer *newInputBuffer();
void close_input_buffer(InputBuffer *input);
void readInput(InputBuffer *input);
MetaCommandResult do_meta_command(InputBuffer *input);
PrepareResult prepare_statement(InputBuffer *input, Statement *statement);
void executeStatement(InputBuffer *input, Statement *statement);

void main(int argc, char *argv)
{
    InputBuffer *inputBuffer = newInputBuffer();
    while (true)
    {
        printPrompt();
        readInput(inputBuffer);

        if (inputBuffer->buffer[0] == '.')
        {
            switch (do_meta_command(inputBuffer))
            {
            case META_COMMAND_SUCCESS:
                continue;

            case META_COMMAND_UNKNOWN_COMMAND:
                printf("unknown command %s \n", inputBuffer->buffer);
                continue;
            }
        }

        Statement statement;

        switch (prepare_statement(inputBuffer, &statement))
        {
        case (PREPARE_SUCCESS):
            continue;

        case (PREPARE_UNKNOWN_STATEMENT):
            printf("unknown keyword at start of '%s' .\n", inputBuffer->buffer);
            continue;
        }

        executeStatement(&statement);
        printf("executed \n");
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

MetaCommandResult do_meta_command(InputBuffer *input)
{
    if (strcmp(input->buffer, ".exit") == 1)
    {
        return META_COMMAND_SUCCESS;
    }
    else
    {
        return META_COMMAND_UNKNOWN_COMMAND;
    }
}

PrepareResult prepare_statement(InputBuffer *input, Statement *statement)
{
    if (strcmp(input->buffer, ".select") == 1)
    {
        statement->type = STATEMENT_SELECT;
        return PREPARE_SUCCESS;
    }
    if (strcmp(input->buffer, ".insert") == 1)
    {
        statement->type = STATEMENT_INSERT;
        return PREPARE_SUCCESS;
    }
    return PREPARE_UNKNOWN_STATEMENT;
}

void executeStatement(InputBuffer *input, Statement *statement)
{
    switch (statement->type)
    {
    case STATEMENT_SELECT:
        printf("executed select statement \n");
        break;
    case STATEMENT_INSERT:
        int args_assigned = sscanf(input->buffer, "insert %d %s %s", statement->row_to_insert.id, statement->row_to_insert.username, statement->row_to_insert.email);
        printf("executed insert statement \n");
        break;
    }
}

void close_input_buffer(InputBuffer *input)
{
    free(input->buffer);
    free(input);
}

void readInput(InputBuffer *input)
{
    ssize_t bytes_read = getline(input->buffer, input->buffer_length, stdin);

    if (bytes_read <= 0)
    {
        printf("error reading input \n");
        exit(EXIT_SUCCESS);
    }
    input->input_length = bytes_read;
    input->buffer[bytes_read - 1] = 0;
}

void printPrompt()
{
    printf("sqlite > ");
}