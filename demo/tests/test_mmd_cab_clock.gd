extends MaszynaGutTest

## `clock: analog` and `clock_seconds:` of an MMD (Train.cpp:12727-12741): the analog clock's
## three hands are the cab model's ClockShand, ClockMhand and ClockHhand, turned a 60th and a 12th
## of a turn a unit, and the instruments after it are still read.

const FIXTURE_PATH:String = "res://tests/fixtures/test_cabin_clock.mmd"

var _definition:MmdCabinDefinition = null


func before_each() -> void:
    _definition = MmdCabinInstancer.parse(ProjectSettings.globalize_path(FIXTURE_PATH), {}, 1, {})


func _instruments(label:String) -> Array[MmdInstrumentDescriptor]:
    var found:Array[MmdInstrumentDescriptor] = []
    for descriptor:MmdInstrumentDescriptor in _definition.instruments:
        if descriptor.label == label:
            found.append(descriptor)
    return found


func test_analog_clock_has_three_hands() -> void:
    var hands:Dictionary = {"clock_seconds": "ClockShand", "clock_minutes": "ClockMhand", "clock_hours": "ClockHhand"}
    for label:String in hands:
        var descriptor:MmdInstrumentDescriptor = _instruments(label)[0]
        assert_eq(descriptor.submodel_name, hands[label], label)
        assert_eq(descriptor.animation_type, "rot", label)
    assert_almost_eq(_instruments("clock_seconds")[0].scale, 1.0 / 60.0, 0.000001)
    assert_almost_eq(_instruments("clock_minutes")[0].scale, 1.0 / 60.0, 0.000001)
    assert_almost_eq(_instruments("clock_hours")[0].scale, 1.0 / 12.0, 0.000001)


func test_instruments_after_the_clock_are_read() -> void:
    assert_eq(_instruments("mainctrl")[0].submodel_name, "nastawnik")
    # the seconds hand of its own as well as the analog clock's
    var seconds:Array[MmdInstrumentDescriptor] = _instruments("clock_seconds")
    assert_eq(seconds.size(), 2)
    assert_eq(seconds[1].submodel_name, "sekundnik")
