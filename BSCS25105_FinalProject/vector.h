#ifndef VECTOR_H
#define VECTOR_H

#include <cstddef>
#include <cstdlib>

// Return codes   
const int VEC_OK = 0; //success 
const int VEC_ERR_ARG = -1; // null pointer or invalid argument 
const int VEC_ERR_MEMORY = -2;// malloc/realloc failed or size overflow 
const int VEC_ERR_INDEX = -3; // index out of range 
const int VEC_ERR_EMPTY = -4; // operation on an empty vector 

/* Generic vector  stores raw bytes, so it works for any element
   type (int, double, struct ). */
struct Vector
{
    void* data;       // heap block holding the elements 
    size_t elem_size;  // size of one element in bytes 
    size_t size;       // number of elements currently stored 
    size_t capacity;   // number of elements the block can hold 
};
/* vec_create
   Purpose : initialises a vector for elements of elem_size bytes .
   Params  : v is the vector to initialise and must not already own memory,elem_size = sizeof(eleme type)
   Returns : VEC_OK,VEC_ERR_ARG ,VEC_ERR_MEMORY
 */
int vec_create(Vector* v, size_t elem_size);

/* vec_destroy
   Purpose : frees the memory and resets the vector to empty.
   Params  : v is the vector to destroy 
   Returns : nothing.
*/
void vec_destroy(Vector* v);

/* vec_push
   Purpose : appends a copy of 'elem' at the end; doubles the capacity first if the vector is full.
   Params  : v is vector, elem is pointer to the element to copy
   Returns : VEC_OK,VEC_ERR_ARG ,VEC_ERR_MEMORY 
*/
int vec_push(Vector* v, const void* elem);

/* vec_pop
   Purpose : removes the last element and copies it into 'out'.
   Params  : v is vector, out is buffer of elem_size bytes 
   Returns : VEC_OK,VEC_ERR_ARG ,VEC_ERR_EMPTY
*/
int vec_pop(Vector* v, void* out);

/* vec_get
   Purpose : copies the element at 'index' into 'out'.
   Params  : v is vector, index = 0 to size-1, out = buffer of elem_size bytes
   Returns : VEC_OK,VEC_ERR_ARG ,VEC_ERR_INDEX 
*/
int vec_get(const Vector* v, size_t index, void* out);

/* vec_set
   Purpose : overwrites the element at 'index' with a copy of 'elem'.
   Params  : v = vector, index = 0 to size-1, elem = element to copy
   Returns : VEC_OK,VEC_ERR_ARG ,VEC_ERR_INDEX 
*/
int vec_set(Vector* v, size_t index, const void* elem);

/* vec_insert
   Purpose : inserts 'elem' at 'index', shifting later elements one place to the right .
   Params  : v is  vector, index is from  0 to size (size means append), elem = element to copy
   Returns : VEC_OK, VEC_ERR_ARG , VEC_ERR_INDEX , VEC_ERR_MEMORY 
*/
int vec_insert(Vector* v, size_t index, const void* elem);

/* vec_erase
   Purpose : removes the element at 'index', shifting later elements one place to the left.
   Params  : v = vector, index = 0 to size-1
   Returns : VEC_OK,VEC_ERR_ARG if null pointer,VEC_ERR_INDEX if index >= size 
*/
int vec_erase(Vector* v, size_t index);

/* vec_size
   Purpose : returns the number of stored elements.
   Params  : v is vector
   Returns : size, or 0 if v is null 
*/
size_t vec_size(const Vector* v);

/* vec_capacity
   Purpose : returns how many elements fit without growing.
   Params  : v is vector
   Returns : capacity, or 0 if v is null 
*/
size_t vec_capacity(const Vector* v);

#endif