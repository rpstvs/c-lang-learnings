#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <malloc.h>
#include <unistd.h>
#include <assert.h>
#include <string.h>
#include <sys/wait.h>

struct free_area
{
    uint8_t marker;
    struct free_area *prev;
    bool in_use;
    uint32_t length;
    struct free_area *next;
};
void reduce_heap_size_if_possible();
int *add_used_block(ssize_t size);
void test_bigger_than_available_malloc();
void call_test(void (*test_func)(), const char *msg);
struct stats
{
    int magical_bytes;
    bool my_simple_lock;
    uint32_t amount_of_blocks;
    uint16_t amount_of_pages;
};

typedef struct stats my_stats;
typedef struct free_area area;

const int MAGICAL_BYES = 0x55;
const int BLOCK_MARKER = 0xDD;
const int PAGE_SIZE = 4096;
const int FIRST_BLOCK_OFFSET = sizeof(area);

char *heap_start;

my_stats *get_malloc_header()
{
    assert(heap_start != NULL);
    my_stats *malloc_header = (my_stats *)heap_start;
    assert(malloc_header->magical_bytes == MAGICAL_BYES);
    return malloc_header;
}

area *find_previous_used_block(area *ptr)
{
    area *mov_ptr = ptr;
    while (mov_ptr->prev != NULL)
    {
        mov_ptr = mov_ptr->prev;
        if (mov_ptr->in_use == true)
        {
            return mov_ptr;
        }
    }
    return NULL;
}
area *find_first_block()
{
    my_stats *header = get_malloc_header();
    return (area *)((char *)header + sizeof(my_stats));
}

area *find_last_block()
{
    my_stats *malloc_header = get_malloc_header();
    area *block = (area *)((char *)malloc_header + sizeof(my_stats));

    while (block->next != NULL)
    {
        block = block->next;
    }
    return block;
}

int *an_malloc(ssize_t size)
{
    if (heap_start == NULL)
    {
        heap_start = sbrk(0);
        sbrk(4096);
    }

    char *heap_end = sbrk(0);
    long int length = heap_end - heap_start;

    if ((*heap_start) != MAGICAL_BYES)
    {
        *(heap_start) = MAGICAL_BYES;
        my_stats *malloc_header = (my_stats *)heap_start;
        malloc_header->amount_of_blocks = 1;
        malloc_header->amount_of_pages = 1;
        area *firstblock = (area *)((char *)heap_start + sizeof(my_stats));
        firstblock->marker = BLOCK_MARKER;
        firstblock->in_use = false;
        firstblock->length = length - sizeof(my_stats) - sizeof(area);
        firstblock->prev = NULL;
        firstblock->next = NULL;
    }
    return add_used_block(size);
}

int *add_used_block(ssize_t size)
{
    my_stats *malloc_header = get_malloc_header();

    while (malloc_header->my_simple_lock)
    {
        sleep(1);
    }

    malloc_header->my_simple_lock = true;

    area *block = (area *)((char *)heap_start + sizeof(my_stats));
    area *smallest_block = NULL;
    area *last_block = block;

    while (block != NULL)
    {
        assert(block->marker == BLOCK_MARKER);
        if ((block->length + sizeof(area)) >= size && block->in_use == false)
        {
            if (smallest_block == NULL || smallest_block->length > block->length)
            {
                smallest_block = block;
            }
        }
        last_block = block;
        block = block->next;
    }

    if (smallest_block == NULL)
    {
        area *last_block = find_last_block();
        while (last_block->length < size)
        {
            sbrk(4096);
            last_block->length += 4096;
            malloc_header->amount_of_pages += 1;
        }
        smallest_block = last_block;
    }

    smallest_block->in_use = true;

    int must_have_size = smallest_block->length - size - sizeof(area) - 1;
    if (must_have_size <= 0)
    {
        sbrk(4096);
        malloc_header->amount_of_pages += 1;
        last_block->length += 4096;
        must_have_size = smallest_block->length - size - sizeof(area) - 1;
    }
    int remaining_size = must_have_size + 1;
    malloc_header->amount_of_blocks += 1;
    area *new_block = (area *)((char *)smallest_block + sizeof(area) + size);
    new_block->marker = BLOCK_MARKER;
    new_block->prev = smallest_block;
    new_block->next = smallest_block->next;

    if (new_block->next != NULL)
    {
        (new_block->next)->prev = new_block;
    }
    smallest_block->next = new_block;
    new_block->length = remaining_size;
    smallest_block->length = size;
    malloc_header->my_simple_lock = false;
    return (int *)((char *)smallest_block + sizeof(area));
}

bool an_free(void *ptr)
{
    my_stats *malloc_header = get_malloc_header();

    while (malloc_header->my_simple_lock)
    {
        sleep(1);
    }
    malloc_header->my_simple_lock = true;

    area *block = ptr - sizeof(area);
    if (block->marker != BLOCK_MARKER)
    {
        return false;
    }
    else
    {
        block->in_use = false;
        memset(ptr, 0, block->length);
        if (block->next != NULL && (block->next)->in_use == false)
        {
            area *not_used_next_block = block->next;
            if (not_used_next_block != NULL)
            {
                block->next = not_used_next_block->next;

                if (not_used_next_block->next != NULL)
                {
                    not_used_next_block->next->prev = block;
                }
            }
            else
            {
                block->next = NULL;
            }
            block->length += sizeof(area) + not_used_next_block->length;
            memset((void *)not_used_next_block, 0, sizeof(area) + not_used_next_block->length);
            malloc_header->amount_of_blocks -= 1;
        }
        if (block->prev != NULL && (block->prev)->in_use == false)
        {
            area *to_delete_block = block;
            block = block->prev;

            block->length += sizeof(area) + to_delete_block->length;

            block->next = to_delete_block->next;

            if (block->next != NULL)
            {
                block->next->prev = block;
            }
            malloc_header->amount_of_blocks -= 1;
        }
        reduce_heap_size_if_possible();
    }
    malloc_header->my_simple_lock = false;
    return true;
}

void reduce_heap_size_if_possible()
{
    area *last_block = find_last_block();
    area *prev_used_block = find_previous_used_block(last_block);

    if (prev_used_block == NULL)
    {
        if (last_block->length > PAGE_SIZE)
        {
            last_block->length = PAGE_SIZE;
        }
        prev_used_block = last_block;
    }

    void *new_end = (void *)prev_used_block + sizeof(area) + prev_used_block->length;
    void *heap_end = sbrk(0);
    while (new_end < heap_end - PAGE_SIZE)
    {
        sbrk(-PAGE_SIZE);
        heap_end = sbrk(0);
        my_stats *malloc_header = get_malloc_header();
        malloc_header->amount_of_pages -= 1;
    }

    if (heap_end - new_end > sizeof(area) + 1)
    {
        area *new_not_used_block = (area *)new_end;
        new_not_used_block->marker = BLOCK_MARKER;
        new_not_used_block->in_use = false;
        new_not_used_block->prev = prev_used_block;
        new_not_used_block->next = NULL;
        new_not_used_block->length = heap_end - new_end - sizeof(area);
        prev_used_block->next = new_not_used_block;
    }
}

void call_test(void (*test_func)(), const char *msg)
{
    pid_t pid = fork();
    if (pid == 0)
    {
        test_func();
        exit(0);
    }
    else
    {
        int status;
        waitpid(pid, &status, 0);
        if (WIFSIGNALED(status))
        {
            printf("%s crashed with signal %d\n", msg, WTERMSIG(status));
        }
        else
        {
            printf("%s passed\n", msg);
        }
    }
}

void test_bigger_than_available_malloc()
{
    uint16_t *ptr = (uint16_t *)an_malloc(5000);
    area *first_block = (void *)ptr - sizeof(area);
    for (uint16_t i = 0; i <= 2499; i = i + 1)
    {
        *(ptr + i) = i;
    }
    assert(first_block->marker == BLOCK_MARKER);
    assert(*ptr == 0);
    assert(*(ptr + 2) == 2);
    assert(*(ptr + 2499) == 2499);

    assert(*((uint8_t *)ptr + 4999) == (2499 >> 8));
    assert(*((uint8_t *)ptr + 4998) == (2499 & 0xFF));
}

void test_basic_malloc()
{
    uint16_t *ptr = (uint16_t *)an_malloc(PAGE_SIZE);
    area *first_block = (void *)ptr - sizeof(area);
    my_stats *header = get_malloc_header();

    assert(first_block->marker == BLOCK_MARKER);
    assert(*ptr == 0);
    assert(first_block->length == PAGE_SIZE);
    assert(header->amount_of_pages == 2);
    assert(header->magical_bytes == MAGICAL_BYES);
}

void test_free()
{
    uint16_t *ptr = (uint16_t *)an_malloc(2048);
    area *first_block = (void *)ptr - sizeof(area);
    assert(first_block->next != NULL);
    assert(first_block->length == 2048);
    area *second_block = first_block->next;
    assert(second_block->marker == BLOCK_MARKER);
    assert(second_block->next == NULL);
    assert(second_block->in_use == false);
    assert(second_block->length == PAGE_SIZE - sizeof(my_stats) - (2 * sizeof(area)) - first_block->length);
    bool free = an_free(ptr);
    assert(free == true);
    assert(first_block->marker == BLOCK_MARKER);
    assert(first_block->next == NULL);
    assert(first_block->length == PAGE_SIZE - sizeof(area) - sizeof(my_stats));
}

int main(int argc, char **argv)
{
    call_test(test_basic_malloc, "Basic malloc");
    call_test(test_free, "Basic free");
    call_test(test_bigger_than_available_malloc, "request more memory malloc");
    return 0;
}