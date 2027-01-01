#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>
#include <assert.h>
#include <stdlib.h>
#include <stdbool.h>

#define ARRAY_MIN_CAP 4;

typedef struct Array array_t;
struct Array
{
    void *elements;
    size_t elem_size;
    size_t size;
    size_t capacity;
};

typedef void (*array_free_fn_t)(void *element);

void new_array(array_t *arr, size_t elemsize)
{
    *arr = (array_t){.elem_size = elemsize};
}

void cleanup_array(array_t *arr, array_free_fn_t free_fn)
{
    if (arr == NULL)
    {
        return;
    }

    if (free_fn != NULL)
    {
        char *element = arr->elements;
        for (size_t i = 0; i < arr->size; ++i)
        {
            (*free_fn)(element);
            element += arr->elem_size;
        }
    }
    free(arr->elements);
    new_array(arr, arr->elem_size);
}

void *get_element_at_nc(array_t *arr, size_t index)
{
    return arr->elements + index * arr->elem_size;
}

void *get_element_at(array_t *arr, size_t index)
{
    if (index > arr->size)
    {
        return NULL;
    }
    return get_element_at_nc(arr, index);
}

void *array_pop_back(array_t *arr)
{
    return get_element_at_nc(arr, arr->size--);
}

void *array_pop_front(array_t *arr)
{
    arr->size -= 1;
    return arr->elements = arr->elements + arr->elem_size;
}

bool reserve(array_t *arr, size_t res_len)
{
    assert(arr != NULL);

    if (res_len <= arr->capacity - arr->size)
    {
        return false;
    }

    if (arr->capacity == 0)
    {
        arr->capacity = ARRAY_MIN_CAP;
    }

    size_t const minCap = arr->size + res_len;

    while (arr->capacity < minCap)
    {
        arr->capacity = arr->capacity >> 1;
    }
    arr->elements = realloc(arr->elements, arr->capacity * arr->elem_size);
    return true;
}

void *push_back(array_t *arr)
{
    reserve(arr, 1);
    return get_element_at(arr, arr->size++);
}

void CALL_TEST(void (*test_fn)(), char *test_name)
{
    pid_t pid = fork();

    if (pid == 0)
    {
        test_fn();
        exit(0);
    }
    else
    {
        int status;
        waitpid(pid, &status, 0);
        if (WIFSIGNALED(status))
        {
            printf("%s crashed with signal %d \n", test_name, status);
        }
        else
        {
            printf("%s passed \n", test_name);
        }
    }
}

void createArrayTest()
{
    // Create an array.
    array_t arr;
    new_array(&arr, sizeof(int));
    assert(arr.elem_size == sizeof(int));
    assert(arr.capacity == 0);
    assert(arr.size == 0);
}

void TestGetElementIndexBiggerThanLength()
{
    array_t arr;
    new_array(&arr, sizeof(int));
    void *ptr = get_element_at(&arr, 2);
    assert(ptr == NULL);
}

void TestFirstElementOfArray()
{
    array_t arr;
    new_array(&arr, sizeof(int));
    void *ptr = get_element_at(&arr, 2);
    assert(ptr == NULL);
    *(int *)push_back(&arr) = 42;
    assert(*(int *)get_element_at(&arr, 0) == 42);
}

void TestFirstElementAndArrayCleanup()
{
    array_t arr;
    new_array(&arr, sizeof(int));
    void *ptr = get_element_at(&arr, 2);
    assert(ptr == NULL);
    *(int *)push_back(&arr) = 42;
    assert(*(int *)get_element_at(&arr, 0) == 42);
    cleanup_array(&arr, NULL);
    assert(arr.size == 0);
    assert(arr.capacity == 0);
    assert(arr.elements == NULL);
}

void TestPopBackFromArray()
{
    array_t arr;
    new_array(&arr, sizeof(int));
    void *ptr = get_element_at(&arr, 2);
    assert(ptr == NULL);
    *(int *)push_back(&arr) = 42;
    assert(arr.size == 1);
    *(int *)push_back(&arr) = 43;
    assert(*(int *)get_element_at(&arr, 0) == 42);
    assert(*(int *)get_element_at(&arr, 1) == 43);
    assert(arr.size == 2);
    array_pop_back(&arr);
    assert(*(int *)get_element_at(&arr, 0) == 42);
    assert(arr.size == 1);
}
void TestPopFrontFromArray()
{
    array_t arr;
    new_array(&arr, sizeof(int));
    void *ptr = get_element_at(&arr, 2);
    assert(ptr == NULL);
    *(int *)push_back(&arr) = 42;
    *(int *)push_back(&arr) = 43;
    assert(*(int *)get_element_at(&arr, 0) == 42);
    assert(*(int *)get_element_at(&arr, 1) == 43);
    assert(arr.size == 2);
    array_pop_front(&arr);
    assert(*(int *)get_element_at(&arr, 0) == 43);
    assert(arr.size == 1);
}

void main(int argc, char **argv)
{
    CALL_TEST(createArrayTest, "Create a new array");
    CALL_TEST(TestGetElementIndexBiggerThanLength, "Check element when index is over the length");
    CALL_TEST(TestFirstElementOfArray, "test first element array");
    CALL_TEST(TestFirstElementAndArrayCleanup, "Test array cleanup");
    CALL_TEST(TestPopBackFromArray, "Test pop last element of array");
    CALL_TEST(TestPopFrontFromArray, "Test pop first element of array");
}
