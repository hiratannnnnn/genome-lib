#ifndef LWS_EXACT_H
# define LWS_EXACT_H

/*
 * Signed permutation convention for this experiment (deliberately different
 * from the rest of the repository, which is unsigned/0-indexed): values are
 * 1-indexed, perm[i] in {-n,...,-1,1,...,n}, and |perm[0..n-1]| is a
 * permutation of {1,...,n}. Identity is {1,2,...,n}.
 *
 * A signed reversal of size k at position i (0-indexed) reverses
 * perm[i..i+k-1] and negates every element in that range.
 */

typedef struct s_lws_universe
{
	int	n;
	int	count;
	int	*perms;
	int	*index_of_key;
	int	key_span;
	int	identity_index;
}				t_lws_universe;

typedef struct s_lws_result
{
	double	cost;
	int		*op_sizes;
	int		*op_positions;
	int		op_count;
	int		reachable;
}				t_lws_result;

void			lws_apply_reversal(const int *perm, int n, int pos, int k,
					int *out);
int				lws_is_identity(const int *perm, int n);
int				lws_satisfies_lambda(const int *perm, int n, int lambda);

t_lws_universe	lws_universe_build(int n);
void			lws_universe_free(t_lws_universe *u);
int				lws_universe_index(const t_lws_universe *u, const int *perm);

/* Uses Dijkstra with a binary heap and stops as soon as the identity state
 * is finalized (all edge weights k^alpha > 0, so this is still exact). */
int				lws_min_cost_sort(const t_lws_universe *u, const int *start,
					double alpha, int max_op_size, int want_path,
					t_lws_result *result);
void			lws_result_free(t_lws_result *result);

/* Indices (into u->perms) of every permutation satisfying the lambda
 * constraint. Caller frees the returned array with xfree using *out_count
 * as the element count (capacity always equals u->count internally, but the
 * array is reallocated down to out_count before returning). */
int				*lws_collect_lambda_indices(const t_lws_universe *u,
					int lambda, int *out_count);

/* Applies a fixed sequence of (position, size) signed reversals to start,
 * in order, and writes the result to out. Used to check whether a specific
 * operation ordering reaches the identity (e.g. testing whether two
 * candidate operations commute). */
void			lws_apply_sequence(const int *start, int n,
					const int *positions, const int *sizes, int op_count,
					int *out);

#endif
