extends MaszynaGutTest

## Cabin layer (#94) on the REAL EP07-424 from td.scn with the player in the cab: cabin controls go
## through CabinSystem, whose callbacks are registered by MaszynaCabinLogic. The line breaker
## closes only after main_on_bt is held for InitialCtrlDelay and then released (Train.cpp:2976-3070,
## 6779-6827), while the vehicle-level "main_switch" command still acts immediately and returns its
## result (#43).

## EP07-424 of td.scn on a cut of its line, with the EP07's own .fiz and .mmd (demo/tests/fixtures)
const FIXTURES_GAME_DIR:String = "res://tests/fixtures"
const SCENERY:String = "ep07.scn"
## Real seconds the player may take to sit after the scenery-loaded signal
const TAKE_OVER_TIMEOUT:float = 1.0
## A press of main_on_bt shorter than the EP07's InitialCtrlDelay (IniCDelay=0.5, 303e-ep.fiz) [s]
const SHORT_PRESS_SECONDS:float = 0.2

var _previous_game_dir:String = ""
var scenery:MaszynaSceneryNode
var player:Player
var controller:VehicleController
var vehicle_rid:RID
## The simulation's time of day as the test found it - a test that sets it puts it back after
var _time_of_day:float


func before_each():
    _time_of_day = SimulationServer.time_of_day
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(FIXTURES_GAME_DIR)
    player = load("res://addons/libreloaded/player/player.tscn").instantiate()
    add_child(player)
    scenery = MaszynaSceneryNode.new()
    scenery.filename = SCENERY
    add_child(scenery)
    # the scenery is announced once its vehicles are built
    if not await wait_loaded(scenery.scenery_loaded, SCENERY):
        return
    vehicle_rid = VehicleServer.vehicle_get_rid_by_id("ep07-424")
    PlayerServer.player_start(vehicle_rid)
    controller = VehicleServer.vehicle_get_controller(vehicle_rid)
    if controller and not await wait_until(func() -> bool: return PlayerServer.player_get_vehicle() == vehicle_rid,
            TAKE_OVER_TIMEOUT):
        fail_test("the player did not take EP07-424 within %.0f s" % TAKE_OVER_TIMEOUT)


func after_each():
    SimulationServer.time_of_day = _time_of_day
    PlayerServer.player_stop()
    player.free()
    scenery.free()
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


## The cabin the player drives from
func _cabin() -> RID:
    return RailVehicleServer.vehicle_get_driver_cabin(vehicle_rid)


func _power_supply() -> RailVehiclePowerSupply:
    return RailVehicleServer.vehicle_component_get(
            vehicle_rid, RailVehicleComponentType.COMPONENT_POWER_SUPPLY) as RailVehiclePowerSupply


func _engine() -> RailVehicleElectricEngine:
    return VehicleServer.vehicle_component_get(
            vehicle_rid, VehicleComponentType.COMPONENT_ENGINE) as RailVehicleElectricEngine


## The low voltage, the pantograph at the wire and the line breaker's relays reset; false when a
## step did not come about (the test has failed there)
func _power_up() -> bool:
    # the player's battery switch, not the vehicle's command (Train.cpp:2891-3070); the battery's
    # low voltage is there from the next step on
    CabinSystem.act(_cabin(), &"battery_sw", &"set", true)
    if not await wait_simulated_until(_power_supply().get_power24_available, TICK, "the battery's low voltage"):
        return false
    VehicleServer.vehicle_send_command(vehicle_rid, "security_acknowledge", true)
    VehicleServer.vehicle_send_command(vehicle_rid, "security_acknowledge", false)
    VehicleServer.vehicle_send_command(vehicle_rid, "pantograph", RailVehicleEnginePowerSource.PANTOGRAPH_FIRST, true)
    # the fixture's EP07 has no model, so no arms to raise: its pantograph is at the wire the step it
    # goes up (RailVehicleServer::vehicle_collect_current()), its tank spawned above MinPress
    # (303e-ep.fiz)
    if not await wait_simulated_until(
            func() -> bool: return controller.get_state().get("current_collector_pantograph_first_voltage", 0.0) > 100.0,
            TICK, "the wire's voltage at the first pantograph"):
        return false
    # the ground relay only resets with a direction set (Mover.cpp:6038-6051)
    VehicleServer.vehicle_send_command(vehicle_rid, "direction_increase")
    VehicleServer.vehicle_send_command(vehicle_rid, "converter_fuse_reset")
    VehicleServer.vehicle_send_command(vehicle_rid, "fuse_reset")
    # the line breaker closes only CtrlDelay (SCDelay) after its last switching, counted from the
    # vehicle's spawn (Mover.cpp:3362)
    var master:RailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            vehicle_rid, RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as RailVehicleMasterController
    return await wait_simulated_until(_engine().get_main_switch_closable, master.step_delay + TICK,
            "a closable line breaker")


func test_main_switch_needs_hold_and_release() -> void:
    assert_not_null(controller, "EP07-424 should exist")
    if not controller:
        return
    if not await _power_up():
        return
    var power_supply:RailVehiclePowerSupply = _power_supply()
    assert_true(power_supply and power_supply.get_power24_available(), "the cab's battery switch gives the low voltage")
    assert_true(controller.get_state().get("main_switch_closable", false), "main switch should be closable once powered")

    # the cab's relay timer runs on the simulation's clock (CabinSystem, MaszynaCabinMainSwitch)
    CabinSystem.act(_cabin(), &"main_on_bt", &"hold")
    await step(ticks(SHORT_PRESS_SECONDS))
    CabinSystem.act(_cabin(), &"main_on_bt", &"release")
    # the release closes the breaker at once, if it is to close (MaszynaCabinMainSwitch._close_released())
    assert_false(controller.get_state().get("main_switch_enabled", true), "a short press must not close the breaker")

    CabinSystem.act(_cabin(), &"main_on_bt", &"hold")
    await step(ticks(_engine().get_line_breaker_initial_delay() + TICK))
    assert_false(controller.get_state().get("main_switch_enabled", true), "the breaker closes on release, not while held")
    CabinSystem.act(_cabin(), &"main_on_bt", &"release")
    assert_true(controller.get_state().get("main_switch_enabled", false), "hold >= IniCDelay and release closes it")

    CabinSystem.act(_cabin(), &"main_off_bt", &"hold")
    CabinSystem.act(_cabin(), &"main_off_bt", &"release")
    assert_false(controller.get_state().get("main_switch_enabled", true), "main_off_bt opens the breaker")


## i-mainbreakerblinking (btLampkaMainBreakerBlinkingIfReady, Train.cpp:9331): with the main circuit
## ready and the breaker open it is lit in the second half of each second of the simulation's
## clock, and steadily once the breaker is closed
func test_blinking_line_breaker_lamp() -> void:
    assert_not_null(controller, "EP07-424 should exist")
    if not controller:
        return
    if not await _power_up():
        return
    var lamp:String = MaszynaCabinMainSwitch.BLINKING_LAMP
    assert_lt(_engine().get_main_switch_time(), 0.0, "the main circuit is ready")
    SimulationServer.time_of_day = 12.0 + 0.25 / Units.SECONDS_PER_HOUR
    assert_false(CabinSystem.vehicle_state_value(vehicle_rid, lamp, true), "dark in the first half of a second")
    SimulationServer.time_of_day = 12.0 + 0.75 / Units.SECONDS_PER_HOUR
    assert_true(CabinSystem.vehicle_state_value(vehicle_rid, lamp, false), "lit in the second half of a second")

    VehicleServer.vehicle_send_command(vehicle_rid, "main_switch", true)
    SimulationServer.time_of_day = 12.0 + 0.25 / Units.SECONDS_PER_HOUR
    assert_true(CabinSystem.vehicle_state_value(vehicle_rid, lamp, false), "lit steadily with the breaker closed")


## Train.cpp:7501-7525 ("hunter-261211"): the converter started while the compressor runs, fed from
## it and switched by hand, trips the converter's overload relay - its lamp lights and the line
## breaker opens - while the player drives (libmaszyna#510)
func test_converter_started_with_the_compressor_on_trips_its_relay() -> void:
    assert_not_null(controller, "EP07-424 should exist")
    if not controller:
        return
    if not await _power_up():
        return
    VehicleServer.vehicle_send_command(vehicle_rid, "main_switch", true)
    VehicleServer.vehicle_send_command(vehicle_rid, "compressor", true)
    assert_false(_engine().get_converter_overload(), "the relay is closed before the converter starts")
    VehicleServer.vehicle_send_command(vehicle_rid, "converter", true)
    if not await wait_simulated_until(_engine().get_converter_overload,
            MaszynaCabinConverterOverload.RELAY_DELAY_SEC, "the converter's overload relay tripped"):
        return
    assert_true(CabinSystem.vehicle_state_value(vehicle_rid, "converter_overload", false), "its lamp's value")
    await step(1)
    assert_false(controller.get_state().get("main_switch_enabled", true), "the trip opens the line breaker")


## The compressor's switch flips where the player put it, whether the compressor runs or not: with
## the converter off it stands still, and the switch still goes off (MaSzyna-Reloaded/reports#33)
func test_compressor_switch_goes_off_while_the_compressor_stands() -> void:
    assert_not_null(controller, "EP07-424 should exist")
    if not controller:
        return
    if not await _power_up():
        return
    var brake:RailVehicleBrake = RailVehicleServer.vehicle_component_get(
            vehicle_rid, RailVehicleComponentType.COMPONENT_BRAKES) as RailVehicleBrake
    var logic:CabinLogic = CabinSystem.vehicle_get_cab_logic(vehicle_rid)
    var was_allowed:bool = brake.get_compressor_allowed()
    logic.press(&"compressor_sw")
    logic.release(&"compressor_sw")
    await step(1)
    assert_ne(brake.get_compressor_allowed(), was_allowed, "the switch flips")
    assert_false(brake.get_compressor_enabled(), "the compressor stands without the converter")
    logic.press(&"compressor_sw")
    logic.release(&"compressor_sw")
    await step(1)
    assert_eq(brake.get_compressor_allowed(), was_allowed, "and flips back")


func test_main_switch_hold_without_power_does_nothing() -> void:
    assert_not_null(controller, "EP07-424 should exist")
    if not controller:
        return
    CabinSystem.act(_cabin(), &"main_on_bt", &"hold")
    await step(ticks(_engine().get_line_breaker_initial_delay() + TICK))
    CabinSystem.act(_cabin(), &"main_on_bt", &"release")
    assert_false(controller.get_state().get("main_switch_enabled", true), "no power - the hold timer must not run")


func test_cabin_controls_are_registered_and_forwarded() -> void:
    assert_not_null(controller, "EP07-424 should exist")
    if not controller:
        return
    var cabin:RID = _cabin()
    assert_true(CabinSystem.has_control(cabin, &"battery_sw"), "battery_sw should be registered")
    var controls:Array = CabinSystem.get_controls(cabin)
    assert_has(controls, &"battery_sw")
    assert_has(controls, &"main_on_bt")
    # the console "cabin <train> controls" listing formats these arrays
    assert_string_contains("\n".join(controls), "main_on_bt")
    assert_string_contains(", ".join(CabinSystem.get_actions()), "hold")
    CabinSystem.act(cabin, &"battery_sw", &"toggle", true)
    assert_true(controller.get_state().get("battery_enabled", false), "battery_sw through CabinSystem switches the battery")
    var power_supply:RailVehiclePowerSupply = _power_supply()
    # the battery's low voltage is there from the next step on
    if not await wait_simulated_until(power_supply.get_power24_available, TICK, "the battery's low voltage"):
        return
    assert_true(power_supply and power_supply.get_power24_available(), "and the battery gives the low voltage")
    assert_eq(CabinSystem.get_control(cabin, &"battery_sw"), true)
    assert_null(CabinSystem.act(cabin, &"no_such_control", &"hold"), "unknown control returns null")

    PlayerServer.player_leave_vehicle()
    # the cab logic is the vehicle's: it stays registered for the cabin while somebody drives from
    # it (CabinSystem.vehicle_attach_cab_logic())
    var crewed:bool = RailVehicleServer.vehicle_get_driver_cabin(vehicle_rid) == cabin
    assert_eq(CabinSystem.has_control(cabin, &"battery_sw"), crewed,
            "leaving the cab unregisters the callbacks, unless a driver is aboard")
    assert_eq(CabinSystem.get_control(cabin, &"battery_sw"), true, "cabin state survives leaving the cab")


## #43 - the vehicle-level command returns whether it was accepted.
func test_send_command_returns_result() -> void:
    assert_not_null(controller, "EP07-424 should exist")
    if not controller:
        return
    if not await _power_up():
        return
    assert_true(VehicleServer.vehicle_send_command(vehicle_rid, "main_switch", true), "closing a closable breaker returns true")
    assert_false(VehicleServer.vehicle_send_command(vehicle_rid, "main_switch", true), "closing it again changes nothing")
    assert_false(VehicleServer.vehicle_get_rid_by_id("no_such_train").is_valid(), "an unknown name reaches no vehicle")


## Console "cabin <train> toggle battery_sw" - no value flips the control, and a cabin widget of
## it shows the new position without reporting it back. The fixture has no cab model to build
## widgets from, so the widget is the test's own, bound as the cab instancer binds one: inside the
## Cabin3D of the cabin it belongs to.
func test_toggle_without_value_flips_control_and_widget() -> void:
    assert_not_null(controller, "EP07-424 should exist")
    if not controller:
        return
    var cabin:RID = _cabin()
    var cabin_node:Cabin3D = Cabin3D.new()
    cabin_node.set_cabin(cabin)
    add_child_autofree(cabin_node)
    var widget:CabinButton = CabinButton.new()
    widget.control_id = &"battery_sw"
    cabin_node.add_child(widget)
    widget.set_vehicle_rid(vehicle_rid)
    # the widget reports its own pose on its first frame, as a cab's widgets do when it is built -
    # this frame's processing, which the next frame's start follows
    await wait_idle_frames(1)

    CabinSystem.act(cabin, &"battery_sw", &"toggle")
    assert_true(controller.get_state().get("battery_enabled", false), "toggle without value switches the battery on")
    assert_true(widget.pushed, "the widget follows the cabin state")
    # a toggle turns the battery off by its low voltage (Train.cpp:2895), there from the next step on
    if not await wait_simulated_until(_power_supply().get_power24_available, TICK, "the battery's low voltage"):
        return

    CabinSystem.act(cabin, &"battery_sw", &"toggle")
    assert_false(controller.get_state().get("battery_enabled", true), "second toggle switches it off")
    assert_false(widget.pushed, "the widget follows the cabin state")
