#include "lw_greedy.h"
#include "../includes/memory.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int	g_failed;

static void	check(int condition, const char *message)
{
	if (condition)
		printf("[PASS] %s\n", message);
	else
	{
		printf("[FAIL] %s\n", message);
		g_failed++;
	}
}

static int	contains(const t_lw_length_set *set, int value)
{
	int	i;

	for (i = 0; i < set->count; i++)
		if (set->values[i] == value)
			return (1);
	return (0);
}

static int	check_preferred_against_brute(void)
{
	static const double	alphas[] = {
		1.0000001, 1.1, 1.5, 1.9, 2.0, 2.0 + 1.0e-12,
		2.01, 2.1, 2.2, 2.5, 2.9, 3.0 - 1.0e-12, 3.0, 3.1, 4.0
	};
	int				alpha_index;
	int				lambda;
	int				k;
	int				best_k;
	long double		best;
	long double		score;
	t_lw_length_set	set;
	int				ok;

	ok = 1;
	for (alpha_index = 0;
		alpha_index < (int)(sizeof(alphas) / sizeof(alphas[0]));
		alpha_index++)
		for (lambda = 2; lambda <= 24; lambda++)
		{
			best = -1.0L;
			best_k = 2;
			for (k = 2; k <= lambda; k++)
			{
				score = lw_bound_score(alphas[alpha_index], k);
				if (score > best)
				{
					best = score;
					best_k = k;
				}
			}
			set = lw_preferred_lengths(alphas[alpha_index], lambda);
			if (set.count == 0 || !contains(&set, best_k))
				ok = 0;
			for (k = 2; k <= lambda; k++)
				if (fabsl(lw_bound_score(alphas[alpha_index], k) - best)
					<= 1.0e-15L * (best > 1.0L ? best : 1.0L)
					&& !contains(&set, k))
					ok = 0;
			if (set.count > 0)
				for (k = 0; k < set.count; k++)
					if (fabsl(lw_bound_score(alphas[alpha_index], set.values[k])
						- best) > 1.0e-15L * (best > 1.0L ? best : 1.0L))
						ok = 0;
			lw_length_set_free(&set);
		}
	return (ok);
}

static int	check_specific_preferred_lengths(void)
{
	t_lw_length_set	set;
	int				ok;

	ok = 1;
	set = lw_preferred_lengths(1.5, 8);
	ok = ok && set.count == 1 && set.values[0] == 8;
	lw_length_set_free(&set);
	set = lw_preferred_lengths(2.1, 20);
	ok = ok && set.count == 1 && set.values[0] == 11;
	lw_length_set_free(&set);
	set = lw_preferred_lengths(2.2, 20);
	ok = ok && set.count == 1 && set.values[0] == 6;
	lw_length_set_free(&set);
	set = lw_preferred_lengths(2.5, 20);
	ok = ok && set.count == 1 && set.values[0] == 3;
	lw_length_set_free(&set);
	set = lw_preferred_lengths(2.1, 5);
	ok = ok && set.count == 1 && set.values[0] == 5;
	lw_length_set_free(&set);
	set = lw_preferred_lengths(3.0, 20);
	ok = ok && set.count == 1 && set.values[0] == 2;
	lw_length_set_free(&set);
	return (ok);
}

static int	check_sorted_run(const int *permutation, int n, int lambda,
	double alpha, int model, const t_lw_search_config *config,
	int expected_fallbacks)
{
	t_lw_run	run;
	int		i;
	int		ok;

	if (lw_inversion_greedy(permutation, n, lambda, alpha, model, config,
		&run) < 0)
		return (0);
	ok = run.completed && lw_is_sorted(run.final_permutation, n)
		&& run.fallbacks == (unsigned long long)expected_fallbacks;
	for (i = 0; i < run.operation_count; i++)
	{
		if (run.operations[i].length < 2
			|| run.operations[i].length > lambda)
			ok = 0;
		if (run.operations[i].delta_inversions <= 0)
			ok = 0;
	}
	lw_run_free(&run);
	return (ok);
}

static int	check_greedy_behavior(void)
{
	static const int	fallback_case[] = {1, 0, 2};
	static const int	reversed[] = {4, 3, 2, 1, 0};
	t_lw_search_config	config;
	t_lw_run			run;
	int					i;
	int					ok;

	config = lw_search_config_upper_bound(LW_FALLBACK_ALL);
	ok = check_sorted_run(fallback_case, 3, 3, 1.5, LW_MODEL_REVERSAL,
		&config, 1);
	config = lw_search_config_upper_bound(LW_FALLBACK_NONE);
	if (lw_inversion_greedy(fallback_case, 3, 3, 1.5, LW_MODEL_REVERSAL,
		&config, &run) < 0)
		return (0);
	ok = ok && !run.completed && run.fallbacks == 0;
	lw_run_free(&run);
	config = lw_search_config_all();
	ok = ok && check_sorted_run(reversed, 5, 2, 4.0, LW_MODEL_BOTH,
		&config, 0);
	if (lw_inversion_greedy(reversed, 5, 4, 2.5, LW_MODEL_BOTH, &config,
		&run) < 0)
		return (0);
	for (i = 0; i < run.operation_count; i++)
		if (run.operations[i].type != LW_MODEL_REVERSAL
			&& run.operations[i].type != LW_MODEL_TRANSPOSITION)
			ok = 0;
	lw_run_free(&run);
	return (ok);
}

static int	check_all_models_terminate(void)
{
	static const int	cases[][6] = {
		{5, 0, 4, 1, 3, 2},
		{2, 5, 1, 4, 0, 3},
		{3, 2, 1, 0, 5, 4},
		{1, 4, 0, 5, 2, 3}
	};
	t_lw_search_config	config;
	int					case_index;
	int					model;

	config = lw_search_config_all();
	for (case_index = 0; case_index < 4; case_index++)
		for (model = LW_MODEL_REVERSAL; model <= LW_MODEL_BOTH; model++)
			if (!check_sorted_run(cases[case_index], 6, 3, 2.1, model,
				&config, 0))
				return (0);
	return (1);
}

int	main(void)
{
	check(check_preferred_against_brute(),
		"preferred lengths agree with brute-force discrete maxima");
	check(check_specific_preferred_lengths(),
		"transition and x* examples select expected lengths");
	check(check_greedy_behavior(),
		"baseline, restriction fallback, and termination are correct");
	check(check_all_models_terminate(),
		"reversal, transposition, and combined models terminate sorted");
	check(mem == 0, "tracked allocations are released after each run");
	if (g_failed != 0)
		printf("%d test group(s) failed\n", g_failed);
	else
		printf("all length-weighted tests passed\n");
	return (g_failed != 0);
}
