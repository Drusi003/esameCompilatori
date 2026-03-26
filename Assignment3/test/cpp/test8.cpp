#include <cstdio>

// Test con 3 loop da fondere
int fun(){
    int i = 0; // %1
    int b = 5; // %2
    int n = 5; // %3
    do{
        int a = b*2; //%8
        int v = (a+b)/i; //%9
        i++; //%4
    }while(i < n);
    return b;
}

int main(){
    printf("Result: %d\n", fun());
    return 0;
}