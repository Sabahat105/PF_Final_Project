#include "vector.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

// Largest value a size_t can hold 
static const size_t SIZE_LIMIT = (size_t) -1;
/*
   Internal helper:
   makes sure there is room for one more element.
   Doubles the capacity when full. A capacity of 0 restarts at 2.
   On failure the vector is unchanged.
*/
static int grow_if_full(Vector* v)
{
    if (v->size < v->capacity)
    {
        return VEC_OK;
    }
    size_t new_cap;
    if (v->capacity == 0)
    {
        new_cap = 2;
    }
    else
    {
        if (v->capacity > SIZE_LIMIT / 2)
        {
            return VEC_ERR_MEMORY;
        }
        new_cap = v->capacity * 2;
    }
    if (new_cap > SIZE_LIMIT / v->elem_size)
    {
        return VEC_ERR_MEMORY;
    }
    void* p = realloc(v->data, new_cap * v->elem_size);
    if (p == nullptr)
    {
        return VEC_ERR_MEMORY;
    }
    v->data = p;
    v->capacity = new_cap;
    return VEC_OK;
}

int vec_create(Vector* v, size_t elem_size)
{
    if (v == nullptr || elem_size == 0 || elem_size > SIZE_LIMIT / 2)
    {
        return VEC_ERR_ARG;
    }
    v->elem_size = elem_size;
    v->size = 0;
    v->capacity = 0;
    v->data = malloc(2 * elem_size);
    if (v->data == nullptr)
    {
        return VEC_ERR_MEMORY;
    }
    v->capacity = 2;
    return VEC_OK;
}

void vec_destroy(Vector* v)
{
    if (v == nullptr)
    {
        return;
    }
    free(v->data);
    v->data = nullptr;
    v->size = 0;
    v->capacity = 0;
}

int vec_push(Vector* v, const void* elem)
{
    if (v == nullptr || v->data == nullptr || elem == nullptr)
    {
        return VEC_ERR_ARG;
    }
    uintptr_t base = (uintptr_t)v->data;
    uintptr_t e = (uintptr_t)elem;
    bool inside; 
    if (e >= base && e < base + v->size * v->elem_size)
    {
        inside = true;
    }
    else
    {
        inside = false;
    }
    size_t offset;
    if (inside)
    {
        offset = (size_t)(e - base);
    }
    else
    {
        offset = 0;
    }
    if (grow_if_full(v) != VEC_OK)
    {
        return VEC_ERR_MEMORY;
    }
    char* d = (char*)v->data;
    if (inside)
    {
        elem = d + offset;
    }
    memcpy(d + v->size * v->elem_size, elem, v->elem_size);
    v->size++;
    return VEC_OK;
}

int vec_pop(Vector* v, void* out)
{
    if (v == nullptr || v->data == nullptr)
    {
        return VEC_ERR_ARG;
    }
    if (v->size == 0)
    {
        return VEC_ERR_EMPTY;
    }
    char* d = (char*)v->data;
    if (out != nullptr)
    {
        memcpy(out, d + (v->size - 1) * v->elem_size, v->elem_size);
    }
    v->size--;
    return VEC_OK;
}

int vec_get(const Vector* v, size_t index, void* out)
{
    if (v == nullptr || v->data == nullptr || out == nullptr)
    {
        return VEC_ERR_ARG;
    }
    if (index >= v->size)
    {
        return VEC_ERR_INDEX;
    }
    const char* d = (const char*)v->data;
    memcpy(out, d + index * v->elem_size, v->elem_size);
    return VEC_OK;
}

int vec_set(Vector* v, size_t index, const void* elem)
{
    if (v == nullptr || v->data == nullptr || elem == nullptr)
    {
        return VEC_ERR_ARG;
    }
    if (index >= v->size)
    {
        return VEC_ERR_INDEX;
    }
    char* d = (char*)v->data;
    memmove(d + index * v->elem_size, elem, v->elem_size);
    return VEC_OK;
}

int vec_insert(Vector* v, size_t index, const void* elem)
{
    if (v == nullptr || v->data == nullptr || elem == nullptr)
    {
        return VEC_ERR_ARG;
    }
    if (index > v->size)
    {
        return VEC_ERR_INDEX;
    }
    void* tmp = malloc(v->elem_size);
    if (tmp == nullptr)
    {
        return VEC_ERR_MEMORY;
    }
    memcpy(tmp, elem, v->elem_size);
    if (grow_if_full(v) != VEC_OK)
    {
        free(tmp);
        return VEC_ERR_MEMORY;
    }
    char* d = (char*)v->data;
    memmove(d+(index + 1)*v->elem_size,d + index * v->elem_size,(v->size - index) * v->elem_size);
    memcpy(d + index * v->elem_size, tmp, v->elem_size);
    free(tmp);
    v->size++;
    return VEC_OK;
}

int vec_erase(Vector* v, size_t index)
{
    if (v == nullptr || v->data == nullptr)
    {
        return VEC_ERR_ARG;
    }
    if (index >= v->size)
    {
        return VEC_ERR_INDEX;
    }
    char* d = (char*)v->data;
    memmove(d + index * v->elem_size, d + (index + 1) * v->elem_size, (v->size - index - 1) * v->elem_size);
    v->size--;
    return VEC_OK;
}

size_t vec_size(const Vector* v)
{
    if (v == nullptr)
    {
        return 0;
    }
    return v->size;
}

size_t vec_capacity(const Vector* v)
{
    if (v == nullptr)
    {
        return 0;
    }
    return v->capacity;
}
int vec_reserve(Vector* v, size_t min_capacity)
{
    if (v == nullptr || v->data == nullptr)
    {
        return VEC_ERR_ARG;
    }
    if (min_capacity <= v->capacity)
    {
        return VEC_OK;
    }
    if (min_capacity > SIZE_LIMIT / v->elem_size)
    {
        return VEC_ERR_MEMORY;
    }
    void* p = realloc(v->data, min_capacity * v->elem_size);
    if (p == nullptr)
    {
        return VEC_ERR_MEMORY;
    }
    v->data = p;
    v->capacity = min_capacity;
    return VEC_OK;
}

int vec_shrink(Vector* v)
{
    if (v == nullptr || v->data == nullptr)
    {
        return VEC_ERR_ARG;
    }
    size_t target = v->size;
    if (target == 0)
    {
        target = 1;
    }
    if (target >= v->capacity)
    {
        return VEC_OK;
    }
    void* p = realloc(v->data, target * v->elem_size);
    if (p == nullptr)
    {
        return VEC_ERR_MEMORY;
    }
    v->data = p;
    v->capacity = target;
    return VEC_OK;
}

int vec_resize(Vector* v, size_t new_size)
{
    if (v == nullptr || v->data == nullptr)
    {
        return VEC_ERR_ARG;
    }
    if (new_size > v->size)
    {
        int rc = vec_reserve(v, new_size);
        if (rc != VEC_OK)
        {
            return rc;
        }
        char* d = (char*)v->data;
        memset(d + v->size * v->elem_size, 0, (new_size - v->size) * v->elem_size);
    }
    v->size = new_size;
    return VEC_OK;
}
int vec_clear(Vector* v)
{
    if (v == nullptr || v->data == nullptr)
    {
        return VEC_ERR_ARG;
    }
    v->size = 0;
    return VEC_OK;
}
int vec_reverse(Vector* v)
{
    if (v == nullptr || v->data == nullptr)
    {
        return VEC_ERR_ARG;
    }
    if (v->size < 2)
    {
        return VEC_OK;
    }
    char* d = (char*)v->data;
    size_t left = 0;
    size_t right = v->size - 1;
    while (left < right)
    {
        char* a = d + left * v->elem_size;
        char* b = d + right * v->elem_size;
        for (size_t k = 0; k < v->elem_size; k++)
        {
            char tmp = a[k];
            a[k] = b[k];
            b[k] = tmp;
        }
        left++;
        right--;
    }
    return VEC_OK;
}

long vec_find(const Vector* v, const void* key, VecCompare cmp)
{
    if (v == nullptr || v->data == nullptr || key == nullptr || cmp == nullptr)
    {
        return -1;
    }
    const char* d = (const char*)v->data;
    for (size_t i = 0; i < v->size; i++)
    {
        if (cmp(d + i * v->elem_size, key) == 0)
        {
            return (long)i;
        }
    }
    return -1;
}

int vec_sort(Vector* v, VecCompare cmp)
{
    if (v == nullptr || v->data == nullptr || cmp == nullptr)
    {
        return VEC_ERR_ARG;
    }
    if (v->size > 1)
    {
        qsort(v->data, v->size, v->elem_size, cmp);
    }
    return VEC_OK;
}