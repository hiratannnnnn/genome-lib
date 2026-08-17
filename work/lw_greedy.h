#ifndef LW_GREEDY_H
# define LW_GREEDY_H

# include <stddef.h>

/* Unsigned rearrangement models. */
# define LW_MODEL_REVERSAL 1
# define LW_MODEL_TRANSPOSITION 2
# define LW_MODEL_BOTH 3

/* Length-selection policies. */
typedef enum e_lw_length_policy
{
	LW_LENGTH_ALL,
	LW_LENGTH_UPPER_BOUND_ONLY,
	LW_LENGTH_UPPER_BOUND_NEIGHBORHOOD,
	LW_LENGTH_CUSTOM
}t_lw_length_policy;

typedef enum e_lw_fallback_policy
{
	LW_FALLBACK_NONE,
	LW_FALLBACK_ALL
}t_lw_fallback_policy;

typedef struct s_lw_length_set
{
	int	*values;
	int	count;
	int	capacity;
}t_lw_length_set;

typedef struct s_lw_search_config
{
	t_lw_length_policy	policy;
	int					radius;
	const int			*custom_lengths;
	int					custom_count;
	t_lw_fallback_policy	fallback;
}t_lw_search_config;

typedef struct s_lw_operation
{
	int	type;
	int	i;
	int	j;
	int	k;
	int	length;
	int	delta_inversions;
}t_lw_operation;

typedef struct s_lw_run
{
	t_lw_operation	*operations;
	int				operation_count;
	int				operation_capacity;
	int				*final_permutation;
	int				n;
	int				histogram_size;
	int				*selected_length_histogram;
	int				iterations;
	double			alpha;
	double			total_cost;
	double			elapsed_ms;
	unsigned long long	candidates_evaluated;
	unsigned long long	inversion_evaluations;
	unsigned long long	restricted_failures;
	unsigned long long	fallbacks;
	int				completed;
}t_lw_run;

/* The preferred integer maximizers of g_alpha(k) on 2 <= k <= lambda. */
t_lw_length_set	lw_preferred_lengths(double alpha, int lambda);
void				lw_length_set_free(t_lw_length_set *set);
long double		lw_bound_score(double alpha, int length);

t_lw_search_config	lw_search_config_all(void);
t_lw_search_config	lw_search_config_upper_bound(t_lw_fallback_policy fallback);
t_lw_search_config	lw_search_config_neighborhood(int radius,
								 t_lw_fallback_policy fallback);
t_lw_search_config	lw_search_config_custom(const int *lengths, int count,
								t_lw_fallback_policy fallback);

/* Returns 0 on success and -1 on invalid input/allocation failure. */
int				lw_inversion_greedy(const int *permutation, int n, int lambda,
								double alpha, int model,
								const t_lw_search_config *config,
								t_lw_run *run);
void				lw_run_free(t_lw_run *run);

/* Utilities used by the tests and benchmark. */
int				lw_count_inversions(const int *permutation, int n);
int				lw_is_sorted(const int *permutation, int n);
void				lw_apply_operation(int *permutation, int n,
								const t_lw_operation *operation);
int				lw_operation_same(const t_lw_operation *left,
								const t_lw_operation *right);
int				lw_operation_length(const t_lw_operation *operation);

#endif
