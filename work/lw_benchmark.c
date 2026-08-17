#include "lw_greedy.h"
#include "../includes/memory.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct s_int_list
{
	int	*values;
	int	count;
}t_int_list;

typedef struct s_double_list
{
	double	*values;
	int		count;
}t_double_list;

static void	print_usage(void)
{
	printf("Usage: ./lw_benchmark [options]\n");
	printf("  --trials N             instances per n\n");
	printf("  --seed N               deterministic base seed\n");
	printf("  --n-list a,b,c         permutation sizes\n");
	printf("  --lambda-list a,b,c    lambda values\n");
	printf("  --alphas a,b,c         alpha values\n");
	printf("  --mode rev|tpos|both   unsigned model (default: both)\n");
	printf("  --output PATH           CSV output (default: stdout)\n");
}

static int	parse_int_list(const char *text, t_int_list *list)
{
	char	*copy;
	char	*token;
	int	capacity;
	int	value;

	list->values = NULL;
	list->count = 0;
	capacity = 1;
	for (value = 0; text[value]; value++)
		if (text[value] == ',')
			capacity++;
	copy = xmalloc(strlen(text) + 1);
	if (!copy)
		return (-1);
	strcpy(copy, text);
	list->values = xmalloc(sizeof(int) * (size_t)capacity);
	if (!list->values)
		return (xfree(copy, strlen(text) + 1), -1);
	token = strtok(copy, ",");
	while (token)
	{
		value = atoi(token);
		if (value <= 0 || list->count >= capacity)
		{
			xfree(copy, strlen(text) + 1);
			xfree(list->values, sizeof(int) * (size_t)capacity);
			list->values = NULL;
			list->count = 0;
			return (-1);
		}
		list->values[list->count++] = value;
		token = strtok(NULL, ",");
	}
	xfree(copy, strlen(text) + 1);
	return (list->count > 0 ? 0 : -1);
}

static int	parse_double_list(const char *text, t_double_list *list)
{
	char	*copy;
	char	*token;
	int	capacity;
	double	value;

	list->values = NULL;
	list->count = 0;
	capacity = 1;
	for (int i = 0; text[i]; i++)
		if (text[i] == ',')
			capacity++;
	copy = xmalloc(strlen(text) + 1);
	if (!copy)
		return (-1);
	strcpy(copy, text);
	list->values = xmalloc(sizeof(double) * (size_t)capacity);
	if (!list->values)
		return (xfree(copy, strlen(text) + 1), -1);
	token = strtok(copy, ",");
	while (token)
	{
		value = atof(token);
		if (!(value > 0.0) || list->count >= capacity)
		{
			xfree(copy, strlen(text) + 1);
			xfree(list->values, sizeof(double) * (size_t)capacity);
			list->values = NULL;
			list->count = 0;
			return (-1);
		}
		list->values[list->count++] = value;
		token = strtok(NULL, ",");
	}
	xfree(copy, strlen(text) + 1);
	return (list->count > 0 ? 0 : -1);
}

static void	free_int_list(t_int_list *list)
{
	if (list->values)
		xfree(list->values, sizeof(int) * (size_t)list->count);
	list->values = NULL;
	list->count = 0;
}

static void	free_double_list(t_double_list *list)
{
	if (list->values)
		xfree(list->values, sizeof(double) * (size_t)list->count);
	list->values = NULL;
	list->count = 0;
}

static uint32_t	next_random(uint32_t *state)
{
	*state = *state * 1664525U + 1013904223U;
	return (*state);
}

static uint32_t	instance_seed(uint32_t seed, int n, int trial)
{
	uint32_t	value;

	value = seed ^ (uint32_t)n * 2246822519U
		^ (uint32_t)(trial + 1) * 3266489917U;
	value ^= value >> 16;
	value *= 2246822519U;
	value ^= value >> 13;
	return (value);
}

static int	*make_instance(int n, uint32_t seed)
{
	int		*permutation;
	int		i;
	int		j;
	int		tmp;
	uint32_t	state;

	permutation = xmalloc(sizeof(int) * (size_t)n);
	if (!permutation)
		return (NULL);
	for (i = 0; i < n; i++)
		permutation[i] = i;
	state = seed;
	for (i = n - 1; i > 0; i--)
	{
		j = (int)(next_random(&state) % (uint32_t)(i + 1));
		tmp = permutation[i];
		permutation[i] = permutation[j];
		permutation[j] = tmp;
	}
	return (permutation);
}

static const char	*model_name(int model)
{
	if (model == LW_MODEL_REVERSAL)
		return ("reversal");
	if (model == LW_MODEL_TRANSPOSITION)
		return ("transposition");
	return ("both");
}

static int	parse_model(const char *text)
{
	if (strcmp(text, "rev") == 0 || strcmp(text, "reversal") == 0)
		return (LW_MODEL_REVERSAL);
	if (strcmp(text, "tpos") == 0 || strcmp(text, "transposition") == 0)
		return (LW_MODEL_TRANSPOSITION);
	if (strcmp(text, "both") == 0)
		return (LW_MODEL_BOTH);
	return (0);
}

static void	print_histogram(FILE *out, const t_lw_run *run)
{
	int	length;
	int	printed;

	printed = 0;
	for (length = 2; length < run->histogram_size; length++)
		if (run->selected_length_histogram[length] > 0)
		{
			if (printed)
				fprintf(out, "|");
			fprintf(out, "%d=%d", length,
				run->selected_length_histogram[length]);
			printed = 1;
		}
	if (!printed)
		fprintf(out, "-");
}

static void	print_lengths(FILE *out, double alpha, int lambda)
{
	t_lw_length_set	set;
	int				i;

	set = lw_preferred_lengths(alpha, lambda);
	for (i = 0; i < set.count; i++)
	{
		if (i > 0)
			fprintf(out, "|");
		fprintf(out, "%d", set.values[i]);
	}
	if (set.count == 0)
		fprintf(out, "-");
	lw_length_set_free(&set);
}

static double	sequence_match_fraction(const t_lw_run *baseline,
	const t_lw_run *candidate, int *same_sequence)
{
	int	common;
	int	same;
	int	i;

	common = baseline->operation_count < candidate->operation_count
		? baseline->operation_count : candidate->operation_count;
	same = 0;
	for (i = 0; i < common; i++)
		if (lw_operation_same(&baseline->operations[i],
			&candidate->operations[i]))
			same++;
	*same_sequence = (same == baseline->operation_count
		&& same == candidate->operation_count);
	if (baseline->operation_count == 0)
		return (*same_sequence ? 1.0 : 0.0);
	return ((double)same / (double)baseline->operation_count);
}

static void	print_row(FILE *out, uint32_t base_seed, uint32_t seed, int trial,
	int n, int lambda, double alpha, int model, const char *policy,
	const t_lw_run *baseline, const t_lw_run *run)
{
	int		same_sequence;
	double	match_fraction;
	double	speedup;
	double	candidate_reduction;

	match_fraction = sequence_match_fraction(baseline, run, &same_sequence);
	speedup = run->elapsed_ms > 0.0
		? baseline->elapsed_ms / run->elapsed_ms : 0.0;
	candidate_reduction = baseline->candidates_evaluated > 0
		? 1.0 - (double)run->candidates_evaluated
		/ (double)baseline->candidates_evaluated : 0.0;
	fprintf(out, "%u,%u,%d,%d,%d,%.12g,%s,%s,%d,%d,%.9f,%.9f,%.6f,"
		"%llu,%llu,%llu,%llu,%d,%.6f,%.6f,%.6f,%d,%.6f,",
		base_seed, seed, trial, n, lambda, alpha, model_name(model), policy,
		run->iterations, run->operation_count, run->total_cost,
		run->elapsed_ms, speedup, run->candidates_evaluated,
		run->inversion_evaluations, run->restricted_failures, run->fallbacks,
		run->completed, baseline->total_cost,
		run->total_cost - baseline->total_cost, candidate_reduction,
		same_sequence, match_fraction);
	print_lengths(out, alpha, lambda);
	fprintf(out, ",");
	print_histogram(out, run);
	fprintf(out, "\n");
}

static int	parse_options(int argc, char **argv, int *trials, uint32_t *seed,
	t_int_list *n_list, t_int_list *lambda_list, t_double_list *alphas,
	int *model, const char **output_path)
{
	int	i;
	unsigned long	parsed_seed;

	for (i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], "--trials") == 0 && i + 1 < argc)
			*trials = atoi(argv[++i]);
		else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc)
		{
			parsed_seed = strtoul(argv[++i], NULL, 10);
			*seed = (uint32_t)parsed_seed;
		}
		else if (strcmp(argv[i], "--n-list") == 0 && i + 1 < argc)
		{
			free_int_list(n_list);
			if (parse_int_list(argv[++i], n_list) < 0)
				return (-1);
		}
		else if (strcmp(argv[i], "--lambda-list") == 0 && i + 1 < argc)
		{
			free_int_list(lambda_list);
			if (parse_int_list(argv[++i], lambda_list) < 0)
				return (-1);
		}
		else if (strcmp(argv[i], "--alphas") == 0 && i + 1 < argc)
		{
			free_double_list(alphas);
			if (parse_double_list(argv[++i], alphas) < 0)
				return (-1);
		}
		else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc)
		{
			*model = parse_model(argv[++i]);
			if (*model == 0)
				return (-1);
		}
		else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc)
			*output_path = argv[++i];
		else
			return (-1);
	}
	return (*trials > 0 && n_list->count > 0 && lambda_list->count > 0
		&& alphas->count > 0);
}

int	main(int argc, char **argv)
{
	t_int_list	n_list;
	t_int_list	lambda_list;
	t_double_list	alphas;
	int		trials;
	uint32_t	seed;
	int		model;
	const char	*output_path;
	FILE		*out;
	int		close_output;
	int		n_index;
	int		lambda_index;
	int		alpha_index;
	int		trial;
	int		policy_index;
	int		policies;
	int		n;
	int		lambda;
	uint32_t	current_seed;
	int		*permutation;
	t_lw_run	baseline;
	t_lw_run	run;
	t_lw_search_config	config;
	static const char	*policy_names[] = {
		"all", "bound_length_only", "neighborhood_r1", "neighborhood_r2"
	};

	n_list.values = NULL;
	n_list.count = 0;
	lambda_list.values = NULL;
	lambda_list.count = 0;
	alphas.values = NULL;
	alphas.count = 0;
	trials = 1;
	seed = 42U;
	model = LW_MODEL_BOTH;
	output_path = NULL;
	if (parse_int_list("10,18,32", &n_list) < 0
		|| parse_int_list("3,6,10", &lambda_list) < 0
		|| parse_double_list("1.1,1.5,1.9,2.0,2.01,2.1,2.2,2.5,2.9,3.0,3.1,4.0",
			&alphas) < 0
		|| parse_options(argc, argv, &trials, &seed, &n_list, &lambda_list,
			&alphas, &model, &output_path) < 0)
	{
		print_usage();
		free_int_list(&n_list);
		free_int_list(&lambda_list);
		free_double_list(&alphas);
		return (1);
	}
	out = stdout;
	close_output = 0;
	if (output_path && strcmp(output_path, "-") != 0)
	{
		out = fopen(output_path, "w");
		if (!out)
		{
			printf("could not open output: %s\n", output_path);
			free_int_list(&n_list);
			free_int_list(&lambda_list);
			free_double_list(&alphas);
			return (1);
		}
		close_output = 1;
	}
	fprintf(out, "base_seed,instance_seed,trial,n,lambda,alpha,model,policy,"
		"iterations,operation_count,total_cost,elapsed_ms,speedup,"
		"candidates_evaluated,inversion_evaluations,restricted_failures,"
		"fallbacks,completed,baseline_cost,cost_delta,candidate_reduction,"
		"same_sequence,same_operation_fraction,preferred_lengths,"
		"selected_length_histogram\n");
	policies = (int)(sizeof(policy_names) / sizeof(policy_names[0]));
	for (n_index = 0; n_index < n_list.count; n_index++)
		for (trial = 0; trial < trials; trial++)
		{
			n = n_list.values[n_index];
			current_seed = instance_seed(seed, n, trial);
			permutation = make_instance(n, current_seed);
			if (!permutation)
				return (1);
			for (lambda_index = 0; lambda_index < lambda_list.count;
				lambda_index++)
			{
				lambda = lambda_list.values[lambda_index];
				for (alpha_index = 0; alpha_index < alphas.count; alpha_index++)
				{
					if (lw_inversion_greedy(permutation, n, lambda,
						alphas.values[alpha_index], model,
						&(t_lw_search_config){LW_LENGTH_ALL, 0, NULL, 0,
						LW_FALLBACK_ALL}, &baseline) < 0)
						return (1);
					print_row(out, seed, current_seed, trial, n, lambda,
						alphas.values[alpha_index], model, "all", &baseline,
						&baseline);
					for (policy_index = 1; policy_index < policies; policy_index++)
					{
						if (policy_index == 1)
							config = lw_search_config_upper_bound(
								LW_FALLBACK_ALL);
						else
							config = lw_search_config_neighborhood(
								policy_index - 1, LW_FALLBACK_ALL);
						if (lw_inversion_greedy(permutation, n, lambda,
							alphas.values[alpha_index], model, &config, &run) < 0)
							return (1);
						print_row(out, seed, current_seed, trial, n, lambda,
							alphas.values[alpha_index], model,
							policy_names[policy_index], &baseline, &run);
						lw_run_free(&run);
					}
					lw_run_free(&baseline);
				}
			}
			xfree(permutation, sizeof(int) * (size_t)n);
		}
	if (close_output)
		fclose(out);
	free_int_list(&n_list);
	free_int_list(&lambda_list);
	free_double_list(&alphas);
	return (0);
}
