#include <iostream>
#include "vector.h"
using namespace std;

// ---------------------------------------------------------------
// Test program for the vector library.
// Every test prints PASS or FAIL, and the total is printed at the end.
// Two element types are tested: int and a small struct (Point).
// ---------------------------------------------------------------

struct Point
{
    int x;
    int y;
};

struct Results
{
    int total;
    int passed;
};

// Records one test result and prints PASS or FAIL.
static void check(Results* r, bool condition, const char* name)
{
    r->total++;
    if (condition)
    {
        r->passed++;
        cout << "PASS: " << name << endl;
    }
    else
    {
        cout << "FAIL: " << name << endl;
    }
}

// Compare functions used by find and sort.
static int compare_int(const void* a, const void* b)
{
    int x = *(const int*)a;
    int y = *(const int*)b;
    if (x < y)
    {
        return -1;
    }
    if (x > y)
    {
        return 1;
    }
    return 0;
}

static int compare_point_x(const void* a, const void* b)
{
    int x = ((const Point*)a)->x;
    int y = ((const Point*)b)->x;
    if (x < y)
    {
        return -1;
    }
    if (x > y)
    {
        return 1;
    }
    return 0;
}

// Returns true when the int vector has exactly the expected elements.
static bool ints_equal(const Vector* v, const int* expected, size_t count)
{
    if (vec_size(v) != count)
    {
        return false;
    }
    for (size_t i = 0; i < count; i++)
    {
        int x = 0;
        if (vec_get(v, i, &x) != VEC_OK || x != expected[i])
        {
            return false;
        }
    }
    return true;
}

// Pushes the numbers 1, 2, ..., count into an int vector.
static void fill(Vector* v, int count)
{
    for (int i = 1; i <= count; i++)
    {
        vec_push(v, &i);
    }
}

// ---------------------------------------------------------------
// create and destroy
// ---------------------------------------------------------------
static void test_create_destroy(Results* r)
{
    Vector v;
    check(r, vec_create(&v, sizeof(int)) == VEC_OK, "create returns VEC_OK");
    check(r, vec_size(&v) == 0 && vec_capacity(&v) == 2, "new vector has size 0 and capacity 2");

    vec_destroy(&v);
    check(r, v.data == nullptr && vec_size(&v) == 0 && vec_capacity(&v) == 0, "destroy resets the vector");

    vec_destroy(&v);
    check(r, true, "destroying twice does not crash");
    vec_destroy(nullptr);
    check(r, true, "destroy(NULL) does not crash");

    int x = 1;
    check(r, vec_push(&v, &x) == VEC_ERR_ARG, "push on a destroyed vector gives VEC_ERR_ARG");

    Vector bad;
    check(r, vec_create(nullptr, sizeof(int)) == VEC_ERR_ARG, "create with NULL vector gives VEC_ERR_ARG");
    check(r, vec_create(&bad, 0) == VEC_ERR_ARG, "create with element size 0 gives VEC_ERR_ARG");
}

// ---------------------------------------------------------------
// push and automatic growth
// ---------------------------------------------------------------
static void test_push_growth(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));

    // expected capacity after pushing 1, 2, ..., 9 elements
    size_t expected_cap[10] = { 0, 2, 2, 4, 4, 8, 8, 8, 8, 16 };
    bool growth_ok = true;
    bool push_ok = true;
    for (int i = 1; i <= 9; i++)
    {
        if (vec_push(&v, &i) != VEC_OK)
        {
            push_ok = false;
        }
        if (vec_capacity(&v) != expected_cap[i])
        {
            growth_ok = false;
        }
    }
    check(r, push_ok, "9 pushes all return VEC_OK");
    check(r, growth_ok, "capacity doubles 2, 4, 8, 16 exactly when the vector is full");

    int expected[9] = { 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    check(r, ints_equal(&v, expected, 9), "elements are kept in order after growth");

    int x = 5;
    check(r, vec_push(&v, nullptr) == VEC_ERR_ARG, "push with NULL element gives VEC_ERR_ARG");
    check(r, vec_push(nullptr, &x) == VEC_ERR_ARG, "push with NULL vector gives VEC_ERR_ARG");
    check(r, vec_size(&v) == 9, "failed pushes do not change the size");

    // pushing an element that lives inside the vector itself
    Vector w;
    vec_create(&w, sizeof(int));
    int a = 7;
    vec_push(&w, &a);
    vec_push(&w, &a);
    bool self_ok = true;
    for (int i = 0; i < 6; i++)
    {
        const int* first = (const int*)w.data;
        if (vec_push(&w, first) != VEC_OK)
        {
            self_ok = false;
        }
    }
    int seven[8] = { 7, 7, 7, 7, 7, 7, 7, 7 };
    check(r, self_ok && ints_equal(&w, seven, 8), "pushing an element of the vector itself works during growth");

    vec_destroy(&w);
    vec_destroy(&v);
}

// ---------------------------------------------------------------
// get and set
// ---------------------------------------------------------------
static void test_get_set(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));
    int x = 0;

    check(r, vec_get(&v, 0, &x) == VEC_ERR_INDEX, "get on an empty vector gives VEC_ERR_INDEX");

    int a = 10, b = 20, c = 30;
    vec_push(&v, &a);
    vec_push(&v, &b);
    vec_push(&v, &c);

    check(r, vec_get(&v, 0, &x) == VEC_OK && x == 10, "get the first element");
    check(r, vec_get(&v, 2, &x) == VEC_OK && x == 30, "get the last element");
    check(r, vec_get(&v, 3, &x) == VEC_ERR_INDEX, "get at index == size gives VEC_ERR_INDEX");
    check(r, vec_get(&v, 1000, &x) == VEC_ERR_INDEX, "get at a very large index gives VEC_ERR_INDEX");
    check(r, vec_get(&v, 0, nullptr) == VEC_ERR_ARG, "get with NULL output gives VEC_ERR_ARG");
    check(r, vec_get(nullptr, 0, &x) == VEC_ERR_ARG, "get with NULL vector gives VEC_ERR_ARG");

    int first = 11, last = 33;
    check(r, vec_set(&v, 0, &first) == VEC_OK, "set the first element");
    check(r, vec_set(&v, 2, &last) == VEC_OK, "set the last element");
    int expected[3] = { 11, 20, 33 };
    check(r, ints_equal(&v, expected, 3), "set changes only the chosen elements");
    check(r, vec_set(&v, 3, &x) == VEC_ERR_INDEX, "set at index == size gives VEC_ERR_INDEX");
    check(r, vec_set(&v, 0, nullptr) == VEC_ERR_ARG, "set with NULL element gives VEC_ERR_ARG");
    check(r, vec_size(&v) == 3, "set never changes the size");

    vec_destroy(&v);
}

// ---------------------------------------------------------------
// pop
// ---------------------------------------------------------------
static void test_pop(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));
    fill(&v, 3);
    int x = 0;

    check(r, vec_pop(&v, &x) == VEC_OK && x == 3, "pop returns the last element");
    check(r, vec_size(&v) == 2, "pop reduces the size by one");
    check(r, vec_pop(&v, nullptr) == VEC_OK && vec_size(&v) == 1, "pop with NULL output removes the element");
    check(r, vec_pop(&v, &x) == VEC_OK && x == 1, "pop the only element");
    check(r, vec_size(&v) == 0, "vector is empty after popping everything");
    check(r, vec_pop(&v, &x) == VEC_ERR_EMPTY, "pop on an empty vector gives VEC_ERR_EMPTY");
    check(r, vec_pop(nullptr, &x) == VEC_ERR_ARG, "pop with NULL vector gives VEC_ERR_ARG");

    x = 42;
    vec_push(&v, &x);
    check(r, vec_get(&v, 0, &x) == VEC_OK && x == 42, "vector still works after becoming empty");

    vec_destroy(&v);
}

// ---------------------------------------------------------------
// insert
// ---------------------------------------------------------------
static void test_insert(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));

    int x = 5;
    check(r, vec_insert(&v, 0, &x) == VEC_OK, "insert into an empty vector at 0");
    int one[1] = { 5 };
    check(r, ints_equal(&v, one, 1), "vector holds the inserted element");

    x = 1;
    check(r, vec_insert(&v, 0, &x) == VEC_OK, "insert at the first position");
    x = 9;
    check(r, vec_insert(&v, vec_size(&v), &x) == VEC_OK, "insert at the end (index == size)");
    x = 3;
    check(r, vec_insert(&v, 1, &x) == VEC_OK, "insert in the middle");
    int expected[4] = { 1, 3, 5, 9 };
    check(r, ints_equal(&v, expected, 4), "insert shifts the later elements correctly");

    check(r, vec_insert(&v, 5, &x) == VEC_ERR_INDEX, "insert at index > size gives VEC_ERR_INDEX");
    check(r, ints_equal(&v, expected, 4), "a failed insert leaves the vector unchanged");
    check(r, vec_insert(&v, 0, nullptr) == VEC_ERR_ARG, "insert with NULL element gives VEC_ERR_ARG");
    check(r, vec_insert(nullptr, 0, &x) == VEC_ERR_ARG, "insert with NULL vector gives VEC_ERR_ARG");

    // insert at the growth boundary
    Vector w;
    vec_create(&w, sizeof(int));
    fill(&w, 2);
    check(r, vec_size(&w) == 2 && vec_capacity(&w) == 2, "vector is exactly full before the insert");
    x = 99;
    check(r, vec_insert(&w, 1, &x) == VEC_OK, "insert into a full vector");
    int grown[3] = { 1, 99, 2 };
    check(r, ints_equal(&w, grown, 3) && vec_capacity(&w) == 4, "insert into a full vector grows the capacity");

    vec_destroy(&w);
    vec_destroy(&v);
}

// ---------------------------------------------------------------
// erase
// ---------------------------------------------------------------
static void test_erase(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));
    fill(&v, 5);

    check(r, vec_erase(&v, 0) == VEC_OK, "erase the first element");
    int a[4] = { 2, 3, 4, 5 };
    check(r, ints_equal(&v, a, 4), "later elements move left after erasing the first");

    check(r, vec_erase(&v, 3) == VEC_OK, "erase the last element");
    int b[3] = { 2, 3, 4 };
    check(r, ints_equal(&v, b, 3), "erasing the last element keeps the others");

    check(r, vec_erase(&v, 1) == VEC_OK, "erase a middle element");
    int c[2] = { 2, 4 };
    check(r, ints_equal(&v, c, 2), "erase a middle element keeps the order");

    check(r, vec_erase(&v, 2) == VEC_ERR_INDEX, "erase at index == size gives VEC_ERR_INDEX");
    check(r, ints_equal(&v, c, 2), "a failed erase leaves the vector unchanged");

    vec_erase(&v, 0);
    vec_erase(&v, 0);
    check(r, vec_size(&v) == 0, "erase every element one by one");
    check(r, vec_erase(&v, 0) == VEC_ERR_INDEX, "erase on an empty vector gives VEC_ERR_INDEX");
    check(r, vec_erase(nullptr, 0) == VEC_ERR_ARG, "erase with NULL vector gives VEC_ERR_ARG");

    vec_destroy(&v);
}

// ---------------------------------------------------------------
// size and capacity
// ---------------------------------------------------------------
static void test_size_capacity(Results* r)
{
    check(r, vec_size(nullptr) == 0, "size of NULL vector is 0");
    check(r, vec_capacity(nullptr) == 0, "capacity of NULL vector is 0");

    Vector v;
    vec_create(&v, sizeof(int));
    fill(&v, 3);
    check(r, vec_size(&v) == 3 && vec_capacity(&v) == 4, "size 3 and capacity 4 after 3 pushes");
    vec_destroy(&v);
}

// ---------------------------------------------------------------
// resize
// ---------------------------------------------------------------
static void test_resize(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));
    fill(&v, 3);

    check(r, vec_resize(&v, 5) == VEC_OK, "resize to a bigger size");
    int grown[5] = { 1, 2, 3, 0, 0 };
    check(r, ints_equal(&v, grown, 5), "new elements are filled with zero bytes");

    check(r, vec_resize(&v, 2) == VEC_OK, "resize to a smaller size");
    int shrunk[2] = { 1, 2 };
    check(r, ints_equal(&v, shrunk, 2), "shrinking drops the extra elements");

    check(r, vec_resize(&v, 2) == VEC_OK && vec_size(&v) == 2, "resize to the same size changes nothing");

    check(r, vec_resize(&v, 100) == VEC_OK && vec_size(&v) == 100 && vec_capacity(&v) >= 100,
        "resize far beyond the capacity grows the capacity");
    bool zeros = true;
    for (size_t i = 2; i < 100; i++)
    {
        int x = -1;
        vec_get(&v, i, &x);
        if (x != 0)
        {
            zeros = false;
        }
    }
    check(r, zeros, "all 98 new elements are zero");

    check(r, vec_resize(&v, 0) == VEC_OK && vec_size(&v) == 0, "resize to 0 empties the vector");
    check(r, vec_resize(nullptr, 3) == VEC_ERR_ARG, "resize with NULL vector gives VEC_ERR_ARG");

    // old values must not come back when growing again
    Vector w;
    vec_create(&w, sizeof(int));
    int seven = 7;
    for (int i = 0; i < 5; i++)
    {
        vec_push(&w, &seven);
    }
    vec_resize(&w, 0);
    vec_resize(&w, 5);
    int zero5[5] = { 0, 0, 0, 0, 0 };
    check(r, ints_equal(&w, zero5, 5), "growing again gives zeros, not the old values");

    vec_destroy(&w);
    vec_destroy(&v);
}

// ---------------------------------------------------------------
// reserve
// ---------------------------------------------------------------
static void test_reserve(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));
    fill(&v, 3);

    check(r, vec_reserve(&v, 100) == VEC_OK, "reserve a bigger capacity");
    check(r, vec_capacity(&v) >= 100, "capacity is at least the reserved amount");
    int expected[3] = { 1, 2, 3 };
    check(r, ints_equal(&v, expected, 3), "reserve keeps the size and the elements");

    size_t cap = vec_capacity(&v);
    check(r, vec_reserve(&v, 10) == VEC_OK && vec_capacity(&v) == cap, "reserve a smaller capacity changes nothing");

    fill(&v, 50);
    check(r, vec_capacity(&v) == cap, "no growth while the reserved space is enough");

    check(r, vec_reserve(nullptr, 10) == VEC_ERR_ARG, "reserve with NULL vector gives VEC_ERR_ARG");

    vec_destroy(&v);
}

// ---------------------------------------------------------------
// shrink
// ---------------------------------------------------------------
static void test_shrink(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));
    fill(&v, 5);
    check(r, vec_capacity(&v) == 8, "capacity is 8 before shrinking 5 elements");

    check(r, vec_shrink(&v) == VEC_OK, "shrink returns VEC_OK");
    check(r, vec_capacity(&v) == 5, "capacity becomes equal to the size");
    int expected[5] = { 1, 2, 3, 4, 5 };
    check(r, ints_equal(&v, expected, 5), "shrink keeps the elements");

    check(r, vec_shrink(&v) == VEC_OK && vec_capacity(&v) == 5, "shrinking again changes nothing");

    int x = 6;
    check(r, vec_push(&v, &x) == VEC_OK && vec_capacity(&v) == 10, "push still grows after a shrink");

    vec_clear(&v);
    check(r, vec_shrink(&v) == VEC_OK && vec_capacity(&v) == 1, "an empty vector shrinks to capacity 1");
    x = 8;
    check(r, vec_push(&v, &x) == VEC_OK && vec_size(&v) == 1, "an empty shrunk vector can still be used");

    check(r, vec_shrink(nullptr) == VEC_ERR_ARG, "shrink with NULL vector gives VEC_ERR_ARG");

    vec_destroy(&v);
}

// ---------------------------------------------------------------
// clear
// ---------------------------------------------------------------
static void test_clear(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));
    fill(&v, 3);

    check(r, vec_clear(&v) == VEC_OK, "clear returns VEC_OK");
    check(r, vec_size(&v) == 0, "size is 0 after clear");
    check(r, vec_capacity(&v) == 4, "capacity does not change after clear");

    int x = 12;
    vec_push(&v, &x);
    int expected[1] = { 12 };
    check(r, ints_equal(&v, expected, 1), "the vector can be used again after clear");

    check(r, vec_clear(nullptr) == VEC_ERR_ARG, "clear with NULL vector gives VEC_ERR_ARG");

    vec_destroy(&v);
}

// ---------------------------------------------------------------
// reverse
// ---------------------------------------------------------------
static void test_reverse(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));

    check(r, vec_reverse(&v) == VEC_OK && vec_size(&v) == 0, "reverse an empty vector");

    int x = 1;
    vec_push(&v, &x);
    check(r, vec_reverse(&v) == VEC_OK, "reverse a vector with one element");
    int one[1] = { 1 };
    check(r, ints_equal(&v, one, 1), "one element stays the same");

    vec_clear(&v);
    fill(&v, 3);
    vec_reverse(&v);
    int odd[3] = { 3, 2, 1 };
    check(r, ints_equal(&v, odd, 3), "reverse an odd number of elements");

    vec_clear(&v);
    fill(&v, 4);
    vec_reverse(&v);
    int even[4] = { 4, 3, 2, 1 };
    check(r, ints_equal(&v, even, 4), "reverse an even number of elements");

    vec_reverse(&v);
    int back[4] = { 1, 2, 3, 4 };
    check(r, ints_equal(&v, back, 4), "reversing twice gives the original order");

    check(r, vec_reverse(nullptr) == VEC_ERR_ARG, "reverse with NULL vector gives VEC_ERR_ARG");

    vec_destroy(&v);
}

// ---------------------------------------------------------------
// find
// ---------------------------------------------------------------
static void test_find(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));

    int key = 10;
    check(r, vec_find(&v, &key, compare_int) == -1, "find in an empty vector gives -1");

    int values[4] = { 10, 20, 30, 20 };
    for (int i = 0; i < 4; i++)
    {
        vec_push(&v, &values[i]);
    }

    key = 10;
    check(r, vec_find(&v, &key, compare_int) == 0, "find the first element");
    key = 30;
    check(r, vec_find(&v, &key, compare_int) == 2, "find a middle element");
    key = 20;
    check(r, vec_find(&v, &key, compare_int) == 1, "find returns the first of two equal elements");
    key = 99;
    check(r, vec_find(&v, &key, compare_int) == -1, "find a missing element gives -1");

    vec_pop(&v, nullptr);
    key = 30;
    check(r, vec_find(&v, &key, compare_int) == 2, "find the last element");

    check(r, vec_find(nullptr, &key, compare_int) == -1, "find with NULL vector gives -1");
    check(r, vec_find(&v, nullptr, compare_int) == -1, "find with NULL key gives -1");
    check(r, vec_find(&v, &key, nullptr) == -1, "find with NULL compare function gives -1");

    vec_destroy(&v);
}

// ---------------------------------------------------------------
// sort
// ---------------------------------------------------------------
static void test_sort(Results* r)
{
    Vector v;
    vec_create(&v, sizeof(int));

    check(r, vec_sort(&v, compare_int) == VEC_OK, "sort an empty vector");

    int x = 4;
    vec_push(&v, &x);
    check(r, vec_sort(&v, compare_int) == VEC_OK, "sort a vector with one element");

    vec_clear(&v);
    int values[6] = { 5, 3, 9, 1, 3, 7 };
    for (int i = 0; i < 6; i++)
    {
        vec_push(&v, &values[i]);
    }
    check(r, vec_sort(&v, compare_int) == VEC_OK, "sort returns VEC_OK");
    int sorted[6] = { 1, 3, 3, 5, 7, 9 };
    check(r, ints_equal(&v, sorted, 6), "elements (with a duplicate) are in ascending order");

    vec_sort(&v, compare_int);
    check(r, ints_equal(&v, sorted, 6), "sorting an already sorted vector changes nothing");

    vec_reverse(&v);
    vec_sort(&v, compare_int);
    check(r, ints_equal(&v, sorted, 6), "a reversed vector is sorted correctly");

    check(r, vec_sort(&v, nullptr) == VEC_ERR_ARG, "sort with NULL compare function gives VEC_ERR_ARG");
    check(r, vec_sort(nullptr, compare_int) == VEC_ERR_ARG, "sort with NULL vector gives VEC_ERR_ARG");

    // a bigger vector, so the vector has grown many times
    vec_clear(&v);
    for (int i = 100; i >= 1; i--)
    {
        vec_push(&v, &i);
    }
    vec_sort(&v, compare_int);
    bool ascending = true;
    for (size_t i = 0; i < 100; i++)
    {
        int y = 0;
        vec_get(&v, i, &y);
        if (y != (int)i + 1)
        {
            ascending = false;
        }
    }
    check(r, ascending, "100 elements pushed in reverse are sorted 1 to 100");

    vec_destroy(&v);
}

// ---------------------------------------------------------------
// a second element type: Point (a struct)
// ---------------------------------------------------------------
static void test_struct_type(Results* r)
{
    Vector v;
    check(r, vec_create(&v, sizeof(Point)) == VEC_OK, "create a vector of Point");

    Point p1 = { 3, 30 };
    Point p2 = { 1, 10 };
    Point p3 = { 2, 20 };
    vec_push(&v, &p1);
    vec_push(&v, &p2);
    vec_push(&v, &p3);
    check(r, vec_size(&v) == 3 && vec_capacity(&v) == 4, "push 3 points (the vector grew once)");

    Point out = { 0, 0 };
    check(r, vec_get(&v, 1, &out) == VEC_OK && out.x == 1 && out.y == 10, "get a point");

    Point p0 = { 0, 0 };
    p0.x = 9;
    p0.y = 90;
    check(r, vec_insert(&v, 0, &p0) == VEC_OK, "insert a point at the front");
    vec_get(&v, 0, &out);
    check(r, out.x == 9 && out.y == 90, "the inserted point is at the front");

    check(r, vec_erase(&v, 0) == VEC_OK, "erase the first point");
    vec_get(&v, 0, &out);
    check(r, out.x == 3 && out.y == 30, "the next point moved to the front");

    Point changed = { 5, 50 };
    vec_set(&v, 2, &changed);
    vec_get(&v, 2, &out);
    check(r, out.x == 5 && out.y == 50, "set a point");

    vec_sort(&v, compare_point_x);
    bool sorted = true;
    int expected_x[3] = { 1, 3, 5 };
    for (size_t i = 0; i < 3; i++)
    {
        vec_get(&v, i, &out);
        if (out.x != expected_x[i])
        {
            sorted = false;
        }
    }
    check(r, sorted, "sort points by x");

    Point key = { 3, 0 };
    check(r, vec_find(&v, &key, compare_point_x) == 1, "find a point by x");
    key.x = 77;
    check(r, vec_find(&v, &key, compare_point_x) == -1, "find a missing point gives -1");

    vec_reverse(&v);
    vec_get(&v, 0, &out);
    check(r, out.x == 5 && out.y == 50, "reverse keeps both fields of each point together");

    check(r, vec_resize(&v, 5) == VEC_OK, "resize the point vector");
    vec_get(&v, 4, &out);
    check(r, out.x == 0 && out.y == 0, "new points are zero");

    vec_clear(&v);
    check(r, vec_size(&v) == 0, "clear the point vector");

    vec_destroy(&v);
}

int main()
{
    Results r;
    r.total = 0;
    r.passed = 0;

    test_create_destroy(&r);
    test_push_growth(&r);
    test_get_set(&r);
    test_pop(&r);
    test_insert(&r);
    test_erase(&r);
    test_size_capacity(&r);
    test_resize(&r);
    test_reserve(&r);
    test_shrink(&r);
    test_clear(&r);
    test_reverse(&r);
    test_find(&r);
    test_sort(&r);
    test_struct_type(&r);

    cout << endl;
    cout << "Total: " << r.passed << " of " << r.total << " tests passed" << endl;
    if (r.passed == r.total)
    {
        cout << "ALL TESTS PASSED" << endl;
        return 0;
    }
    cout << "SOME TESTS FAILED" << endl;
    return 1;
}