extends MaszynaGutTest

## The keys of a cab are its logic's (MaszynaCabinLogic.input()), as TTrain::OnCommand_* take them
## (Train.cpp:3156) - a few only with their gauge in the cab's MMD (`requires_gauge`): a control the cab's MMD models takes its key
## with no 3D cab built - the widgets only show. Before, only a widget took the key of a modelled
## control, so a cab without its model (a fixture, a model that failed to load) had dead keys.

const SM42:VehicleController = preload("res://tests/fixtures/sm42_vehicle.tres")
## Frames a knob's key is held for
const KNOB_HOLD_FRAMES:int = 10
## The local brake's positions, the joint controller's range below zero (LocalBrakePosNo, hamulce.h:45)
const LOCAL_BRAKE_POSITIONS:int = 10

var train:VehicleController
var logic:MaszynaCabinLogic
## The front cabin, whose controls the logic registers
var cabin:RID


func before_each() -> void:
    train = build_vehicle("TestCabinKeys", SM42, 0.0, MaszynaVehicleData.DriverType.DRIVER_HEAD)
    # the horn lever's commands (horn_low/horn_high), which the fixture has no horns for
    train.add_component(MaszynaMoverRailVehicleHorns.new())
    train.apply_configuration()
    var cab_controls:MaszynaCabinControls = MaszynaCabinControls.new()
    for label:String in ["battery_sw", "mainctrl", "dirkey", "security_reset_bt", "brakectrl", "horn_bt"]:
        var entry:Dictionary = MmdSemanticCatalog.get_entry(label)
        cab_controls.add_control(StringName(label), entry["widget_class"], entry["fixed_fields"],
                CabinButton.ButtonType.TOGGLE, entry.get("target", CabinState.Target.OCCUPIED))
    logic = MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return cab_controls)
    cabin = RailVehicleServer.vehicle_get_cabin(train.get_rid(), RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT)
    logic.register(train.get_rid(), cabin)
    await step(2)


func after_each() -> void:
    logic.unregister()


func _action(action:StringName, pressed:bool) -> InputEventAction:
    var event:InputEventAction = InputEventAction.new()
    event.action = action
    event.pressed = pressed
    return event


func _key(action:String, echo:bool) -> InputEventKey:
    var source:InputEventKey = InputMap.action_get_events(action)[0] as InputEventKey
    var event:InputEventKey = InputEventKey.new()
    event.keycode = source.keycode
    event.physical_keycode = source.physical_keycode
    event.pressed = true
    event.echo = echo
    return event


func _power24() -> bool:
    return (RailVehicleServer.vehicle_component_get(train.get_rid(), RailVehicleComponentType.COMPONENT_POWER_SUPPLY)
            as RailVehiclePowerSupply).get_power24_available()


func test_a_modelled_switch_takes_its_key_without_a_widget() -> void:
    logic.input(_action(&"battery_toggle", true))
    logic.input(_action(&"battery_toggle", false))
    await step(2)
    assert_true(_power24(), "battery_sw is in the cab's MMD and no widget is built - its key switches it")


## A monostable button (the vigilance reset) is held by its key and let go on the key's release
func test_a_monostable_button_is_held_while_its_key_is() -> void:
    logic.input(_action(&"security_acknowledge", true))
    assert_true(CabinSystem.get_control(cabin, &"security_reset_bt"), "pressing the key holds it")
    logic.input(_action(&"security_acknowledge", false))
    assert_false(CabinSystem.get_control(cabin, &"security_reset_bt"), "releasing it lets it go")


## OnCommand_mastercontrollerincrease acts on key repeat too (Train.cpp:1096) - holding + keeps
## stepping the controller; a control without repeat_on_hold (the reverser) ignores the echo
func test_repeat_on_hold_steps_on_key_echo() -> void:
    VehicleServer.vehicle_send_command(train.get_rid(), "battery", true)
    VehicleServer.vehicle_send_command(train.get_rid(), "cab_activation", true)
    await step(2)
    logic.input(_key("direction_increase", false))
    logic.input(_key("direction_increase", true))
    await step(2)
    assert_eq(train.get_direction(), 1, "the reverser takes the press, not the key repeat")

    var master:RailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            train.get_rid(), RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as RailVehicleMasterController
    for echo:bool in [false, true, true]:
        logic.input(_key("main_controller_increase", echo))
        await step(1)
    assert_eq(master.get_main_position(), 3, "press + two key repeats step the controller three times")


## A knob held by its key moves while it is held and stays where it was let go
func test_a_knob_moves_while_its_key_is_held() -> void:
    var brake:RailVehicleBrake = RailVehicleServer.vehicle_component_get(
            train.get_rid(), RailVehicleComponentType.COMPONENT_BRAKES) as RailVehicleBrake
    var before:float = brake.get_controller_position_normalized()
    logic.input(_action(&"brake_level_increase", true))
    await step(KNOB_HOLD_FRAMES)
    logic.input(_action(&"brake_level_increase", false))
    await step(2)
    var held:float = brake.get_controller_position_normalized()
    assert_gt(held, before, "the brake handle moved while the key was held")
    await step(KNOB_HOLD_FRAMES)
    assert_eq(brake.get_controller_position_normalized(), held, "and stays where it was let go")


## The widget is only a view: a key reaches the control once, through the logic, with the widget in
## the tree; a click on the widget is the logic's press too
func test_a_widget_does_not_take_the_key_a_second_time() -> void:
    # the widget finds the logic as the vehicle's, registered for its occupied cab
    logic.unregister()
    CabinSystem.vehicle_attach_cab_logic(train.get_rid(), logic)
    var widget:CabinButton = CabinButton.new()
    widget.control_id = &"battery_sw"
    add_child_autofree(widget)
    widget.set_vehicle_rid(train.get_rid())
    await step(1)

    Input.parse_input_event(_action(&"battery_toggle", true))
    Input.parse_input_event(_action(&"battery_toggle", false))
    logic.input(_action(&"battery_toggle", true))
    logic.input(_action(&"battery_toggle", false))
    await step(2)
    assert_true(_power24(), "one key, one switch - the widget takes no key")

    widget.press()
    widget.release()
    await step(2)
    assert_false(_power24(), "a click is the logic's press")
    CabinSystem.vehicle_attach_cab_logic(train.get_rid(), null)


# Train.cpp:7934, 7978 - a cab with only horn_bt takes both horn keys on it, as the original's
# low and high horn commands accept ggHornButton in place of their own button
func test_a_shared_horn_lever_takes_both_horn_keys() -> void:
    logic.input(_action(&"horn_low", true))
    assert_eq(CabinSystem.get_control(cabin, &"horn_bt"), 1, "low tone")
    logic.input(_action(&"horn_low", false))
    logic.input(_action(&"horn_high", true))
    assert_eq(CabinSystem.get_control(cabin, &"horn_bt"), -1, "high tone")
    logic.input(_action(&"horn_high", false))


## fuel/oil/water pump are RailVehicleDieselEngine's own commands (RailVehicleDieselEngine::
## _register_commands()) - SM42 (the fixture) has one, so the key still works with no widget and no
## control even declared in the cab's MMD, same as every other switch here
func test_water_pump_key_works_on_a_diesel_engine_with_no_widget_or_control() -> void:
    var diesel:RailVehicleDieselEngine = VehicleServer.vehicle_component_get(
            train.get_rid(), VehicleComponentType.COMPONENT_ENGINE) as RailVehicleDieselEngine
    assert_not_null(diesel, "the fixture is a diesel engine")
    logic.input(_action(&"water_pump_toggle", true))
    logic.input(_action(&"water_pump_toggle", false))
    await step(2)
    assert_true(diesel.get_water_pump_enabled(), "the key switched the pump on with no widget built")


## A vehicle with another engine has no fuel/oil/water pump to call at all - reports#99
## (en57-2074rb'21: "Unknown command: water_pump_switch_off"): the cab tried the diesel-only
## commands on an EN57 (RailVehicleElectricEngine) because the behaviour was built for every
## vehicle regardless of its engine, and the command does not exist there to take the key
func test_water_pump_key_does_nothing_without_a_diesel_engine() -> void:
    var electric:VehicleController = build_vehicle("TestCabinKeysElectric")
    var electric_cabin:RID = RailVehicleServer.vehicle_get_cabin(
            electric.get_rid(), RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT)
    var electric_logic:MaszynaCabinLogic = MaszynaCabinLogic.new(
            func(_cabin:RID) -> MaszynaCabinControls: return MaszynaCabinControls.new())
    electric_logic.register(electric.get_rid(), electric_cabin)
    await step(2)
    assert_null(VehicleServer.vehicle_component_get(electric.get_rid(), VehicleComponentType.COMPONENT_ENGINE),
            "the fixture has no engine at all, let alone a diesel one")
    # the key took nothing - this is also a regression test for the "Unknown command" push_error
    # GUT fails the test on: a vehicle with no diesel engine has no water_pump command to call
    electric_logic.input(_action(&"water_pump_toggle", true))
    electric_logic.input(_action(&"water_pump_toggle", false))
    await step(2)
    electric_logic.unregister()


## The joint controller's handle stands where the controllers are, whoever moved them
## (Train.cpp:7699-7714): below the no-power position its keys apply the local brake
## (Train.cpp:1138), shown in its negative range - the 36WEa's handle stood still on "-" while its
## brake worked (MaSzyna-Reloaded/reports#17) - and so is a local brake set past the cab
func test_the_joint_controller_shows_the_local_brake() -> void:
    logic.unregister()
    var cab_controls:MaszynaCabinControls = MaszynaCabinControls.new()
    var entry:Dictionary = MmdSemanticCatalog.get_entry("jointctrl")
    cab_controls.add_control(&"jointctrl", entry["widget_class"], entry["fixed_fields"],
            CabinButton.ButtonType.TOGGLE, entry.get("target", CabinState.Target.OCCUPIED))
    logic = MaszynaCabinLogic.new(func(_cabin:RID) -> MaszynaCabinControls: return cab_controls)
    logic.register(train.get_rid(), cabin)
    # the handle shows what the cab shows, while its interior is
    CabinSystem.vehicle_set_cabin_scene(train.get_rid(), build_cabin_scene())
    CabinSystem.cabin_show(cabin, self)
    await step(2)
    var master:RailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            train.get_rid(), RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as RailVehicleMasterController

    logic.input(_action(&"main_controller_decrease", true))
    logic.input(_action(&"main_controller_decrease", false))
    await step(1)
    assert_lt(master.get_joint_position(), 0, "\"-\" at the no-power position applies the local brake")
    assert_eq(CabinSystem.get_control(cabin, &"jointctrl"), master.get_joint_position(), "and the handle shows it")

    logic.input(_action(&"main_controller_increase", true))
    logic.input(_action(&"main_controller_increase", false))
    await step(1)
    assert_eq(master.get_joint_position(), 0, "\"+\" releases it")
    assert_eq(CabinSystem.get_control(cabin, &"jointctrl"), 0, "and the handle goes back")

    VehicleServer.vehicle_send_command(train.get_rid(), "local_brake_set", 1.0)
    await step(1)
    assert_eq(master.get_joint_position(), -LOCAL_BRAKE_POSITIONS, "a local brake set past the cab")
    assert_eq(CabinSystem.get_control(cabin, &"jointctrl"), -LOCAL_BRAKE_POSITIONS, "moves the handle as well")
    CabinSystem.vehicle_hide_cabin(train.get_rid())
    # the cab hidden is freed at the end of the frame
    await wait_idle_frames(1)
