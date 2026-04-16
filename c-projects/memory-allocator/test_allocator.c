#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "allocator.h"

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) static void name(void)
#define RUN(name) do { \
    printf("  %-40s", #name); \
    name(); \
    printf("PASS\n"); \
    tests_passed++; \
} while(0)

TEST(test_malloc_basic) {
    int *p = my_malloc(sizeof(int));
    assert(p != NULL);
    *p = 42;
    assert(*p == 42);
    my_free(p);
}

TEST(test_malloc_zero) {
    void *p = my_malloc(0);
    assert(p == NULL);
}

TEST(test_malloc_multiple) {
    int *a = my_malloc(sizeof(int));
    int *b = my_malloc(sizeof(int));
    int *c = my_malloc(sizeof(int));
    assert(a != NULL && b != NULL && c != NULL);
    assert(a != b && b != c && a != c);
    *a = 1; *b = 2; *c = 3;
    assert(*a == 1 && *b == 2 && *c == 3);
    my_free(a);
    my_free(b);
    my_free(c);
}

TEST(test_malloc_large) {
    char *p = my_malloc(4096);
    assert(p != NULL);
    memset(p, 'A', 4096);
    assert(p[0] == 'A' && p[4095] == 'A');
    my_free(p);
}

TEST(test_free_null) {
    my_free(NULL);
}

TEST(test_calloc_basic) {
    int *p = my_calloc(10, sizeof(int));
    assert(p != NULL);
    for (int i = 0; i < 10; i++)
        assert(p[i] == 0);
    my_free(p);
}

TEST(test_calloc_zero) {
    void *p = my_calloc(0, sizeof(int));
    assert(p == NULL);
}

TEST(test_realloc_null) {
    int *p = my_realloc(NULL, sizeof(int) * 5);
    assert(p != NULL);
    for (int i = 0; i < 5; i++)
        p[i] = i;
    assert(p[4] == 4);
    my_free(p);
}

TEST(test_realloc_grow) {
    int *p = my_malloc(sizeof(int) * 4);
    assert(p != NULL);
    for (int i = 0; i < 4; i++)
        p[i] = i * 10;

    int *q = my_realloc(p, sizeof(int) * 8);
    assert(q != NULL);
    for (int i = 0; i < 4; i++)
        assert(q[i] == i * 10);
    my_free(q);
}

TEST(test_realloc_free) {
    int *p = my_malloc(sizeof(int));
    assert(p != NULL);
    void *q = my_realloc(p, 0);
    assert(q == NULL);
}

TEST(test_reuse_freed_block) {
    void *a = my_malloc(128);
    assert(a != NULL);
    my_free(a);
    void *b = my_malloc(128);
    assert(b != NULL);
    my_free(b);
}

TEST(test_stress) {
    void *ptrs[100];
    for (int i = 0; i < 100; i++) {
        ptrs[i] = my_malloc((i + 1) * 8);
        assert(ptrs[i] != NULL);
    }
    for (int i = 0; i < 100; i++)
        my_free(ptrs[i]);
}

int main(void) {
    printf("Running allocator tests:\n\n");

    RUN(test_malloc_basic);
    RUN(test_malloc_zero);
    RUN(test_malloc_multiple);
    RUN(test_malloc_large);
    RUN(test_free_null);
    RUN(test_calloc_basic);
    RUN(test_calloc_zero);
    RUN(test_realloc_null);
    RUN(test_realloc_grow);
    RUN(test_realloc_free);
    RUN(test_reuse_freed_block);
    RUN(test_stress);

    printf("\nResults: %d passed, %d failed\n", tests_passed, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
