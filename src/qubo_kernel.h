#ifndef QUBO_KERNEL_H
#define QUBO_KERNEL_H

#include <stdbool.h>

#define MAX_QUBO_SIZE 256

typedef struct {
    double q_matrix[MAX_QUBO_SIZE * MAX_QUBO_SIZE];
    int state[MAX_QUBO_SIZE];
    int size;
} QuboProblem;

/* Single-responsibility pure functions under 25 LOC, depth <= 2 */

double compute_delta_e(const QuboProblem *p, int idx);
bool try_metropolis_flip(QuboProblem *p, int idx, double temp, double rand_val);
double compute_total_energy(const QuboProblem *p);
int perform_single_sweep(QuboProblem *p, double temp, unsigned int *seed);
void cool_temperature(double *temp, double cooling_rate);
int run_annealing(QuboProblem *p, int max_sweeps, double start_temp, double cooling_rate, unsigned int seed);
void init_qubo_random(QuboProblem *p, int size, unsigned int seed);
void apply_penalty_update(QuboProblem *p, int i, int j, double penalty);

#endif
