extends RefCounted
class_name MaszynaCabinBrakeProfile

## The brake's delay setting switches of the cab (brakeprofile_sw, brakeprofileg_sw,
## brakeprofiler_sw): each step sets the occupied vehicle's brake to a new setting
## (OnCommand_brakeactingspeed*, Train.cpp:2457-2533) with the brake's own command, and each
## switch shows the setting in use (set_train_brake_speed(), Train.cpp:1046-1066).

const PROFILE_SWITCH:StringName = &"brakeprofile_sw"
const CARGO_SWITCH:StringName = &"brakeprofileg_sw"
const RAPID_SWITCH:StringName = &"brakeprofiler_sw"
## the positions the switches show
const PROFILE_POSITION:String = "brake_profile_position"
const CARGO_POSITION:String = "brake_profile_cargo"
const RAPID_POSITION:String = "brake_profile_rapid"
## brakeprofile_sw stands at 2 in R, otherwise at the setting less one (G 0, P 1)
const PROFILE_RAPID_POSITION:int = 2
## bdelay_G, bdelay_P, bdelay_R, bdelay_M (MOVER.h)
const DELAY_G:int = 1
const DELAY_P:int = 2
const DELAY_R:int = 4
const DELAY_M:int = 8

var _vehicle_rid:RID
var _cabin:RID


func control_ids() -> Array[StringName]:
    return [PROFILE_SWITCH, CARGO_SWITCH, RAPID_SWITCH]


func register(vehicle_rid:RID, cabin:RID) -> void:
    _vehicle_rid = vehicle_rid
    _cabin = cabin
    CabinSystem.register_control(cabin, PROFILE_SWITCH, _profile)
    CabinSystem.register_control(cabin, CARGO_SWITCH, _cargo)
    CabinSystem.register_control(cabin, RAPID_SWITCH, _rapid)
    CabinSystem.state_computed_value_register(vehicle_rid, PROFILE_POSITION, _profile_position)
    CabinSystem.state_computed_value_register(vehicle_rid, CARGO_POSITION, _cargo_position)
    CabinSystem.state_computed_value_register(vehicle_rid, RAPID_POSITION, _rapid_position)


func unregister() -> void:
    CabinSystem.unregister_control(_cabin, PROFILE_SWITCH, _profile)
    CabinSystem.unregister_control(_cabin, CARGO_SWITCH, _cargo)
    CabinSystem.unregister_control(_cabin, RAPID_SWITCH, _rapid)
    CabinSystem.state_computed_value_unregister(_vehicle_rid, PROFILE_POSITION)
    CabinSystem.state_computed_value_unregister(_vehicle_rid, CARGO_POSITION)
    CabinSystem.state_computed_value_unregister(_vehicle_rid, RAPID_POSITION)


func _setting() -> int:
    return int(CabinSystem.vehicle_state_value(_vehicle_rid, "brake_delay_setting", DELAY_P))


func _set_delay(state:CabinState, setting:int) -> Variant:
    return state.send_vehicle_command("brake_delay_set", setting)


# brakeactingspeedincrease/decrease (Train.cpp:2457-2501): one setting faster or slower, the
# mountain setting (M) added past R and taken off first
func _profile(state:CabinState, action:StringName, value:Variant) -> Variant:
    var setting:int = _setting()
    if action == &"set" and not value == null:
        var position:int = int(value)
        var current:int = _profile_position()
        action = &"increase" if position > current else &"decrease" if position < current else &""
    match action:
        &"increase":
            if (setting & DELAY_M) != 0:
                return null
            return _set_delay(state, setting << 1 if setting < DELAY_R else setting | DELAY_M)
        &"decrease":
            if setting == DELAY_G:
                return null
            return _set_delay(state, setting >> 1 if setting < DELAY_M else setting ^ DELAY_M)
    return null


# brakeactingspeedsetcargo / setpassenger (Train.cpp:2503-2531)
func _cargo(state:CabinState, action:StringName, value:Variant) -> Variant:
    return _two_way(state, action, value, DELAY_G, _cargo_position() == 1)


# brakeactingspeedsetrapid / setpassenger (drivermouseinput.cpp:552-554)
func _rapid(state:CabinState, action:StringName, value:Variant) -> Variant:
    return _two_way(state, action, value, DELAY_R, _rapid_position() == 1)


func _two_way(state:CabinState, action:StringName, value:Variant, setting:int, is_on:bool) -> Variant:
    var on:bool
    match action:
        &"increase":
            on = true
        &"decrease":
            on = false
        &"set", &"toggle":
            on = bool(value) if not value == null else not is_on
        _:
            return null
    return _set_delay(state, setting if on else DELAY_P)


func _profile_position() -> int:
    var setting:int = _setting()
    return PROFILE_RAPID_POSITION if (setting & DELAY_R) != 0 else setting - 1


func _cargo_position() -> int:
    return 1 if _setting() == DELAY_G else 0


func _rapid_position() -> int:
    return 1 if (_setting() & DELAY_R) != 0 else 0
