extends MaszynaGutTest

## MaszynaDriverHintsCore checks MaszynaDriverHints' hints in C++, by their number: both name the
## same hints in the same order.


func test_hint_names_follow_the_hints_of_the_gdscript() -> void:
    assert_eq(Array(MaszynaDriverHintsCore.hint_names()), MaszynaDriverHints.Hint.keys(),
            "MaszynaDriverHintsCore.Hint as MaszynaDriverHints.Hint")
