/*
N : number of job classes 4 
r: job reward r = (100, 50, 10, 1) 
λ: packet arrival rate 105pkts/s 
c × λ: channel capacity c = 1/2 
p: distribution p = (1/3, 1/12, 1/4, 1/3) 
*/

#include <stdio.h>
#include <stdint.h>

#define N 4 // number of job classes
#define LAMBDA 105 // packets per second
#define c .5 // channel capacity factor

// job rewards
int32_t r[N] = {100, 50, 10, 1}; 
// classes probablities
float p[N] = {1/3, 1/12, 1/4, 1/3};

int main(int argc, char **argv[])
{
	printf("Hello world");
	return 0;
}


