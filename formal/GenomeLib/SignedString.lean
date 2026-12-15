import Mathlib.Data.Finset.Card
import Mathlib.Data.Fintype.Card
import Mathlib.Algebra.BigOperators.Fin
import Mathlib.Data.List.Count

set_option linter.style.header false

/-!
# Signed strings with repeated genes

Genomes with duplicated genes and unequal gene content are modelled as lists of
signed genes.  Unlike `Equiv.Perm (Fin n)`, a label may occur several times or
not at all.  Positions are zero-based and segments are half-open `[i, j)`.

The paper-independent operations are

* `reverseSeg S i j`   : reversal of `[i, j)`, flipping orientations,
* `transposeSeg S i j k` : exchange of `[i, j)` and `[j, k)`,
* `insertAt S i Q`     : insertion of `Q` before position `i`,
* `deleteSeg S i len`  : deletion of `len` genes starting at `i`,

together with operation lists, their application, and the fact that a list of
insertions is undone by the reversed list of matching deletions.
-/

namespace GenomeLib

/-- A gene occurrence: a label and an orientation (`true` = `+`). -/
structure SGene where
  label : ℕ
  pos : Bool
  deriving DecidableEq, Repr, Inhabited

namespace SGene

/-- Flip the orientation. -/
def neg (g : SGene) : SGene := ⟨g.label, !g.pos⟩

@[simp] theorem neg_label (g : SGene) : g.neg.label = g.label := rfl

@[simp] theorem neg_neg (g : SGene) : g.neg.neg = g := by
  cases g; simp [neg]

/-- Read a signed integer: `+a ↦ (a, +)`, `-a ↦ (a, −)`. -/
def ofInt (z : ℤ) : SGene := ⟨z.natAbs, decide (0 ≤ z)⟩

end SGene

/-- A signed string (genome without the `+0`, `+(M+1)` extension). -/
abbrev SString := List SGene

namespace SString

open Finset

/-- Build a signed string from signed integers, e.g. `ofInts [1, -2, -2]`. -/
def ofInts (L : List ℤ) : SString := L.map SGene.ofInt

/-- `occ(α, S)`: the number of occurrences of label `α`. -/
def occ (α : ℕ) (S : SString) : ℕ := S.countP fun g => g.label = α

/-- The alphabet `Σ_S`: labels occurring in `S`. -/
def alphabet (S : SString) : Finset ℕ := (S.map SGene.label).toFinset

/-- Common genes `Σ_S ∩ Σ_P`. -/
def common (S P : SString) : Finset ℕ := alphabet S ∩ alphabet P

def IsSingleton (α : ℕ) (S : SString) : Prop := occ α S = 1

def IsReplica (α : ℕ) (S : SString) : Prop := 2 ≤ occ α S

/-- No label occurs twice. -/
def NoReplicas (S : SString) : Prop := ∀ g ∈ S, occ g.label S ≤ 1

instance (α : ℕ) (S : SString) : Decidable (IsSingleton α S) := by
  unfold IsSingleton; infer_instance
instance (α : ℕ) (S : SString) : Decidable (IsReplica α S) := by
  unfold IsReplica; infer_instance
instance (S : SString) : Decidable (NoReplicas S) := by
  unfold NoReplicas; infer_instance

theorem mem_alphabet {α : ℕ} {S : SString} : α ∈ alphabet S ↔ 0 < occ α S := by
  simp [alphabet, occ, List.countP_pos_iff]

/-- `occ` counted over positions. -/
theorem occ_eq_card (α : ℕ) (S : SString) :
    occ α S = (univ.filter fun i : Fin S.length => (S.get i).label = α).card := by
  induction S with
  | nil => simp [occ]
  | cons g S ih =>
      have h : (univ.filter fun i : Fin (g :: S).length => ((g :: S).get i).label = α).card =
          (if g.label = α then 1 else 0) +
            ∑ i : Fin S.length, (if (S.get i).label = α then 1 else 0) := by
        rw [card_filter]; exact Fin.sum_univ_succ (n := S.length) _
      rw [h, ← card_filter, ← ih]
      simp only [occ, List.countP_cons]
      split_ifs <;> simp_all [Nat.add_comm]

/-! ## Operations -/

/-- Reversal of the segment `[i, j)`: reverse the order and flip every sign. -/
def reverseSeg (S : SString) (i j : ℕ) : SString :=
  S.take i ++ ((S.drop i).take (j - i)).reverse.map SGene.neg ++ S.drop j

/-- Transposition exchanging `[i, j)` and `[j, k)`. -/
def transposeSeg (S : SString) (i j k : ℕ) : SString :=
  S.take i ++ (S.drop j).take (k - j) ++ (S.drop i).take (j - i) ++ S.drop k

/-- Insertion of `Q` before position `i`. -/
def insertAt (S : SString) (i : ℕ) (Q : SString) : SString :=
  S.take i ++ Q ++ S.drop i

/-- Deletion of `len` genes starting at position `i`. -/
def deleteSeg (S : SString) (i len : ℕ) : SString :=
  S.take i ++ S.drop (i + len)

theorem split3 (S : SString) {i j : ℕ} (hij : i ≤ j) :
    S = S.take i ++ (S.drop i).take (j - i) ++ S.drop j := by
  conv_lhs => rw [← List.take_append_drop i S]
  rw [List.append_assoc]
  congr 1
  conv_lhs => rw [← List.take_append_drop (j - i) (S.drop i)]
  rw [List.drop_drop, Nat.add_sub_cancel' hij]

theorem occ_append (α : ℕ) (A B : SString) : occ α (A ++ B) = occ α A + occ α B := by
  simp [occ, List.countP_append]

theorem occ_reverse_map_neg (α : ℕ) (A : SString) :
    occ α (A.reverse.map SGene.neg) = occ α A := by
  simp only [occ, List.countP_map, List.countP_reverse, Function.comp_def, SGene.neg_label]
  apply List.countP_congr
  intro x _
  simp

/-- Reversals do not change gene content. -/
theorem occ_reverseSeg (α : ℕ) (S : SString) {i j : ℕ} (hij : i ≤ j) :
    occ α (reverseSeg S i j) = occ α S := by
  conv_rhs => rw [split3 S hij]
  simp only [reverseSeg, occ_append, occ_reverse_map_neg]

/-- Insertions add the content of `Q`. -/
theorem occ_insertAt (α : ℕ) (S : SString) (i : ℕ) (Q : SString) :
    occ α (insertAt S i Q) = occ α S + occ α Q := by
  conv_rhs => rw [← List.take_append_drop i S]
  simp only [insertAt, occ_append]; omega

theorem length_insertAt (S : SString) (i : ℕ) (Q : SString) (h : i ≤ S.length) :
    (insertAt S i Q).length = S.length + Q.length := by
  simp [insertAt, List.length_take, List.length_drop]; omega

/-- Deleting what was just inserted restores the string. -/
theorem deleteSeg_insertAt (S : SString) (i : ℕ) (Q : SString) (h : i ≤ S.length) :
    deleteSeg (insertAt S i Q) i Q.length = S := by
  have hlen : (S.take i).length = i := by simp [List.length_take]; omega
  simp only [deleteSeg, insertAt, List.append_assoc]
  rw [List.take_left' hlen, ← List.drop_drop, List.drop_left' hlen, List.drop_left]
  exact List.take_append_drop i S

/-- Reversing twice restores the string. -/
theorem reverseSeg_reverseSeg (S : SString) {i j : ℕ} (hij : i ≤ j) (hj : j ≤ S.length) :
    reverseSeg (reverseSeg S i j) i j = S := by
  set A := S.take i
  set B := (S.drop i).take (j - i)
  set C := S.drop j
  have hA : A.length = i := by simp [A, List.length_take]; omega
  have hB : B.length = j - i := by simp [B, List.length_take, List.length_drop]; omega
  have hB' : (B.reverse.map SGene.neg).length = j - i := by simp [hB]
  have e1 : (A ++ B.reverse.map SGene.neg ++ C).take i = A := by
    rw [List.append_assoc, List.take_append_of_le_length (by omega), List.take_of_length_le
      (by omega)]
  have e2 : ((A ++ B.reverse.map SGene.neg ++ C).drop i).take (j - i) =
      B.reverse.map SGene.neg := by
    rw [List.append_assoc, List.drop_append, hA, Nat.sub_self, List.drop_zero,
      List.drop_of_length_le (by omega), List.nil_append, List.take_append_of_le_length
      (by omega), List.take_of_length_le (by omega)]
  have e3 : (A ++ B.reverse.map SGene.neg ++ C).drop j = C := by
    rw [List.drop_append, List.length_append, hA, hB', show j - (i + (j - i)) = 0 by omega,
      List.drop_zero, List.drop_of_length_le (by simp [hA]; omega), List.nil_append]
  show (reverseSeg (A ++ B.reverse.map SGene.neg ++ C) i j) = S
  have : (SGene.neg ∘ SGene.neg) = id := by funext g; simp
  rw [reverseSeg, e1, e2, e3, List.map_reverse, List.map_map, this, List.map_id,
    List.reverse_reverse]
  exact (split3 S hij).symm

/-! ## Operation lists -/

/-- A rearrangement or indel operation. -/
inductive Op where
  | rev (i j : ℕ)
  | trans (i j k : ℕ)
  | ins (i : ℕ) (Q : SString)
  | del (i len : ℕ)
  deriving DecidableEq, Repr

namespace Op

def apply : Op → SString → SString
  | rev i j, S => reverseSeg S i j
  | trans i j k, S => transposeSeg S i j k
  | ins i Q, S => insertAt S i Q
  | del i len, S => deleteSeg S i len

/-- The operation is applicable (indices in range). -/
def Valid (S : SString) : Op → Prop
  | rev i j => i ≤ j ∧ j ≤ S.length
  | trans i j k => i < j ∧ j < k ∧ k ≤ S.length
  | ins i _ => i ≤ S.length
  | del i len => i + len ≤ S.length

def IsIns : Op → Prop
  | ins _ _ => True
  | _ => False

/-- Algorithm 3, line 14: an insertion becomes the deletion of what it inserted;
reversals and transpositions are their own (appropriately re-indexed) inverses
and are left unchanged here. -/
def insToDel : Op → Op
  | ins i Q => del i Q.length
  | o => o

end Op

/-- Apply a list of operations from left to right. -/
def applyAll (S : SString) (L : List Op) : SString :=
  L.foldl (fun S o => o.apply S) S

/-- Every operation of the list is applicable at the moment it is applied. -/
def ValidRun : SString → List Op → Prop
  | _, [] => True
  | S, o :: L => o.Valid S ∧ ValidRun (o.apply S) L

@[simp] theorem applyAll_nil (S : SString) : applyAll S [] = S := rfl

@[simp] theorem applyAll_cons (S : SString) (o : Op) (L : List Op) :
    applyAll S (o :: L) = applyAll (o.apply S) L := rfl

theorem applyAll_append (S : SString) (L₁ L₂ : List Op) :
    applyAll S (L₁ ++ L₂) = applyAll (applyAll S L₁) L₂ := by
  simp [applyAll, List.foldl_append]

/-- **Undoing insertions.**  If `L` consists of applicable insertions taking
`P` to `P'`, then the reversed list of matching deletions takes `P'` back to `P`.
This is the correctness of line 14 of Algorithm 3 (Siqueira et al. 2024). -/
theorem undo_insertions :
    ∀ (L : List Op) (P : SString), (∀ o ∈ L, o.IsIns) → ValidRun P L →
      applyAll (applyAll P L) (L.reverse.map Op.insToDel) = P := by
  intro L
  induction L with
  | nil => intro P _ _; rfl
  | cons o L ih =>
      intro P hins hvalid
      obtain ⟨hv, hrest⟩ := hvalid
      cases o with
      | ins i Q =>
          rw [applyAll_cons, List.reverse_cons, List.map_append, applyAll_append,
            ih _ (fun o' h => hins o' (List.mem_cons_of_mem _ h)) hrest]
          simp only [List.map_cons, List.map_nil, Op.insToDel, applyAll_cons, applyAll_nil,
            Op.apply]
          exact deleteSeg_insertAt P i Q hv
      | rev i j => exact absurd (hins _ List.mem_cons_self) (by simp [Op.IsIns])
      | trans i j k => exact absurd (hins _ List.mem_cons_self) (by simp [Op.IsIns])
      | del i len => exact absurd (hins _ List.mem_cons_self) (by simp [Op.IsIns])

end SString
end GenomeLib
