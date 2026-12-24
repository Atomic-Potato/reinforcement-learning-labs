#include <stdio.h>

#define HAS_TRAPS 0
#define K 12	// World side length
#define REWARD -1
#define REWARD_TRAP -2*(K-1)
#define REWARD_TERMINAL 2*(K-1)
#define ESTIMATION_ACCURACY 1 // basically theta in the algorithm
#define GAMMA .75

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))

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

Vector get_next_state_from_policy(Vector state)
{

}

int get_state_reward(Vector state)
{
	if (state.x == K-1 && state.y == K-1) 
		return REWARD_TERMINAL;
	return REWARD;
}

// returns a random valid direction
int get_random_direction_form_state(Vector state)
{
	int* valid_directions = malloc(4 * sizeof(int));
	int index = 0;
	if (state.y != 0){
		valid_directions[index] = SOUTH;
		index += 1;
	}
	if (state.y != K-1){
		valid_directions[index] = NORTH;
		index += 1;
	}
	if (state.x != 0){
		valid_directions[index] = WEST;
		index += 1;
	}
	if (state.x != K-1){
		valid_directions[index] = EAST;
		index += 1;
	}
	int random_direction = valid_directions[(int)(((double)rand() / (double)RAND_MAX) * index)]
	
	return random_direction;
}

void initialize()
{
	value_function = malloc(K*K * sizeof(double));
	policy_pi = malloc(K*K * sizeof(int));
	for (int i=0; i<K; i++)
	{
		for (int j=0; j<K; j++)
		{
			Vector state = {j, i};
			value_function[i][j] = 0.0; // idk if i should randomize for now
			policy_pi[i][j] = get_random_direction_form_state(state);
		}
	}
}

void evaluate()
{
	double delta_error = 0.0;
	while(delta_error < ESTIMATION_ACCURACY)
	{
		delta_error = 0.0;
		for (int i=0; i<K; i++)
		{
			for (int j=0; j<K; j++)
			{
				Vector state = {j, i};
				double state_value = value_function[state.y][state.x];
				int reward = get_state_reward(state);
				Vector next_state = get_next_state_from_policy(state);
				double next_state_value = value_function[next_state.y][next_state.x];

				value_function[state.y][state.x] = reward + GAMMA * next_state_value;
				delta_error = MAX(delta_error, state_value - value_function[state.x][state.y]);
			}
		}
	}
}

int main()
{
	initialize();
	evaluate();
	
	printf("Reward trap: %d\n", REWARD_TRAP);
	return 0;
}
