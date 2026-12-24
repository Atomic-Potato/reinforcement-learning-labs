#include <stdio.h>
#include <stdlib.h>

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
typedef enum {NORTH, SOUTH, EAST, WEST} Direction; // Is also our actions

// NOTE: the y access is reversed in our case because of how we create the matrix
const Vector DIRECTIONS[4] = {
	[NORTH] = {0, -1},
    [EAST]  = {1, 0},
    [SOUTH] = {0, 1},
    [WEST]  = {-1, 0}
};

double (*value_function)[K]; // V(s)
Direction (*policy_pi)[K];

Vector vector_add(Vector v1, Vector v2)
{
	Vector v = {v1.x+v2.x, v1.y+v2.y};
	return v;
}

Vector get_next_state_from_policy(Vector state)
{
	Vector direction = DIRECTIONS[policy_pi[state.y][state.x]];
	return vector_add(state, direction);
}

int get_state_reward(Vector state)
{
	if (state.x == K-1 && state.y == K-1) 
		return REWARD_TERMINAL;
	return REWARD;
}

Direction* get_valid_directions_from_state(Vector state)
{
	Direction* valid_directions = malloc(4 * sizeof(int));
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
	valid_directions = realloc(valid_directions, index * sizeof(int));
	return valid_directions;
}

// returns a random valid direction
Direction get_random_direction_form_state(Vector state)
{
	Direction* valid_directions = get_valid_directions_from_state(state);
	int directions_count = sizeof(valid_directions) / sizeof(int);
	int random_direction = valid_directions[(int)(((double)rand() / (double)RAND_MAX) * directions_count)];
	free(valid_directions);
	return random_direction;
}

// Returns the direction/action from this state with the best value 
Direction argmax(Vector state)
{
	Direction* valid_directions = get_valid_directions_from_state(state);
	int directions_count = sizeof(valid_directions) / sizeof(int);
	if (directions_count == 0)
	{
		fprintf(stderr, "ERROR_argmax: state(%d,%d) has no valid directions!", state.x, state.y);
		exit(EXIT_FAILURE);
	}
	
	double max_value = 0.0;
	Direction max_direction = valid_directions[0];
	for(int i=0; i<directions_count; i++)
	{
		Vector direction_state = vector_add(state, DIRECTIONS[valid_directions[i]]);
		double direction_value = value_function[direction_state.y][direction_state.x];
		if (direction_value > max_value)
		{
			max_value = direction_value;
			max_direction = valid_directions[i];
		}
	}
	return max_direction;
}

void initialize()
{
	value_function = malloc(K*K * sizeof(double));
	policy_pi = malloc(K*K * sizeof(Direction));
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

// Returns 1 if optimal, 0 otherwise
int improve()
{
	int is_policy_stable = 1;
	for (int i=0; i<K; i++)
	{
		for (int j=0; j<K; j++)
		{
			Vector state = {j, i};
			Direction old_action = policy_pi[state.y][state.x];
			policy_pi[state.y][state.x] = argmax(state);
			if (old_action != policy_pi[state.y][state.x])
				is_policy_stable = 0;
		}
	}
	return is_policy_stable;
}

int main()
{
	int is_optimal = 0;
	initialize();
	while (!is_optimal)
	{
		evaluate();
		is_optimal = improve();
	}
	printf("\n--- OPTIMAL POLICY FOUND ---\n");
	return 0;
}
