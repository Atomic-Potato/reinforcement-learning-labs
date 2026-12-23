// COMPILING COMMAND:
// gcc main.c -o main -lm

// TP1: OPTIMAL TRAFFIC ADMISSION CONTROL USING STOCHASTIC APPROXIMATIONS
#define TASK 4  // 2: Decreasing step size
				// 3: Static step size
				// 4: Decreasing step size and Polyak averaging

/*
N : number of job classes 4 
r: job reward r = (100, 50, 10, 1) 
λ: packet arrival rate 100000 pkts/s 
c × λ: channel capacity c = 1/2 
p: distribution p = (1/3, 1/12, 1/4, 1/3) 
*/

// TODO: do the poisson distribution for the incoming packets

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <time.h>

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))

#define MAX_EPISODES 30000
#define N 4 // number of job classes
#define LAMBDA 100000 // packets per second
#define c .5 // channel capacity factor
#define EPSILON .1 // >= 0 | is also epsilon_0 for decreasing step size
#define GAMMA .55 // between (.5, 1]
#define T .1 // window size in seconds

int32_t r[N] = {100, 50, 10, 1}; // job rewards
float p[N] = {1.0/3.0, 1.0/12.0, 1.0/4.0, 1.0/3.0}; // classes probablities
													// NOTE: These probablities are invisible to the optimisation algo

// SECTION START: Robbins-Monro algorithm
double get_decreasing_step_size(uint64_t episode) // TASK 2 btw
{
	return EPSILON / pow(episode, GAMMA);
}

double get_step_size(uint64_t episode) // Task 3 btw
{
	if (TASK == 2 || TASK == 4) return get_decreasing_step_size(episode);
	else return EPSILON;
}

double get_utilization_Z(double admitted, double rejected)
{
	return admitted / (admitted + rejected);
}

double get_next_alpha(double current_alpha, double step_size, double utilization_Z)
{
	// robbins-monro thingy
	double x = current_alpha + step_size * (c - utilization_Z);
	return MIN(N, MAX(0, x));
}

// basically mu_j(alpha)
double apply_policy(int packet_class, double alpha)
{
	if ((double)packet_class <= alpha)
		return 1;
	else if (packet_class <= ((int)alpha + 1))
		return alpha - (int)alpha;
	else
		return 0;
}
// SECTION END

// SECTION START: Packets generation
static double sample_standard_normal(void) 
{
    double u1 = ((double)rand() + 1.0) / ((double)RAND_MAX + 2.0);
    double u2 = (double)rand() / ((double)RAND_MAX + 1.0);
    return sqrt(-2.0 * log(u1)) * cos(2.0 * M_PI * u2);
}

uint64_t generate_packets_count(void) 
{
	// I really dont get why we needed poisson distribution
	// we could have just chose a random value in a range but eh whatever
    double mu = (double)LAMBDA * T;
    double z = sample_standard_normal();
    double k = round(mu + sqrt(mu) * z);
    return (k > 0.0) ? (uint64_t)k : 0;
}

// returns in range [1, N]
uint32_t get_packet_class(double probablity)
{
	double cummulative_probablity = 0.0;
	for(uint64_t i=0; i<N; i++)
	{
		cummulative_probablity += p[i];
		if (probablity <= cummulative_probablity)
			return i+1;
	}
	return N;
}
// SECTION END

int main()
{
	// C CODE INITIALIZATION
	srand(time(NULL)); // seeding our rand function
	FILE *csv = fopen("ode_data.csv", "w");
	if (!csv) {
		perror("fopen");
		return 1;
	}
	fprintf(csv, "episode,time_t,alpha,polyak_alpha,utilization_Z\n");

	// ALGORITHM INITIALIZATION
	uint64_t episode = 1;
	double alpha = ((double)rand() / (double)RAND_MAX) * N;
	printf("Alpha initialized to: %f | ~2.33 (optimal)\n", alpha);

	double alphas_sum = alpha;
	double time_t = 0.0;
	while(1)
	{
		printf("\n\n ---- EPISODE %ld ----\n", episode);
		uint64_t packets = generate_packets_count();
		printf("Packets: %ld\n", packets);

		double admitted = 0.0;
		double rejected = 0.0;
		for (int i=0; i < packets; i++)
		{
			double packet_probability = rand() / (RAND_MAX + 1.0);
			double packet_class = get_packet_class(packet_probability);
			double policy_result = apply_policy(packet_class, alpha);
			admitted += policy_result;
			rejected += 1.0 - policy_result;
		} 

		double utilization_Z = get_utilization_Z(admitted, rejected);
		double step_size = get_step_size(episode);
		alpha = get_next_alpha(alpha, step_size, utilization_Z);
		printf("Alpha updated to: %f | ~2.33 (optimal)\n", alpha);
		double polyak_alpha = alphas_sum / episode;
		if (TASK == 4) printf("Polyak averaged alpha: %f\n", polyak_alpha);
		printf("Continuous ODE (time_t, alpha_t) = (%f, %f)\n", time_t, alpha);

		fprintf(csv, "%llu,%.6f,%.6f,%.6f,%.6f\n",
            (unsigned long long)episode, time_t, alpha, polyak_alpha, utilization_Z);

		time_t += step_size;
		alphas_sum += alpha;
		episode++;

		if (episode > MAX_EPISODES){
			printf("\n --- TRAINING FINISHED --- \n");
			break;
		}
	}
	fclose(csv);
	return 0;
}

/*
Note to self on Task 4:

From observing in my output, the real alpha converges much faster to the optimal.
Meanwhile the average converges much slower to the optimal.
The important distinction however can be seen if we plot the values, the real alpha
would be much more chaotic, while the averaged one is much smoother.

It also has come to my attention that you do not feed that averaged alpha back to the policy, so not:
double policy_result = apply_policy(packet_class, alphas_sum / episode);
instead we just log it. Otherwise we would have an overshooting behavior, where both the real and everaged
alphas overshoot the optimal and get pulled back to it and so on.
*/

