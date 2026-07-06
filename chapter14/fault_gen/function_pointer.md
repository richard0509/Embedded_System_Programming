**function pointer in C / C++**

``` c
#include <stdio.h>

int Add(int a, int b) {
    return a + b;
}

void printHello() {
    printf("hello everyone\n");
}

// if we don't use parenthesis to declare function pointer
// declaring a function that would return int*
int *Func(int, int);
// declaring a function pointer
int (*Func2)(int, int);

int main() 
{
    int c;
    // funciton pointer declaration
    // function return type (*function pointer name) (function arguemnts)
    int (*p)(int, int);

    p = &Add;
    // below is equivalent
    p = Add; // function name will return us pointer

    // use case
    c = (*p)(2, 3);
    // below is equivalent
    c = p(2, 3);

    void (*ptrHello)();
    ptrHello = &printHello;
    ptrHello();

    printf("%d\n", c);
    return 0;
}
```