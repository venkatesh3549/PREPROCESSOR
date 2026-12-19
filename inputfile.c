#include <stdio.h>
#define PI 3.14
#define SQUARE(x) ((x) * (x))

// A sample program for testing the preprocessor
int main(void)
{
    /* Macro examples */
    float area = PI * SQUARE(5);
    printf("Area = %f\n", area);
    return 0;
}
