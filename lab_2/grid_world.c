#include <stdio.h>

#define HAS_TRAPS 0
#define K 12	// World side length
#define REWARD -1
#define REWARD_TRAP -2*(K-1)
#define REWARD_TERMINAL 2*(K-1)

typedef struct {int x; int y;} Vector;

const Vector NORTH = {0, 1};
const Vector SOUTH = {0, -1};
const Vector EAST = {1, 0};
const Vector WEST = {-1, 0};

int main()
{
	printf("Reward trap: %d\n", REWARD_TRAP);
	return 0;
}
