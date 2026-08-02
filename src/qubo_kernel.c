#include "qubo_kernel.h"
#include <math.h>
#include <stdlib.h>

/* Simple LCG for reentrant rand without rand_r dependency */
static unsigned int lcg_next(unsigned int *seed) {
    *seed = (*seed * 1103515245u + 12345u) & 0x7fffffffu;
    return *seed;
}

/* Computes local ΔE for flipping spin at idx. <25 LOC, depth 1 */
double compute_delta_e(const QuboProblem *p, int idx) {
    if (!p || idx < 0 || idx >= p->size) return 0.0;
    double local_sum = 0.0;
    int current = p->state[idx];
    int flipped = 1 - current;
    for (int j = 0; j < p->size; j++) {
        if (j == idx) continue;
        local_sum += p->q_matrix[idx * p->size + j] * p->state[j];
    }
    double diag = p->q_matrix[idx * p->size + idx];
    return (flipped - current) * (diag + local_sum);
}

/* Metropolis accept/reject flip. Single step. */
bool try_metropolis_flip(QuboProblem *p, int idx, double temp, double rand_val) {
    if (!p || temp <= 0.0 || idx < 0 || idx >= p->size) return false;
    double delta = compute_delta_e(p, idx);
    if (delta < 0.0 || rand_val < exp(-delta / temp)) {
        p->state[idx] = 1 - p->state[idx];
        return true;
    }
    return false;
}

/* Total Hamiltonian energy. Pure reduction. */
double compute_total_energy(const QuboProblem *p) {
    if (!p || p->size <= 0) return 0.0;
    double energy = 0.0;
    for (int i = 0; i < p->size; i++) {
        energy += p->q_matrix[i * p->size + i] * p->state[i];
        for (int j = i + 1; j < p->size; j++) {
            energy += p->q_matrix[i * p->size + j] * p->state[i] * p->state[j];
        }
    }
    return energy;
}

/* One full Metropolis sweep over all variables. */
int perform_single_sweep(QuboProblem *p, double temp, unsigned int *seed) {
    if (!p || !seed) return 0;
    int flips = 0;
    for (int i = 0; i < p->size; i++) {
        double r = (double)lcg_next(seed) / 0x7fffffff;
        if (try_metropolis_flip(p, i, temp, r)) flips++;
    }
    return flips;
}

/* Geometric cooling step. Isolated. */
void cool_temperature(double *temp, double cooling_rate) {
    if (!temp || cooling_rate <= 0.0 || cooling_rate >= 1.0) return;
    *temp *= cooling_rate;
}

/* Full annealing schedule. Orchestrates sweeps + cool. */
int run_annealing(QuboProblem *p, int max_sweeps, double start_temp,
                  double cooling_rate, unsigned int seed) {
    if (!p || max_sweeps <= 0) return -1;
    double temp = start_temp;
    unsigned int s = seed;
    int total_flips = 0;
    for (int k = 0; k < max_sweeps; k++) {
        total_flips += perform_single_sweep(p, temp, &s);
        cool_temperature(&temp, cooling_rate);
        if (temp < 1e-8) break;
    }
    return total_flips;
}

/* Random binary init, bounded. */
void init_qubo_random(QuboProblem *p, int size, unsigned int seed) {
    if (!p || size <= 0 || size > MAX_QUBO_SIZE) return;
    p->size = size;
    unsigned int s = seed;
    for (int i = 0; i < size; i++) {
        p->state[i] = (lcg_next(&s) % 2);
        for (int j = 0; j < size; j++) {
            p->q_matrix[i * size + j] = 0.0;
        }
    }
}

/* Hamiltonian penalty term injection for constraints. */
void apply_penalty_update(QuboProblem *p, int i, int j, double penalty) {
    if (!p || i < 0 || j < 0 || i >= p->size || j >= p->size) return;
    p->q_matrix[i * p->size + j] += penalty;
    if (i != j) p->q_matrix[j * p->size + i] += penalty;
}
