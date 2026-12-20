import GenomeLib.SignedString

set_option linter.style.header false

/-!
# Normal form of reversal + indel sequences

Every sequence of reversals, insertions and deletions transforming `S` into `P`
can be rearranged so that all insertions come first, then all reversals, then
all deletions, **without changing the number of operations of each kind**.
Hence an optimal solution of the reversal + indel distance can always be taken
in the form "insertions → reversals → deletions" (`docs/sequeira/findings_rid.md`,
Section 4).

The proof is an exchange argument on adjacent operations:

* reversal, then insertion  ⟶ insertion, then reversal
  (an insertion inside the reversed block becomes an insertion of the reversed
  block before the reversal, and the reversal is widened to cover it);
* deletion, then reversal   ⟶ reversal, then deletion (symmetric);
* deletion, then insertion  ⟶ insertion, then deletion.

Operations are first described relationally by how they cut the string
(`Step`), which makes the exchanges pure list algebra; `op_of_step` and
`step_of_op` translate back to the index-based `Op` of `GenomeLib.SignedString`,
and `normal_form_ops` is the statement for `applyAll` / `ValidRun`.
-/

namespace GenomeLib
namespace SString

/-! ## Reversed and sign-flipped blocks -/

/-- A block read backwards with every orientation flipped. -/
def rv (B : SString) : SString := B.reverse.map SGene.neg

@[simp] theorem rv_nil : rv [] = [] := rfl

@[simp] theorem rv_append (X Y : SString) : rv (X ++ Y) = rv Y ++ rv X := by
  simp [rv]

@[simp] theorem rv_rv (X : SString) : rv (rv X) = X := by
  simp [rv, List.map_reverse, List.map_map, Function.comp_def]

@[simp] theorem length_rv (X : SString) : (rv X).length = X.length := by
  simp [rv]

/-! ## Operations as cuts of the string -/

/-- The three kinds of operations of the reversal + indel model. -/
inductive Kind
  | ins
  | rev
  | del
  deriving DecidableEq, Repr

/-- Every label may be inserted or deleted. -/
def Free : ℕ → Prop := fun _ => True

/-- One operation of kind `k` takes `S` to `T`; inserted genes have labels
satisfying `ι` and deleted genes labels satisfying `δ`.  With `ι = δ = Free`
any block may be inserted or deleted; the reversal + indel distance of
Siqueira et al. only inserts genes missing from `S` and only deletes genes
missing from `P` (`ridIns`, `ridDel` in `GenomeLib.Contraction`). -/
def Step (ι δ : ℕ → Prop) : Kind → SString → SString → Prop
  | .ins, S, T => ∃ A Q C : SString, S = A ++ C ∧ T = A ++ Q ++ C ∧ ∀ g ∈ Q, ι g.label
  | .rev, S, T => ∃ A B C : SString, S = A ++ B ++ C ∧ T = A ++ rv B ++ C
  | .del, S, T => ∃ A D C : SString, S = A ++ D ++ C ∧ T = A ++ C ∧ ∀ g ∈ D, δ g.label

/-- A sequence of operations with kinds `ks` takes `S` to `U`. -/
inductive Path (ι δ : ℕ → Prop) : List Kind → SString → SString → Prop
  | nil (S : SString) : Path ι δ [] S S
  | cons {k : Kind} {ks : List Kind} {S T U : SString} :
      Step ι δ k S T → Path ι δ ks T U → Path ι δ (k :: ks) S U

variable {ι δ : ℕ → Prop}

theorem forall_mem_rv {q : ℕ → Prop} {Q : SString} (h : ∀ g ∈ Q, q g.label) :
    ∀ g ∈ rv Q, q g.label := by
  intro g hg
  simp only [rv, List.mem_map, List.mem_reverse] at hg
  obtain ⟨x, hx, rfl⟩ := hg
  simpa using h x hx

namespace Path

theorem nil_inv {S U : SString} (h : Path ι δ [] S U) : S = U := by
  cases h; rfl

theorem cons_inv {k : Kind} {ks : List Kind} {S U : SString} (h : Path ι δ (k :: ks) S U) :
    ∃ T, Step ι δ k S T ∧ Path ι δ ks T U := by
  cases h with
  | cons h₁ h₂ => exact ⟨_, h₁, h₂⟩

theorem append {ks ls : List Kind} {S T U : SString} (h₁ : Path ι δ ks S T) (h₂ : Path ι δ ls T U) :
    Path ι δ (ks ++ ls) S U := by
  induction h₁ with
  | nil => exact h₂
  | cons hs _ ih => exact .cons hs (ih h₂)

theorem split {ks ls : List Kind} {S U : SString} (h : Path ι δ (ks ++ ls) S U) :
    ∃ T, Path ι δ ks S T ∧ Path ι δ ls T U := by
  induction ks generalizing S with
  | nil => exact ⟨S, .nil S, h⟩
  | cons k ks ih =>
      obtain ⟨T, hs, hp⟩ := cons_inv h
      obtain ⟨M, h₁, h₂⟩ := ih hp
      exact ⟨M, .cons hs h₁, h₂⟩

end Path

/-! ## Exchanging adjacent operations -/

/-- Where the cut of `X ++ Y` falls in a string cut into three pieces. -/
theorem append3_eq_append {A M C X Y : SString} (h : A ++ M ++ C = X ++ Y) :
    (∃ A₁ A₂, A = A₁ ++ A₂ ∧ X = A₁ ∧ Y = A₂ ++ M ++ C) ∨
      (∃ M₁ M₂, M = M₁ ++ M₂ ∧ X = A ++ M₁ ∧ Y = M₂ ++ C) ∨
      (∃ C₁ C₂, C = C₁ ++ C₂ ∧ X = A ++ M ++ C₁ ∧ Y = C₂) := by
  rcases List.append_eq_append_iff.mp h with ⟨c', hX, hC⟩ | ⟨c', hAM, hY⟩
  · exact .inr (.inr ⟨c', Y, hC, hX, rfl⟩)
  · rcases List.append_eq_append_iff.mp hAM with ⟨a', hX, hM⟩ | ⟨a', hA, hc'⟩
    · exact .inr (.inl ⟨a', c', hM, hX, hY⟩)
    · exact .inl ⟨X, a', hA, rfl, by simp [hY, hc']⟩

/-- A reversal followed by an insertion can be replaced by an insertion followed
by a reversal. -/
theorem rev_ins {S T U : SString} (h₁ : Step ι δ .rev S T) (h₂ : Step ι δ .ins T U) :
    ∃ T', Step ι δ .ins S T' ∧ Step ι δ .rev T' U := by
  obtain ⟨A, B, C, rfl, rfl⟩ := h₁
  obtain ⟨X, Q, Y, hT, rfl, hQ⟩ := h₂
  rcases append3_eq_append hT with ⟨A₁, A₂, rfl, rfl, rfl⟩ | ⟨M₁, M₂, hM, rfl, rfl⟩ |
      ⟨C₁, C₂, rfl, rfl, rfl⟩
  · exact ⟨X ++ Q ++ A₂ ++ B ++ C, ⟨X, Q, A₂ ++ B ++ C, by simp, by simp, hQ⟩,
      ⟨X ++ Q ++ A₂, B, C, by simp, by simp⟩⟩
  · -- the insertion falls inside the reversed block
    have hB : B = rv M₂ ++ rv M₁ := by rw [← rv_rv B, hM, rv_append]
    subst hB
    exact ⟨A ++ rv M₂ ++ rv Q ++ rv M₁ ++ C,
      ⟨A ++ rv M₂, rv Q, rv M₁ ++ C, by simp, by simp, forall_mem_rv hQ⟩,
      ⟨A, rv M₂ ++ rv Q ++ rv M₁, C, by simp, by simp⟩⟩
  · exact ⟨A ++ B ++ C₁ ++ Q ++ Y, ⟨A ++ B ++ C₁, Q, Y, by simp, by simp, hQ⟩,
      ⟨A, B, C₁ ++ Q ++ Y, by simp, by simp⟩⟩

/-- A deletion followed by a reversal can be replaced by a reversal followed by
a deletion. -/
theorem del_rev {S T U : SString} (h₁ : Step ι δ .del S T) (h₂ : Step ι δ .rev T U) :
    ∃ T', Step ι δ .rev S T' ∧ Step ι δ .del T' U := by
  obtain ⟨X, D, Y, rfl, rfl, hD⟩ := h₁
  obtain ⟨A, B, C, hT, rfl⟩ := h₂
  rcases append3_eq_append hT.symm with ⟨A₁, A₂, rfl, rfl, rfl⟩ | ⟨M₁, M₂, rfl, rfl, rfl⟩ |
      ⟨C₁, C₂, rfl, rfl, rfl⟩
  · exact ⟨X ++ D ++ A₂ ++ rv B ++ C, ⟨X ++ D ++ A₂, B, C, by simp, by simp⟩,
      ⟨X, D, A₂ ++ rv B ++ C, by simp, by simp, hD⟩⟩
  · -- the deleted block lies inside the block that is reversed afterwards
    exact ⟨A ++ rv M₂ ++ rv D ++ rv M₁ ++ C, ⟨A, M₁ ++ D ++ M₂, C, by simp, by simp⟩,
      ⟨A ++ rv M₂, rv D, rv M₁ ++ C, by simp, by simp, forall_mem_rv hD⟩⟩
  · exact ⟨A ++ rv B ++ C₁ ++ D ++ Y, ⟨A, B, C₁ ++ D ++ Y, by simp, by simp⟩,
      ⟨A ++ rv B ++ C₁, D, Y, by simp, by simp, hD⟩⟩

/-- A deletion followed by an insertion can be replaced by an insertion followed
by a deletion. -/
theorem del_ins {S T U : SString} (h₁ : Step ι δ .del S T) (h₂ : Step ι δ .ins T U) :
    ∃ T', Step ι δ .ins S T' ∧ Step ι δ .del T' U := by
  obtain ⟨X, D, Y, rfl, rfl, hD⟩ := h₁
  obtain ⟨A, Q, C, hT, rfl, hQ⟩ := h₂
  rcases List.append_eq_append_iff.mp hT with ⟨a', rfl, rfl⟩ | ⟨c', rfl, rfl⟩
  · exact ⟨X ++ D ++ a' ++ Q ++ C, ⟨X ++ D ++ a', Q, C, by simp, by simp, hQ⟩,
      ⟨X, D, a' ++ Q ++ C, by simp, by simp, hD⟩⟩
  · exact ⟨A ++ Q ++ c' ++ D ++ Y, ⟨A, Q, c' ++ D ++ Y, by simp, by simp, hQ⟩,
      ⟨A ++ Q ++ c', D, Y, by simp, by simp, hD⟩⟩

/-- Push one operation of kind `k₁` past `n` operations of kind `k₂`, given that
one exchange is always possible. -/
theorem push {k₁ k₂ : Kind}
    (hc : ∀ {S T U : SString}, Step ι δ k₁ S T → Step ι δ k₂ T U →
      ∃ T', Step ι δ k₂ S T' ∧ Step ι δ k₁ T' U) :
    ∀ (n : ℕ) {S T U : SString}, Step ι δ k₁ S T → Path ι δ (List.replicate n k₂) T U →
      ∃ T', Path ι δ (List.replicate n k₂) S T' ∧ Step ι δ k₁ T' U := by
  intro n
  induction n with
  | zero =>
      intro S T U hs hp
      rw [List.replicate_zero] at hp
      exact ⟨S, .nil S, hp.nil_inv ▸ hs⟩
  | succ n ih =>
      intro S T U hs hp
      rw [List.replicate_succ] at hp ⊢
      obtain ⟨V, hv, hp⟩ := hp.cons_inv
      obtain ⟨T', h₁, h₂⟩ := hc hs hv
      obtain ⟨T'', h₃, h₄⟩ := ih h₂ hp
      exact ⟨T'', .cons h₁ h₃, h₄⟩

/-! ## The normal form -/

/-- The kinds of `ks` sorted as insertions, reversals, deletions. -/
def normalize (ks : List Kind) : List Kind :=
  List.replicate (ks.count .ins) .ins ++ List.replicate (ks.count .rev) .rev ++
    List.replicate (ks.count .del) .del

/-- Sorting keeps the number of operations of each kind. -/
theorem count_normalize (k : Kind) (ks : List Kind) : (normalize ks).count k = ks.count k := by
  cases k <;> simp [normalize, List.count_replicate]

theorem normalize_perm (ks : List Kind) : List.Perm (normalize ks) ks :=
  List.perm_iff_count.mpr fun k => count_normalize k ks

theorem length_normalize (ks : List Kind) : (normalize ks).length = ks.length :=
  (normalize_perm ks).length_eq

/-- **Normal form.**  If operations of kinds `ks` take `S` to `U`, then so do
operations of kinds `normalize ks`: all insertions, then all reversals, then all
deletions, with the same number of operations of each kind. -/
theorem normal_form {ks : List Kind} {S U : SString} (h : Path ι δ ks S U) :
    Path ι δ (normalize ks) S U := by
  induction h with
  | nil S => exact .nil S
  | @cons k ks S T U hs _ ih =>
      have hsplit : Path ι δ (List.replicate (ks.count .ins) .ins ++
          (List.replicate (ks.count .rev) .rev ++ List.replicate (ks.count .del) .del)) T U := by
        simpa [normalize, List.append_assoc] using ih
      obtain ⟨M₁, hI, hRD⟩ := hsplit.split
      cases k with
      | ins =>
          have := Path.cons hs ih
          simp only [normalize, List.count_cons_self, List.replicate_succ] at this ⊢
          simpa [List.count_cons] using this
      | rev =>
          obtain ⟨T', hI', hr⟩ := push rev_ins _ hs hI
          have := hI'.append (Path.cons hr hRD)
          simpa [normalize, List.replicate_succ, List.append_assoc] using this
      | del =>
          obtain ⟨M₂, hR, hD⟩ := hRD.split
          obtain ⟨T', hI', hd⟩ := push del_ins _ hs hI
          obtain ⟨T'', hR', hd'⟩ := push del_rev _ hd hR
          have := hI'.append (hR'.append (Path.cons hd' hD))
          simpa [normalize, List.replicate_succ, List.append_assoc] using this

/-! ## Back to index-based operations -/

/-- The kind of an operation (`none` for transpositions). -/
def Op.kind? : Op → Option Kind
  | .rev _ _ => some .rev
  | .ins _ _ => some .ins
  | .del _ _ => some .del
  | .trans _ _ _ => none

/-- An applicable operation is a step of its kind. -/
theorem step_of_op {o : Op} {k : Kind} {S : SString} (hk : o.kind? = some k) (hv : o.Valid S) :
    Step Free Free k S (o.apply S) := by
  cases o with
  | rev i j =>
      cases hk
      exact ⟨S.take i, (S.drop i).take (j - i), S.drop j, split3 S hv.1, rfl⟩
  | ins i Q =>
      cases hk
      exact ⟨S.take i, Q, S.drop i, (List.take_append_drop i S).symm, rfl, fun _ _ => trivial⟩
  | del i len =>
      cases hk
      refine ⟨S.take i, (S.drop i).take len, S.drop (i + len), ?_, rfl, fun _ _ => trivial⟩
      simpa only [Nat.add_sub_cancel_left] using split3 S (Nat.le_add_right i len)
  | trans i j k => cases hk

/-- Every step is realised by an applicable operation of its kind. -/
theorem op_of_step {k : Kind} {S T : SString} (h : Step ι δ k S T) :
    ∃ o : Op, o.kind? = some k ∧ o.Valid S ∧ o.apply S = T := by
  cases k with
  | ins =>
      obtain ⟨A, Q, C, rfl, rfl, -⟩ := h
      exact ⟨.ins A.length Q, rfl, by simp [Op.Valid], by simp [Op.apply, insertAt]⟩
  | rev =>
      obtain ⟨A, B, C, rfl, rfl⟩ := h
      refine ⟨.rev A.length (A.length + B.length), rfl, by simp [Op.Valid], ?_⟩
      simp [Op.apply, reverseSeg, rv, List.drop_append]
  | del =>
      obtain ⟨A, D, C, rfl, rfl, -⟩ := h
      refine ⟨.del A.length D.length, rfl, by simp [Op.Valid], ?_⟩
      simp [Op.apply, deleteSeg, List.drop_append]

theorem path_of_ops :
    ∀ (L : List Op) (ks : List Kind) (S : SString), L.map Op.kind? = ks.map some →
      ValidRun S L → Path Free Free ks S (applyAll S L) := by
  intro L
  induction L with
  | nil =>
      intro ks S hk _
      cases ks with
      | nil => exact .nil S
      | cons _ _ => simp at hk
  | cons o L ih =>
      intro ks S hk hv
      cases ks with
      | nil => simp at hk
      | cons k ks =>
          simp only [List.map_cons, List.cons.injEq] at hk
          exact .cons (step_of_op hk.1 hv.1) (ih ks _ hk.2 hv.2)

theorem ops_of_path {ks : List Kind} {S T : SString} (h : Path ι δ ks S T) :
    ∃ L : List Op, L.map Op.kind? = ks.map some ∧ ValidRun S L ∧ applyAll S L = T := by
  induction h with
  | nil S => exact ⟨[], rfl, trivial, rfl⟩
  | cons hs _ ih =>
      obtain ⟨o, hk, hv, rfl⟩ := op_of_step hs
      obtain ⟨L, hL, hvL, happ⟩ := ih
      exact ⟨o :: L, by simp [hk, hL], ⟨hv, hvL⟩, happ⟩

/-- **Normal form for `Op` sequences.**  Let the applicable reversals,
insertions and deletions `L` (kinds `ks`) take `S` to `applyAll S L`.  Then some
applicable sequence `L'` with kinds `normalize ks` (insertions, then reversals,
then deletions, the same number of each) does the same; in particular
`L'.length = L.length`. -/
theorem normal_form_ops {S : SString} {L : List Op} {ks : List Kind}
    (hk : L.map Op.kind? = ks.map some) (hv : ValidRun S L) :
    ∃ L' : List Op, L'.map Op.kind? = (normalize ks).map some ∧ ValidRun S L' ∧
      applyAll S L' = applyAll S L ∧ L'.length = L.length := by
  obtain ⟨L', hk', hv', happ⟩ := ops_of_path (normal_form (path_of_ops L ks S hk hv))
  refine ⟨L', hk', hv', happ, ?_⟩
  have h₁ := congrArg List.length hk'
  have h₂ := congrArg List.length hk
  simp only [List.length_map, length_normalize] at h₁ h₂
  omega

end SString
end GenomeLib
