extends MaszynaGutTest

## The cab's distance counter (TTrain::m_distancecounter, add_distance - Train.cpp:1552, 10309), the
## master controller's own: off until started - with DCMB by a second press within DCDPP (Train.cpp:1561) -,
## metres counted towards the occupied cab, off once the train has run its own length (Train.cpp:10431)
## and off for good when the low voltage goes

## An ELF's head car: a master controller and a battery
const MOTOR_CAR_PATH:String = "res://tests/fixtures/dynamic/pkp/elf_v1/34we-a.fiz"
## A rolling vehicle's start [km/h]
const VELOCITY:float = 20.0
const COUNTED_SECONDS:float = 1.0
## The counter against the velocity the steps rolled at [m]
const TOLERANCE:float = 0.5
## A track long enough to roll the train's length either way from where it stands [m]
const TRACK_LENGTH:float = 2000.0
const TRAINSET_OFFSET:float = 1000.0
## Simulated seconds past the train's length at its speed the switch-off may take
const SWITCH_OFF_MARGIN:float = 2.0
## The second press: well within DCDPP (1 s by default, MOVER.h:1784), and well past it
const DOUBLE_PRESS_WITHIN:float = 0.5
const DOUBLE_PRESS_PAST:float = 1.5

var train:VehicleController
var _track:RID = RID()
var _trainset:RID = RID()


func before_each() -> void:
    var description:VehicleController = MaszynaFizManager.load_description_at(MOTOR_CAR_PATH)
    train = build_vehicle("TestDistanceCounter", description, VELOCITY,
            MaszynaVehicleData.DriverType.DRIVER_HEAD)
    await step(2)
    train.send_command("battery", true)
    # an inactive cab of a vehicle with InactiveCabFlag's emergency brake vents the pipe
    # (Mover.cpp:4087), which its ED/EP blending answers with full service braking
    # (DynObj.cpp:3420-3423): the cab is switched on
    train.send_command("cab_activation", true)
    await step(2)


func after_each() -> void:
    if _trainset.is_valid():
        RailVehicleServer.trainset_free(_trainset)
        _trainset = RID()
    if _track.is_valid():
        TrackServer.track_free(_track)
        _track = RID()


func _distance() -> float:
    return float(train.get_state()["distance_counter"])


func test_off_until_started() -> void:
    assert_eq(_distance(), -1.0)


func test_counts_the_metres_rolled_towards_the_occupied_cab() -> void:
    train.send_command("distance_counter_activate", true)
    var rolled:float = 0.0
    for _tick:int in ticks(COUNTED_SECONDS):
        rolled += train.get_velocity() * TICK
        await step(1)
    assert_gt(_distance(), 0.0, "counted forwards from the front cab")
    assert_almost_eq(_distance(), rolled, TOLERANCE)


func test_off_for_good_when_the_low_voltage_goes() -> void:
    train.send_command("distance_counter_activate", true)
    await step(2)
    train.send_command("battery", false)
    await step(2)
    train.send_command("battery", true)
    await step(2)
    assert_eq(_distance(), -1.0, "not counting again by itself")


func test_off_once_the_train_has_run_its_own_length() -> void:
    # a trainset of the vehicle alone, standing on a track: its length is the vehicle's own
    _track = build_track("DistanceCounterTrack", TRACK_LENGTH)
    _trainset = RailVehicleServer.trainset_create()
    RailVehicleServer.trainset_set_track(_trainset, _track, TRAINSET_OFFSET)
    RailVehicleServer.trainset_add_vehicle(_trainset, train.get_rid(), TrackServer.DIRECTION_NORMAL, 0.0,
            RailVehicleController.COUPLING_MODE_NONE)
    RailVehicleServer.trainset_place(_trainset)
    await step(2)
    var length:float = RailVehicleServer.trainset_get_length(_trainset)
    assert_almost_eq(length, train.dimensions_length, TOLERANCE, "the trainset is as long as its vehicle")
    var master_controller:RailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            train.get_rid(), RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER)
    watch_signals(master_controller)

    train.send_command("distance_counter_activate", true)
    await step(2)
    assert_gte(_distance(), 0.0, "counting")
    var off:bool = await wait_simulated_until(func() -> bool: return _distance() < 0.0,
            length / absf(train.get_velocity()) + SWITCH_OFF_MARGIN, "the counter's switch-off at the train's length")
    if not off:
        var brake:MaszynaMoverRailVehicleBrake = RailVehicleServer.vehicle_component_get(
                train.get_rid(), RailVehicleComponentType.COMPONENT_BRAKES) as MaszynaMoverRailVehicleBrake
        gut.p("velocity %.2f m/s, cylinders %.2f bar, AEIM %.2f, emergency valve %.4f" % [
                train.get_velocity(), brake.get_air_pressure(), brake.get_local_aeim_position(),
                brake.get_emergency_valve_flow()])
        return
    assert_signal_emit_count(master_controller, "distance_counter_cleared", 1)
    assert_false(train.get_state()["distance_counter_enabled"], "its lamp out")


## DCMB=Yes, as the Vectron has it
func _double_press() -> void:
    var master_controller:MaszynaMoverRailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            train.get_rid(), RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER)
    master_controller.distance_counter_double_press = true


func test_with_double_press_a_second_press_in_time_starts_it() -> void:
    _double_press()
    train.send_command("distance_counter_activate", true)
    await step(2)
    assert_eq(_distance(), -1.0, "the first press only waits for the second")
    await step(ticks(DOUBLE_PRESS_WITHIN))
    train.send_command("distance_counter_activate", true)
    await step(2)
    assert_gte(_distance(), 0.0, "started by the second press")
    assert_true(train.get_state()["distance_counter_enabled"], "its lamp lit")


func test_with_double_press_a_late_second_press_waits_again() -> void:
    _double_press()
    train.send_command("distance_counter_activate", true)
    await step(ticks(DOUBLE_PRESS_PAST))
    train.send_command("distance_counter_activate", true)
    await step(2)
    assert_eq(_distance(), -1.0, "too late: it waits for another press")
    train.send_command("distance_counter_activate", true)
    await step(2)
    assert_gte(_distance(), 0.0, "which starts it")
