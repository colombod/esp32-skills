import Std

namespace Display
def rows (y : Nat) : Nat := min 24 (360 - y)

theorem strip_bounded (y : Nat) : rows y ≤ 24 := Nat.min_le_left _ _
theorem inside_screen (y : Nat) (h : y ≤ 360) : y + rows y ≤ 360 := by
  have upper : rows y ≤ 360 - y := Nat.min_le_right _ _
  omega
theorem outside_empty (y : Nat) (h : 360 ≤ y) : rows y = 0 := by
  simp [rows, Nat.sub_eq_zero_of_le h]
theorem two_strip_bytes : 2 * 360 * 24 * 2 = (34560 : Nat) := by decide
end Display

def main : IO Unit := do
  let cases : List Nat := List.range 362 ++ [65535, 4294967295]
  for y in cases do
    IO.println s!"{y} {Display.rows y}"
