extends RefCounted
class_name MaszynaCabinOccupiedCouplerDisconnect

## Uncoupling at the occupied cab's end, a keyboard-only control of the original cab layer:
## TTrain::OnCommand_occupiedcarcouplingdisconnect (Train.cpp:6285) uncouples at the end the cab
## faces (cab_to_end(), Train.h:216), with or without a couplingdisconnect_sw: gauge. A control of
## its own, so the AI uncouples the way a player does. The machine room (cab 0) faces no end.
## The cab's couplingdisconnect_sw: and couplingdisconnectback_sw: buttons do the same at the end
## the cab faces and at the other one, and show while they are held
## (OnCommand_occupiedcarcouplingdisconnect/back, Train.cpp:8064-8117).

const CONTROL:StringName = &"coupler_disconnect_occupied"
const ACTION:StringName = &"coupler_disconnect_occupied"
const SWITCH:StringName = &"couplingdisconnect_sw"
const BACK_SWITCH:StringName = &"couplingdisconnectback_sw"

var _cabin:RID


func control_ids() -> Array[StringName]:
    return [CONTROL, SWITCH, BACK_SWITCH]


func register(_vehicle_rid:RID, cabin:RID) -> void:
    _cabin = cabin
    CabinSystem.register_control(cabin, CONTROL, _disconnect)
    CabinSystem.register_control(cabin, SWITCH, _switch)
    CabinSystem.register_control(cabin, BACK_SWITCH, _back_switch)


func unregister() -> void:
    CabinSystem.unregister_control(_cabin, CONTROL, _disconnect)
    CabinSystem.unregister_control(_cabin, SWITCH, _switch)
    CabinSystem.unregister_control(_cabin, BACK_SWITCH, _back_switch)


func _disconnect(state:CabinState, action:StringName, _value:Variant) -> Variant:
    if not action == &"hold":
        return null
    return _uncouple(state, false)


func _switch(state:CabinState, action:StringName, value:Variant) -> Variant:
    return _button(state, action, value, SWITCH, false)


func _back_switch(state:CabinState, action:StringName, value:Variant) -> Variant:
    return _button(state, action, value, BACK_SWITCH, true)


# m_couplingdisconnect/back: the button down while it is held, the uncoupling on the press
func _button(state:CabinState, action:StringName, value:Variant, control_id:StringName, back:bool) -> Variant:
    var pressed:bool = state.is_pressed(control_id, action, value)
    state.set_value(control_id, pressed)
    if not pressed:
        return null
    return _uncouple(state, back)


# uncouple(cab_to_end()), uncouple(1 - cab_to_end()) for the other end
func _uncouple(state:CabinState, back:bool) -> Variant:
    var kind:RailVehicleCabinKind.Kind = RailVehicleServer.cabin_get_kind(state.cabin)
    if kind == RailVehicleCabinKind.RAIL_VEHICLE_CABIN_MACHINE:
        return null
    var rear:bool = kind == RailVehicleCabinKind.RAIL_VEHICLE_CABIN_REAR
    if back:
        rear = not rear
    return state.send_vehicle_command("coupler_disconnect",
            RailVehicleController.COUPLER_END_REAR if rear else RailVehicleController.COUPLER_END_FRONT)
