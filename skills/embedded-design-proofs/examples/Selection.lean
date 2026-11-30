import Std

namespace Selection

structure State where
  saved : Nat
  cursor : Nat
  deriving Repr

def browse (s : State) (choice : Nat) : State := {s with cursor := choice}
def restart (s : State) : State := ⟨s.saved, s.saved⟩
-- Model assumption: the store commits this one value atomically.
def confirm (s : State) : State := {s with saved := s.cursor}

theorem browse_preserves (s : State) (choices : List Nat) :
    (restart (choices.foldl browse s)).saved = s.saved := by
  induction choices generalizing s with
  | nil => rfl
  | cons c rest ih => exact ih (browse s c)

theorem confirmed_survives (s : State) (choice : Nat) :
    (restart (confirm (browse s choice))).cursor = choice := by rfl

#eval restart (browse ⟨1, 1⟩ 2)
#eval restart (confirm (browse ⟨1, 1⟩ 2))

end Selection
