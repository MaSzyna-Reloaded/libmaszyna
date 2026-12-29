extends MaszynaGutTest

## The single light switches (leftlight_sw:, rearleftlight_sw:, ...) light the end of the cab the
## driver sits in and the far one, whether that cab is switched on or not (cab_to_end(),
## Train.h:220-227; OnCommand_headlighttoggleleft, Train.cpp:5267)

const SM42:VehicleController = preload("res://tests/fixtures/sm42_vehicle.tres")

var train: VehicleController


func before_each():
    train = build_vehicle("TestLightSwitches", SM42, 0.0, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    train.add_component(MaszynaMoverRailVehicleLighting.new())
    train.apply_configuration()
    await wait_idle_frames(2)


## docs/findings-archive.md 2026-10-06: a switch in the SU46's rear cab, switched off, lit the front
## end's lamps - the end was taken from the active cab
func test_the_rear_cab_lights_its_own_end_switched_off():
    VehicleServer.cabin_person_move(RailVehicleServer.vehicle_get_cabin(VehicleServer.person_get_vehicle(get_vehicle_driver(train.get_rid())), RailVehicleCabinKind.RAIL_VEHICLE_CABIN_REAR), get_vehicle_driver(train.get_rid()))
    assert_eq(int(train.get_state()["cabin"]), 0, "no cab switched on")

    train.send_command("light_switch", "right", true)
    train.send_command("light_switch", "rearleft", true)

    var state:Dictionary = train.get_state()
    assert_true(state["lights_rear_headlight_right_enabled"], "its own end's right lamp")
    assert_false(state["lights_front_headlight_right_enabled"], "not the front end's")
    assert_true(state["lights_front_headlight_left_enabled"], "the far end's left lamp")
    assert_false(state["lights_rear_headlight_left_enabled"], "not its own end's")


## The headlights dimmer (dimheadlights_sw:, Train.cpp:6146-6195) is the vehicle's: it holds what it
## was switched to, whichever simulation runs the vehicle
func test_the_headlights_dimmer_holds_what_it_was_switched_to():
    assert_false(train.get_state()["headlights_dimmed"], "not dimmed at first")

    train.send_command("headlights_dim", true)
    assert_true(train.get_state()["headlights_dimmed"])

    train.send_command("headlights_dim", false)
    assert_false(train.get_state()["headlights_dimmed"])


## A headlight and its red marker on one three-way switch (leftlight_sw: of a cab with no
## leftend_sw:, Train.cpp:5531, 5772): red lights the marker and puts the headlight out, white the
## other way round, off both
func test_a_three_way_switch_lights_white_or_red_never_both():
    train.send_command("light_switch_position_left", 1)
    var state:Dictionary = train.get_state()
    assert_true(state["lights_active_headlight_left_enabled"], "white lights the headlight")
    assert_eq(int(state["lights_active_left_position"]), 1)

    train.send_command("light_switch_position_left", -1)
    state = train.get_state()
    assert_false(state["lights_active_headlight_left_enabled"], "red puts the headlight out")
    assert_true(state["lights_active_redmarker_left_enabled"], "red lights the marker")
    assert_eq(int(state["lights_active_left_position"]), -1)

    train.send_command("light_switch_position_left", 0)
    state = train.get_state()
    assert_false(state["lights_active_headlight_left_enabled"])
    assert_false(state["lights_active_redmarker_left_enabled"])
    assert_eq(int(state["lights_active_left_position"]), 0)


## The right switch is its own: it leaves the left one and the upper headlight as they were
func test_a_three_way_switch_leaves_the_other_lights_alone():
    train.send_command("light_switch", "upper", true)
    train.send_command("light_switch_position_left", 1)
    train.send_command("light_switch_position_right", -1)

    var state:Dictionary = train.get_state()
    assert_true(state["lights_active_headlight_upper_enabled"], "the upper one stays")
    assert_eq(int(state["lights_active_left_position"]), 1)
    assert_eq(int(state["lights_active_right_position"]), -1)
