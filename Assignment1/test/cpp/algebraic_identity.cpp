#include <cstdio>

int algebraic_identity_test(int a, int b, int c, int d){
    a = a * 1; 
    b = a + 0; 
    a = b / b; 
    
    // ADD - SUB 
    c = a - 10; 
    d = c - 1; 
    b = d + 5; 


    // ADD (commutative) - SUB 
    c = 1 + a; 
    d = c - 1;
    b = d * 5;

    // TEST
    a = 0 - a;
    b = b - 0;
    c = c - c;
    
    return a;
}

int main() {
    std::printf("Result: %d\n", algebraic_identity_test(10, 0, 0, 0));
    return 0;
}