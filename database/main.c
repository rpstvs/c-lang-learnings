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
    PREPARE_SYNTAX_ERROR,
} PrepareResult;

typedef enum
{
    STATEMENT_INSERT,
    STATEMENT_SELECT,
} StatementType;

typedef enum
{
    EXECUTE_SUCCESS,
    EXECUTE_TABLE_FULL,
    EXECUTE_FAILED,
} ExecuteResult;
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

#define size_of_atribute(Struct, Attribute) sizeof(((Struct *)0)->Attribute);
#define TABLE_MAX_PAGES 100;
const uint32_t PAGE_SIZE = 4096;
const uint32_t ROWS_PER_PAGE = PAGE_SIZE / ROW_SIZE;
const uint32_t TABLE_MAX_ROWS = ROWS_PER_PAGE * TABLE_MAX_PAGES;
typedef struct Table
{
    uint32_t num_rows;
    void *pages[TABLE_MAX_PAGES];
} Table;

const uint32_t ID_SIZE = size_of_atribute(Row, id);
const uint32_t USERNAME_SIZE = size_of_atribute(Row, username);
const uint32_t EMAIL_SIZE = size_of_atribute(Row, email);
const uint32_t ID_OFFSET = 0;
const uint32_t USERNAME_OFFSET = ID_OFFSET + ID_SIZE;
const uint32_t EMAIL_OFFSET = USERNAME_OFFSET + USERNAME_SIZE;
const uint32_t ROW_SIZE = ID_SIZE + USERNAME_SIZE + EMAIL_SIZE;

void printPrompt();
InputBuffer *newInputBuffer();
Table *new_table();
void close_input_buffer(InputBuffer *input);
void readInput(InputBuffer *input);
MetaCommandResult do_meta_command(InputBuffer *input);
PrepareResult prepare_statement(InputBuffer *input, Statement *statement);
ExecuteResult executeStatement(InputBuffer *input, Statement *statement, Table *table);
ExecuteResult execute_select(Statement *statement, Table *table);
ExecuteResult execute_insert(Statement *statement, Table *table);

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

        executeStatement(inputBuffer, &statement);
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

MetaCommandResult do_meta_command(InputBuffer *input, Table *table)
{
    if (strcmp(input->buffer, ".exit") == 1)
    {
        close_input_buffer(input);
        free_table(table);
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

ExecuteResult execute_select(Statement *statement, Table *table)
{
    Row row;

    for (size_t i = 0; i < table->num_rows; i++)
    {
        deserialize_row(row_slot(table, i), &row);
        printRow(row);
    }
    return EXECUTE_SUCCESS;
}

ExecuteResult execute_insert(Statement *statement, Table *table)
{
    if (table->num_rows >= TABLE_MAX_ROWS)
    {
        return EXECUTE_TABLE_FULL;
    }

    Row *row_to_insert = &(statement->row_to_insert);

    serializerow(row_to_insert, row_slot(table, table->num_rows));
    table->num_rows += 1;
    return EXECUTE_SUCCESS;
}

ExecuteResult executeStatement(InputBuffer *input, Statement *statement, Table *table)
{
    switch (statement->type)
    {
    case STATEMENT_SELECT:
        return execute_select(statement, table);
    case STATEMENT_INSERT:
        return execute_insert(statement, table);
    }
}

void *row_slot(Table *table, uint32_t row_num)
{
    uint32_t page_num = row_num / ROWS_PER_PAGE;
    void *page = table->pages[page_num];

    if (page == NULL)
    {
        page = table->pages[page_num] = malloc(sizeof(PAGE_SIZE));
    }
    uint32_t row_offset = row_num % ROWS_PER_PAGE;
    uint32_t byte_offset = row_offset * ROW_SIZE;
    return page + byte_offset;
}

Table *new_table()
{
    Table *table = (Table *)malloc(sizeof(Table));

    for (uint32_t i = 0; i < TABLE_MAX_PAGES; i++)
    {
        table->pages[i] = NULL;
    }

    return table;
}

void free_table(Table *table)
{
    for (uint32_t i = 0; table->pages[i]; i++)
    {
        free(table->pages[i]);
    }
    free(table);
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

void serializerow(Row *source, void *destination)
{
    memcpy(destination + ID_OFFSET, &(source->id), ID_SIZE);
    memcpy(destination + USERNAME_OFFSET, &(source->username), USERNAME_SIZE);
    memcpy(destination + EMAIL_OFFSET, &(source->email), EMAIL_SIZE);
}

void deserialize_row(void *source, Row *destination)
{
    memcpy(&(destination->id), source + ID_OFFSET, ID_SIZE);
    memcpy(&(destination->username), source + USERNAME_OFFSET, USERNAME_SIZE);
    memcpy(&(destination->email), source + EMAIL_OFFSET, EMAIL_SIZE);
}

void printPrompt()
{
    printf("sqlite > ");
}