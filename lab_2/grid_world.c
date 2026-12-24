#include <stdio.h>

#define HAS_TRAPS 0
#define K 12	// World side length
#define REWARD -1
#define REWARD_TRAP -2*(K-1)
#define REWARD_TERMINAL 2*(K-1)

typedef struct {int x; int y;} Vector;
typedef enum {NORTH, SOUTH, EAST, WEST} Direction;

// NOTE: the y access is reversed in our case because of how we create the matrix
const Vector DIRECTIONS[4] = {
	[NORTH] = {0, -1},
    [EAST]  = {1, 0},
    [SOUTH] = {0, 1},
    [WEST]  = {-1, 0}
};

double* value_function; // V(s)
int* policy_pi;

// returns a random valid direction
int get_random_direction_form_state(int i, int j)
{
	int* valid_directions = malloc(4 * sizeof(int));
	int index = 0;
	if (i != 0){
		valid_directions[index] = SOUTH;
		index += 1;
	}
	if (i != K-1){
		valid_directions[index] = NORTH;
		index += 1;
	}
	if (j != 0){
		valid_directions[index] = WEST;
		index += 1;
	}
	if (j != K-1){
		valid_directions[index] = EAST;
		index += 1;
	}
	int random_direction = valid_directions[(int)(((double)rand() / (double)RAND_MAX) * index)]
	
	return random_direction;
}

int main()
{
	// INITIALIZATION
	value_function = malloc(K*K * sizeof(double));
	policy_pi = malloc(K*K * sizeof(int));
	for (int i=0; i<K; i++)
	{
		for (int j=0; j<K; j++)
		{
			value_function[i][j] = 0.0; // idk if i should randomize for now
			policy_pi[i][j] = get_random_direction_form_state(i,j);
		}
	}
	
	printf("Reward trap: %d\n", REWARD_TRAP);
	return 0;
}
