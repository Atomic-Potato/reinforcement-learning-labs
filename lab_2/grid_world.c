// compiling command:
// gcc grid_world.c -o grid-world
// compiling with debugging
// gcc grid_world.c -o grid-world -O0 -g -fsanitize=address,undefined

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>

#define ALGORITHM Q_LEARNING // check the algorithms enum below
#define HAS_TRAPS 1
#define K 12	// World side length
#define REWARD -1
#define REWARD_TRAP -2*(K-1)
#define REWARD_TERMINAL 2*(K-1)
#define ESTIMATION_ACCURACY .1 // basically theta in the algorithm
#define GAMMA .95 // (0,1] this may brake VALUE_ITERATION and SARSA if it is too low
#define ALPHA .5 // (0,1]
#define EPSILON .1 // [0,1] for epsilon greedy algorithms
#define EPISODES 150 // Used in Temporal Difference and Monte Carlo
#define MAX_STEPS 100 // Used in Monte Carlo

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))

typedef struct {int x; int y;} Vector;
typedef enum {NORTH, SOUTH, EAST, WEST} Direction; // Is also our actions
typedef enum {POLICY_ITERATION, VALUE_ITERATION, SARSA, Q_LEARNING, MC_FIRST_VISIT, MC_EVERY_VISIT} Algorithm;

const Vector DIRECTIONS[4] = {
	[NORTH] = {0, 1},
    [EAST]  = {1, 0},
    [SOUTH] = {0, -1},
    [WEST]  = {-1, 0}
};
const Vector TERMINAL_STATE = {K - 2, K - 2};
const Vector START_STATE = {0, 0};

double (*value_function)[K]; // V(s) value state function
double (*action_function)[K][4]; // Q(s,a) action state function
Direction (*policy_pi)[K];
double (*returns)[K][2]; // used in Monte Carlo; 0: count 1: sum

Vector vector_add(Vector v1, Vector v2)
{
	Vector v = {v1.x+v2.x, v1.y+v2.y};
	return v;
}
int vector_is_equal(Vector v1, Vector v2)
{
	if (v1.x != v2.x) return 0;
	if (v1.y != v2.y) return 0; 
	return 1;
}
int is_state_trap(Vector state)
{
	return 
		(0 <= state.x && state.x <= 7 && state.y == 3) 
		|| (4 <= state.x && state.x <= 11 && state.y == 7);
}

void print_value_matrix()
{
	printf("Value function:\n");
	for (int i=K-1; i>=0; i--)
	{
		for (int j=0; j<K; j++)
		{
			printf("%6.1f", value_function[i][j]);
		}
		printf("\n");
	}
}

char get_direction_symbol(Direction direction)
{
	if (direction == NORTH) return '^';
	if (direction == SOUTH) return 'v';
	if (direction == EAST) return '>';
	if (direction == WEST) return '<';
	return '?';
}

void print_policy_matrix()
{
	printf("Policy matrix:\n");
	for (int i=K-1; i>=0; i--)
	{
		for (int j=0; j<K; j++)
		{
			Vector state = {j, i};
			if (vector_is_equal(state, TERMINAL_STATE)){
				printf(" T "); 
				continue;
			}
			if (vector_is_equal(state, START_STATE)){
				printf("S%c ", get_direction_symbol(policy_pi[i][j]));
				continue;
			}
			if (is_state_trap(state)){
				printf("xxx"); 
				continue;
			}
			printf(" %c ", get_direction_symbol(policy_pi[i][j]));
		}
		printf("\n");
	}
}

void clear_console(void)
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// START SECTION: Getters and setters
void set_value(Vector state, double value)
{
	value_function[state.y][state.x] = value;
}
double get_value(Vector state)
{
	return value_function[state.y][state.x];
}

void set_action(Vector state, Direction action, double value)
{
	action_function[state.y][state.x][action] = value;
}
double get_action(Vector state, Direction action)
{
	return action_function[state.y][state.x][action];
}

void set_policy(Vector state, Direction action)
{
	policy_pi[state.y][state.x] = action;
}
Direction get_policy(Vector state)
{
	return policy_pi[state.y][state.x];
}
// END SECTION

void append_return(Vector state, double value)
{
	returns[state.y][state.x][0] += 1.0;
	returns[state.y][state.x][1] += value;
}
double get_state_avg_returns(Vector state)
{
	double count = returns[state.y][state.x][0];
	double sum = returns[state.y][state.x][1];
	return sum/count;
}

Vector get_next_state_from_policy(Vector state)
{
	Vector direction = DIRECTIONS[get_policy(state)];
	return vector_add(state, direction);
}

int get_state_reward(Vector state)
{
	if (is_state_trap(state))
		return REWARD_TRAP;
	if (vector_is_equal(state, TERMINAL_STATE)) 
		return REWARD_TERMINAL;
	return REWARD;
}

Direction* get_valid_directions_from_state(Vector state, int* count)
{
	Direction* valid_directions = malloc(4 * sizeof(int));
	*count = 0;
	if (state.y != 0){
		valid_directions[*count] = SOUTH;
		*count += 1;
	}
	if (state.y != K-1){
		valid_directions[*count] = NORTH;
		*count += 1;
	}
	if (state.x != 0){
		valid_directions[*count] = WEST;
		*count += 1;
	}
	if (state.x != K-1){
		valid_directions[*count] = EAST;
		*count += 1;
	}
	valid_directions = realloc(valid_directions, *count * sizeof(int));
	return valid_directions;
}

// returns a random valid direction
Direction get_random_direction_form_state(Vector state)
{
	int directions_count = 0;
	Direction* valid_directions = get_valid_directions_from_state(state, &directions_count);
	int random_direction = valid_directions[(int)(((double)rand() / (double)RAND_MAX) * directions_count)];
	free(valid_directions);
	return random_direction;
}

int is_direction_valid(Vector state, Direction direction)
{
	int count = 0;
	Direction* valids = get_valid_directions_from_state(state, &count);
	for (int i=0; i< count; i++)
	{
		if (valids[i] == direction)
		{
			free(valids); return 1;
		}
	}
	free(valids); return 0;
}

// Returns the direction/action from this state with the best value
Direction argmax(Vector state)
{
	int directions_count = 0;
	Direction* valid_directions = get_valid_directions_from_state(state, &directions_count);
	if (directions_count == 0)
	{
		fprintf(stderr, "ERROR_argmax: state(%d,%d) has no valid directions!", state.x, state.y);
		exit(EXIT_FAILURE);
	}

	double max_value = ALGORITHM == SARSA || ALGORITHM == Q_LEARNING? 
		get_action(state, valid_directions[0]) : -INFINITY;
	Direction max_direction = valid_directions[0];
	for(int i=0; i<directions_count; i++)
	{
		Vector direction_state = vector_add(state, DIRECTIONS[valid_directions[i]]);
		double direction_value; 
		if (ALGORITHM == SARSA || ALGORITHM == Q_LEARNING)
			direction_value = get_action(state, valid_directions[i]);
		else
			direction_value = get_state_reward(direction_state) + GAMMA * get_value(direction_state);
		if (direction_value > max_value)
		{
			max_value = direction_value;
			max_direction = valid_directions[i];
		}
	}
	free(valid_directions);
	return max_direction;
}

Direction epsilon_greedy_action(Vector state)
{
	float p = ((float)rand()/(float)RAND_MAX);
	if (p < EPSILON)
		return get_random_direction_form_state(state);
	return argmax(state);
}

// Returns the max value from all directions
double max_value(Vector state)
{
	int directions_count = 0;
	Direction* valid_directions = get_valid_directions_from_state(state, &directions_count);
	if (directions_count == 0)
	{
		fprintf(stderr, "ERROR_max: state(%d,%d) has no valid directions!", state.x, state.y);
		exit(EXIT_FAILURE);
	}

	double max_value = ALGORITHM == Q_LEARNING ? get_action(state, valid_directions[0]) : -INFINITY;
	for(int i=0; i<directions_count; i++)
	{
		Vector direction_state = vector_add(state, DIRECTIONS[valid_directions[i]]);
		double direction_value;
		if (ALGORITHM == Q_LEARNING)
			direction_value = get_action(state, valid_directions[i]);
		else
			direction_value = get_state_reward(direction_state) + GAMMA * get_value(direction_state);
		
		if (direction_value > max_value)
			max_value = direction_value;
	}
	free(valid_directions);
	return max_value;
}

void evaluate_temporal_difference()
{
	int episode = 1;
	while(episode <= EPISODES)
	{
		Vector state = START_STATE;
		Direction action;
		if (ALGORITHM == SARSA)
			action = epsilon_greedy_action(state);
		int step = 1;
		while(!vector_is_equal(state, TERMINAL_STATE))
		{
			clear_console();
			printf("\n --- EPISODE %d STEP %d ---\n", episode, step);

			if (ALGORITHM == Q_LEARNING)
				action = epsilon_greedy_action(state);
			
			Vector next_state = vector_add(state, DIRECTIONS[action]);
			int reward = get_state_reward(next_state);

			Direction next_action = epsilon_greedy_action(next_state);
			double action_value = get_action(state, action);
			double new_action_value = action_value;
			if (ALGORITHM == SARSA)
			{
				double next_action_value = get_action(next_state, next_action); 
				new_action_value = action_value + ALPHA*(reward + GAMMA*next_action_value - action_value);
			}
			else if (ALGORITHM == Q_LEARNING)
			{
				new_action_value = action_value + ALPHA*(reward + GAMMA*max_value(next_state) - action_value);
			}
			set_action(state, action, new_action_value);
			
			set_policy(state, argmax(state));
			print_policy_matrix();
			
			state = next_state;
			if (ALGORITHM == SARSA)
				action = next_action;
			step++;
		}
		episode++;
	}
}

// TODO: idk man i give up, idc anymore..
void evaluate_monte_carlo()
{
	int episode = 1;
	while(episode <= EPISODES)
	{
		// Generating episode
		Vector state = START_STATE;
		Direction action = get_policy(state);
		int capacity = K*K;
		Vector* episode_states = malloc(capacity * sizeof(Vector));
		double* episode_rewards = malloc(capacity * sizeof(double));
		int step = 0;
		while(!vector_is_equal(state, TERMINAL_STATE)) // NOTE: fuking stoopid, im counting this would loop at least once
		{
			clear_console();
			printf("\n --- EPISODE %d STEP %d ---\n", episode, step);
			print_value_matrix();
			print_policy_matrix();
			
			episode_states[step] = state;
			Vector next_state = get_next_state_from_policy(state);
			episode_rewards[step] = get_state_reward(next_state);
			state = next_state;
			step++;

			if (step >= capacity)
			{
				capacity *= 2;
				episode_states = realloc(episode_states, (size_t)capacity * sizeof(Vector));
				episode_rewards = realloc(episode_rewards, (size_t)capacity * sizeof(double));
			}

			if (step >= MAX_STEPS) break;
		}
		step--;

		double return_G = 0.0;
		while (step>=0)
		{
			
			
			return_G = GAMMA*return_G + episode_rewards[step];
			
			int is_current_step_state_in_past_episode = 0; // its 12am and im tiered
			int aux_step = step-1;
			while(aux_step >= 0){
				if (vector_is_equal(episode_states[step], episode_states[aux_step]))
				{
					is_current_step_state_in_past_episode = 1;
					break;
				}
				aux_step--;
			}

			if (!is_current_step_state_in_past_episode)
			{
				append_return(episode_states[step], return_G);
				set_value(episode_states[step], get_state_avg_returns(episode_states[step]));
				// set_policy(episode_states[step], argmax(episode_states[step]));
			}
			step--;
		}

		free(episode_states);
		free(episode_rewards);
		episode++;
	}
}

void initialize()
{
	value_function = malloc(sizeof(*value_function) * K);
	action_function = malloc(sizeof(*action_function) * K);
	policy_pi = malloc(sizeof(*policy_pi) * K);
	returns = malloc(sizeof(*returns) * K);
	
	for (int i=0; i<K; i++)
	{
		for (int j=0; j<K; j++)
		{
			Vector state = {j, i};
			set_value(state, 0.0); // idk if i should randomize for now
			set_policy(state, get_random_direction_form_state(state));
			
			for(int k=0; k<4; k++)
			{
				if (vector_is_equal(TERMINAL_STATE, state))
					set_action(state, k, 0.0);
				else // you should randomize, but this works just as well
					set_action(state, k, 0.0);
			}
			for(int k=0; k<2; k++)
				returns[i][j][k] = 0.0;
		}
	}
}

void evaluate()
{
	double delta_error = 0.0;
	do{
		delta_error = 0.0;
		for (int i=0; i<K; i++)
		{
			for (int j=0; j<K; j++)
			{
				Vector state = {j, i};
				if (vector_is_equal(state, TERMINAL_STATE))
					continue;

				double old_state_value = get_value(state);
				if (ALGORITHM == POLICY_ITERATION)
				{
					Vector next_state = get_next_state_from_policy(state);
					int reward = get_state_reward(next_state);
					set_value(state, reward + GAMMA * get_value(next_state));
				}
				else if (ALGORITHM == VALUE_ITERATION){
					set_value(state, max_value(state));
				}
				
				delta_error = MAX(delta_error, fabs(old_state_value - get_value(state)));
			}
		}
	}while(delta_error >= ESTIMATION_ACCURACY);
	printf("Evaluated with accuracy: %f\n", delta_error);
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
			Direction old_action = get_policy(state);
			set_policy(state, argmax(state));
			if (old_action != get_policy(state))
				is_policy_stable = 0;
		}
	}
	return is_policy_stable;
}

int main()
{
	printf("--- INITIALZING ---\n");
	initialize();
	if (ALGORITHM == POLICY_ITERATION)
	{
		print_value_matrix();
		print_policy_matrix();
		
		int episode = 1;
		int is_optimal = 0;
		while (!is_optimal)
		{
			clear_console();
			printf("\n --- EPISODE %d ---\n", episode);
			
			evaluate(); print_value_matrix();
			is_optimal = improve(); print_policy_matrix();
			episode++;
		}
	}
	else if(ALGORITHM == VALUE_ITERATION) // you should notice that is much faster, like gawd dayum
	{
		print_value_matrix();
		print_policy_matrix();
		
		evaluate();
		improve();
		
		clear_console();
		print_value_matrix();
		print_policy_matrix();
	}
	else if (ALGORITHM == SARSA || ALGORITHM == Q_LEARNING)
	{
		evaluate_temporal_difference();
	}
	else if (ALGORITHM == MC_FIRST_VISIT || ALGORITHM == MC_EVERY_VISIT)
	{
		printf("I didnt implement Monte Carlo. I was doing them but i rage quit..");
		return 1;
		evaluate_monte_carlo();
	}
	else
	{
		printf("\nGiven policy not found! Terminating..\n");
		return 1;
	}
	
	printf("\n--- OPTIMAL POLICY FOUND ---\n");
	return 0;
}
