extends MaszynaGutTest

## PlayerServer - what the player drives: taking a vehicle over and letting it go, the way the
## vehicle's driver steps back and takes over again, announced to whoever follows it.

const TRACK_NAME:String = "player_server_test"
const TRACK_LENGTH:float = 200.0
const FIRST_OFFSET:float = 50.0
const SECOND_OFFSET:float = 150.0
## Enough frames for the vehicles to take their controllers and stand on their track
const SETTLE_FRAMES:int = 4
## The master controller's active cab with its driver in the front cabin (CabActive follows
## CabOccupied 1, Train.cpp:9147)
const HEAD_CAB:int = 1

var _track:RID
var _first:RailVehicle3D
var _second:RailVehicle3D
## What PlayerServer announced: [vehicle, previous] per change
var _announced:Array = []


## An AI driver that does nothing of its own: only who sits at the controls is tested
class IdleDriver extends DriverImplementation:
    pass


func before_each() -> void:
    _announced.clear()
    _track = build_track(TRACK_NAME, TRACK_LENGTH)
    _first = build_rail_vehicle("PlayerServerFirst", TRACK_NAME, FIRST_OFFSET, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    _second = build_rail_vehicle("PlayerServerSecond", TRACK_NAME, SECOND_OFFSET, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    PlayerServer.player_vehicle_changed.connect(_on_player_vehicle_changed)


func after_each() -> void:
    PlayerServer.player_leave_vehicle()
    PlayerServer.player_vehicle_changed.disconnect(_on_player_vehicle_changed)
    if is_instance_valid(_first):
        free_rail_vehicle(_first)
    if is_instance_valid(_second):
        free_rail_vehicle(_second)
    TrackServer.track_free(_track)
    TrackServer.topology_rebuild()


func _on_player_vehicle_changed(vehicle:RID, previous:RID) -> void:
    _announced.append([vehicle, previous])


func test_taking_over_and_letting_go_are_announced_with_the_vehicle_before() -> void:
    await wait_idle_frames(SETTLE_FRAMES)
    var first:RID = _first.get_rid()
    var second:RID = _second.get_rid()

    PlayerServer.player_take_over_vehicle(first)
    PlayerServer.player_take_over_vehicle(first)
    PlayerServer.player_take_over_vehicle(second)
    PlayerServer.player_leave_vehicle()

    assert_eq(_announced, [[first, RID()], [second, first], [RID(), second]], "the same vehicle again is no change")
    assert_eq(PlayerServer.player_get_vehicle(), RID())


## drivermode.cpp:266 - the driver of the vehicle taken over only takes orders; let go, it drives
## again (TakeControl(), Driver.cpp:5700)
func test_the_driver_steps_back_while_the_player_drives() -> void:
    await wait_idle_frames(SETTLE_FRAMES)
    var vehicle:RID = _first.get_rid()
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, IdleDriver.new())

    PlayerServer.player_take_over_vehicle(vehicle)
    assert_false(DriverServer.vehicle_is_control_active(vehicle), "the player drives")
    PlayerServer.player_leave_vehicle()
    assert_true(DriverServer.vehicle_is_control_active(vehicle), "the driver drives again")
    attach_driver_implementation(driver, null)


func test_entering_the_cab_leaves_the_driver_driving() -> void:
    await wait_idle_frames(SETTLE_FRAMES)
    var vehicle:RID = _first.get_rid()
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, IdleDriver.new())

    PlayerServer.player_enter_vehicle(vehicle)
    assert_eq(PlayerServer.player_get_vehicle(), vehicle, "the player sits in its cab")
    assert_true(DriverServer.vehicle_is_control_active(vehicle), "the driver drives on")
    PlayerServer.player_enter_vehicle(vehicle)
    assert_true(DriverServer.vehicle_is_control_active(vehicle), "entered again, still the driver's")
    attach_driver_implementation(driver, null)


## Train.cpp:9147 - taking a vehicle over activates the cab its crew sits in, with or without a 3D
## cab to look from
func test_taking_over_activates_the_cab() -> void:
    var physics_node:VehiclePhysicsNode = _first.get_node(_first.controller_path) as VehiclePhysicsNode
    var controller:VehicleController = VehicleServer.vehicle_get_controller(physics_node.get_vehicle_rid())
    # the active cab is the master controller's - a vehicle with a cab has one
    controller.add_component(MaszynaMoverRailVehicleMasterController.new())
    controller.apply_configuration()
    await wait_idle_frames(SETTLE_FRAMES)
    var vehicle:RID = _first.get_rid()
    assert_eq(RailVehicleServer.cabin_get_kind(RailVehicleServer.vehicle_get_driver_cabin(vehicle)),
            RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT, "the crew sits in the front cabin")
    assert_eq(VehicleServer.vehicle_dump_state(vehicle).get("cabin", -1), 0, "no cab active before")

    PlayerServer.player_take_over_vehicle(vehicle)
    await wait_idle_frames(SETTLE_FRAMES)

    assert_eq(VehicleServer.vehicle_dump_state(vehicle).get("cabin", 0), HEAD_CAB)


func test_a_vehicle_without_a_cabin_is_refused() -> void:
    var vehicle:RID = build_vehicle("PlayerServerBare").get_rid()
    for cabin:RID in VehicleServer.vehicle_get_cabins(vehicle):
        VehicleServer.cabin_free(cabin)
    await wait_idle_frames(SETTLE_FRAMES)

    PlayerServer.player_take_over_vehicle(vehicle)

    assert_engine_error("The vehicle has no cabin to sit in")
    assert_eq(PlayerServer.player_get_vehicle(), RID())
    assert_eq(_announced, [])


func test_a_freed_vehicle_is_let_go() -> void:
    await wait_idle_frames(SETTLE_FRAMES)
    var vehicle:RID = _first.get_rid()
    PlayerServer.player_take_over_vehicle(vehicle)

    free_rail_vehicle(_first)

    assert_eq(PlayerServer.player_get_vehicle(), RID())
    assert_eq(_announced.back(), [RID(), vehicle])


## The player's role in the cabin it sits in
func _player_role() -> VehiclePersonRole.Role:
    return VehicleServer.person_get_role(PlayerServer.player_get_person())


## The player drove a trainset, looked at another as an observer and is back: it drives again,
## the driver aboard riding along
func test_back_in_the_cab_after_an_observer_visit_the_player_drives_again() -> void:
    await wait_idle_frames(SETTLE_FRAMES)
    var first:RID = _first.get_rid()
    var second:RID = _second.get_rid()
    var driver:RID = get_vehicle_driver(first)
    attach_driver_implementation(driver, IdleDriver.new())

    PlayerServer.player_take_over_vehicle(first)
    PlayerServer.player_enter_vehicle(second)
    assert_eq(_player_role(), VehiclePersonRole.VEHICLE_PERSON_ROLE_OBSERVER, "an observer in the other trainset")
    assert_true(DriverServer.vehicle_is_control_active(first), "the driver drives the one left")
    PlayerServer.player_enter_vehicle(first)

    assert_eq(PlayerServer.player_get_vehicle(), first)
    assert_eq(_player_role(), VehiclePersonRole.VEHICLE_PERSON_ROLE_DRIVER, "the player drives again")
    assert_eq(VehicleServer.person_get_role(driver), VehiclePersonRole.VEHICLE_PERSON_ROLE_OBSERVER, "the driver rides along")
    assert_eq(VehicleServer.person_get_cabin(driver), VehicleServer.person_get_cabin(PlayerServer.player_get_person()))
    assert_false(DriverServer.vehicle_is_control_active(first), "the player has the controls")
    attach_driver_implementation(driver, null)


## A gangway between two trainsets: the walk back from the one visited
func test_a_walk_back_through_a_gangway_after_an_observer_visit_gives_the_controls_back() -> void:
    await wait_idle_frames(SETTLE_FRAMES)
    var first:RID = _first.get_rid()
    var second:RID = _second.get_rid()
    var driver:RID = get_vehicle_driver(first)
    attach_driver_implementation(driver, IdleDriver.new())
    RailVehicleServer.coupler_attach(first, RailVehicleController.COUPLER_END_REAR, second,
            RailVehicleController.COUPLER_END_FRONT, RailVehicleController.COUPLING_FLAG_GANGWAY)

    PlayerServer.player_take_over_vehicle(first)
    PlayerServer.player_enter_vehicle(second)
    var person:RID = PlayerServer.player_get_person()
    assert_eq(PlayerServer.player_get_vehicle(), second)
    assert_eq(RailVehicleServer.person_change_cabin(person, RailVehicleServer.CABIN_CHANGE_FORWARD), OK, "through the gangway")

    assert_eq(PlayerServer.player_get_vehicle(), first, "the player is back in its vehicle")
    assert_eq(_player_role(), VehiclePersonRole.VEHICLE_PERSON_ROLE_DRIVER, "and drives it")
    assert_eq(VehicleServer.person_get_cabin(driver), VehicleServer.person_get_cabin(person), "the driver rides along")
    attach_driver_implementation(driver, null)


## What the player drove is let go of with the visit: nothing is given back for it
func test_a_trainset_let_go_is_not_driven_again_on_return() -> void:
    await wait_idle_frames(SETTLE_FRAMES)
    var first:RID = _first.get_rid()
    var second:RID = _second.get_rid()

    PlayerServer.player_take_over_vehicle(first)
    PlayerServer.player_enter_vehicle(second)
    PlayerServer.player_leave_vehicle()
    PlayerServer.player_enter_vehicle(first)

    assert_eq(_player_role(), VehiclePersonRole.VEHICLE_PERSON_ROLE_OBSERVER)


## Taking the visited trainset over makes it the one driven
func test_a_trainset_taken_over_after_a_visit_is_the_one_driven() -> void:
    await wait_idle_frames(SETTLE_FRAMES)
    var first:RID = _first.get_rid()
    var second:RID = _second.get_rid()

    PlayerServer.player_take_over_vehicle(first)
    PlayerServer.player_enter_vehicle(second)
    PlayerServer.player_take_over_vehicle(second)
    PlayerServer.player_enter_vehicle(first)

    assert_eq(PlayerServer.player_get_vehicle(), first)
    assert_eq(_player_role(), VehiclePersonRole.VEHICLE_PERSON_ROLE_OBSERVER, "second is the one driven now")


## A player who only looked at a trainset has nothing to take back from it
func test_an_observer_stays_an_observer_between_trainsets() -> void:
    await wait_idle_frames(SETTLE_FRAMES)
    var first:RID = _first.get_rid()
    var second:RID = _second.get_rid()

    PlayerServer.player_enter_vehicle(first)
    PlayerServer.player_enter_vehicle(second)
    PlayerServer.player_enter_vehicle(first)

    assert_eq(_player_role(), VehiclePersonRole.VEHICLE_PERSON_ROLE_OBSERVER)
