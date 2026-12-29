extends MaszynaGutTest

## The AI driver of WMB10 (wmb10_v1, fixtures/scenery/driven_wmb10_v1.scn: the draisine's trainset of
## Wrzosy's ic8310_dekoracje.scm, standing with its driver active) starts the engine of a vehicle
## with a gearbox shifted by hand, and moves it off when told to go. The first update shifted the
## gearbox into first gear while the engine was off, the second controller stood up and the line
## breaker (the engine's start) closes only with it at zero: the driver kept stepping the master
## controller down and up, and the draisine never started (#560, reports #133, #134). The original
## reaches SpeedSet() only once the engine is active (UpdateSituation(), Driver.cpp:5025).

const FIXTURES_GAME_DIR:String = "res://tests/fixtures"
const SCENERY:String = "driven_wmb10_v1.scn"
const DRIVEN:String = "wmb10"
## The driver's update it takes the engine started and the vehicle ready on (6 s measured)
const READY_UPDATE:int = 6
## The speed asked for on the way off [km/h]
const DEPARTURE_VELOCITY:float = 40.0
## What the vehicle takes to move off once it is told to go [s] - an allowance, measured 20 s:
## the spring brake lets go and the gearbox waits for the engine
const MOVING_OFF:float = 40.0

var _previous_game_dir:String = ""
var scenery:MaszynaSceneryNode
var vehicle_rid:RID


func before_each():
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(FIXTURES_GAME_DIR)
    scenery = MaszynaSceneryNode.new()
    scenery.filename = SCENERY
    add_child(scenery)
    # the scenery is announced once its vehicles are built and its drivers given their AI
    if not await wait_loaded(scenery.scenery_loaded, SCENERY):
        return
    vehicle_rid = VehicleServer.vehicle_get_rid_by_id(DRIVEN)


func after_each():
    scenery.free()
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


func test_the_driver_starts_the_engine_with_the_second_controller_at_zero() -> void:
    var driver:RID = DriverServer.vehicle_get_driver(vehicle_rid)
    assert_true(driver.is_valid(), "%s has its scenery driver (headdriver)" % DRIVEN)
    if not driver.is_valid():
        return
    var ready:Callable = func() -> bool: return get_driver_internal_state(driver).get("engine_active", false)
    if not await wait_simulated_until(ready, READY_UPDATE * MaszynaAIDriver.PREPARE_TIME, "the engine started for its driver"):
        gut.p(_vehicle())
        return
    var engine:RailVehicleEngine = VehicleServer.vehicle_component_get(
            vehicle_rid, VehicleComponentType.COMPONENT_ENGINE) as RailVehicleEngine
    assert_true(engine.get_main_switch_enabled(), "the engine's line breaker closed: %s" % _vehicle())


func test_the_driver_told_to_go_moves_the_vehicle_off() -> void:
    var driver:RID = DriverServer.vehicle_get_driver(vehicle_rid)
    assert_true(driver.is_valid(), "%s has its scenery driver (headdriver)" % DRIVEN)
    if not driver.is_valid():
        return
    var ready:Callable = func() -> bool: return get_driver_internal_state(driver).get("engine_active", false)
    if not await wait_simulated_until(ready, READY_UPDATE * MaszynaAIDriver.PREPARE_TIME, "the engine started for its driver"):
        return
    DriverServer.driver_send_command(driver, DriverCommand.create(
            "SetVelocity", DEPARTURE_VELOCITY, DEPARTURE_VELOCITY))
    var moving:Callable = func() -> bool:
        return VehicleServer.vehicle_get_speed(vehicle_rid) > MaszynaDriverTrainset.NO_MOVEMENT_SPEED
    if not await wait_simulated_until(moving, MOVING_OFF, "the vehicle moving off"):
        gut.p(_vehicle())


func _vehicle() -> String:
    var master:RailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            vehicle_rid, RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as RailVehicleMasterController
    var engine:RailVehicleEngine = VehicleServer.vehicle_component_get(
            vehicle_rid, VehicleComponentType.COMPONENT_ENGINE) as RailVehicleEngine
    return "%s main controller %d, second controller %d, line breaker %s, closable %s" % [
            DRIVEN, master.get_main_position(), master.get_second_position(),
            engine.get_main_switch_enabled(), engine.get_main_switch_closable()]
