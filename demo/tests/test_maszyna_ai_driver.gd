extends MaszynaGutTest

## The original's driver (MaszynaAIDriver) as DriverServer runs it

const Order = MaszynaAIDriver.Order
## Simulated seconds an order takes to be carried out: the driver's next update, a standing driver's
## reaction time away at most (MaszynaAIDriver.PREPARE_TIME)
const DRIVER_UPDATE:float = MaszynaAIDriver.PREPARE_TIME + TICK
## A water heater that switches itself off at this [C] (HeaterMaxTemperature)
const WATER_HEATER_MAX_TEMPERATURE:float = 60.0
const SM42:VehicleController = preload("res://tests/fixtures/sm42_vehicle.tres")
## A wagon whose doors passengers open and close by hand (OpenCtrl=CloseCtrl=Passenger)
const WAGON_PATH:String = "res://tests/fixtures/test_wagon.fiz"
## The wagon's battery [V], for its doors' low voltage
const WAGON_BATTERY_VOLTAGE:float = 24.0
## Doors that stay open until they are closed (no DoorStayOpen: no auto_timer, Mover.cpp:8780)
const DOORS_STAY_OPEN:float = -1.0
const SHUNT_SPEED:float = 40.0
## What a moving train starts with [km/h]
const STARTING_SPEED:float = 10.0
## The track every driver's vehicle stands on, and where [m]: off the tracks a vehicle is in no
## trainset, whose type the driver reads (RailVehicleServer.trainset_get_type())
const TRACK_NAME:String = "AIDriverTrack"
const TRACK_LENGTH:float = 5000.0
const TRACK_OFFSET:float = 2500.0

var _track:RID



func before_each() -> void:
    _track = build_track(TRACK_NAME, TRACK_LENGTH)


func after_each() -> void:
    TrackServer.track_free(_track)


## A vehicle of `description` with a driver at its front cab, standing on the track
func _build_on_track(vehicle_id:String, description:VehicleController) -> VehicleController:
    var train:VehicleController = build_vehicle(vehicle_id, description, 0.0, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    RailVehicleServer.vehicle_set_track(train.get_rid(), _track, TRACK_OFFSET, TrackServer.DIRECTION_NORMAL)
    return train

func test_a_driver_state_comes_from_its_implementation() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var driver:RID = _create_driver(ai)
    var bare:RID = _create_driver(DriverImplementation.new())

    assert_true(DriverServer.driver_get_state(driver).waiting_for_orders)
    assert_null(DriverServer.driver_get_state(bare), "an implementation without a state of its own, no state")

    DriverServer.driver_send_command(driver, DriverCommand.create("ShuntVelocity", 40.0, -1.0))

    var state:DriverState = DriverServer.driver_get_state(driver)
    assert_false(state.waiting_for_orders)
    assert_eq(state.task, tr("Start the engine"), "the order it took up, as the player reads it")


func test_shunt_velocity_starts_the_engine_and_then_shunts() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var driver:RID = _create_driver(ai)

    DriverServer.driver_send_command(driver, DriverCommand.create("ShuntVelocity", 40.0, -1.0))

    var state:Dictionary = get_driver_internal_state(driver)
    assert_eq(state["orders"], PackedInt32Array([Order.WAIT_FOR_ORDERS, Order.PREPARE_ENGINE, Order.SHUNT]))
    assert_eq(state["order"], Order.PREPARE_ENGINE, "the engine first")
    assert_eq(state["shunt_velocity"], 40.0)
    assert_false(state["stop_here"])


func test_set_velocity_zero_keeps_it_standing_and_a_speed_makes_it_a_train() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var driver:RID = _create_driver(ai)

    DriverServer.driver_send_command(driver, DriverCommand.create("SetVelocity", 0.0, 0.0))
    assert_true(get_driver_internal_state(driver)["stop_here"])
    assert_eq(get_driver_internal_state(driver)["orders"], PackedInt32Array([Order.WAIT_FOR_ORDERS]), "no order for a stop")

    DriverServer.driver_send_command(driver, DriverCommand.create("SetVelocity", 60.0, 40.0))
    var state:Dictionary = get_driver_internal_state(driver)
    assert_eq(state["orders"], PackedInt32Array([Order.WAIT_FOR_ORDERS, Order.PREPARE_ENGINE, Order.OBEY_TRAIN]))
    assert_eq(state["velocity"], 60.0)
    assert_eq(state["velocity_next"], 40.0)


func test_no_timetable_means_shunting() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var driver:RID = _create_driver(ai)

    DriverServer.driver_send_command(driver, DriverCommand.create("Timetable:none", 30.0, 0.0))

    var state:Dictionary = get_driver_internal_state(driver)
    assert_eq(state["timetable"], RID(), "no timetable")
    assert_eq(state["orders"], PackedInt32Array([Order.WAIT_FOR_ORDERS, Order.PREPARE_ENGINE, Order.SHUNT]))
    assert_eq(state["order_position"], 1, "a speed starts it at the first order")
    assert_eq(state["velocity"], 30.0)


## A timetable sent from a place turns the driver towards it (Driver.cpp:5008-5023) - the world's
## origin too: l053_poludnie turns its EN57 at Debica with `putvalues ... 0 0 0 Timetable:...`, and
## taken for no place the unit stood facing away from the signal it was let go by (#526)
func test_a_timetable_from_the_worlds_origin_turns_the_driver_towards_it() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var driver:RID = _create_driver(ai)

    DriverServer.driver_send_command(driver, DriverCommand.create_from("Timetable:none", 30.0, 0.0, Vector3.ZERO))

    assert_eq(get_driver_internal_state(driver)["direction_order"], -1, "towards the origin, behind it")


## A trainset's timetable comes from no place: the driver keeps the way it faces
func test_a_timetable_from_no_place_keeps_the_way() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var driver:RID = _create_driver(ai)

    DriverServer.driver_send_command(driver, DriverCommand.create("Timetable:none", 30.0, 0.0))

    assert_eq(get_driver_internal_state(driver)["direction_order"], 1, "the way its cab faces")


func test_shunt_with_nothing_coupled_stands() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var driver:RID = _create_driver(ai)

    DriverServer.driver_send_command(driver, DriverCommand.create("Shunt", 0.0, 0.0))

    var state:Dictionary = get_driver_internal_state(driver)
    assert_true(state["stop_here"], "nothing on either side: it stands")
    assert_eq(state["velocity"], 0.0)
    assert_eq(state["vehicle_count"], 0)
    assert_true(Order.SHUNT in state["orders"])


func test_a_putvalues_order_reaches_the_activators_driver() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var driver:RID = _create_driver(ai)
    var vehicle:RID = VehicleServer.person_get_vehicle(driver)
    var action:MaszynaVehicleCommandAction = MaszynaVehicleCommandAction.new()
    action.command = "Radio_channel"
    action.value1 = 4.0
    var event:RID = ScenarioEventServer.event_create()
    ScenarioEventServer.event_attach_action(event, action)

    ScenarioEventServer.event_queue(event, vehicle)
    # an event of no delay runs on the clock's next step
    if not await wait_simulated_until(func() -> bool: return not ScenarioEventServer.event_is_queued(event), TICK,
            "the event run"):
        return

    assert_eq(get_driver_internal_state(driver)["radio_channel"], 4)
    ScenarioEventServer.event_free(event)


func test_the_engine_is_prepared_and_released_through_the_cab() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = _build_on_track("AIDriverCabTest", SM42)
    var vehicle:RID = train.get_rid()
    # a cab with no controls of its own: every catalog control is there unmodelled
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, ai)

    DriverServer.driver_send_command(driver, DriverCommand.create("Prepare_engine", 1.0, 0.0))
    if not await wait_simulated_until(func() -> bool: return train.get_state()["battery_enabled"], DRIVER_UPDATE,
            "the battery switched on by the driver"):
        return
    assert_true(train.get_state()["battery_enabled"], "the battery is switched on")
    assert_eq(CabinSystem.get_control(RailVehicleServer.vehicle_get_cabin(vehicle, RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT), &"battery_sw"), true, "by its switch in the cab")

    DriverServer.driver_send_command(driver, DriverCommand.create("Prepare_engine", 0.0, 0.0))
    if not await wait_simulated_until(func() -> bool: return not train.get_state()["battery_enabled"], DRIVER_UPDATE,
            "the battery switched off by the driver"):
        return
    assert_false(train.get_state()["battery_enabled"], "put away, the battery is off")
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)


## FINDINGS.md 2026-09-29: EP07-329's line breaker tripped at a switch and the driver, taking the
## engine for ready still, rolled on without power - the consist's state is what takes it away
func test_the_trainset_shows_a_powered_vehicles_line_breaker_open() -> void:
    var train:VehicleController = _build_on_track("AIDriverBreakerTest", SM42)
    var trainset:MaszynaDriverTrainset = MaszynaDriverTrainset.new()

    trainset.update(train.get_rid(), 1, true)

    assert_false(train.get_state()["main_switch_enabled"], "a cold engine's line breaker is open")
    assert_true(trainset.line_breaker_open, "and the trainset's state shows it")


## reports#79: a second engine joined by the control line, cold, keeps the hint to close the line
## breaker after the driver's own is closed (IsAnyLineBreakerOpen, driverhints.cpp:370-379); the
## hint to open it is about the controlling vehicle alone (driverhints.cpp:381-391)
func test_the_line_breaker_hint_stays_while_an_engine_under_control_has_it_open() -> void:
    var train:VehicleController = _build_on_track("AIDriverOwnBreakerTest", SM42)
    var vehicle:RID = train.get_rid()
    var other:RID = build_vehicle("AIDriverOtherBreakerTest", SM42).get_rid()
    # the driver starts the engine through the cab, a cab whose every control is there unmodelled
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    DriverServer.driver_send_command(driver, DriverCommand.create("Prepare_engine", 1.0, 0.0))
    var started:bool = await wait_simulated_until(func() -> bool: return train.get_state()["main_switch_enabled"],
            MaszynaStartupTest.STEP_TIMEOUT, "the driver's own line breaker closed")
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)
    if not started:
        return
    RailVehicleServer.coupler_attach(vehicle, RailVehicleController.COUPLER_END_REAR, other,
            RailVehicleController.COUPLER_END_FRONT,
            RailVehicleController.COUPLING_FLAG_COUPLER | RailVehicleController.COUPLING_FLAG_CONTROL)
    var situation:MaszynaDriverTraction.Situation = MaszynaDriverTraction.Situation.new()
    situation.vehicle = vehicle
    situation.controlling = vehicle
    situation.trainset = MaszynaDriverTrainset.new()

    situation.trainset.update(vehicle, 1, true)

    assert_true(situation.trainset.line_breaker_open, "the other engine's line breaker is open")
    assert_false(MaszynaDriverHints.is_done(situation, MaszynaDriverHints.Hint.LINE_BREAKER_CLOSE, 0.0),
            "so the hint to close it stays")
    assert_false(MaszynaDriverHints.is_done(situation, MaszynaDriverHints.Hint.LINE_BREAKER_OPEN, 0.0),
            "the hint to open it reads the driver's own, closed")


## en57akm-1642 stood forever, its controller stepped to zero every frame: MAIN_CIRCUIT_GROUND_RESET
## sent ground_relay_reset to the occupied cab, which has no engine and no such command on an EMU's
## control car - the relay actually on the motor car (situation.controlling) never reset, so
## prepare() (maszyna_driver_traction.gd:152) kept finding it open and re-cueing the hint forever
func test_main_circuit_ground_reset_targets_the_controlling_vehicle_not_the_occupied_one() -> void:
    assert_eq(MaszynaDriverHintsCore.command_device(MaszynaDriverHints.Hint.MAIN_CIRCUIT_GROUND_RESET),
            MaszynaDriverHintsCore.DEVICE_CONTROLLING,
            "the ground relay is the controlling vehicle's engine - an occupied control car may have no engine at all")


## The ground relay's reset was hinted with no key beside it: the motor overload relay's button resets
## it as well (FuseOn(), Mover.cpp:6988), on the car under control, so the hint shows that one's key
func test_main_circuit_ground_reset_is_hinted_on_the_motor_overload_relay_button() -> void:
    assert_eq(MaszynaDriverHints.CONTROLS[MaszynaDriverHints.Hint.MAIN_CIRCUIT_GROUND_RESET],
            MaszynaDriverHints.CONTROLS[MaszynaDriverHints.Hint.TRACTION_MOTOR_OVERLOAD_RESET],
            "the ground relay's reset by the fuse_bt key")


## reports#80: the doors passengers close by hand are closed on a player's train too, once its engine
## is set past idle or it moves (control_doors(), Driver.cpp:6545-6566; Doors(), Driver.cpp:4396-4411)
## - left open, they held the station dispatch for ever
func test_a_players_train_closes_the_doors_passengers_close_set_past_idle() -> void:
    var train:VehicleController = _build_on_track("AIDriverDoorsTest", SM42)
    var vehicle:RID = train.get_rid()
    var wagon:VehicleController = build_vehicle("AIDriverDoorsWagon", MaszynaFizManager.load_description_at(WAGON_PATH))
    # the wagon behind the engine, their buffers touching
    RailVehicleServer.vehicle_set_track(wagon.get_rid(), _track, TRACK_OFFSET
            - (VehicleServer.vehicle_get_dimensions(vehicle).z + VehicleServer.vehicle_get_dimensions(wagon.get_rid()).z) / 2.0,
            TrackServer.DIRECTION_NORMAL)
    await wait_idle_frames(2)
    train.couple(wagon, RailVehicleController.COUPLER_END_REAR, RailVehicleController.COUPLER_END_FRONT,
            RailVehicleController.COUPLING_FLAG_COUPLER)
    # the wagon's doors work on its low voltage (DoorVoltage=24), which the fixture has no battery for
    var power_supply:RailVehiclePowerSupply = RailVehicleServer.vehicle_component_get(
            wagon.get_rid(), RailVehicleComponentType.COMPONENT_POWER_SUPPLY) as RailVehiclePowerSupply
    power_supply.battery_voltage = WAGON_BATTERY_VOLTAGE
    power_supply.apply_config()
    VehicleServer.vehicle_send_command(wagon.get_rid(), "battery", true)
    var doors:RailVehicleDoors = VehicleServer.vehicle_component_get(
            wagon.get_rid(), VehicleComponentType.COMPONENT_DOORS) as RailVehicleDoors
    # open until closed, as the report's Bd4: the fixture's close by themselves (DoorStayOpen)
    doors.open_time = DOORS_STAY_OPEN
    doors.apply_config()
    VehicleServer.vehicle_send_command(wagon.get_rid(), "doors_left_local", true)
    # the engine started by the driver through the cab, a cab whose every control is there unmodelled
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, MaszynaAIDriver.new())
    DriverServer.driver_send_command(driver, DriverCommand.create("Prepare_engine", 1.0, 0.0))
    var ready:bool = await wait_simulated_until(
            func() -> bool: return get_driver_internal_state(driver)["engine_active"] and doors.get_left_open(),
            MaszynaStartupTest.STEP_TIMEOUT, "the engine ready and the wagon's left doors open")
    if ready:
        # the player takes it over and sets the engine past idle, standing
        PlayerServer.player_take_over_vehicle(vehicle)
        VehicleServer.vehicle_send_command(vehicle, "main_controller_increase")
        ready = await wait_simulated_until(func() -> bool: return not doors.get_left_open(),
                MaszynaAIDriver.PREPARE_TIME + doors.close_delay + doors.max_shift / doors.close_speed + TICK,
                "the wagon's left doors closed")
    PlayerServer.player_leave_vehicle()
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)
    if not ready:
        return
    assert_false(doors.get_left_open(), "the player's train closes them, its engine set past idle")


func test_a_driver_not_in_control_touches_nothing() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = _build_on_track("AIDriverControlTest", SM42)
    var vehicle:RID = train.get_rid()
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    assert_false(DriverServer.vehicle_is_control_active(vehicle), "nobody drives a vehicle without a driver")
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, ai)
    assert_true(DriverServer.vehicle_is_control_active(vehicle), "its driver drives it")

    # a player in the cab (Player)
    PlayerServer.player_take_over_vehicle(vehicle)
    DriverServer.driver_send_command(driver, DriverCommand.create("Prepare_engine", 1.0, 0.0))
    if not await wait_simulated_until(func() -> bool: return _hinted(driver, MaszynaDriverHints.Hint.BATTERY_ON),
            DRIVER_UPDATE, "the battery's hint"):
        return
    assert_false(train.get_state()["battery_enabled"], "the order is taken, the battery left alone")
    assert_eq(_hint_count(driver, MaszynaDriverHints.Hint.BATTERY_ON), 1,
            "the player is hinted to switch the battery on, once (cue_action(), driverhints.cpp:83)")

    PlayerServer.player_leave_vehicle()
    if not await wait_simulated_until(func() -> bool: return train.get_state()["battery_enabled"], DRIVER_UPDATE,
            "the battery switched on by the driver back in control"):
        return
    assert_true(train.get_state()["battery_enabled"], "back in control, it carries the order out")
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)


func test_a_player_gets_the_next_hint_once_one_is_done() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = _build_on_track("AIDriverHintTest", SM42)
    var vehicle:RID = train.get_rid()
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, ai)
    PlayerServer.player_take_over_vehicle(vehicle)
    DriverServer.driver_send_command(driver, DriverCommand.create("Prepare_engine", 1.0, 0.0))
    if not await wait_simulated_until(func() -> bool: return _hinted(driver, MaszynaDriverHints.Hint.BATTERY_ON),
            DRIVER_UPDATE, "the battery's hint"):
        return
    # the hints window shows the hint's key: its control, and the action of the cab binding it
    var battery_hint:Dictionary = {}
    for entry:Dictionary in get_driver_internal_state(driver)["hints"]:
        if entry["hint"] == MaszynaDriverHints.Hint.BATTERY_ON:
            battery_hint = entry
    assert_eq(battery_hint.get("control"), &"battery_sw", "the battery hint is about the battery switch")
    var cab_logic:CabinLogic = CabinSystem.vehicle_get_cab_logic(vehicle)
    assert_eq(cab_logic.get_action(battery_hint.get("control", &""), battery_hint.get("gesture", CabinLogic.Gesture.PRESS)),
            &"battery_toggle", "whose key is the battery's")
    assert_eq(cab_logic.get_action(MaszynaCabinMainSwitch.KEY, CabinLogic.Gesture.PRESS), &"main_switch_toggle",
            "the line breaker's key is M's, whatever switches the cab has")
    assert_eq(cab_logic.get_action(&"mainctrl", CabinLogic.Gesture.INCREASE), &"main_controller_increase",
            "a knob's increase has its own key")
    assert_eq(cab_logic.get_action(&"sand_bt", CabinLogic.Gesture.PRESS), &"", "and a control without a key has none")

    CabinSystem.act(RailVehicleServer.vehicle_get_driver_cabin(vehicle), &"battery_sw", &"toggle", true)
    if not await wait_simulated_until(func() -> bool: return not _hinted(driver, MaszynaDriverHints.Hint.BATTERY_ON),
            DRIVER_UPDATE, "the battery's hint gone"):
        return

    assert_true(train.get_state()["battery_enabled"], "the player switched the battery on")
    assert_false(_hinted(driver, MaszynaDriverHints.Hint.BATTERY_ON), "its hint is gone")
    assert_true(_hinted(driver, MaszynaDriverHints.Hint.OIL_PUMP_ON), "the diesel's oil pump stays hinted")
    var engine:RailVehicleDieselEngine = VehicleServer.vehicle_component_get(
            vehicle, VehicleComponentType.COMPONENT_ENGINE) as RailVehicleDieselEngine
    assert_false(engine.get_oil_pump_enabled(), "and left for the player")
    PlayerServer.player_leave_vehicle()
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)


## A pump the vehicle starts by itself needs no hint (driverhints.cpp:198) - the operator's report of
## 2026-10-06, "Switch on fuel pump" hanging for good
func test_a_pump_not_switched_by_hand_is_never_hinted() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = _build_on_track("AIDriverPumpHintTest", SM42)
    var vehicle:RID = train.get_rid()
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var engine:RailVehicleDieselEngine = VehicleServer.vehicle_component_get(
            vehicle, VehicleComponentType.COMPONENT_ENGINE) as RailVehicleDieselEngine
    engine.fuel_pump_start_mode = RailVehicleController.START_MODE_AUTOMATIC
    engine.oil_pump_start_mode = RailVehicleController.START_MODE_MANUAL
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, ai)
    PlayerServer.player_take_over_vehicle(vehicle)
    DriverServer.driver_send_command(driver, DriverCommand.create("Prepare_engine", 1.0, 0.0))
    if not await wait_simulated_until(func() -> bool: return _hinted(driver, MaszynaDriverHints.Hint.BATTERY_ON),
            DRIVER_UPDATE, "the battery's hint"):
        return

    assert_false(engine.get_fuel_pump_enabled(), "the fuel pump is off")
    assert_false(_hinted(driver, MaszynaDriverHints.Hint.FUEL_PUMP_ON), "but it starts by itself: no hint")
    assert_true(_hinted(driver, MaszynaDriverHints.Hint.OIL_PUMP_ON), "the oil pump, switched by hand, is hinted")
    PlayerServer.player_leave_vehicle()
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)


## PrepareHeating() (Driver.cpp:5032-5085): a diesel whose water heater switches itself off is
## always heated - the player is hinted to start the water pump first, and nothing is touched
func test_a_diesel_with_a_water_heater_is_hinted_its_water_pump() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = _build_on_track("AIDriverHeatingHintTest", SM42)
    var vehicle:RID = train.get_rid()
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var engine:RailVehicleDieselEngine = VehicleServer.vehicle_component_get(
            vehicle, VehicleComponentType.COMPONENT_ENGINE) as RailVehicleDieselEngine
    engine.cooling_heater_max_temperature = WATER_HEATER_MAX_TEMPERATURE
    engine.water_pump_start_mode = RailVehicleController.START_MODE_MANUAL
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, ai)
    PlayerServer.player_take_over_vehicle(vehicle)
    DriverServer.driver_send_command(driver, DriverCommand.create("Prepare_engine", 1.0, 0.0))
    if not await wait_simulated_until(func() -> bool: return _hinted(driver, MaszynaDriverHints.Hint.WATER_PUMP_ON),
            DRIVER_UPDATE, "the water pump's hint"):
        return

    assert_true(_hinted(driver, MaszynaDriverHints.Hint.WATER_PUMP_BREAKER_ON), "the water pump's breaker first")
    assert_true(_hinted(driver, MaszynaDriverHints.Hint.WATER_PUMP_ON), "then the water pump")
    assert_false(engine.get_water_pump_enabled(), "left for the player")
    PlayerServer.player_leave_vehicle()
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)


func test_a_driver_created_for_a_vehicle_a_player_drives_touches_nothing() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = _build_on_track("AIDriverLateDriverTest", SM42)
    var vehicle:RID = train.get_rid()
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var driver:RID = get_vehicle_driver(vehicle)
    # the player takes the cab while the scenery still loads, before the drivers are built
    PlayerServer.player_take_over_vehicle(vehicle)
    attach_driver_implementation(driver, ai)
    assert_false(DriverServer.vehicle_is_control_active(vehicle), "the player drives it, not its new driver")

    DriverServer.driver_send_command(driver, DriverCommand.create("Prepare_engine", 1.0, 0.0))
    # the driver's next update, which leaves the battery alone
    await step(ticks(MaszynaAIDriver.PREPARE_TIME))
    assert_false(train.get_state()["battery_enabled"], "the order is taken, the battery left alone")

    PlayerServer.player_leave_vehicle()
    if not await wait_simulated_until(func() -> bool: return train.get_state()["battery_enabled"], DRIVER_UPDATE,
            "the battery switched on by the driver, the player gone"):
        return
    assert_true(train.get_state()["battery_enabled"], "the player gone, it carries the order out")
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)


func test_the_driver_reads_its_trainset() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = _build_on_track("AIDriverTrainsetTest", SM42)
    var vehicle:RID = train.get_rid()
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, ai)

    # on its first update, at once on attaching
    if not await wait_simulated_until(
            func() -> bool: return not get_driver_internal_state(driver)["trainset_vehicles"].is_empty(),
            TICK, "the driver's trainset read"):
        return

    var state:Dictionary = get_driver_internal_state(driver)
    var alone:Array[RID] = [vehicle]
    assert_eq(state["trainset_vehicles"], alone, "a vehicle on its own is its whole trainset")
    assert_eq(state["trainset_mass"], float(train.get_state()["mass_total"]))
    assert_almost_eq(state["trainset_gravity_acceleration"], 0.0, 0.0001, "on the flat nothing pulls")


func test_a_new_driver_is_told_to_drive_the_way_it_faces() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var driver:RID = _create_driver(ai)

    var state:Dictionary = get_driver_internal_state(driver)
    assert_ne(state["direction_order"], 0, "never told to drive no way (Driver.cpp:1872)")
    assert_eq(state["direction_order"], state["direction"])



## A train that starts moving is driven the way it moves, whichever way its driver's cab faces - a
## locomotive reversed at the head of its train moves backwards and pulls it on (DirectionInitial(),
## Driver.cpp:2612-2622)
func test_a_driver_of_a_moving_train_drives_the_way_it_moves() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = build_vehicle(
            "AIDriverMovingTest", SM42, -STARTING_SPEED, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    var vehicle:RID = train.get_rid()
    RailVehicleServer.vehicle_set_track(vehicle, _track, TRACK_OFFSET, TrackServer.DIRECTION_NORMAL)
    await step(2)
    assert_lt(VehicleServer.vehicle_get_velocity(vehicle), 0.0, "moving backwards, the cab at its front")
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, ai)

    var state:Dictionary = get_driver_internal_state(driver)
    assert_eq(state["direction"], -1, "the way it moves")
    assert_eq(state["direction_order"], -1)
    attach_driver_implementation(driver, null)

func test_taking_control_back_takes_the_way_of_the_cab_left() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = _build_on_track("AIDriverTakeoverTest", SM42)
    var vehicle:RID = train.get_rid()
    # a cab with no controls of its own: every catalog control is there unmodelled
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, ai)
    PlayerServer.player_take_over_vehicle(vehicle)
    var cabin:RID = RailVehicleServer.vehicle_get_driver_cabin(vehicle)
    # the player puts the reverser backwards and leaves the vehicle
    CabinSystem.act(cabin, MaszynaDriverHints.REVERSER, &"decrease")
    var left_with:int = int(train.get_state()["direction"])

    PlayerServer.player_leave_vehicle()

    var way:int = get_driver_internal_state(driver)["direction"]
    var cab_active:int = int(train.get_state()["cabin"])
    assert_eq(left_with, -1, "the player left the reverser backwards")
    assert_ne(cab_active, 0, "the driver switches its cab on")
    assert_eq(way, cab_active, "standing, the driver drives the way of the cab")
    assert_eq(int(train.get_state()["direction"]), way * cab_active, "and puts the reverser that way")
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)


## FINDINGS.md 2026-10-06: on Stary Jawor the player changed the cab to drive back to an open dwarf
## and the driving aid kept reading the way left - the player's reverser turns the driver
## (DirectionChange(), Train.cpp:2670-2842)
func test_a_players_reverser_turns_the_driver() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = _build_on_track("AIDriverReverserTest", SM42)
    var vehicle:RID = train.get_rid()
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, ai)
    PlayerServer.player_take_over_vehicle(vehicle)
    var cabin:RID = RailVehicleServer.vehicle_get_driver_cabin(vehicle)
    VehicleServer.vehicle_send_command(vehicle, "cab_activation", true)
    var cab_active:int = int(train.get_state()["cabin"])
    var way:int = get_driver_internal_state(driver)["direction"]

    # the reverser stepped all the way against the way the driver drives
    while not int(train.get_state()["direction"]) == -way * cab_active:
        var before:int = int(train.get_state()["direction"])
        CabinSystem.act(cabin, MaszynaDriverHints.REVERSER, &"decrease" if way * cab_active > 0 else &"increase")
        if int(train.get_state()["direction"]) == before:
            break

    assert_ne(cab_active, 0, "the cab is on")
    assert_eq(int(train.get_state()["direction"]), -way * cab_active, "the player set the reverser the other way")
    assert_eq(get_driver_internal_state(driver)["direction"], -way, "and the driver drives that way")
    PlayerServer.player_leave_vehicle()
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)


## FINDINGS.md 2026-10-06: the driver took the way of the cab left on a cab change, one change late -
## it read the active cab before the new one was switched on (TTrain::CabChange(), Train.cpp:10335)
func test_a_players_cab_change_turns_the_driver_the_way_of_the_new_cab() -> void:
    var ai:MaszynaAIDriver = MaszynaAIDriver.new()
    var train:VehicleController = _build_on_track("AIDriverCabChangeTest", SM42)
    var vehicle:RID = train.get_rid()
    var controls:MaszynaCabinControls = MaszynaCabinControls.new()
    CabinSystem.vehicle_attach_cab_logic(
            vehicle, MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return controls))
    var driver:RID = get_vehicle_driver(vehicle)
    attach_driver_implementation(driver, ai)
    PlayerServer.player_take_over_vehicle(vehicle)
    VehicleServer.vehicle_send_command(vehicle, "cab_activation", true)
    CabinSystem.act(RailVehicleServer.vehicle_get_driver_cabin(vehicle), MaszynaDriverHints.REVERSER, &"increase")
    var way:int = get_driver_internal_state(driver)["direction"]

    RailVehicleServer.person_change_cabin(PlayerServer.player_get_person(), RailVehicleServer.CABIN_CHANGE_BACKWARD)

    var absolute:int = int(train.get_state()["direction_absolute"])
    assert_eq(absolute, -way, "the new cab, its reverser forward, drives the other way")
    assert_eq(get_driver_internal_state(driver)["direction"], absolute, "and so does the driver at once")
    PlayerServer.player_leave_vehicle()
    attach_driver_implementation(driver, null)
    CabinSystem.vehicle_attach_cab_logic(vehicle, null)


func test_a_turn_forgets_the_stop_of_a_signal_passed() -> void:
    var vehicle:RID = _build_on_track("RouteTurnTest", SM42).get_rid()
    var trainset:MaszynaDriverTrainset = MaszynaDriverTrainset.new()
    var route:MaszynaDriverRoute = MaszynaDriverRoute.new()
    var timetable:MaszynaDriverTimetable = MaszynaDriverTimetable.new()
    trainset.update(vehicle, 1, true)
    route.update(vehicle, Order.SHUNT, false, SHUNT_SPEED, 0.0, MaszynaDriverSpeed.EASY_ACCELERATION,
            MaszynaDriverSpeed.NO_LIMIT, trainset, timetable, 0.0, SHUNT_SPEED, 0.0, false, MaszynaDriverBraking.new(), false)
    # a signal at stop passed, behind it now
    route.signal_velocity_last = 0.0

    trainset.update(vehicle, -1, true)
    route.update(vehicle, Order.SHUNT, false, SHUNT_SPEED, 0.0, MaszynaDriverSpeed.EASY_ACCELERATION,
            MaszynaDriverSpeed.NO_LIMIT, trainset, timetable, 0.0, SHUNT_SPEED, 0.0, false, MaszynaDriverBraking.new(), false)

    assert_eq(route.signal_velocity_last, MaszynaDriverSpeed.NO_LIMIT,
            "turned, the stop of the signal passed does not hold it (Driver.cpp:520-524)")


## The person build_vehicle() seats at the controls of a vehicle of its own, driven by the implementation
func _create_driver(implementation:DriverImplementation) -> RID:
    var driver:RID = get_vehicle_driver(_build_on_track("AIDriverTest", null).get_rid())
    attach_driver_implementation(driver, implementation)
    return driver


## The driver's hints of `hint` (MaszynaAIDriver.get_internal_state()["hints"])
func _hint_count(driver:RID, hint:MaszynaDriverHints.Hint) -> int:
    var count:int = 0
    for entry:Dictionary in get_driver_internal_state(driver).get("hints", []):
        if entry["hint"] == hint:
            count += 1
    return count


func _hinted(driver:RID, hint:MaszynaDriverHints.Hint) -> bool:
    return _hint_count(driver, hint) > 0
