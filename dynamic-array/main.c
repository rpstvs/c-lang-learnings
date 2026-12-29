#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>
#include <assert.h>
#include <stdlib.h>

typedef struct Array array_t;
struct Array
{
    void *elements;
    size_t elem_size;
    size_t size;
    size_t capacity;
};

void new_array(array_t *arr, size_t elemsize)
{
    *arr = (array_t){.elem_size = elemsize};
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

void main(int argc, char **argv)
{
    CALL_TEST(createArrayTest, "Create a new array");
}
