extends MaszynaGutTest

## A vehicle's MMD read as entries the way the game reads it (MmdCabinInstancer.parse_entries()): an
## include followed, its parameters put in from the vehicle's own, a block's words kept in its
## label's entry (#461)

const MMD:String = "res://tests/fixtures/mmd_parameters/vehicle.mmd"


func _entries() -> Array[PackedStringArray]:
    return MmdCabinInstancer.parse_entries(ProjectSettings.globalize_path(MMD), {"p1": "body", "p2": "bogie", "p3": "lamp"})


func test_an_included_files_entries_come_with_their_parameters_put_in() -> void:
    var entries:Array[PackedStringArray] = _entries()

    assert_eq(entries[0], PackedStringArray(["models:", "bogie.t3d#"]), "the include's (p1), the vehicle's (p2)")


func test_a_blocks_words_are_its_labels_entry() -> void:
    var attachments:PackedStringArray = _entries()[1]

    assert_eq(attachments[0], "attachments:")
    assert_has(attachments, "parts/lamp.t3d")
    assert_has(attachments, "extra_body")
    assert_eq(_entries().size(), 2, "no label of the block's words opening one")
