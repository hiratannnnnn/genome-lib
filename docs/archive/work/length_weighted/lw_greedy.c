#define _POSIX_C_SOURCE 200809L
#include "lw_greedy.h"
#include "../includes/memory.h"
#include <math.h>
#include <string.h>
#include <time.h>

static int	lw_min_int(int left, int right)
{
	return (left < right ? left : right);
}

static int	lw_max_int(int left, int right)
{
	return (left > right ? left : right);
}

static int	lw_clamp_real_length(long double length, int max_length)
{
	if (length <= 2.0L)
		return (2);
	if (length >= (long double)max_length)
		return (max_length);
	return ((int)length);
}

long double	lw_bound_score(double alpha, int length)
{
	if (length < 2 || !(alpha > 0.0) || !isfinite(alpha))
		return (0.0L);
	return ((long double)(length - 1)
		/ (2.0L * powl((long double)length, (long double)alpha - 1.0L)));
}

static int	lw_add_unique(int *values, int *count, int capacity, int value)
{
	int	i;

	if (value < 2)
		return (0);
	for (i = 0; i < *count; i++)
		if (values[i] == value)
			return (0);
	if (*count >= capacity)
		return (-1);
	values[*count] = value;
	(*count)++;
	return (0);
}

/*
 * g_alpha is unimodal on the positive real line.  Thus floor/ceil of its
 * stationary point, after clamping, are sufficient in the middle regime.
 * We evaluate those integer candidates and return every tied maximizer among
 * them.  The endpoint regimes have a monotone optimum.
 */
t_lw_length_set	lw_preferred_lengths(double alpha, int lambda)
{
	t_lw_length_set	set;
	int				max_length;
	int				candidates[2];
	int				candidate_count;
	int				value;
	int				i;
	long double		best;
	long double		score;
	long double		tolerance;

	set.values = NULL;
	set.count = 0;
	set.capacity = 0;
	max_length = lambda;
	if (max_length < 2 || !(alpha > 0.0) || !isfinite(alpha))
		return (set);
	candidate_count = 0;
	if (alpha <= 2.0)
		candidates[candidate_count++] = max_length;
	else if (alpha >= 3.0)
		candidates[candidate_count++] = 2;
	else
	{
		long double	x;

		x = ((long double)alpha - 1.0L) / ((long double)alpha - 2.0L);
		value = lw_clamp_real_length(floorl(x), max_length);
		candidates[candidate_count++] = value;
		value = lw_clamp_real_length(ceill(x), max_length);
		if (value != candidates[0])
			candidates[candidate_count++] = value;
	}
	best = -1.0L;
	for (i = 0; i < candidate_count; i++)
	{
		score = lw_bound_score(alpha, candidates[i]);
		if (score > best)
			best = score;
	}
	set.values = xmalloc(sizeof(int) * (size_t)candidate_count);
	if (!set.values)
		return (set);
	set.capacity = candidate_count;
	tolerance = 1.0e-18L * lw_max_int(1, (int)fabsl(best));
	if (tolerance < 1.0e-18L)
		tolerance = 1.0e-18L;
	for (i = 0; i < candidate_count; i++)
	{
		score = lw_bound_score(alpha, candidates[i]);
		if (fabsl(score - best) <= tolerance)
			lw_add_unique(set.values, &set.count, candidate_count,
				candidates[i]);
	}
	return (set);
}

void	lw_length_set_free(t_lw_length_set *set)
{
	if (!set)
		return ;
	if (set->values)
		xfree(set->values, sizeof(int) * (size_t)set->capacity);
	set->values = NULL;
	set->count = 0;
	set->capacity = 0;
}

t_lw_search_config	lw_search_config_all(void)
{
	t_lw_search_config	config;

	config.policy = LW_LENGTH_ALL;
	config.radius = 0;
	config.custom_lengths = NULL;
	config.custom_count = 0;
	config.fallback = LW_FALLBACK_ALL;
	return (config);
}

t_lw_search_config	lw_search_config_upper_bound(t_lw_fallback_policy fallback)
{
	t_lw_search_config	config;

	config = lw_search_config_all();
	config.policy = LW_LENGTH_UPPER_BOUND_ONLY;
	config.fallback = fallback;
	return (config);
}

t_lw_search_config	lw_search_config_neighborhood(int radius,
		t_lw_fallback_policy fallback)
{
	t_lw_search_config	config;

	config = lw_search_config_all();
	config.policy = LW_LENGTH_UPPER_BOUND_NEIGHBORHOOD;
	config.radius = radius < 0 ? 0 : radius;
	config.fallback = fallback;
	return (config);
}

t_lw_search_config	lw_search_config_custom(const int *lengths, int count,
		t_lw_fallback_policy fallback)
{
	t_lw_search_config	config;

	config = lw_search_config_all();
	config.policy = LW_LENGTH_CUSTOM;
	config.custom_lengths = lengths;
	config.custom_count = count < 0 ? 0 : count;
	config.fallback = fallback;
	return (config);
}

int	lw_count_inversions(const int *permutation, int n)
{
	int	count;
	int	i;
	int	j;

	count = 0;
	for (i = 0; i < n; i++)
		for (j = i + 1; j < n; j++)
			if (permutation[i] > permutation[j])
				count++;
	return (count);
}

int	lw_is_sorted(const int *permutation, int n)
{
	int	i;

	for (i = 0; i < n; i++)
		if (permutation[i] != i)
			return (0);
	return (1);
}

static void	lw_apply_reversal(int *permutation, int left, int right)
{
	int	tmp;

	while (left < right)
	{
		tmp = permutation[left];
		permutation[left++] = permutation[right];
		permutation[right--] = tmp;
	}
}

static void	lw_apply_transposition(int *permutation, int left, int middle,
	int right)
{
	int	first_length;
	int	second_length;
	int	*buffer;

	first_length = middle - left;
	second_length = right - middle;
	buffer = xmalloc(sizeof(int) * (size_t)(right - left));
	if (!buffer)
		return ;
	memcpy(buffer, permutation + middle, sizeof(int) * (size_t)second_length);
	memcpy(buffer + second_length, permutation + left,
		sizeof(int) * (size_t)first_length);
	memcpy(permutation + left, buffer,
		sizeof(int) * (size_t)(first_length + second_length));
	xfree(buffer, sizeof(int) * (size_t)(right - left));
}

void	lw_apply_operation(int *permutation, int n,
	const t_lw_operation *operation)
{
	if (!permutation || !operation || operation->i < 0
		|| operation->i >= n || operation->j <= operation->i)
		return ;
	if (operation->type == LW_MODEL_REVERSAL)
	{
		if (operation->j < n)
			lw_apply_reversal(permutation, operation->i, operation->j);
	}
	else if (operation->type == LW_MODEL_TRANSPOSITION
		&& operation->k > operation->j && operation->k <= n)
		lw_apply_transposition(permutation, operation->i, operation->j,
			operation->k);
}

int	lw_operation_length(const t_lw_operation *operation)
{
	if (!operation)
		return (0);
	if (operation->type == LW_MODEL_REVERSAL)
		return (operation->j - operation->i + 1);
	if (operation->type == LW_MODEL_TRANSPOSITION)
		return (operation->k - operation->i);
	return (0);
}

int	lw_operation_same(const t_lw_operation *left,
	const t_lw_operation *right)
{
	if (!left || !right)
		return (0);
	return (left->type == right->type && left->i == right->i
		&& left->j == right->j && left->k == right->k);
}

static int	lw_reversal_delta(const int *permutation, int left, int right)
{
	int	inside;
	int	maximum;
	int	a;
	int	b;

	inside = 0;
	for (a = left; a < right; a++)
		for (b = a + 1; b <= right; b++)
			if (permutation[a] > permutation[b])
				inside++;
	maximum = (right - left + 1) * (right - left) / 2;
	return (2 * inside - maximum);
}

static int	lw_transposition_delta(const int *permutation, int left,
	int middle, int right)
{
	int	removed;
	int	added;
	int	a;
	int	b;

	removed = 0;
	added = 0;
	for (a = left; a < middle; a++)
		for (b = middle; b < right; b++)
		{
			if (permutation[a] > permutation[b])
				removed++;
			if (permutation[b] > permutation[a])
				added++;
		}
	return (removed - added);
}

static int	lw_length_allowed(const int *lengths, int length_count,
	int length)
{
	int	i;

	for (i = 0; i < length_count; i++)
		if (lengths[i] == length)
			return (1);
	return (0);
}

static int	lw_build_lengths(const t_lw_search_config *config, double alpha,
	int n, int lambda, int **out_lengths, int *out_count)
{
	t_lw_length_set	preferred;
	int				max_length;
	int				capacity;
	int				*lengths;
	int				count;
	int				i;
	int				length;

	*out_lengths = NULL;
	*out_count = 0;
	max_length = lw_min_int(n, lambda);
	if (max_length < 2)
		return (0);
	if (!config || config->policy == LW_LENGTH_ALL)
	{
		lengths = xmalloc(sizeof(int) * (size_t)(max_length - 1));
		if (!lengths)
			return (-1);
		for (i = 0; i < max_length - 1; i++)
			lengths[i] = i + 2;
		*out_lengths = lengths;
		*out_count = max_length - 1;
		return (0);
	}
	capacity = max_length - 1;
	lengths = xmalloc(sizeof(int) * (size_t)capacity);
	if (!lengths)
		return (-1);
	count = 0;
	if (config->policy == LW_LENGTH_UPPER_BOUND_ONLY
		|| config->policy == LW_LENGTH_UPPER_BOUND_NEIGHBORHOOD)
	{
		preferred = lw_preferred_lengths(alpha, max_length);
		for (i = 0; i < preferred.count; i++)
		{
			if (config->policy == LW_LENGTH_UPPER_BOUND_ONLY)
				length = preferred.values[i];
			else
				length = preferred.values[i] - config->radius;
			while (config->policy == LW_LENGTH_UPPER_BOUND_NEIGHBORHOOD
				&& length <= preferred.values[i] + config->radius)
			{
				if (length >= 2 && length <= max_length
					&& !lw_length_allowed(lengths, count, length))
					lengths[count++] = length;
				length++;
			}
			if (config->policy == LW_LENGTH_UPPER_BOUND_ONLY
				&& !lw_length_allowed(lengths, count, length))
				lengths[count++] = length;
		}
		lw_length_set_free(&preferred);
	}
	else
	{
		for (i = 0; i < config->custom_count; i++)
			if (config->custom_lengths && config->custom_lengths[i] >= 2
				&& config->custom_lengths[i] <= max_length
				&& !lw_length_allowed(lengths, count, config->custom_lengths[i]))
				lengths[count++] = config->custom_lengths[i];
	}
	if (count == 0)
	{
		xfree(lengths, sizeof(int) * (size_t)capacity);
		return (0);
	}
	*out_lengths = lengths;
	*out_count = count;
	return (0);
}

static void	lw_free_length_buffer(int *lengths, int n, int lambda)
{
	int	max_length;

	max_length = lw_min_int(n, lambda);
	if (lengths && max_length >= 2)
		xfree(lengths, sizeof(int) * (size_t)(max_length - 1));
}

static int	lw_ensure_operation_capacity(t_lw_run *run)
{
	int	new_capacity;
	t_lw_operation	*operations;

	if (run->operation_count < run->operation_capacity)
		return (0);
	new_capacity = run->operation_capacity * 2;
	if (new_capacity < 1)
		new_capacity = 1;
	operations = xrealloc(run->operations,
		sizeof(t_lw_operation) * (size_t)run->operation_capacity,
		sizeof(t_lw_operation) * (size_t)new_capacity);
	if (!operations)
		return (-1);
	run->operations = operations;
	run->operation_capacity = new_capacity;
	return (0);
}

static void	lw_reset_best(t_lw_operation *best, int *best_delta,
	double *best_score)
{
	memset(best, 0, sizeof(*best));
	best->type = 0;
	best->i = -1;
	best->j = -1;
	best->k = -1;
	*best_delta = 0;
	*best_score = 0.0;
}

static void	lw_consider_reversal(const int *permutation, int n, double alpha,
	const int *lengths, int length_count, t_lw_operation *best,
	int *best_delta, double *best_score, t_lw_run *run)
{
	int	i;
	int	j;
	int	length;
	int	delta;
	double	score;

	for (i = 0; i < n; i++)
		for (j = i + 1; j < n; j++)
		{
			length = j - i + 1;
			if (!lw_length_allowed(lengths, length_count, length))
				continue ;
			run->candidates_evaluated++;
			delta = lw_reversal_delta(permutation, i, j);
			run->inversion_evaluations++;
			if (delta <= 0)
				continue ;
			score = (double)delta / pow((double)length, alpha);
			if (score > *best_score)
			{
				*best_score = score;
				*best_delta = delta;
				best->type = LW_MODEL_REVERSAL;
				best->i = i;
				best->j = j;
				best->k = -1;
				best->length = length;
			}
		}
}

static void	lw_consider_transpositions(const int *permutation, int n,
	double alpha, const int *lengths, int length_count,
	t_lw_operation *best, int *best_delta, double *best_score, t_lw_run *run)
{
	int	i;
	int	j;
	int	k;
	int	length;
	int	delta;
	double	score;

	for (i = 0; i < n; i++)
		for (j = i + 1; j < n; j++)
			for (k = j + 1; k <= n; k++)
			{
				length = k - i;
				if (!lw_length_allowed(lengths, length_count, length))
					continue ;
				run->candidates_evaluated++;
				delta = lw_transposition_delta(permutation, i, j, k);
				run->inversion_evaluations++;
				if (delta <= 0)
					continue ;
				score = (double)delta / pow((double)length, alpha);
				if (score > *best_score)
				{
					*best_score = score;
					*best_delta = delta;
					best->type = LW_MODEL_TRANSPOSITION;
					best->i = i;
					best->j = j;
					best->k = k;
					best->length = length;
				}
			}
}

static void	lw_search(const int *permutation, int n, double alpha, int model,
	const int *lengths, int length_count, t_lw_run *run,
	t_lw_operation *best, int *best_delta)
{
	double	best_score;

	lw_reset_best(best, best_delta, &best_score);
	if (model == LW_MODEL_REVERSAL || model == LW_MODEL_BOTH)
		lw_consider_reversal(permutation, n, alpha, lengths, length_count, best,
			best_delta, &best_score, run);
	if (model == LW_MODEL_TRANSPOSITION || model == LW_MODEL_BOTH)
		lw_consider_transpositions(permutation, n, alpha, lengths, length_count,
			best, best_delta, &best_score, run);
	best->delta_inversions = *best_delta;
}

static int	lw_prepare_run(t_lw_run *run, int n, int lambda, double alpha)
{
	memset(run, 0, sizeof(*run));
	run->n = n;
	run->alpha = alpha;
	run->operation_capacity = 1;
	run->operations = xmalloc(sizeof(t_lw_operation));
	run->final_permutation = xmalloc(sizeof(int) * (size_t)n);
	run->histogram_size = lambda + 1;
	if (run->histogram_size < 1)
		run->histogram_size = 1;
	run->selected_length_histogram = xcalloc(run->histogram_size,
		sizeof(int));
	if (!run->operations || !run->final_permutation
		|| !run->selected_length_histogram)
	{
		lw_run_free(run);
		return (-1);
	}
	return (0);
}

int	lw_inversion_greedy(const int *permutation, int n, int lambda,
	double alpha, int model, const t_lw_search_config *config, t_lw_run *run)
{
	struct timespec	start;
	struct timespec	end;
	int				*current;
	int				*lengths;
	int				length_count;
	int				current_inversions;
	int				max_iterations;
	int				best_delta;
	t_lw_operation	best;
	int				*all_lengths;
	int				all_length_count;
	int				restricted_search;

	if (!permutation || !run || n < 0 || !(alpha > 0.0)
		|| !isfinite(alpha) || (model != LW_MODEL_REVERSAL
			&& model != LW_MODEL_TRANSPOSITION && model != LW_MODEL_BOTH))
		return (-1);
	if (lw_prepare_run(run, n, lambda, alpha) < 0)
		return (-1);
	clock_gettime(CLOCK_MONOTONIC, &start);
	current = xmalloc(sizeof(int) * (size_t)n);
	if (!current)
		return (lw_run_free(run), -1);
	memcpy(current, permutation, sizeof(int) * (size_t)n);
	if (lw_build_lengths(config, alpha, n, lambda, &lengths,
		&length_count) < 0)
	{
		xfree(current, sizeof(int) * (size_t)n);
		return (lw_run_free(run), -1);
	}
	all_lengths = NULL;
	all_length_count = 0;
	restricted_search = (config && config->policy != LW_LENGTH_ALL);
	if (restricted_search && config->fallback == LW_FALLBACK_ALL
		&& lw_build_lengths(NULL, alpha, n, lambda, &all_lengths,
			&all_length_count) < 0)
	{
		lw_free_length_buffer(lengths, n, lambda);
		xfree(current, sizeof(int) * (size_t)n);
		return (lw_run_free(run), -1);
	}
	current_inversions = lw_count_inversions(current, n);
	max_iterations = current_inversions + 1;
	while (current_inversions > 0 && run->iterations < max_iterations)
	{
		lw_search(current, n, alpha, model, lengths, length_count, run, &best,
			&best_delta);
		if (best.i < 0 && restricted_search
			&& config->fallback == LW_FALLBACK_ALL)
		{
			run->restricted_failures++;
			run->fallbacks++;
			lw_search(current, n, alpha, model, all_lengths,
				all_length_count, run, &best, &best_delta);
		}
		if (best.i < 0)
			break ;
		if (lw_ensure_operation_capacity(run) < 0)
		{
			lw_free_length_buffer(lengths, n, lambda);
			lw_free_length_buffer(all_lengths, n, lambda);
			xfree(current, sizeof(int) * (size_t)n);
			return (lw_run_free(run), -1);
		}
		lw_apply_operation(current, n, &best);
		run->operations[run->operation_count++] = best;
		run->iterations++;
		run->total_cost += pow((double)best.length, alpha);
		if (best.length < run->histogram_size)
			run->selected_length_histogram[best.length]++;
		current_inversions -= best_delta;
	}
	run->completed = (current_inversions == 0 && lw_is_sorted(current, n));
	memcpy(run->final_permutation, current, sizeof(int) * (size_t)n);
	clock_gettime(CLOCK_MONOTONIC, &end);
	run->elapsed_ms = (end.tv_sec - start.tv_sec) * 1000.0
		+ (end.tv_nsec - start.tv_nsec) / 1.0e6;
	lw_free_length_buffer(lengths, n, lambda);
	lw_free_length_buffer(all_lengths, n, lambda);
	xfree(current, sizeof(int) * (size_t)n);
	return (0);
}

void	lw_run_free(t_lw_run *run)
{
	if (!run)
		return ;
	if (run->operations)
		xfree(run->operations,
			sizeof(t_lw_operation) * (size_t)run->operation_capacity);
	if (run->final_permutation)
		xfree(run->final_permutation, sizeof(int) * (size_t)run->n);
	if (run->selected_length_histogram)
		xfree(run->selected_length_histogram,
			sizeof(int) * (size_t)run->histogram_size);
	memset(run, 0, sizeof(*run));
}
