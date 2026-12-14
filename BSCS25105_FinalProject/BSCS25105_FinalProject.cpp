#include <iostream>
#include <iomanip>
#include "vector.h"
using namespace std;

/* 
   Display helpers only for making the output look nice
*/
static void line(char c, int n)
{
    for (int i = 0; i < n; i++)
        cout << c;
    cout << endl;
}
static void banner(const char* title)
{
    cout << "\n";
    line('=', 56);
    cout << "  " << title << endl;
    line('=', 56);
}
static void section(const char* title)
{
    cout << "\n>>> " << title << endl;
    line('-', 56);
}
/* returns code into a readable name */
static const char* rc_name(int rc)
{
    switch (rc)
    {
    case VEC_OK:         
        return "OK";
    case VEC_ERR_ARG:    
        return "ERR_ARG";
    case VEC_ERR_MEMORY: 
        return "ERR_MEMORY";
    case VEC_ERR_INDEX:  
        return "ERR_INDEX";
    case VEC_ERR_EMPTY:  
        return "ERR_EMPTY";
    }
    return "UNKNOWN";
}

/* Prints one operation and its result */
static void report(const char* label, int rc, const char* note = "")
{
    cout << "  " << left << setw(24) << label
        << " -> " << rc_name(rc) << " ( rc=" << rc << ")";
    if (note[0] != '\0')
        cout << "   <-- " << note;
    cout << right << endl;
}
/* Draws the vector as boxes, with empty slots, indexes and a bar */
static void draw(const Vector* v)
{
    size_t n = vec_size(v);
    size_t cap = vec_capacity(v);
    int x;
    cout << "\n  ";
    for (size_t i = 0; i < cap; i++)
        cout << "+-----";
    cout << "+\n  ";
    for (size_t i = 0; i < cap; i++)
    {
        if (i < n)
        {
            vec_get(v, i, &x);
            cout << "|" << right << setw(4) << x << " ";
        }
        else
        {
            cout << "|     ";
        }
    }
    cout << "|\n  ";

    for (size_t i = 0; i < cap; i++)
        cout << "+-----";
    cout << "+\n  ";

    for (size_t i = 0; i < n; i++)
        cout << " " << setw(4) << i << " ";
    cout << "   (index)\n";

    cout << "  size = " << n << "   capacity = " << cap << "   [";
    for (size_t i = 0; i < cap; i++)
        cout << (i < n ? '#' : '-');
    cout << "]" << endl;
}

int main44()
{
    Vector v;
    int x, rc;

    banner ("C-STYLE VECTOR  -  Phase 1 Demo");
    cout << "  Generic dynamic array built with malloc/realloc/free\n";
    cout << "  # = used slot, - = free slot, rc = return code\n";

    // 1) Create 
    section("1) CREATE ");
    rc = vec_create(&v, sizeof(int));
    report("vec_create", rc);
    draw(&v);

    // 2) Push and growth 
    section("2) PUSH + AUTOMATIC GROWTH  ");
    for (int i = 1; i <= 5; i++)
    {
        x = i * 10;
        size_t before = vec_capacity(&v);
        rc = vec_push(&v, &x);
        cout << "  push " << setw(3) << x << " -> " << rc_name(rc)
            << "   size=" << vec_size(&v)
            << " capacity=" << vec_capacity(&v);
        if (vec_capacity(&v) > before)
            cout << "   <-- capacity grew " << before << " -> " << vec_capacity(&v);
        cout << endl;
    }
    draw(&v);

    /* 3) Get and set */
    section("3) GET + SET");
    rc = vec_get(&v, 2, &x);
    cout << "  get(2) gives value " << x << endl;
    report("vec_get(index 2)", rc);
    x = 99;
    rc = vec_set(&v, 2, &x);
    report("vec_set(index 2, 99)", rc);
    draw(&v);
    rc = vec_get(&v, 5, &x);
    report("vec_get(index 5)", rc, "invalid index, handled safely");

    /* 4) Insert */
    section("4) INSERT  (elements shift right)");
    x = 5;
    rc = vec_insert(&v, 0, &x);
    report("insert(0, 5)", rc, "at the front");

    x = 100;
    rc = vec_insert(&v, vec_size(&v), &x);
    report("insert(end, 100)", rc, "at the end");
    draw(&v);

    rc = vec_insert(&v, 50, &x);
    report("insert(50, 100)", rc, "invalid index, handled safely");

    /* 5) Erase */
    section("5) ERASE  (elements shift left)");
    rc = vec_erase(&v, 0);
    report("erase(first)", rc);

    rc = vec_erase(&v, vec_size(&v) - 1);
    report("erase(last)", rc);
    draw(&v);

    rc = vec_erase(&v, 50);
    report("erase(50)", rc, "invalid index, handled safely");

    /* 6) Pop */
    section("6) POP ");
    while (vec_pop(&v, &x) == VEC_OK)
        cout << "  popped " << setw(3) << x
        << "   (size now " << vec_size(&v) << ")" << endl;
    draw(&v);
    rc = vec_pop(&v, &x);
    report("pop on empty vector", rc, "empty vector, handled safely");

    /* 7) Destroy */
    section("7) DESTROY ");
    vec_destroy(&v);
    cout << "  size = " << vec_size(&v)
        << "   capacity = " << vec_capacity(&v) << endl;

    banner("Demo finished - no crashes, every error handled");
    return 0;
}