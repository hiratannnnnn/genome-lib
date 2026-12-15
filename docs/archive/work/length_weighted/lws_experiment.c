#define _POSIX_C_SOURCE 200809L
#include "lws_exact.h"
#include "../includes/memory.h"
#include <math.h>
#include <stdio.h>

static void	print_perm(const int *perm, int n)
{
	int	i;

	printf("(");
	i = 0;
	while (i < n)
	{
		printf("%d", perm[i]);
		if (i + 1 < n)
			printf(", ");
		i++;
	}
	printf(")");
}

static int	*task2_and_task4(const t_lws_universe *u, const int *indices,
	int count, double alpha, int label, int *out_beneficial_count)
{
	int			*beneficial;
	int			beneficial_count;
	int			i;
	t_lws_result	r2;
	t_lws_result	r3;
	const int	*perm;

	printf("[タスク%d] n=%d, lambda=3: 対象のλ-置換の総数 = %d\n", label,
		u->n, count);
	beneficial = xmalloc(sizeof(int) * (size_t)count);
	beneficial_count = 0;
	i = 0;
	while (i < count)
	{
		perm = u->perms + (size_t)indices[i] * u->n;
		lws_min_cost_sort(u, perm, alpha, 2, 0, &r2);
		lws_min_cost_sort(u, perm, alpha, 3, 0, &r3);
		if (r3.cost < r2.cost - 1e-9)
		{
			beneficial[beneficial_count++] = indices[i];
			printf("  π=");
			print_perm(perm, u->n);
			printf("  cost_maxop2=%.4f  cost_maxop3=%.4f  差=%.4f\n",
				r2.cost, r3.cost, r2.cost - r3.cost);
		}
		i++;
	}
	printf("  alpha=%.2f: size-3が有益な置換: %d / %d\n\n", alpha,
		beneficial_count, count);
	*out_beneficial_count = beneficial_count;
	return (beneficial);
}

static void	task3(const t_lws_universe *u, const int *indices, int count)
{
	double		alpha;
	int			step;
	int			i;
	int			beneficial_count;
	double		max_diff;
	t_lws_result	r2;
	t_lws_result	r3;
	const int	*perm;

	printf("[タスク3] alphaを2.0〜3.0まで0.1刻みで変化, n=%d, lambda=3\n",
		u->n);
	step = 0;
	while (step <= 10)
	{
		alpha = 2.0 + 0.1 * step;
		beneficial_count = 0;
		max_diff = 0.0;
		i = 0;
		while (i < count)
		{
			perm = u->perms + (size_t)indices[i] * u->n;
			lws_min_cost_sort(u, perm, alpha, 2, 0, &r2);
			lws_min_cost_sort(u, perm, alpha, 3, 0, &r3);
			if (r3.cost < r2.cost - 1e-9)
			{
				beneficial_count++;
				if (r2.cost - r3.cost > max_diff)
					max_diff = r2.cost - r3.cost;
			}
			i++;
		}
		printf("  alpha=%.1f: 有益な置換数=%3d  最大差=%.4f\n", alpha,
			beneficial_count, max_diff);
		step++;
	}
	printf("\n");
}

static void	task5(void)
{
	int		i;
	double	alpha;
	double	k_star;
	double	f_max;
	double	best_alpha;
	double	best_f;
	int		exceed_count;

	printf("[タスク5] f(k, alpha) = (k-1) / (2 k^(alpha-1)) の数値分析、"
		"k*=(alpha-1)/(alpha-2) で最大化\n");
	best_f = -1.0;
	best_alpha = 0.0;
	exceed_count = 0;
	i = 0;
	while (i < 50)
	{
		alpha = 2.01 + (2.99 - 2.01) * (double)i / 49.0;
		k_star = (alpha - 1.0) / (alpha - 2.0);
		f_max = (k_star - 1.0) / (2.0 * pow(k_star, alpha - 1.0));
		printf("  alpha=%.2f, k*=%.2f, f(k*,alpha)=%.4f\n", alpha, k_star,
			f_max);
		if (f_max > 1.0)
			exceed_count++;
		if (f_max > best_f)
		{
			best_f = f_max;
			best_alpha = alpha;
		}
		i++;
	}
	printf("  f(k*,alpha) が 1 を超えたサンプル数: %d/50\n", exceed_count);
	printf("  サンプル内での最大値: alpha=%.3f, f_max=%.4f\n\n",
		best_alpha, best_f);
}

static void	task6(void)
{
	double	alphas[3];
	double	alpha;
	double	ratio;
	int		a;
	int		k;

	alphas[0] = 2.1;
	alphas[1] = 2.5;
	alphas[2] = 2.9;
	printf("[タスク6] replacement_ratio(k, alpha) = (k-1) * 2^alpha / k^alpha"
		" の探索\n");
	a = 0;
	while (a < 3)
	{
		alpha = alphas[a];
		printf("\n  alpha = %.1f\n", alpha);
		k = 2;
		while (k <= 19)
		{
			ratio = (double)(k - 1) * pow(2.0, alpha) / pow((double)k, alpha);
			if (ratio > 1.0)
				printf("    k=%2d: replacement_ratio = %.4f > 1 <- size-k"
					" が有利\n", k, ratio);
			else
				printf("    k=%2d: replacement_ratio = %.4f <= 1\n", k,
					ratio);
			k++;
		}
		a++;
	}
	printf("\n");
}

static void	task7(const t_lws_universe *u, const int *beneficial,
	int beneficial_count, double alpha)
{
	int			i;
	int			j;
	t_lws_result	r2;
	t_lws_result	r3;
	const int	*perm;

	printf("[タスク7] タスク2で有益だった置換の最適解を再構築 (alpha=%.1f)\n",
		alpha);
	i = 0;
	while (i < beneficial_count)
	{
		perm = u->perms + (size_t)beneficial[i] * u->n;
		lws_min_cost_sort(u, perm, alpha, 3, 1, &r3);
		lws_min_cost_sort(u, perm, alpha, 2, 1, &r2);
		printf("  π=");
		print_perm(perm, u->n);
		printf("\n    max_op=3: cost=%.4f 操作サイズ列=[", r3.cost);
		j = 0;
		while (j < r3.op_count)
		{
			printf("%d", r3.op_sizes[j]);
			if (j + 1 < r3.op_count)
				printf(",");
			j++;
		}
		printf("]\n    max_op=2: cost=%.4f 操作サイズ列=[", r2.cost);
		j = 0;
		while (j < r2.op_count)
		{
			printf("%d", r2.op_sizes[j]);
			if (j + 1 < r2.op_count)
				printf(",");
			j++;
		}
		printf("]\n");
		lws_result_free(&r2);
		lws_result_free(&r3);
		i++;
	}
	printf("\n");
}

int	main(void)
{
	t_lws_universe	u3;
	t_lws_universe	u4;
	int				*idx3;
	int				count3;
	int				*idx4;
	int				count4;
	int				*beneficial3;
	int				beneficial3_count;
	int				*beneficial4;
	int				beneficial4_count;

	u3 = lws_universe_build(3);
	idx3 = lws_collect_lambda_indices(&u3, 3, &count3);
	beneficial3 = task2_and_task4(&u3, idx3, count3, 2.5, 2,
			&beneficial3_count);
	task3(&u3, idx3, count3);
	u4 = lws_universe_build(4);
	idx4 = lws_collect_lambda_indices(&u4, 3, &count4);
	beneficial4 = task2_and_task4(&u4, idx4, count4, 2.5, 4,
			&beneficial4_count);
	task5();
	task6();
	task7(&u3, beneficial3, beneficial3_count, 2.5);
	xfree(beneficial4, sizeof(int) * (size_t)count4);
	xfree(beneficial3, sizeof(int) * (size_t)count3);
	xfree(idx4, sizeof(int) * (size_t)count4);
	xfree(idx3, sizeof(int) * (size_t)count3);
	lws_universe_free(&u4);
	lws_universe_free(&u3);
	return (0);
}
