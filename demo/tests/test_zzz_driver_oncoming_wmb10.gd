extends MaszynaGutTest

## A WMB10 (wmb10_v1, fixtures/scenery/head_on_wmb10_v1.scn) driven by its scenery driver stands
## facing a second one that rolls at it on the same track without a driver. The original takes a vehicle
## ahead for one going the same way and lets one that is faster go on (Driver.cpp:7417-7420), the one coming
## at the trainset included: the driver went on at its full speed to meet it, as the draisine of Rakowice
## on Wrzosy did, 824 m after it saw the train of the player (#562). A vehicle that comes at a trainset stands
## in its way whatever its speed is, so its driver wants a speed to stop in front of it.

const FIXTURES_GAME_DIR:String = "res://tests/fixtures"
const SCENERY:String = "head_on_wmb10_v1.scn"
const ROLLING:String = "wmb10-a"
const DRIVEN:String = "wmb10-b"
## The speed asked for of the driven one [km/h]
const DEPARTURE_VELOCITY:float = 40.0
## The driver's updates it takes to start the engine and turn to the other cab (14 s measured)
const READY_TIME:float = 20.0
## The distance between them [m] at which its driver has had the rolling one in sight for long: it
## takes 330 m of the 600 m they start apart
const NEAR_DISTANCE:float = 150.0
## How long they take to come that near [s] (28 s measured, the rolling one at 50 km/h)
const APPROACH_TIME:float = 60.0

var _previous_game_dir:String = ""
var scenery:MaszynaSceneryNode


func before_each():
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(FIXTURES_GAME_DIR)
    scenery = MaszynaSceneryNode.new()
    scenery.filename = SCENERY
    add_child(scenery)
    if not await wait_loaded(scenery.scenery_loaded, SCENERY):
        return


func after_each():
    scenery.free()
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


func test_a_driver_wants_to_stop_in_front_of_a_vehicle_coming_at_it() -> void:
    var rolling:RID = VehicleServer.vehicle_get_rid_by_id(ROLLING)
    var driven:RID = VehicleServer.vehicle_get_rid_by_id(DRIVEN)
    var driver:RID = DriverServer.vehicle_get_driver(driven)
    assert_true(driver.is_valid(), "%s has its scenery driver (headdriver)" % DRIVEN)
    if not driver.is_valid():
        return
    # its cab is the other end of the vehicle, which stands the way the line leads, so it turns to the
    # line's other end before it goes
    DriverServer.driver_send_command(driver, DriverCommand.create("Change_direction", 0.0, 0.0))
    await step(ticks(READY_TIME))
    DriverServer.driver_send_command(driver, DriverCommand.create(
            "SetVelocity", DEPARTURE_VELOCITY, DEPARTURE_VELOCITY))
    var near:Callable = func() -> bool:
        return VehicleServer.vehicle_get_transform(rolling).origin.distance_to(
                VehicleServer.vehicle_get_transform(driven).origin) < NEAR_DISTANCE
    if not await wait_simulated_until(near, APPROACH_TIME, "the rolling vehicle %.0f m from the driven one" % NEAR_DISTANCE):
        return
    var desired:float = get_driver_internal_state(driver).get("velocity_desired", DEPARTURE_VELOCITY)
    assert_lt(desired, DEPARTURE_VELOCITY, "its driver wants a lower speed with a vehicle coming at it")
