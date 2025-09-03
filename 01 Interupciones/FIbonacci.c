#include <stdio.h>
#include <stdlib.h>
#include <time.h>

long fib (long n)
{
    // printf(".");
    if (n <= 1) 
        return n;
    
    return fib(n-1) + fib(n-2);
}

int main (int argc, char *argv[])
{
    long n = atoi(argv[1]);
    double start_t = clock();
    
    long res = fib(n);

    double diff_t = ((clock() - start_t) / (double) CLOCKS_PER_SEC) * 1000;
    
    printf("Fibonacci(%ld) = %ld\n", n, res);
    printf("    Tiempo de ejecucion: %fms\n", diff_t);
    
    return 0;
}