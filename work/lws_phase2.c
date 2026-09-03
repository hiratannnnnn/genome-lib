#define _POSIX_C_SOURCE 200809L
#include "lws_exact.h"
#include "../includes/memory.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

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

static void	print_ops(const t_lws_result *r)
{
	int	j;

	printf("[");
	j = 0;
	while (j < r->op_count)
	{
		printf("pos%d:size%d", r->op_positions[j], r->op_sizes[j]);
		if (j + 1 < r->op_count)
			printf(", ");
		j++;
	}
	printf("]");
}

static int	is_valid_signed_perm(const int *perm, int n)
{
	int	seen[32];
	int	i;
	int	v;

	memset(seen, 0, sizeof(seen));
	i = 0;
	while (i < n)
	{
		v = perm[i] < 0 ? -perm[i] : perm[i];
		if (v < 1 || v > n || seen[v])
			return (0);
		seen[v] = 1;
		i++;
	}
	return (1);
}

static int	count_op_size(const t_lws_result *r, int size)
{
	int	j;
	int	count;

	count = 0;
	j = 0;
	while (j < r->op_count)
	{
		if (r->op_sizes[j] == size)
			count++;
		j++;
	}
	return (count);
}

/* ---- Task 1-A: independent gadgets ---- */

static void	task1a(void)
{
	t_lws_universe	u;
	int				pa[6];
	int				pb[6];
	int				pc[6];
	t_lws_result	ra;
	t_lws_result	rb;
	t_lws_result	rc;
	double			alpha;

	printf("[タスク1-A] 独立な2ガジェット vs 結合ガジェット (n=6, alpha=2.5,"
		" max_op=3)\n");
	alpha = 2.5;
	u = lws_universe_build(6);
	memcpy(pa, (int[]){-3, -2, -1, 4, 5, 6}, sizeof(pa));
	memcpy(pb, (int[]){1, 2, 3, -6, -5, -4}, sizeof(pb));
	memcpy(pc, (int[]){-3, -2, -1, -6, -5, -4}, sizeof(pc));
	lws_min_cost_sort(&u, pa, alpha, 3, 1, &ra);
	lws_min_cost_sort(&u, pb, alpha, 3, 1, &rb);
	lws_min_cost_sort(&u, pc, alpha, 3, 1, &rc);
	printf("  pi_A="); print_perm(pa, 6);
	printf(" lambda_ok=%d cost=%.4f ops=", lws_satisfies_lambda(pa, 6, 4),
		ra.cost);
	print_ops(&ra);
	printf("\n  pi_B="); print_perm(pb, 6);
	printf(" lambda_ok=%d cost=%.4f ops=", lws_satisfies_lambda(pb, 6, 4),
		rb.cost);
	print_ops(&rb);
	printf("\n  pi_C="); print_perm(pc, 6);
	printf(" lambda_ok=%d cost=%.4f ops=", lws_satisfies_lambda(pc, 6, 4),
		rc.cost);
	print_ops(&rc);
	printf("\n  cost_A + cost_B = %.4f  vs  cost_C = %.4f  差=%.6f\n",
		ra.cost + rb.cost, rc.cost, (ra.cost + rb.cost) - rc.cost);
	printf("  独立性(加法性)が成立: %s\n\n",
		fabs((ra.cost + rb.cost) - rc.cost) < 1e-9 ? "YES" : "NO");
	lws_result_free(&ra);
	lws_result_free(&rb);
	lws_result_free(&rc);
	lws_universe_free(&u);
}

/* ---- Task 1-B: adjacent/overlapping gadget candidates ---- */

static void	eval_and_print(t_lws_universe *u, const int *perm, double alpha,
	const char *name)
{
	t_lws_result	r2;
	t_lws_result	r3;

	printf("  %s=", name);
	print_perm(perm, u->n);
	printf(" lambda(4)_ok=%d lambda(3)_ok=%d\n",
		lws_satisfies_lambda(perm, u->n, 4),
		lws_satisfies_lambda(perm, u->n, 3));
	if (!is_valid_signed_perm(perm, u->n))
	{
		printf("    [無効] |値| が {1,...,%d} の置換になっていない"
			"（状態空間に存在しない）\n\n", u->n);
		return ;
	}
	lws_min_cost_sort(u, perm, alpha, 2, 1, &r2);
	lws_min_cost_sort(u, perm, alpha, 3, 1, &r3);
	printf("    cost_maxop2=%.4f ops=", r2.cost); print_ops(&r2);
	printf("\n    cost_maxop3=%.4f ops=", r3.cost); print_ops(&r3);
	printf("\n    size-3が有益: %s (差=%.4f)\n\n",
		r3.cost < r2.cost - 1e-9 ? "YES" : "NO", r2.cost - r3.cost);
	lws_result_free(&r2);
	lws_result_free(&r3);
}

static void	task1b(void)
{
	t_lws_universe	u;
	int				pd[6];
	int				pe[6];
	int				pd_fixed[6];
	int				pe_fixed[6];
	double			alpha;

	printf("[タスク1-B] 隣接ガジェット候補 (n=6, alpha=2.5, lambda=4)\n");
	alpha = 2.5;
	u = lws_universe_build(6);
	memcpy(pd, (int[]){-3, -2, -1, 3, 2, 1}, sizeof(pd));
	memcpy(pe, (int[]){-2, -3, -1, 2, 3, 4}, sizeof(pe));
	eval_and_print(&u, pd, alpha, "pi_D (提示された値そのまま)");
	eval_and_print(&u, pe, alpha, "pi_E (提示された値そのまま)");
	printf("  -> pi_D, pi_E は |値| が {1,...,6} の置換になっていない"
		"（例: pi_D は 4,5,6 が欠落し 1,2,3 が重複）ため、n=6の状態空間には"
		"存在しない。以下は値を補って作った妥当な類似置換での検証。\n\n");
	memcpy(pd_fixed, (int[]){-3, -2, -1, 6, 5, 4}, sizeof(pd_fixed));
	memcpy(pe_fixed, (int[]){-2, -3, -1, 4, 5, 6}, sizeof(pe_fixed));
	eval_and_print(&u, pd_fixed, alpha,
		"pi_D' (前半=完全ガジェット, 後半=符号反転なしの単純逆転)");
	eval_and_print(&u, pe_fixed, alpha,
		"pi_E' (前半=巡回変形+全符号反転, 後半=既に正しい位置)");
	lws_universe_free(&u);
}

/* ---- Task 1-C: systematic n=6, lambda=3 sweep ---- */

static int	*task1c(t_lws_universe *u, int *out_count, int *out_beneficial,
	int *out_multi_gadget)
{
	int				*indices;
	int				count;
	int				*beneficial;
	int				beneficial_count;
	int				multi_gadget_count;
	int				i;
	t_lws_result	r2;
	t_lws_result	r3;
	const int		*perm;
	double			alpha;

	alpha = 2.5;
	indices = lws_collect_lambda_indices(u, 3, &count);
	printf("[タスク1-C] n=6, lambda=3: 対象のλ-置換の総数 = %d\n", count);
	beneficial = xmalloc(sizeof(int) * (size_t)count);
	beneficial_count = 0;
	multi_gadget_count = 0;
	i = 0;
	while (i < count)
	{
		perm = u->perms + (size_t)indices[i] * u->n;
		lws_min_cost_sort(u, perm, alpha, 2, 0, &r2);
		if (r2.reachable)
		{
			lws_min_cost_sort(u, perm, alpha, 3, 1, &r3);
			if (r3.cost < r2.cost - 1e-9)
			{
				beneficial[beneficial_count++] = indices[i];
				if (count_op_size(&r3, 3) >= 2)
				{
					multi_gadget_count++;
					printf("  [重複ガジェット候補] pi=");
					print_perm(perm, u->n);
					printf(" cost2=%.4f cost3=%.4f ops=", r2.cost, r3.cost);
					print_ops(&r3);
					printf("\n");
				}
			}
			lws_result_free(&r3);
		}
		i++;
	}
	printf("  size-3が有益な置換: %d / %d (%.2f%%)\n", beneficial_count,
		count, 100.0 * beneficial_count / count);
	printf("  n=3: 7/48 (14.58%%), n=4: 28/224 (12.50%%) との比較\n");
	printf("  size-3操作を2回以上使う最適解(重複ガジェット): %d 件\n\n",
		multi_gadget_count);
	xfree(indices, sizeof(int) * (size_t)count);
	*out_count = count;
	*out_beneficial = beneficial_count;
	*out_multi_gadget = multi_gadget_count;
	return (beneficial);
}

/* ---- Task 2: max diff structure across n ---- */

static void	report_max_diff(const t_lws_universe *u, const int *indices,
	int count, double alpha, int n_label)
{
	int				i;
	t_lws_result	r2;
	t_lws_result	r3;
	const int		*perm;
	double			best_diff;
	int				best_idx;

	best_diff = -1.0;
	best_idx = -1;
	i = 0;
	while (i < count)
	{
		perm = u->perms + (size_t)indices[i] * u->n;
		lws_min_cost_sort(u, perm, alpha, 2, 0, &r2);
		lws_min_cost_sort(u, perm, alpha, 3, 0, &r3);
		if (r2.reachable && r3.reachable && r2.cost - r3.cost > best_diff)
		{
			best_diff = r2.cost - r3.cost;
			best_idx = indices[i];
		}
		i++;
	}
	printf("  n=%d: 最大差=%.4f", n_label, best_diff);
	if (best_idx >= 0)
	{
		printf(" (pi=");
		print_perm(u->perms + (size_t)best_idx * u->n, u->n);
		printf(")");
	}
	printf("\n");
}

static void	task2(void)
{
	t_lws_universe	u3;
	t_lws_universe	u4;
	t_lws_universe	u6;
	int				*idx3;
	int				*idx4;
	int				*idx6;
	int				c3;
	int				c4;
	int				c6;

	printf("[タスク2] alpha=2.5固定でnごとの最大差 (cost_2 - cost_3) を比較\n");
	u3 = lws_universe_build(3);
	u4 = lws_universe_build(4);
	u6 = lws_universe_build(6);
	idx3 = lws_collect_lambda_indices(&u3, 3, &c3);
	idx4 = lws_collect_lambda_indices(&u4, 3, &c4);
	idx6 = lws_collect_lambda_indices(&u6, 3, &c6);
	report_max_diff(&u3, idx3, c3, 2.5, 3);
	report_max_diff(&u4, idx4, c4, 2.5, 4);
	report_max_diff(&u6, idx6, c6, 2.5, 6);
	printf("\n");
	xfree(idx3, sizeof(int) * (size_t)c3);
	xfree(idx4, sizeof(int) * (size_t)c4);
	xfree(idx6, sizeof(int) * (size_t)c6);
	lws_universe_free(&u3);
	lws_universe_free(&u4);
	lws_universe_free(&u6);
}

/* ---- Task 3: interference between overlapping size-3 windows ---- */

static void	task3(void)
{
	t_lws_universe	u;
	int				*idx;
	int				count;
	int				i;
	int				j;
	int				found;
	t_lws_result	r3;
	const int		*perm;
	double			alpha;
	int				alt_ab[6];
	int				alt_ba[6];
	int				pos_ab[2];
	int				pos_ba[2];
	int				sizes2[2];

	alpha = 2.5;
	u = lws_universe_build(5);
	idx = lws_collect_lambda_indices(&u, 4, &count);
	printf("[タスク3] 干渉実験: n=5, lambda=4, 対象置換数=%d\n", count);
	found = 0;
	sizes2[0] = 3;
	sizes2[1] = 3;
	i = 0;
	while (i < count)
	{
		perm = u.perms + (size_t)idx[i] * u.n;
		lws_min_cost_sort(&u, perm, alpha, 3, 1, &r3);
		if (r3.reachable)
		{
			j = 0;
			while (j < r3.op_count - 1)
			{
				if (r3.op_sizes[j] == 3 && r3.op_sizes[j + 1] == 3
					&& r3.op_positions[j] == 0 && r3.op_positions[j + 1] == 2)
				{
					found++;
					printf("  [発見] pi=");
					print_perm(perm, u.n);
					printf(" cost=%.4f ops=", r3.cost);
					print_ops(&r3);
					printf("\n");
					pos_ab[0] = 0;
					pos_ab[1] = 2;
					lws_apply_sequence(perm, u.n, pos_ab, sizes2, 2, alt_ab);
					pos_ba[0] = 2;
					pos_ba[1] = 0;
					lws_apply_sequence(perm, u.n, pos_ba, sizes2, 2, alt_ba);
					printf("    順序(0,2)->(2,3): 結果=");
					print_perm(alt_ab, u.n);
					printf(" identity=%d\n", lws_is_identity(alt_ab, u.n));
					printf("    順序(2,3)->(0,2): 結果=");
					print_perm(alt_ba, u.n);
					printf(" identity=%d\n", lws_is_identity(alt_ba, u.n));
				}
				j++;
			}
		}
		lws_result_free(&r3);
		i++;
	}
	printf("  重複ウィンドウ(pos0-2 と pos2-4)を両方使う最適解: %d 件\n\n",
		found);
	xfree(idx, sizeof(int) * (size_t)count);
	lws_universe_free(&u);
}

/* ---- Task 4: is k* the only beneficial size, or do 4/5 show up too? ---- */

static void	task4(void)
{
	t_lws_universe	u;
	int				i;
	double			alpha;
	t_lws_result	r2;
	t_lws_result	r4;
	t_lws_result	r6;
	const int		*perm;
	int				beyond2;
	int				beyond4;
	int				uses_size4or5;
	int				has_size4;
	int				has_size5;
	int				has_size6;
	int				op_hist[7];
	int				s;

	alpha = 2.2;
	u = lws_universe_build(6);
	printf("[タスク4] alpha=2.2 (k*=6), n=6, lambda=6 (全%d置換): "
		"size<=2 vs <=4 vs <=6\n", u.count);
	beyond2 = 0;
	beyond4 = 0;
	uses_size4or5 = 0;
	has_size4 = 0;
	has_size5 = 0;
	has_size6 = 0;
	memset(op_hist, 0, sizeof(op_hist));
	i = 0;
	while (i < u.count)
	{
		perm = u.perms + (size_t)i * u.n;
		lws_min_cost_sort(&u, perm, alpha, 2, 0, &r2);
		lws_min_cost_sort(&u, perm, alpha, 4, 0, &r4);
		if (r4.cost < r2.cost - 1e-9)
			beyond2++;
		lws_min_cost_sort(&u, perm, alpha, 6, 1, &r6);
		if (r6.cost < r4.cost - 1e-9)
		{
			beyond4++;
			s = 1;
			while (s <= 6)
			{
				op_hist[s] += count_op_size(&r6, s);
				s++;
			}
			if (count_op_size(&r6, 4) > 0)
				has_size4++;
			if (count_op_size(&r6, 5) > 0)
				has_size5++;
			if (count_op_size(&r6, 6) > 0)
				has_size6++;
			if (count_op_size(&r6, 4) > 0 || count_op_size(&r6, 5) > 0)
			{
				uses_size4or5++;
				if (uses_size4or5 <= 20)
				{
					printf("  [size4/5使用] pi=");
					print_perm(perm, u.n);
					printf(" cost2=%.4f cost4=%.4f cost6=%.4f ops=",
						r2.cost, r4.cost, r6.cost);
					print_ops(&r6);
					printf("\n");
				}
			}
		}
		lws_result_free(&r6);
		i++;
	}
	printf("  size>2が有益(cost4<cost2): %d / %d\n", beyond2, u.count);
	printf("  size>4が有益(cost6<cost4): %d / %d\n", beyond4, u.count);
	printf("  最適解に実際にsize4または5を含む: %d 件"
		" (size4含む:%d件, size5含む:%d件, size6含む:%d件)\n",
		uses_size4or5, has_size4, has_size5, has_size6);
	s = 1;
	printf("  size>4が有益なケース内でのop_size出現回数ヒストグラム: ");
	while (s <= 6)
	{
		printf("size%d=%d ", s, op_hist[s]);
		s++;
	}
	printf("\n\n");
	lws_universe_free(&u);
}

static void	task4b(void)
{
	t_lws_universe	u;
	int				i;
	double			alpha;
	t_lws_result	r2;
	t_lws_result	r4;
	const int		*perm;
	int				beyond2;
	int				literal_size4;

	alpha = 2.2;
	u = lws_universe_build(6);
	printf("[タスク4-補足] alpha=2.2, n=6: cost4<cost2 な置換のうち、"
		"最適解が実際にsize4を含む割合\n");
	beyond2 = 0;
	literal_size4 = 0;
	i = 0;
	while (i < u.count)
	{
		perm = u.perms + (size_t)i * u.n;
		lws_min_cost_sort(&u, perm, alpha, 2, 0, &r2);
		lws_min_cost_sort(&u, perm, alpha, 4, 1, &r4);
		if (r4.cost < r2.cost - 1e-9)
		{
			beyond2++;
			if (count_op_size(&r4, 4) > 0)
			{
				literal_size4++;
				if (literal_size4 <= 10)
				{
					printf("  [size4使用] pi=");
					print_perm(perm, u.n);
					printf(" cost2=%.4f cost4=%.4f ops=", r2.cost, r4.cost);
					print_ops(&r4);
					printf("\n");
				}
			}
		}
		lws_result_free(&r4);
		i++;
	}
	printf("  cost4<cost2: %d / %d\n", beyond2, u.count);
	printf("  そのうち実際にsize4を使う: %d 件 (%.2f%%)\n\n", literal_size4,
		100.0 * literal_size4 / beyond2);
	lws_universe_free(&u);
}

int	main(int argc, char **argv)
{
	if (argc > 1 && strcmp(argv[1], "task4") == 0)
	{
		task4();
		return (0);
	}
	if (argc > 1 && strcmp(argv[1], "task4b") == 0)
	{
		task4b();
		return (0);
	}
	task1a();
	task1b();
	{
		t_lws_universe	u6;
		int				count;
		int				beneficial_count;
		int				multi_gadget;
		int				*beneficial;

		u6 = lws_universe_build(6);
		beneficial = task1c(&u6, &count, &beneficial_count, &multi_gadget);
		xfree(beneficial, sizeof(int) * (size_t)count);
		lws_universe_free(&u6);
	}
	task2();
	task3();
	printf("[タスク4] は計算コストが大きいため別実行 "
		"(./lws_phase2 task4) を推奨\n");
	return (0);
}
