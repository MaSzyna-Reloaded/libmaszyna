extends RefCounted
class_name MaszynaCabinDirectionLamps

## The lamps of the reverser's direction (i-forward, i-neutral, i-backward), as TTrain::Update
## lights btLampkaForward, btLampkaNeutral and btLampkaBackward (Train.cpp:9440-9454): the one of
## the controlled vehicle's direction (DirActive), all dark without the low voltage
## (Train.cpp:9307, 9552-9554), and all dark above HideDirStatusSpeed when the FIZ has
## HideDirStatusWhenMoving=Yes. Any cab with the lamps has them, whatever sets its reverser.

const FORWARD_LAMP:String = "direction_lamp_forward"
const NEUTRAL_LAMP:String = "direction_lamp_neutral"
const BACKWARD_LAMP:String = "direction_lamp_backward"
const LAMPS:Dictionary[String, VehicleController.Direction] = {
    FORWARD_LAMP: VehicleController.DIRECTION_FORWARD,
    NEUTRAL_LAMP: VehicleController.DIRECTION_NEUTRAL,
    BACKWARD_LAMP: VehicleController.DIRECTION_BACKWARD,
}

var _vehicle_rid:RID


func control_ids() -> Array[StringName]:
    return []


func register(vehicle_rid:RID, _cabin:RID) -> void:
    _vehicle_rid = vehicle_rid
    for key:String in LAMPS:
        CabinSystem.state_computed_value_register(vehicle_rid, key, _lamp.bind(LAMPS[key]))


func unregister() -> void:
    for key:String in LAMPS:
        CabinSystem.state_computed_value_unregister(_vehicle_rid, key)


func _lamp(direction:VehicleController.Direction) -> bool:
    var occupied:VehicleController = VehicleServer.vehicle_get_controller(_vehicle_rid)
    var power_supply:RailVehiclePowerSupply = RailVehicleServer.vehicle_component_get(
            _vehicle_rid, RailVehicleComponentType.COMPONENT_POWER_SUPPLY) as RailVehiclePowerSupply
    # lowvoltagepower (Train.cpp:9136)
    if not (power_supply and (power_supply.get_power24_available() or power_supply.get_power110_available())):
        return false
    var controlled_rid:RID = CabinState.vehicle_of(_vehicle_rid, CabinState.Target.CONTROLLED)
    var master_controller:MaszynaMoverRailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            _vehicle_rid, RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as MaszynaMoverRailVehicleMasterController
    if (master_controller and master_controller.direction_lamps_hidden_when_moving and occupied
            and absf(occupied.get_speed()) > master_controller.direction_lamps_hidden_speed):
        return false
    # the direction of the vehicle the controls drive, not the dirkey's position: a reverser
    # stepping past forward to the high start shows forward (MaszynaCabinDirectionKey)
    var controlled:VehicleController = VehicleServer.vehicle_get_controller(controlled_rid)
    # DirActive > 0, == 0, < 0 (Train.cpp:9451-9453)
    return controlled != null and signi(int(controlled.get_direction())) == int(direction)
