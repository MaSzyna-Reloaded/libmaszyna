extends RefCounted
class_name MaszynaCabinAntislip

## The wheelspin brake button (antislip_bt, OnCommand_wheelspinbrakeactivate, Train.cpp:2225-2277):
## held, it applies the controlled vehicle's anti-slip brake on every step (Train.cpp:10040-10044);
## on an electro-pneumatic brake it is the EP brake's switch instead - an St113 handle's EP brake
## applied on the press, every EP brake released on the release.

const CONTROL:StringName = &"antislip_bt"

var _cabin:RID
var _electro_pneumatic:bool = false
var _st113:bool = false


func control_ids() -> Array[StringName]:
    return [CONTROL]


func register(vehicle_rid:RID, cabin:RID) -> void:
    _cabin = cabin
    var brake:RailVehicleBrake = RailVehicleServer.vehicle_component_get(
            vehicle_rid, RailVehicleComponentType.COMPONENT_BRAKES) as RailVehicleBrake
    _electro_pneumatic = brake != null \
            and brake.cntrl_brake_system == RailVehicleBrake.BRAKE_SYSTEM_ELECTRO_PNEUMATIC
    var maszyna_brake:MaszynaMoverRailVehicleBrake = brake as MaszynaMoverRailVehicleBrake
    _st113 = maszyna_brake != null \
            and maszyna_brake.cntrl_brake_handle_type == MaszynaMoverRailVehicleBrake.BRAKE_HANDLE_TYPE_ST113
    CabinSystem.register_control(cabin, CONTROL, _button)
    CabinSystem.register_process(cabin, _process)


func unregister() -> void:
    CabinSystem.unregister_control(_cabin, CONTROL, _button)
    CabinSystem.unregister_process(_cabin, _process)


func _button(state:CabinState, action:StringName, value:Variant) -> Variant:
    var pressed:bool = state.is_pressed(CONTROL, action, value)
    state.set_value(CONTROL, pressed)
    if not _electro_pneumatic:
        return null
    if pressed:
        return state.send_vehicle_command("ep_brake", true) if _st113 else null
    return state.send_vehicle_command("ep_brake", false)


# the anti-slip brake, maintained while the button is down (Train.cpp:10040-10044)
func _process(state:CabinState, _delta:float) -> void:
    if not _electro_pneumatic and state.values.get(CONTROL, false):
        state.send_vehicle_command("antislip", null, null, CabinState.Target.CONTROLLED)
