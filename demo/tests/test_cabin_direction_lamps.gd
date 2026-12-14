extends MaszynaGutTest

## The lamps of the reverser's direction (i-forward, i-neutral, i-backward): lit by the direction
## of the controlled vehicle, dark without the low voltage, and dark above HideDirStatusSpeed when
## the FIZ has HideDirStatusWhenMoving=Yes (Train.cpp:9440-9454, 9552-9554; the Vectron:
## HideDirStatusWhenMoving=Yes HideDirStatusSpeed=5).

const LOCOMOTIVE_PATH:String = "res://tests/fixtures/dynamic/pkp/ep09_v1/104e-039.fiz"
const FIXTURE_PATH:String = "res://tests/fixtures/test_vehicle.fiz"
const HIDDEN_FIXTURE_PATH:String = "user://test_cabin_direction_lamps.fiz"
const HIDE_KEYS:String = " HideDirStatusWhenMoving=Yes HideDirStatusSpeed=5"
const HIDDEN_SPEED:float = 5.0
## km/h: above the Vectron's HideDirStatusSpeed
const MOVING_VELOCITY:float = 20.0
## Simulation steps after a command: the low voltage is the Mover's step's (Power24vIsAvailable,
## Power110vIsAvailable, Mover.cpp:1562-1565), not the command's
const SETTLE_TICKS:int = 3

var logic:MaszynaCabinLogic


func after_each() -> void:
    if logic:
        logic.unregister()
    logic = null


func _drive(initial_velocity:float, hidden_when_moving:bool) -> RID:
    var train:VehicleController = build_vehicle("TestDirectionLamps", MaszynaFizManager.load_description_at(LOCOMOTIVE_PATH),
            initial_velocity, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    var vehicle_rid:RID = train.get_rid()
    var master_controller:MaszynaMoverRailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            vehicle_rid, RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as MaszynaMoverRailVehicleMasterController
    master_controller.direction_lamps_hidden_when_moving = hidden_when_moving
    master_controller.direction_lamps_hidden_speed = HIDDEN_SPEED
    await wait_idle_frames(2)
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    logic = MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls)
    logic.register(vehicle_rid, RailVehicleServer.vehicle_get_cabin(vehicle_rid, RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT))
    VehicleServer.vehicle_send_command(vehicle_rid, "battery", true)
    VehicleServer.vehicle_send_command(vehicle_rid, "cab_activation", true)
    await step(SETTLE_TICKS)
    assert_true(CabinSystem.vehicle_has_low_voltage(vehicle_rid), "the battery gives the low voltage")
    return vehicle_rid


func _lamps(vehicle_rid:RID) -> Array[bool]:
    return [
        bool(CabinSystem.vehicle_state_value(vehicle_rid, MaszynaCabinDirectionLamps.FORWARD_LAMP, false)),
        bool(CabinSystem.vehicle_state_value(vehicle_rid, MaszynaCabinDirectionLamps.NEUTRAL_LAMP, false)),
        bool(CabinSystem.vehicle_state_value(vehicle_rid, MaszynaCabinDirectionLamps.BACKWARD_LAMP, false)),
    ]


func test_the_lamp_of_the_direction_is_lit() -> void:
    var vehicle_rid:RID = await _drive(0.0, true)
    assert_eq(_lamps(vehicle_rid), [false, true, false] as Array[bool], "neutral")
    VehicleServer.vehicle_send_command(vehicle_rid, "direction_increase")
    await step(SETTLE_TICKS)
    assert_eq(_lamps(vehicle_rid), [true, false, false] as Array[bool], "forward")
    VehicleServer.vehicle_send_command(vehicle_rid, "direction_decrease")
    VehicleServer.vehicle_send_command(vehicle_rid, "direction_decrease")
    await step(SETTLE_TICKS)
    assert_eq(_lamps(vehicle_rid), [false, false, true] as Array[bool], "backward")


func test_the_lamps_are_dark_without_the_low_voltage() -> void:
    var vehicle_rid:RID = await _drive(0.0, false)
    VehicleServer.vehicle_send_command(vehicle_rid, "battery", false)
    await step(SETTLE_TICKS)
    var state:Dictionary = VehicleServer.vehicle_dump_state(vehicle_rid)
    assert_false(state["power24_available"] or state["power110_available"], "no low voltage")
    assert_eq(_lamps(vehicle_rid), [false, false, false] as Array[bool], "all dark")


func test_the_lamps_go_dark_above_the_speed_when_hidden_when_moving() -> void:
    var vehicle_rid:RID = await _drive(MOVING_VELOCITY, true)
    assert_gt(absf(VehicleServer.vehicle_get_controller(vehicle_rid).get_speed()), HIDDEN_SPEED, "moving")
    assert_eq(_lamps(vehicle_rid), [false, false, false] as Array[bool], "all dark while moving")


func test_the_lamps_stay_lit_moving_without_hidden_when_moving() -> void:
    var vehicle_rid:RID = await _drive(MOVING_VELOCITY, false)
    assert_gt(absf(VehicleServer.vehicle_get_controller(vehicle_rid).get_speed()), HIDDEN_SPEED, "moving")
    assert_eq(_lamps(vehicle_rid), [false, true, false] as Array[bool], "neutral lit while moving")


## HideDirStatusWhenMoving and HideDirStatusSpeed of Cntrl. (Mover.cpp:11626-11627) reach the
## master controller; without them the lamps never hide, from 1 km/h (MOVER.h:1781-1782)
func test_the_fiz_keys_reach_the_master_controller() -> void:
    var source:String = FileAccess.get_file_as_string(FIXTURE_PATH)
    var lines:PackedStringArray = source.split("\n")
    for i:int in lines.size():
        if lines[i].begins_with("Cntrl."):
            lines[i] += HIDE_KEYS
    var file:FileAccess = FileAccess.open(HIDDEN_FIXTURE_PATH, FileAccess.WRITE)
    file.store_string("\n".join(lines))
    file.close()
    var hidden:MaszynaMoverRailVehicleMasterController = _master_controller(HIDDEN_FIXTURE_PATH)
    assert_true(hidden.direction_lamps_hidden_when_moving)
    assert_eq(hidden.direction_lamps_hidden_speed, HIDDEN_SPEED)
    var plain:MaszynaMoverRailVehicleMasterController = _master_controller(FIXTURE_PATH)
    assert_false(plain.direction_lamps_hidden_when_moving)
    assert_eq(plain.direction_lamps_hidden_speed, 1.0)
    DirAccess.remove_absolute(HIDDEN_FIXTURE_PATH)


func _master_controller(path:String) -> MaszynaMoverRailVehicleMasterController:
    var description:VehicleController = MaszynaFizManager.load_description_at(path)
    return description.get_rail_component(RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as MaszynaMoverRailVehicleMasterController
