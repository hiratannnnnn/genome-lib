#define _POSIX_C_SOURCE 200809L
#include "lws_exact.h"
#include "../includes/permutation.h"
#include "../includes/memory.h"
#include <math.h>
#include <string.h>

void	lws_apply_reversal(const int *perm, int n, int pos, int k, int *out)
{
	int	i;

	memcpy(out, perm, sizeof(int) * (size_t)n);
	i = 0;
	while (i < k)
	{
		out[pos + i] = -perm[pos + k - 1 - i];
		i++;
	}
}

int	lws_is_identity(const int *perm, int n)
{
	int	i;

	i = 0;
	while (i < n)
	{
		if (perm[i] != i + 1)
			return (0);
		i++;
	}
	return (1);
}

int	lws_satisfies_lambda(const int *perm, int n, int lambda)
{
	int	i;
	int	diff;

	i = 0;
	while (i < n)
	{
		diff = perm[i] < 0 ? -perm[i] : perm[i];
		diff -= (i + 1);
		if (diff < 0)
			diff = -diff;
		if (diff >= lambda)
			return (0);
		i++;
	}
	return (1);
}

static long	lws_key_span(int n)
{
	long	span;
	int		i;

	span = 1;
	i = 0;
	while (i < n)
	{
		span *= (2 * n + 1);
		i++;
	}
	return (span);
}

static long	lws_encode(const int *perm, int n)
{
	long	key;
	long	base;
	int		i;

	key = 0;
	base = 1;
	i = 0;
	while (i < n)
	{
		key += (long)(perm[i] + n) * base;
		base *= (2 * n + 1);
		i++;
	}
	return (key);
}

int	lws_universe_index(const t_lws_universe *u, const int *perm)
{
	long	key;

	key = lws_encode(perm, u->n);
	if (key < 0 || key >= u->key_span)
		return (-1);
	return (u->index_of_key[key]);
}

t_lws_universe	lws_universe_build(int n)
{
	t_lws_universe	u;
	int				*base;
	long			total;
	long			span;
	int				perm_count;
	int				mask;
	int				i;
	int				*cur;

	memset(&u, 0, sizeof(u));
	u.n = n;
	total = 1;
	i = 2;
	while (i <= n)
		total *= i++;
	total *= (1L << n);
	u.count = (int)total;
	u.perms = xmalloc(sizeof(int) * (size_t)u.count * (size_t)n);
	span = lws_key_span(n);
	u.key_span = (int)span;
	u.index_of_key = xmalloc(sizeof(int) * (size_t)span);
	i = 0;
	while (i < span)
		u.index_of_key[i++] = -1;
	base = xmalloc(sizeof(int) * (size_t)n);
	identity_permutation(base, n, 1);
	perm_count = 0;
	while (1)
	{
		mask = 0;
		while (mask < (1 << n))
		{
			cur = u.perms + (size_t)perm_count * n;
			i = 0;
			while (i < n)
			{
				cur[i] = (mask & (1 << i)) ? -base[i] : base[i];
				i++;
			}
			u.index_of_key[lws_encode(cur, n)] = perm_count;
			if (lws_is_identity(cur, n))
				u.identity_index = perm_count;
			perm_count++;
			mask++;
		}
		if (!next_permutation(base, n))
			break ;
	}
	xfree(base, sizeof(int) * (size_t)n);
	return (u);
}

void	lws_universe_free(t_lws_universe *u)
{
	if (!u)
		return ;
	if (u->perms)
		xfree(u->perms, sizeof(int) * (size_t)u->count * (size_t)u->n);
	if (u->index_of_key)
		xfree(u->index_of_key, sizeof(int) * (size_t)u->key_span);
	memset(u, 0, sizeof(*u));
}

/*
 * Binary min-heap over (dist, state index), with lazy deletion: stale
 * entries (superseded by a later, smaller relaxation) are simply skipped
 * when popped, instead of paying for a decrease-key operation.
 */
typedef struct s_lws_heap
{
	double	*dist;
	int		*idx;
	int		size;
	int		capacity;
}				t_lws_heap;

static void	lws_heap_swap(t_lws_heap *h, int a, int b)
{
	double	tmp_dist;
	int		tmp_idx;

	tmp_dist = h->dist[a];
	h->dist[a] = h->dist[b];
	h->dist[b] = tmp_dist;
	tmp_idx = h->idx[a];
	h->idx[a] = h->idx[b];
	h->idx[b] = tmp_idx;
}

static void	lws_heap_push(t_lws_heap *h, double dist, int idx)
{
	int	i;
	int	parent;
	int	new_capacity;

	if (h->size >= h->capacity)
	{
		new_capacity = h->capacity * 2;
		if (new_capacity < 64)
			new_capacity = 64;
		h->dist = xrealloc(h->dist, sizeof(double) * (size_t)h->capacity,
				sizeof(double) * (size_t)new_capacity);
		h->idx = xrealloc(h->idx, sizeof(int) * (size_t)h->capacity,
				sizeof(int) * (size_t)new_capacity);
		h->capacity = new_capacity;
	}
	i = h->size++;
	h->dist[i] = dist;
	h->idx[i] = idx;
	parent = (i - 1) / 2;
	while (i > 0 && h->dist[parent] > h->dist[i])
	{
		lws_heap_swap(h, i, parent);
		i = parent;
		parent = (i - 1) / 2;
	}
}

static int	lws_heap_pop(t_lws_heap *h, double *out_dist)
{
	int	result_idx;
	int	i;
	int	left;
	int	right;
	int	smallest;

	if (h->size == 0)
		return (-1);
	result_idx = h->idx[0];
	*out_dist = h->dist[0];
	h->size--;
	h->dist[0] = h->dist[h->size];
	h->idx[0] = h->idx[h->size];
	i = 0;
	while (1)
	{
		left = 2 * i + 1;
		right = 2 * i + 2;
		smallest = i;
		if (left < h->size && h->dist[left] < h->dist[smallest])
			smallest = left;
		if (right < h->size && h->dist[right] < h->dist[smallest])
			smallest = right;
		if (smallest == i)
			break ;
		lws_heap_swap(h, i, smallest);
		i = smallest;
	}
	return (result_idx);
}

static void	lws_relax_neighbors(const t_lws_universe *u, double *dist,
	int *prev_state, int *prev_size, int *prev_pos, int cur, double alpha,
	int max_op_size, t_lws_heap *heap)
{
	int		k;
	int		pos;
	int		v_idx;
	double	alt;
	int		scratch[32];

	k = 1;
	while (k <= max_op_size)
	{
		pos = 0;
		while (pos + k <= u->n)
		{
			lws_apply_reversal(u->perms + (size_t)cur * u->n, u->n, pos, k,
				scratch);
			v_idx = lws_universe_index(u, scratch);
			if (v_idx >= 0)
			{
				alt = dist[cur] + pow((double)k, alpha);
				if (dist[v_idx] < 0.0 || alt < dist[v_idx] - 1e-12)
				{
					dist[v_idx] = alt;
					prev_state[v_idx] = cur;
					prev_size[v_idx] = k;
					prev_pos[v_idx] = pos;
					lws_heap_push(heap, alt, v_idx);
				}
			}
			pos++;
		}
		k++;
	}
}

static void	lws_reconstruct_path(const t_lws_universe *u,
	const int *prev_state, const int *prev_size, const int *prev_pos,
	int start_idx, t_lws_result *result)
{
	int	cur;
	int	count;
	int	i;

	count = 0;
	cur = u->identity_index;
	while (cur != start_idx)
	{
		count++;
		cur = prev_state[cur];
	}
	result->op_count = count;
	result->op_sizes = xmalloc(sizeof(int) * (size_t)(count > 0 ? count : 1));
	result->op_positions = xmalloc(sizeof(int)
			* (size_t)(count > 0 ? count : 1));
	cur = u->identity_index;
	i = count - 1;
	while (cur != start_idx)
	{
		result->op_sizes[i] = prev_size[cur];
		result->op_positions[i] = prev_pos[cur];
		i--;
		cur = prev_state[cur];
	}
}

int	lws_min_cost_sort(const t_lws_universe *u, const int *start,
	double alpha, int max_op_size, int want_path, t_lws_result *result)
{
	double		*dist;
	int			*visited;
	int			*prev_state;
	int			*prev_size;
	int			*prev_pos;
	int			start_idx;
	int			cur;
	double		popped_dist;
	int			i;
	t_lws_heap	heap;

	memset(result, 0, sizeof(*result));
	start_idx = lws_universe_index(u, start);
	if (start_idx < 0)
		return (-1);
	dist = xmalloc(sizeof(double) * (size_t)u->count);
	visited = xcalloc(u->count, sizeof(int));
	prev_state = xmalloc(sizeof(int) * (size_t)u->count);
	prev_size = xmalloc(sizeof(int) * (size_t)u->count);
	prev_pos = xmalloc(sizeof(int) * (size_t)u->count);
	i = 0;
	while (i < u->count)
	{
		dist[i] = -1.0;
		prev_state[i] = -1;
		prev_size[i] = 0;
		prev_pos[i] = 0;
		i++;
	}
	dist[start_idx] = 0.0;
	memset(&heap, 0, sizeof(heap));
	lws_heap_push(&heap, 0.0, start_idx);
	while (1)
	{
		cur = lws_heap_pop(&heap, &popped_dist);
		if (cur < 0)
			break ;
		if (visited[cur])
			continue ;
		visited[cur] = 1;
		if (cur == u->identity_index)
			break ;
		lws_relax_neighbors(u, dist, prev_state, prev_size, prev_pos, cur,
			alpha, max_op_size, &heap);
	}
	if (dist[u->identity_index] < 0.0)
		result->reachable = 0;
	else
	{
		result->reachable = 1;
		result->cost = dist[u->identity_index];
		if (want_path)
			lws_reconstruct_path(u, prev_state, prev_size, prev_pos,
				start_idx, result);
	}
	xfree(heap.dist, sizeof(double) * (size_t)heap.capacity);
	xfree(heap.idx, sizeof(int) * (size_t)heap.capacity);
	xfree(dist, sizeof(double) * (size_t)u->count);
	xfree(visited, sizeof(int) * (size_t)u->count);
	xfree(prev_state, sizeof(int) * (size_t)u->count);
	xfree(prev_size, sizeof(int) * (size_t)u->count);
	xfree(prev_pos, sizeof(int) * (size_t)u->count);
	return (0);
}

void	lws_result_free(t_lws_result *result)
{
	if (!result)
		return ;
	if (result->op_sizes)
		xfree(result->op_sizes,
			sizeof(int) * (size_t)(result->op_count > 0 ? result->op_count : 1));
	if (result->op_positions)
		xfree(result->op_positions,
			sizeof(int) * (size_t)(result->op_count > 0 ? result->op_count : 1));
	result->op_sizes = NULL;
	result->op_positions = NULL;
	result->op_count = 0;
}

int	*lws_collect_lambda_indices(const t_lws_universe *u, int lambda,
	int *out_count)
{
	int	*indices;
	int	*shrunk;
	int	count;
	int	i;

	indices = xmalloc(sizeof(int) * (size_t)u->count);
	count = 0;
	i = 0;
	while (i < u->count)
	{
		if (lws_satisfies_lambda(u->perms + (size_t)i * u->n, u->n, lambda))
			indices[count++] = i;
		i++;
	}
	shrunk = xrealloc(indices, sizeof(int) * (size_t)u->count,
			sizeof(int) * (size_t)(count > 0 ? count : 1));
	*out_count = count;
	return (shrunk);
}

void	lws_apply_sequence(const int *start, int n, const int *positions,
	const int *sizes, int op_count, int *out)
{
	int	i;
	int	scratch[32];

	memcpy(scratch, start, sizeof(int) * (size_t)n);
	i = 0;
	while (i < op_count)
	{
		lws_apply_reversal(scratch, n, positions[i], sizes[i], out);
		memcpy(scratch, out, sizeof(int) * (size_t)n);
		i++;
	}
	memcpy(out, scratch, sizeof(int) * (size_t)n);
}
