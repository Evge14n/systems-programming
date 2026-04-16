#include "allocator.h"
#include <unistd.h>
#include <string.h>
#include <pthread.h>

#define ALIGN(x) (((x) + sizeof(size_t) - 1) & ~(sizeof(size_t) - 1))
#define HEADER_SIZE ALIGN(sizeof(block_header_t))
#define MIN_SPLIT_SIZE 64

static block_header_t *head = NULL;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static block_header_t *find_free_block(size_t size) {
    block_header_t *curr = head;
    while (curr) {
        if (curr->is_free && curr->size >= size)
            return curr;
        curr = curr->next;
    }
    return NULL;
}

static void split_block(block_header_t *block, size_t size) {
    if (block->size < size + HEADER_SIZE + MIN_SPLIT_SIZE)
        return;

    block_header_t *new_block = (block_header_t *)((char *)block + HEADER_SIZE + size);
    new_block->size = block->size - size - HEADER_SIZE;
    new_block->is_free = 1;
    new_block->next = block->next;

    block->size = size;
    block->next = new_block;
}

static void coalesce(void) {
    block_header_t *curr = head;
    while (curr && curr->next) {
        if (curr->is_free && curr->next->is_free) {
            curr->size += HEADER_SIZE + curr->next->size;
            curr->next = curr->next->next;
            continue;
        }
        curr = curr->next;
    }
}

static block_header_t *request_space(size_t size) {
    block_header_t *block = sbrk(0);
    void *request = sbrk(HEADER_SIZE + size);
    if (request == (void *)-1)
        return NULL;

    block->size = size;
    block->is_free = 0;
    block->next = NULL;

    if (!head) {
        head = block;
    } else {
        block_header_t *curr = head;
        while (curr->next)
            curr = curr->next;
        curr->next = block;
    }

    return block;
}

void *my_malloc(size_t size) {
    if (size == 0)
        return NULL;

    size = ALIGN(size);
    pthread_mutex_lock(&lock);

    block_header_t *block = find_free_block(size);
    if (block) {
        split_block(block, size);
        block->is_free = 0;
        pthread_mutex_unlock(&lock);
        return (char *)block + HEADER_SIZE;
    }

    block = request_space(size);
    pthread_mutex_unlock(&lock);

    if (!block)
        return NULL;

    return (char *)block + HEADER_SIZE;
}

void my_free(void *ptr) {
    if (!ptr)
        return;

    pthread_mutex_lock(&lock);
    block_header_t *block = (block_header_t *)((char *)ptr - HEADER_SIZE);
    block->is_free = 1;
    coalesce();
    pthread_mutex_unlock(&lock);
}

void *my_realloc(void *ptr, size_t size) {
    if (!ptr)
        return my_malloc(size);

    if (size == 0) {
        my_free(ptr);
        return NULL;
    }

    block_header_t *block = (block_header_t *)((char *)ptr - HEADER_SIZE);
    if (block->size >= size)
        return ptr;

    void *new_ptr = my_malloc(size);
    if (!new_ptr)
        return NULL;

    memcpy(new_ptr, ptr, block->size);
    my_free(ptr);
    return new_ptr;
}

void *my_calloc(size_t nmemb, size_t size) {
    size_t total = nmemb * size;
    if (nmemb != 0 && total / nmemb != size)
        return NULL;

    void *ptr = my_malloc(total);
    if (ptr)
        memset(ptr, 0, total);
    return ptr;
}
