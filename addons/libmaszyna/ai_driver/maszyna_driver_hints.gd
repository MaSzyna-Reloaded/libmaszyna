@tool
extends RefCounted
class_name MaszynaDriverHints

## The original's driver hints (driver_hint, driverhints_def.h; TController::cue_action(), hint(),
## update_hints(), driverhints.cpp:16-1350): every step the driver decides on is cued - a driver
## the computer is (AIControllFlag) takes it, and either way the step is kept in the driver's list
## until the vehicle shows it done, so a player who drives sees what the driver would do. The list
## is the driver's own (MaszynaAIDriver.AIDriverState.hints), changed only by cue() and
## update(). The original's AI sets the Mover directly; here it operates the cab's control, as a
## player does (CabinSystem.act()), or gives the vehicle its command.

## driverhints_def.h, in its order, which MaszynaDriverHintsCore.Hint keeps too (hint_names())
enum Hint {
    BATTERY_ON,
    BATTERY_OFF,
    RADIO_ON,
    RADIO_OFF,
    RADIO_CHANNEL,
    OIL_PUMP_ON,
    OIL_PUMP_OFF,
    FUEL_PUMP_ON,
    FUEL_PUMP_OFF,
    PANTOGRAPH_AIR_SOURCE_SET_MAIN,
    PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY,
    PANTOGRAPH_COMPRESSOR_ON,
    PANTOGRAPH_COMPRESSOR_OFF,
    PANTOGRAPHS_VALVE_ON,
    PANTOGRAPHS_VALVE_OFF,
    FRONT_PANTOGRAPH_VALVE_ON,
    FRONT_PANTOGRAPH_VALVE_OFF,
    REAR_PANTOGRAPH_VALVE_ON,
    REAR_PANTOGRAPH_VALVE_OFF,
    CONVERTER_ON,
    CONVERTER_OFF,
    PRIMARY_CONVERTER_OVERLOAD_RESET,
    MAIN_CIRCUIT_GROUND_RESET,
    TRACTION_MOTOR_OVERLOAD_RESET,
    LINE_BREAKER_CLOSE,
    LINE_BREAKER_OPEN,
    COMPRESSOR_ON,
    COMPRESSOR_OFF,
    FRONT_MOTOR_BLOWERS_ON,
    FRONT_MOTOR_BLOWERS_OFF,
    REAR_MOTOR_BLOWERS_ON,
    REAR_MOTOR_BLOWERS_OFF,
    SPRING_BRAKE_ON,
    SPRING_BRAKE_OFF,
    MANUAL_BRAKE_ON,
    MANUAL_BRAKE_OFF,
    MASTER_CONTROLLER_SET_IDLE,
    MASTER_CONTROLLER_SET_SERIES_MODE,
    WATER_HEATER_ON,
    WATER_HEATER_OFF,
    WATER_HEATER_BREAKER_ON,
    WATER_HEATER_BREAKER_OFF,
    WATER_PUMP_ON,
    WATER_PUMP_OFF,
    WATER_PUMP_BREAKER_ON,
    WATER_PUMP_BREAKER_OFF,
    WATER_CIRCUITS_LINK_ON,
    WATER_CIRCUITS_LINK_OFF,
    WAIT_TEMPERATURE_TOO_LOW,
    MASTER_CONTROLLER_SET_ZERO_SPEED,
    MASTER_CONTROLLER_SET_REVERSER_UNLOCK,
    TRAIN_BRAKE_SET_PIPE_UNLOCK,
    ## Not the original's: it holds the button with no hint (control_main_pipe(), Driver.cpp:8252)
    MAIN_PIPE_UNLOCK,
    TRAIN_BRAKE_RELEASE,
    TRAIN_BRAKE_APPLY,
    DIRECTION_FORWARD,
    DIRECTION_BACKWARD,
    DIRECTION_OTHER,
    DIRECTION_NONE,
    WAIT_PRESSURE_TOO_LOW,
    WAIT_PANTOGRAPH_PRESSURE_TOO_LOW,
    SANDING_ON,
    SANDING_OFF,
    CONSIST_DOOR_LOCKS_ON,
    DEPARTURE_SIGNAL_ON,
    DEPARTURE_SIGNAL_OFF,
    DOOR_RIGHT_OPEN,
    DOOR_RIGHT_CLOSE,
    DOOR_LEFT_OPEN,
    DOOR_LEFT_CLOSE,
    DOOR_RIGHT_PERMIT_ON,
    DOOR_RIGHT_PERMIT_OFF,
    DOOR_LEFT_PERMIT_ON,
    DOOR_LEFT_PERMIT_OFF,
    ## Not the original's: one key that force-revokes both sides at once, where the per-side
    ## revoking hints have no key at all (see CONTROLS)
    DOOR_PERMIT_REVOKE_ALL,
    HORN_ON,
    HORN_OFF,
    CONSIST_LIGHTS_ON,
    CONSIST_LIGHTS_OFF,
    CONSIST_HEATING_ON,
    CONSIST_HEATING_OFF,
    SECURITY_SYSTEM_RESET,
    SHP_SYSTEM_RESET,
    COUPLING_ADAPTER_ATTACH,
    COUPLING_ADAPTER_REMOVE,
    SECOND_CONTROLLER_SET_ZERO,
    TRACTIVE_FORCE_DECREASE,
    TRACTIVE_FORCE_INCREASE,
    BRAKING_FORCE_DECREASE,
    BRAKING_FORCE_INCREASE,
    BRAKING_FORCE_SET_ZERO,
    BRAKING_FORCE_LAP,
    INDEPENDENT_BRAKE_APPLY,
    INDEPENDENT_BRAKE_RELEASE,
    ## Not the original's: a car of the trainset left with its own independent brake applied holds
    ## it, released only from that car's cab
    INDEPENDENT_BRAKE_RELEASE_OTHER_END,
    ANTISLIP,
    WAIT_LOAD_EXCHANGE,
    WAIT_DEPARTURE_TIME,
    HEADCODE_PC1,
    HEADCODE_PC2,
    HEADCODE_PC5,
    HEADCODE_TB1,
    LIGHTS_OFF,
    RELEASER_ON,
    RELEASER_OFF,
    BUFFERS_COMPRESS,
    CAB_ACTIVATION,
    CAB_DEACTIVATION,
    ## Not the original's: it asks for the deactivation in a cab that cannot do it - only the cab
    ## with the control can (CabDeactivisation(), IsCabMaster(), Mover.cpp:2684)
    CAB_DEACTIVATION_OTHER_END,
}

## The vehicle of the driver's trainset a hint's device belongs to: the one it sits in
## (mvOccupied), the engine its controls drive (mvControlling) and the one whose pantographs it
## raises (mvPantographUnit)
enum Device {
    OCCUPIED,
    CONTROLLING,
    PANTOGRAPH_UNIT,
}

## The text of each hint (driverhints_def.h), the msgid the game's catalogue translates - kept to
## the letter, the original's typo too; `%.0f` takes the hint's parameter
const TEXTS:Dictionary[Hint, String] = {
    Hint.BATTERY_ON: "Switch on battery",
    Hint.BATTERY_OFF: "Switch off battery",
    Hint.RADIO_ON: "Switch on radio",
    Hint.RADIO_OFF: "Switch off radio",
    Hint.RADIO_CHANNEL: "Tune into channel %.0f",
    Hint.OIL_PUMP_ON: "Switch on oil pump",
    Hint.OIL_PUMP_OFF: "Switch off oil pump",
    Hint.FUEL_PUMP_ON: "Switch on fuel pump",
    Hint.FUEL_PUMP_OFF: "Switch off fuel pump",
    Hint.PANTOGRAPH_AIR_SOURCE_SET_MAIN: "Switch pantograph 3-way valve to primary air source",
    Hint.PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY: "Switch pantograph 3-way valve to auxiliary air source",
    Hint.PANTOGRAPH_COMPRESSOR_ON: "Switch on pantograph compressor",
    Hint.PANTOGRAPH_COMPRESSOR_OFF: "Switch off pantograph compressor",
    Hint.PANTOGRAPHS_VALVE_ON: "Enable pantographs valve",
    Hint.PANTOGRAPHS_VALVE_OFF: "Disable pantographcs valve",
    Hint.FRONT_PANTOGRAPH_VALVE_ON: "Raise pantograph A",
    Hint.FRONT_PANTOGRAPH_VALVE_OFF: "Lower pantograph A",
    Hint.REAR_PANTOGRAPH_VALVE_ON: "Raise pantograph B",
    Hint.REAR_PANTOGRAPH_VALVE_OFF: "Lower pantograph B",
    Hint.CONVERTER_ON: "Switch on converter",
    Hint.CONVERTER_OFF: "Switch off converter",
    Hint.PRIMARY_CONVERTER_OVERLOAD_RESET: "Reset converter overload relay",
    Hint.MAIN_CIRCUIT_GROUND_RESET: "Reset main circuit ground relay",
    Hint.TRACTION_MOTOR_OVERLOAD_RESET: "Reset traction motors overload relay",
    Hint.LINE_BREAKER_CLOSE: "Close line breaker",
    Hint.LINE_BREAKER_OPEN: "Open line breaker",
    Hint.COMPRESSOR_ON: "Switch on compressor",
    Hint.COMPRESSOR_OFF: "Switch off compressor",
    Hint.FRONT_MOTOR_BLOWERS_ON: "Switch on front motor blowers",
    Hint.FRONT_MOTOR_BLOWERS_OFF: "Switch off front motor blowers",
    Hint.REAR_MOTOR_BLOWERS_ON: "Switch on rear motor blowers",
    Hint.REAR_MOTOR_BLOWERS_OFF: "Switch off rear motor blowers",
    Hint.SPRING_BRAKE_ON: "Apply spring brake",
    Hint.SPRING_BRAKE_OFF: "Release spring brake",
    Hint.MANUAL_BRAKE_ON: "Apply manual brake",
    Hint.MANUAL_BRAKE_OFF: "Release manual brake",
    Hint.MASTER_CONTROLLER_SET_IDLE: "Set engine to idle",
    Hint.MASTER_CONTROLLER_SET_SERIES_MODE: "Set master controller to series mode",
    Hint.WATER_HEATER_ON: "Switch on water heater",
    Hint.WATER_HEATER_OFF: "Switch off water heater",
    Hint.WATER_HEATER_BREAKER_ON: "Switch on water heater breaker",
    Hint.WATER_HEATER_BREAKER_OFF: "Switch off water heater breaker",
    Hint.WATER_PUMP_ON: "Switch on water pump",
    Hint.WATER_PUMP_OFF: "Switch off water pump",
    Hint.WATER_PUMP_BREAKER_ON: "Switch on water pump breaker",
    Hint.WATER_PUMP_BREAKER_OFF: "Switch off water pump breaker",
    Hint.WATER_CIRCUITS_LINK_ON: "Link water circuits",
    Hint.WATER_CIRCUITS_LINK_OFF: "Unlink water circuits",
    Hint.WAIT_TEMPERATURE_TOO_LOW: "Wait for warm up to complete",
    Hint.MASTER_CONTROLLER_SET_ZERO_SPEED: "Set master controller to neutral",
    Hint.MASTER_CONTROLLER_SET_REVERSER_UNLOCK: "Set master controller to position %.0f",
    Hint.TRAIN_BRAKE_SET_PIPE_UNLOCK: "Set brake controller to pipe filling mode",
    Hint.MAIN_PIPE_UNLOCK: "Hold the main pipe unlock button",
    Hint.TRAIN_BRAKE_RELEASE: "Release train brake",
    Hint.TRAIN_BRAKE_APPLY: "Apply train brake",
    Hint.DIRECTION_FORWARD: "Set reverser to forward",
    Hint.DIRECTION_BACKWARD: "Set reverser to reverse",
    Hint.DIRECTION_OTHER: "Switch reverser to opposite direction",
    Hint.DIRECTION_NONE: "Set reverser to neutral",
    Hint.WAIT_PRESSURE_TOO_LOW: "Wait for main reservoir to fill",
    Hint.WAIT_PANTOGRAPH_PRESSURE_TOO_LOW: "Wait for sufficient air pressure in pantograph subsystem",
    Hint.SANDING_ON: "Switch on sanding",
    Hint.SANDING_OFF: "Switch off sanding",
    Hint.CONSIST_DOOR_LOCKS_ON: "Switch on door locks",
    Hint.DEPARTURE_SIGNAL_ON: "Switch on departure signal",
    Hint.DEPARTURE_SIGNAL_OFF: "Switch off departure signal",
    Hint.DOOR_RIGHT_OPEN: "Open doors",
    Hint.DOOR_RIGHT_CLOSE: "Close doors",
    Hint.DOOR_LEFT_OPEN: "Open doors",
    Hint.DOOR_LEFT_CLOSE: "Close doors",
    Hint.DOOR_RIGHT_PERMIT_ON: "Grant permit to open doors",
    Hint.DOOR_RIGHT_PERMIT_OFF: "Revoke permit to open doors",
    Hint.DOOR_LEFT_PERMIT_ON: "Grant permit to open doors",
    Hint.DOOR_LEFT_PERMIT_OFF: "Revoke permit to open doors",
    Hint.DOOR_PERMIT_REVOKE_ALL: "Close all doors",
    Hint.HORN_ON: "Sound the horn",
    Hint.HORN_OFF: "Switch off horn",
    Hint.CONSIST_LIGHTS_ON: "Switch on consist lights",
    Hint.CONSIST_LIGHTS_OFF: "Switch off consist lights",
    Hint.CONSIST_HEATING_ON: "Switch on consist heating",
    Hint.CONSIST_HEATING_OFF: "Switch off consist heating",
    Hint.SECURITY_SYSTEM_RESET: "Acknowledge alerter",
    Hint.SHP_SYSTEM_RESET: "Acknowledge SHP",
    Hint.COUPLING_ADAPTER_ATTACH: "Attach coupling adapter",
    Hint.COUPLING_ADAPTER_REMOVE: "Remove coupling adapter",
    Hint.SECOND_CONTROLLER_SET_ZERO: "Switch off field shunting",
    Hint.TRACTIVE_FORCE_DECREASE: "Reduce tractive force",
    Hint.TRACTIVE_FORCE_INCREASE: "Increase tractive force",
    Hint.BRAKING_FORCE_DECREASE: "Reduce braking force",
    Hint.BRAKING_FORCE_INCREASE: "Increase braking force",
    Hint.BRAKING_FORCE_SET_ZERO: "Release train brakes",
    Hint.BRAKING_FORCE_LAP: "Lap train brake",
    Hint.INDEPENDENT_BRAKE_APPLY: "Apply independent brake",
    Hint.INDEPENDENT_BRAKE_RELEASE: "Release independent brake",
    Hint.INDEPENDENT_BRAKE_RELEASE_OTHER_END: "Release the independent brake at the other end",
    Hint.ANTISLIP: "Apply anti slip brake",
    Hint.WAIT_LOAD_EXCHANGE: "Wait for passenger exchange to complete",
    Hint.WAIT_DEPARTURE_TIME: "Wait for departure time",
    Hint.HEADCODE_PC1: "Switch on Pc 1 head lamp code",
    Hint.HEADCODE_PC2: "Switch on Pc 2 head lamp code",
    Hint.HEADCODE_PC5: "Switch on Pc 5 tail lamp code",
    Hint.HEADCODE_TB1: "Switch on Tb 1 head lamp code",
    Hint.LIGHTS_OFF: "Switch off lights",
    Hint.RELEASER_ON: "Actuate",
    Hint.RELEASER_OFF: "Stop actuating",
    Hint.BUFFERS_COMPRESS: "Apply tractive force to compress buffers",
    Hint.CAB_ACTIVATION: "Activate cabin",
    Hint.CAB_DEACTIVATION: "Deactivate cabin",
    Hint.CAB_DEACTIVATION_OTHER_END: "Deactivate the cabin at the other end",
}

## A switch of the cab: the switch of a hint and the position it wants
const SWITCHES:Dictionary = {
    Hint.BATTERY_ON: [&"battery_sw", true],
    Hint.BATTERY_OFF: [&"battery_sw", false],
    Hint.CAB_ACTIVATION: [&"cabactivation_sw", true],
    Hint.RADIO_ON: [&"radio_sw", true],
    Hint.RADIO_OFF: [&"radio_sw", false],
    Hint.OIL_PUMP_ON: [&"oilpump_sw", true],
    Hint.OIL_PUMP_OFF: [&"oilpump_sw", false],
    Hint.FUEL_PUMP_ON: [&"fuelpump_sw", true],
    Hint.FUEL_PUMP_OFF: [&"fuelpump_sw", false],
    Hint.CONVERTER_ON: [&"converter_sw", true],
    Hint.CONVERTER_OFF: [&"converter_sw", false],
    Hint.COMPRESSOR_ON: [&"compressor_sw", true],
    Hint.COMPRESSOR_OFF: [&"compressor_sw", false],
}
## A button of the cab pressed and let go: the relays' resets
const BUTTONS:Dictionary[Hint, StringName] = {
    Hint.PRIMARY_CONVERTER_OVERLOAD_RESET: &"converterfuse_bt",
    Hint.TRACTION_MOTOR_OVERLOAD_RESET: &"fuse_bt",
}
## The pantographs' valves are operated directly, as the original's driver does
## (`mvOccupied->OperatePantographValve(end::front, operation_t::enable)`, driverhints.cpp:269-313):
## through the cab they could not be - a cab with a pantograph selector (pantselect_sw: E186,
## ES64F4) has no pantfront_sw/pantrear_sw, and its selector takes the valves over (Train.cpp:3154),
## so its driver never raised them (docs/findings-archive.md, 2026-10-03 scenarios that did not
## start). The valve and the operation of a hint
const PANTOGRAPH_VALVES:Dictionary = {
    Hint.FRONT_PANTOGRAPH_VALVE_ON: [RailVehicleEnginePowerSource.PANTOGRAPH_FIRST, RailVehicleEnginePowerSource.VALVE_OPERATION_ENABLE],
    Hint.FRONT_PANTOGRAPH_VALVE_OFF: [RailVehicleEnginePowerSource.PANTOGRAPH_FIRST, RailVehicleEnginePowerSource.VALVE_OPERATION_DISABLE],
    Hint.REAR_PANTOGRAPH_VALVE_ON: [RailVehicleEnginePowerSource.PANTOGRAPH_SECOND, RailVehicleEnginePowerSource.VALVE_OPERATION_ENABLE],
    Hint.REAR_PANTOGRAPH_VALVE_OFF: [RailVehicleEnginePowerSource.PANTOGRAPH_SECOND, RailVehicleEnginePowerSource.VALVE_OPERATION_DISABLE],
}
## A hint the original takes outside the cab, by the vehicle's command: the vehicle, the command and
## its value (null for none)
const COMMANDS:Dictionary = {
    Hint.PANTOGRAPH_AIR_SOURCE_SET_MAIN: [Device.PANTOGRAPH_UNIT, &"pantograph_compressor_valve", false],
    Hint.PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY: [Device.PANTOGRAPH_UNIT, &"pantograph_compressor_valve", true],
    Hint.PANTOGRAPH_COMPRESSOR_ON: [Device.PANTOGRAPH_UNIT, &"pantograph_compressor", true],
    Hint.PANTOGRAPH_COMPRESSOR_OFF: [Device.PANTOGRAPH_UNIT, &"pantograph_compressor", false],
    Hint.PANTOGRAPHS_VALVE_ON: [Device.PANTOGRAPH_UNIT, &"pantographs_valve", true],
    Hint.WATER_PUMP_ON: [Device.CONTROLLING, &"water_pump", true],
    Hint.WATER_PUMP_OFF: [Device.CONTROLLING, &"water_pump", false],
    Hint.WATER_PUMP_BREAKER_ON: [Device.CONTROLLING, &"water_pump_breaker", true],
    Hint.WATER_PUMP_BREAKER_OFF: [Device.CONTROLLING, &"water_pump_breaker", false],
    Hint.WATER_HEATER_ON: [Device.CONTROLLING, &"water_heater", true],
    Hint.WATER_HEATER_OFF: [Device.CONTROLLING, &"water_heater", false],
    Hint.WATER_HEATER_BREAKER_ON: [Device.CONTROLLING, &"water_heater_breaker", true],
    Hint.WATER_HEATER_BREAKER_OFF: [Device.CONTROLLING, &"water_heater_breaker", false],
    Hint.WATER_CIRCUITS_LINK_ON: [Device.CONTROLLING, &"water_circuits_link", true],
    Hint.WATER_CIRCUITS_LINK_OFF: [Device.CONTROLLING, &"water_circuits_link", false],
    Hint.SPRING_BRAKE_ON: [Device.OCCUPIED, &"set_spring_brake_active", true],
    Hint.CONSIST_HEATING_ON: [Device.OCCUPIED, &"heating", true],
    Hint.CONSIST_HEATING_OFF: [Device.OCCUPIED, &"heating", false],
    Hint.CONSIST_DOOR_LOCKS_ON: [Device.OCCUPIED, &"doors_lock", true],
    Hint.DEPARTURE_SIGNAL_ON: [Device.OCCUPIED, &"doors_departure_signal", true],
    Hint.DEPARTURE_SIGNAL_OFF: [Device.OCCUPIED, &"doors_departure_signal", false],
    Hint.CAB_DEACTIVATION: [Device.OCCUPIED, &"cab_activation", false],
    # the relay is the engine's, not the occupied cab's - an EMU's control car has no
    # ground_relay_reset command to take it at all (no engine), so the relay on its motor car
    # never got reset and the driver stayed at MASTER_CONTROLLER_SET_ZERO_SPEED forever
    # (en57akm-1642 standing with its controller stepped down every frame)
    Hint.MAIN_CIRCUIT_GROUND_RESET: [Device.CONTROLLING, &"ground_relay_reset", null],
    Hint.SPRING_BRAKE_OFF: [Device.OCCUPIED, &"set_spring_brake_active", false],
    Hint.SANDING_ON: [Device.CONTROLLING, &"sand", true],
    Hint.SANDING_OFF: [Device.CONTROLLING, &"sand", false],
    Hint.ANTISLIP: [Device.CONTROLLING, &"antislip", null],
    Hint.DOOR_RIGHT_OPEN: [Device.OCCUPIED, &"doors_right", true],
    Hint.DOOR_RIGHT_CLOSE: [Device.OCCUPIED, &"doors_right", false],
    Hint.DOOR_LEFT_OPEN: [Device.OCCUPIED, &"doors_left", true],
    Hint.DOOR_LEFT_CLOSE: [Device.OCCUPIED, &"doors_left", false],
    Hint.DOOR_RIGHT_PERMIT_ON: [Device.OCCUPIED, &"doors_right_permit", true],
    Hint.DOOR_RIGHT_PERMIT_OFF: [Device.OCCUPIED, &"doors_right_permit", false],
    Hint.DOOR_LEFT_PERMIT_ON: [Device.OCCUPIED, &"doors_left_permit", true],
    Hint.DOOR_LEFT_PERMIT_OFF: [Device.OCCUPIED, &"doors_left_permit", false],
}
## The doors a conductor works open and close for a player too (driverhints.cpp:1056-1093)
const DOOR_OPERATIONS:Array[Hint] = [Hint.DOOR_RIGHT_OPEN, Hint.DOOR_RIGHT_CLOSE, Hint.DOOR_LEFT_OPEN, Hint.DOOR_LEFT_CLOSE]
## A pantograph's hint in a cab with the pantograph selector, as the player is shown it while the
## selector is to be turned to a preset raising it (MaszynaCabinPantographPresets.pantograph_control()) -
## lowering keeps its own words; the original has no such text, its hints show no key
const PANTOGRAPH_SELECTOR_TEXTS:Dictionary = {
    Hint.FRONT_PANTOGRAPH_VALVE_ON: "Select pantograph A",
    Hint.REAR_PANTOGRAPH_VALVE_ON: "Select pantograph B",
}
## The same once the preset is right and the valves lever sets the valves to it - a lever with no
## key, which the hint sends the player's hand to
const PANTOGRAPH_VALVES_LEVER_TEXTS:Dictionary = {
    Hint.FRONT_PANTOGRAPH_VALVE_ON: "Raise pantograph A with the switch in the cab",
    Hint.FRONT_PANTOGRAPH_VALVE_OFF: "Lower pantograph A with the switch in the cab",
    Hint.REAR_PANTOGRAPH_VALVE_ON: "Raise pantograph B with the switch in the cab",
    Hint.REAR_PANTOGRAPH_VALVE_OFF: "Lower pantograph B with the switch in the cab",
}
## The traction motors' blowers at an end: the hint and the end's commands, switched on and its
## "off" switch let go (MotorBlowersSwitchOff(false), MotorBlowersSwitch(true), driverhints.cpp:416-441)
const MOTOR_BLOWERS:Dictionary = {
    Hint.FRONT_MOTOR_BLOWERS_ON: [RailVehicleController.COUPLER_END_FRONT, &"motor_blowers_front", &"motor_blowers_front_switch_off"],
    Hint.REAR_MOTOR_BLOWERS_ON: [RailVehicleController.COUPLER_END_REAR, &"motor_blowers_rear", &"motor_blowers_rear_switch_off"],
}

## The control a hint is about and the gesture of the player's hand that does it - what the hints
## window shows its key by (MaszynaCabinLogic.get_action()). A hint whose step goes either way
## (DIRECTION_NONE), is let go (a horn's, a releaser's end) or has no
## key of its own (sanding, heating, the headcodes) is not here
const CONTROLS:Dictionary = {
    Hint.BATTERY_ON: [&"battery_sw", CabinLogic.Gesture.PRESS],
    Hint.BATTERY_OFF: [&"battery_sw", CabinLogic.Gesture.PRESS],
    Hint.RADIO_ON: [&"radio_sw", CabinLogic.Gesture.PRESS],
    Hint.RADIO_OFF: [&"radio_sw", CabinLogic.Gesture.PRESS],
    Hint.OIL_PUMP_ON: [&"oilpump_sw", CabinLogic.Gesture.PRESS],
    Hint.OIL_PUMP_OFF: [&"oilpump_sw", CabinLogic.Gesture.PRESS],
    Hint.FUEL_PUMP_ON: [&"fuelpump_sw", CabinLogic.Gesture.PRESS],
    Hint.FUEL_PUMP_OFF: [&"fuelpump_sw", CabinLogic.Gesture.PRESS],
    Hint.PANTOGRAPH_AIR_SOURCE_SET_MAIN: [&"pantcompressorvalve_sw", CabinLogic.Gesture.PRESS],
    Hint.PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY: [&"pantcompressorvalve_sw", CabinLogic.Gesture.PRESS],
    Hint.PANTOGRAPH_COMPRESSOR_ON: [&"pantcompressor_sw", CabinLogic.Gesture.PRESS],
    # the compressor runs while its switch is held (Train.cpp:10114): the same key, let go
    Hint.PANTOGRAPH_COMPRESSOR_OFF: [&"pantcompressor_sw", CabinLogic.Gesture.PRESS],
    # the pantographs' master valve: Ctrl+Shift+O opens it in any cab, with its lever or without
    # (OnCommand_pantographtoggleselected, Train.cpp:3368)
    Hint.PANTOGRAPHS_VALVE_ON: [MaszynaCabinPantographSelected.RAISE, CabinLogic.Gesture.PRESS],
    # a cab with the pantograph selector names its own (get_list())
    Hint.FRONT_PANTOGRAPH_VALVE_ON: [&"pantfront_sw", CabinLogic.Gesture.PRESS],
    Hint.FRONT_PANTOGRAPH_VALVE_OFF: [&"pantfront_sw", CabinLogic.Gesture.PRESS],
    Hint.REAR_PANTOGRAPH_VALVE_ON: [&"pantrear_sw", CabinLogic.Gesture.PRESS],
    Hint.REAR_PANTOGRAPH_VALVE_OFF: [&"pantrear_sw", CabinLogic.Gesture.PRESS],
    Hint.CONVERTER_ON: [&"converter_sw", CabinLogic.Gesture.PRESS],
    Hint.CONVERTER_OFF: [&"converter_sw", CabinLogic.Gesture.PRESS],
    Hint.PRIMARY_CONVERTER_OVERLOAD_RESET: [&"converterfuse_bt", CabinLogic.Gesture.PRESS],
    Hint.TRACTION_MOTOR_OVERLOAD_RESET: [&"fuse_bt", CabinLogic.Gesture.PRESS],
    # the motor overload relay's button resets the ground relay as well (FuseOn(), Mover.cpp:6988),
    # on the car under control - the one ground_relay_reset goes to
    Hint.MAIN_CIRCUIT_GROUND_RESET: [&"fuse_bt", CabinLogic.Gesture.PRESS],
    Hint.LINE_BREAKER_CLOSE: [MaszynaCabinMainSwitch.KEY, CabinLogic.Gesture.PRESS],
    Hint.LINE_BREAKER_OPEN: [MaszynaCabinMainSwitch.KEY, CabinLogic.Gesture.PRESS],
    Hint.COMPRESSOR_ON: [&"compressor_sw", CabinLogic.Gesture.PRESS],
    Hint.COMPRESSOR_OFF: [&"compressor_sw", CabinLogic.Gesture.PRESS],
    Hint.FRONT_MOTOR_BLOWERS_ON: [&"motorblowersfront_sw", CabinLogic.Gesture.PRESS],
    Hint.FRONT_MOTOR_BLOWERS_OFF: [&"motorblowersfront_sw", CabinLogic.Gesture.PRESS],
    Hint.REAR_MOTOR_BLOWERS_ON: [&"motorblowersrear_sw", CabinLogic.Gesture.PRESS],
    Hint.REAR_MOTOR_BLOWERS_OFF: [&"motorblowersrear_sw", CabinLogic.Gesture.PRESS],
    Hint.SPRING_BRAKE_ON: [&"springbraketoggle_bt", CabinLogic.Gesture.PRESS],
    Hint.SPRING_BRAKE_OFF: [&"springbraketoggle_bt", CabinLogic.Gesture.PRESS],
    Hint.MANUAL_BRAKE_ON: [MaszynaCabinManualBrake.CONTROL, CabinLogic.Gesture.INCREASE],
    Hint.MANUAL_BRAKE_OFF: [MaszynaCabinManualBrake.CONTROL, CabinLogic.Gesture.DECREASE],
    Hint.MASTER_CONTROLLER_SET_SERIES_MODE: [MASTER_CONTROLLER, CabinLogic.Gesture.DECREASE],
    # only up: the original steps up while the position has no clutch in (driverhints.cpp:491-494)
    Hint.MASTER_CONTROLLER_SET_IDLE: [MASTER_CONTROLLER, CabinLogic.Gesture.INCREASE],
    Hint.WATER_HEATER_ON: [&"waterheater_sw", CabinLogic.Gesture.PRESS],
    Hint.WATER_HEATER_OFF: [&"waterheater_sw", CabinLogic.Gesture.PRESS],
    Hint.WATER_HEATER_BREAKER_ON: [&"waterheaterbreaker_sw", CabinLogic.Gesture.PRESS],
    Hint.WATER_HEATER_BREAKER_OFF: [&"waterheaterbreaker_sw", CabinLogic.Gesture.PRESS],
    Hint.WATER_PUMP_ON: [&"waterpump_sw", CabinLogic.Gesture.PRESS],
    Hint.WATER_PUMP_OFF: [&"waterpump_sw", CabinLogic.Gesture.PRESS],
    Hint.WATER_PUMP_BREAKER_ON: [&"waterpumpbreaker_sw", CabinLogic.Gesture.PRESS],
    Hint.WATER_PUMP_BREAKER_OFF: [&"waterpumpbreaker_sw", CabinLogic.Gesture.PRESS],
    Hint.WATER_CIRCUITS_LINK_ON: [&"watercircuitslink_sw", CabinLogic.Gesture.PRESS],
    Hint.WATER_CIRCUITS_LINK_OFF: [&"watercircuitslink_sw", CabinLogic.Gesture.PRESS],
    Hint.MASTER_CONTROLLER_SET_ZERO_SPEED: [MASTER_CONTROLLER, CabinLogic.Gesture.DECREASE],
    Hint.MASTER_CONTROLLER_SET_REVERSER_UNLOCK: [MASTER_CONTROLLER, CabinLogic.Gesture.DECREASE],
    Hint.TRAIN_BRAKE_RELEASE: [TRAIN_BRAKE_RELEASE, CabinLogic.Gesture.PRESS],
    Hint.TRAIN_BRAKE_APPLY: [TRAIN_BRAKE, CabinLogic.Gesture.INCREASE],
    Hint.DIRECTION_FORWARD: [REVERSER, CabinLogic.Gesture.INCREASE],
    Hint.DIRECTION_BACKWARD: [REVERSER, CabinLogic.Gesture.DECREASE],
    Hint.CONSIST_DOOR_LOCKS_ON: [&"door_signalling_sw", CabinLogic.Gesture.PRESS],
    Hint.DEPARTURE_SIGNAL_ON: [&"departure_signal_bt", CabinLogic.Gesture.PRESS],
    Hint.DOOR_RIGHT_OPEN: [&"door_right_sw", CabinLogic.Gesture.PRESS],
    # the all-close button closes both sides under the same condition as the side toggles
    # (_driver_controlled(), doors.gd) - its key is the one actually on a modern cab's panel,
    # where the legacy per-side toggle has no gauge and only a keyboard fallback (reports: 36WE)
    Hint.DOOR_RIGHT_CLOSE: [MaszynaCabinDoors.ALL_CLOSE, CabinLogic.Gesture.PRESS],
    Hint.DOOR_LEFT_OPEN: [&"door_left_sw", CabinLogic.Gesture.PRESS],
    Hint.DOOR_LEFT_CLOSE: [MaszynaCabinDoors.ALL_CLOSE, CabinLogic.Gesture.PRESS],
    # a permit is revoked by closing the doors (Mover.cpp:8745-8749) - a push permit button only
    # grants (Train.cpp:7213-7220), so the revoking hints have no key; but the preset switch's,
    # where the vehicle has one (get_list())
    Hint.DOOR_RIGHT_PERMIT_ON: [&"doorrightpermit_sw", CabinLogic.Gesture.PRESS],
    Hint.DOOR_LEFT_PERMIT_ON: [&"doorleftpermit_sw", CabinLogic.Gesture.PRESS],
    Hint.DOOR_PERMIT_REVOKE_ALL: [MaszynaCabinDoorPermitRevoke.CONTROL, CabinLogic.Gesture.PRESS],
    Hint.SANDING_ON: [&"sand_bt", CabinLogic.Gesture.PRESS],
    Hint.HORN_ON: [&"hornlow_bt", CabinLogic.Gesture.PRESS],
    Hint.CONSIST_HEATING_ON: [&"trainheating_sw", CabinLogic.Gesture.PRESS],
    Hint.CONSIST_HEATING_OFF: [&"trainheating_sw", CabinLogic.Gesture.PRESS],
    Hint.SECURITY_SYSTEM_RESET: [SECURITY_RESET, CabinLogic.Gesture.PRESS],
    Hint.SHP_SYSTEM_RESET: [CABSIGNAL_RESET, CabinLogic.Gesture.PRESS],
    Hint.SECOND_CONTROLLER_SET_ZERO: [SECOND_CONTROLLER, CabinLogic.Gesture.DECREASE],
    Hint.TRACTIVE_FORCE_DECREASE: [MASTER_CONTROLLER, CabinLogic.Gesture.DECREASE],
    Hint.TRACTIVE_FORCE_INCREASE: [MASTER_CONTROLLER, CabinLogic.Gesture.INCREASE],
    Hint.BRAKING_FORCE_DECREASE: [TRAIN_BRAKE, CabinLogic.Gesture.DECREASE],
    Hint.BRAKING_FORCE_INCREASE: [TRAIN_BRAKE, CabinLogic.Gesture.INCREASE],
    Hint.BRAKING_FORCE_SET_ZERO: [TRAIN_BRAKE_RELEASE, CabinLogic.Gesture.PRESS],
    Hint.INDEPENDENT_BRAKE_APPLY: [INDEPENDENT_BRAKE, CabinLogic.Gesture.INCREASE],
    Hint.INDEPENDENT_BRAKE_RELEASE: [INDEPENDENT_BRAKE, CabinLogic.Gesture.DECREASE],
    Hint.RELEASER_ON: [RELEASER, CabinLogic.Gesture.PRESS],
    Hint.BUFFERS_COMPRESS: [MASTER_CONTROLLER, CabinLogic.Gesture.INCREASE],
    Hint.CAB_ACTIVATION: [&"cabactivation_sw", CabinLogic.Gesture.PRESS],
    Hint.CAB_DEACTIVATION: [&"cabactivation_sw", CabinLogic.Gesture.PRESS],
}

## The hints that rule each other out (remove_train_brake_hints(), remove_master_controller_hints(),
## remove_reverser_hints(), driverhints.cpp:46-76)
const TRAIN_BRAKE_HINTS:Array[Hint] = [
    Hint.TRAIN_BRAKE_SET_PIPE_UNLOCK, Hint.TRAIN_BRAKE_RELEASE, Hint.TRAIN_BRAKE_APPLY, Hint.BRAKING_FORCE_DECREASE,
    Hint.BRAKING_FORCE_INCREASE, Hint.BRAKING_FORCE_SET_ZERO, Hint.BRAKING_FORCE_LAP,
]
const MASTER_CONTROLLER_HINTS:Array[Hint] = [
    Hint.MASTER_CONTROLLER_SET_IDLE, Hint.MASTER_CONTROLLER_SET_SERIES_MODE, Hint.MASTER_CONTROLLER_SET_ZERO_SPEED,
    Hint.MASTER_CONTROLLER_SET_REVERSER_UNLOCK, Hint.TRACTIVE_FORCE_DECREASE, Hint.TRACTIVE_FORCE_INCREASE,
    Hint.BUFFERS_COMPRESS,
]
## The reverser hint of the vehicle's one way and the other - what a rear cab shows instead
const REVERSER_SIDES:Dictionary[Hint, Hint] = {
    Hint.DIRECTION_FORWARD: Hint.DIRECTION_BACKWARD,
    Hint.DIRECTION_BACKWARD: Hint.DIRECTION_FORWARD,
}
const REVERSER_HINTS:Array[Hint] = [Hint.DIRECTION_FORWARD, Hint.DIRECTION_BACKWARD, Hint.DIRECTION_OTHER, Hint.DIRECTION_NONE]
## The group of hints a hint's cue takes away - the others of it, the hint keeping its place
const GROUPS:Dictionary = {
    Hint.MASTER_CONTROLLER_SET_IDLE: MASTER_CONTROLLER_HINTS,
    Hint.MASTER_CONTROLLER_SET_SERIES_MODE: MASTER_CONTROLLER_HINTS,
    Hint.MASTER_CONTROLLER_SET_ZERO_SPEED: MASTER_CONTROLLER_HINTS,
    Hint.MASTER_CONTROLLER_SET_REVERSER_UNLOCK: MASTER_CONTROLLER_HINTS,
    Hint.SECOND_CONTROLLER_SET_ZERO: MASTER_CONTROLLER_HINTS,
    Hint.TRACTIVE_FORCE_DECREASE: MASTER_CONTROLLER_HINTS,
    Hint.TRACTIVE_FORCE_INCREASE: MASTER_CONTROLLER_HINTS,
    Hint.BUFFERS_COMPRESS: MASTER_CONTROLLER_HINTS,
    Hint.TRAIN_BRAKE_SET_PIPE_UNLOCK: TRAIN_BRAKE_HINTS,
    Hint.TRAIN_BRAKE_RELEASE: TRAIN_BRAKE_HINTS,
    Hint.TRAIN_BRAKE_APPLY: TRAIN_BRAKE_HINTS,
    Hint.BRAKING_FORCE_DECREASE: TRAIN_BRAKE_HINTS,
    Hint.BRAKING_FORCE_INCREASE: TRAIN_BRAKE_HINTS,
    Hint.BRAKING_FORCE_SET_ZERO: TRAIN_BRAKE_HINTS,
    Hint.BRAKING_FORCE_LAP: TRAIN_BRAKE_HINTS,
    Hint.DIRECTION_FORWARD: REVERSER_HINTS,
    Hint.DIRECTION_BACKWARD: REVERSER_HINTS,
    Hint.DIRECTION_OTHER: REVERSER_HINTS,
    Hint.DIRECTION_NONE: REVERSER_HINTS,
}
## The other hints a hint's cue takes away. Quirk kept: the auxiliary air source takes away the
## pantograph compressor's hint, not the main air source's (driverhints.cpp:229)
const OPPOSITES:Dictionary = {
    Hint.BATTERY_ON: [Hint.BATTERY_OFF],
    Hint.BATTERY_OFF: [Hint.BATTERY_ON],
    Hint.CAB_ACTIVATION: [Hint.CAB_DEACTIVATION, Hint.CAB_DEACTIVATION_OTHER_END],
    Hint.CAB_DEACTIVATION: [Hint.CAB_ACTIVATION, Hint.CAB_DEACTIVATION_OTHER_END],
    Hint.CAB_DEACTIVATION_OTHER_END: [Hint.CAB_ACTIVATION, Hint.CAB_DEACTIVATION],
    Hint.RADIO_ON: [Hint.RADIO_OFF],
    Hint.RADIO_OFF: [Hint.RADIO_ON],
    Hint.OIL_PUMP_ON: [Hint.OIL_PUMP_OFF],
    Hint.OIL_PUMP_OFF: [Hint.OIL_PUMP_ON],
    Hint.FUEL_PUMP_ON: [Hint.FUEL_PUMP_OFF],
    Hint.FUEL_PUMP_OFF: [Hint.FUEL_PUMP_ON],
    Hint.PANTOGRAPH_AIR_SOURCE_SET_MAIN: [Hint.PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY],
    Hint.PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY: [Hint.PANTOGRAPH_COMPRESSOR_ON],
    Hint.PANTOGRAPH_COMPRESSOR_ON: [Hint.PANTOGRAPH_COMPRESSOR_OFF],
    Hint.PANTOGRAPH_COMPRESSOR_OFF: [Hint.PANTOGRAPH_COMPRESSOR_ON],
    Hint.PANTOGRAPHS_VALVE_ON: [Hint.PANTOGRAPHS_VALVE_OFF],
    Hint.FRONT_PANTOGRAPH_VALVE_ON: [Hint.FRONT_PANTOGRAPH_VALVE_OFF],
    Hint.FRONT_PANTOGRAPH_VALVE_OFF: [Hint.FRONT_PANTOGRAPH_VALVE_ON],
    Hint.REAR_PANTOGRAPH_VALVE_ON: [Hint.REAR_PANTOGRAPH_VALVE_OFF],
    Hint.REAR_PANTOGRAPH_VALVE_OFF: [Hint.REAR_PANTOGRAPH_VALVE_ON],
    Hint.CONVERTER_ON: [Hint.CONVERTER_OFF],
    Hint.CONVERTER_OFF: [Hint.CONVERTER_ON],
    Hint.LINE_BREAKER_CLOSE: [Hint.LINE_BREAKER_OPEN],
    Hint.LINE_BREAKER_OPEN: [Hint.LINE_BREAKER_CLOSE],
    Hint.COMPRESSOR_ON: [Hint.COMPRESSOR_OFF],
    Hint.COMPRESSOR_OFF: [Hint.COMPRESSOR_ON],
    Hint.FRONT_MOTOR_BLOWERS_ON: [Hint.FRONT_MOTOR_BLOWERS_OFF],
    Hint.REAR_MOTOR_BLOWERS_ON: [Hint.REAR_MOTOR_BLOWERS_OFF],
    Hint.SPRING_BRAKE_ON: [Hint.SPRING_BRAKE_OFF],
    Hint.SPRING_BRAKE_OFF: [Hint.SPRING_BRAKE_ON],
    Hint.MANUAL_BRAKE_ON: [Hint.MANUAL_BRAKE_OFF],
    Hint.MANUAL_BRAKE_OFF: [Hint.MANUAL_BRAKE_ON],
    Hint.WATER_PUMP_ON: [Hint.WATER_PUMP_OFF],
    Hint.WATER_PUMP_OFF: [Hint.WATER_PUMP_ON],
    Hint.WATER_PUMP_BREAKER_ON: [Hint.WATER_PUMP_BREAKER_OFF],
    Hint.WATER_PUMP_BREAKER_OFF: [Hint.WATER_PUMP_BREAKER_ON],
    Hint.WATER_HEATER_ON: [Hint.WATER_HEATER_OFF],
    Hint.WATER_HEATER_OFF: [Hint.WATER_HEATER_ON],
    Hint.WATER_HEATER_BREAKER_ON: [Hint.WATER_HEATER_BREAKER_OFF],
    Hint.WATER_HEATER_BREAKER_OFF: [Hint.WATER_HEATER_BREAKER_ON],
    Hint.WATER_CIRCUITS_LINK_ON: [Hint.WATER_CIRCUITS_LINK_OFF],
    Hint.WATER_CIRCUITS_LINK_OFF: [Hint.WATER_CIRCUITS_LINK_ON],
    # the tractive force taken up clears what braked it (driverhints.cpp:571-576)
    Hint.TRACTIVE_FORCE_INCREASE: [Hint.BRAKING_FORCE_INCREASE, Hint.INDEPENDENT_BRAKE_APPLY],
    Hint.INDEPENDENT_BRAKE_APPLY: [Hint.INDEPENDENT_BRAKE_RELEASE],
    Hint.INDEPENDENT_BRAKE_RELEASE: [Hint.INDEPENDENT_BRAKE_APPLY],
    Hint.SANDING_ON: [Hint.SANDING_OFF],
    Hint.SANDING_OFF: [Hint.SANDING_ON],
    Hint.HORN_ON: [Hint.HORN_OFF],
    Hint.DEPARTURE_SIGNAL_ON: [Hint.DEPARTURE_SIGNAL_OFF],
    Hint.DEPARTURE_SIGNAL_OFF: [Hint.DEPARTURE_SIGNAL_ON],
    Hint.DOOR_RIGHT_OPEN: [Hint.DOOR_RIGHT_CLOSE],
    Hint.DOOR_RIGHT_CLOSE: [Hint.DOOR_RIGHT_OPEN],
    Hint.DOOR_LEFT_OPEN: [Hint.DOOR_LEFT_CLOSE],
    Hint.DOOR_LEFT_CLOSE: [Hint.DOOR_LEFT_OPEN],
    Hint.DOOR_RIGHT_PERMIT_ON: [Hint.DOOR_RIGHT_PERMIT_OFF],
    Hint.DOOR_RIGHT_PERMIT_OFF: [Hint.DOOR_RIGHT_PERMIT_ON],
    Hint.DOOR_LEFT_PERMIT_ON: [Hint.DOOR_LEFT_PERMIT_OFF],
    Hint.DOOR_LEFT_PERMIT_OFF: [Hint.DOOR_LEFT_PERMIT_ON],
    Hint.CONSIST_LIGHTS_ON: [Hint.CONSIST_LIGHTS_OFF],
    Hint.CONSIST_LIGHTS_OFF: [Hint.CONSIST_LIGHTS_ON],
    Hint.CONSIST_HEATING_ON: [Hint.CONSIST_HEATING_OFF],
    Hint.CONSIST_HEATING_OFF: [Hint.CONSIST_HEATING_ON],
    Hint.HEADCODE_PC1: [Hint.HEADCODE_PC2, Hint.HEADCODE_TB1, Hint.LIGHTS_OFF],
    Hint.HEADCODE_PC2: [Hint.HEADCODE_PC1, Hint.HEADCODE_TB1, Hint.LIGHTS_OFF],
    Hint.HEADCODE_TB1: [Hint.HEADCODE_PC1, Hint.HEADCODE_PC2, Hint.HEADCODE_PC5, Hint.LIGHTS_OFF],
    Hint.HEADCODE_PC5: [Hint.HEADCODE_TB1, Hint.LIGHTS_OFF],
    Hint.LIGHTS_OFF: [Hint.HEADCODE_PC1, Hint.HEADCODE_PC2, Hint.HEADCODE_PC5, Hint.HEADCODE_TB1],
    Hint.RELEASER_ON: [Hint.RELEASER_OFF],
    Hint.RELEASER_OFF: [Hint.RELEASER_ON],
}
## The hints that raise the pantographs
const PANTOGRAPHS_RAISING:Array[Hint] = [
    Hint.PANTOGRAPHS_VALVE_ON, Hint.FRONT_PANTOGRAPH_VALVE_ON, Hint.REAR_PANTOGRAPH_VALVE_ON]
## Not the original's: a hint listed ahead of the hints it must come before, which may be in the
## list already. The pantographs' air falls short only after they were hinted up (reports#36): at
## the end of the list a player raised them on the main reservoir, the three-way valve not turned
const PRECEDING:Dictionary = {
    Hint.PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY: PANTOGRAPHS_RAISING,
    Hint.PANTOGRAPH_COMPRESSOR_ON: PANTOGRAPHS_RAISING,
    Hint.WAIT_PANTOGRAPH_PRESSURE_TOO_LOW: PANTOGRAPHS_RAISING,
}
## Hints the original takes but never keeps: the lapped brake and the horn off (driverhints.cpp:874,
## 1005); the horn's own hint goes by itself
const UNKEPT:Array[Hint] = [Hint.BRAKING_FORCE_LAP, Hint.HORN_OFF]

const LINE_BREAKER_CLOSE:StringName = MaszynaCabinMainSwitch.ON_BUTTON
const LINE_BREAKER_OPEN:StringName = MaszynaCabinMainSwitch.OFF_BUTTON
const MASTER_CONTROLLER:StringName = &"mainctrl"
const SECOND_CONTROLLER:StringName = &"scndctrl"
const REVERSER:StringName = &"dirkey"
const TRAIN_BRAKE_RELEASE:StringName = MaszynaCabinControls.BRAKE_LEVEL_DRIVE
const SECURITY_RESET:StringName = &"security_reset_bt"
const CABSIGNAL_RESET:StringName = &"shp_reset_bt"
const RELEASER:StringName = &"releaser_bt"
const TRAIN_BRAKE:StringName = &"brakectrl"
## The light selector (lights_sw, Train.cpp:5220) and the hints it lights
const LIGHT_SELECTOR:StringName = &"lights_sw"
const LIGHT_CODES:Array[Hint] = [Hint.HEADCODE_PC1, Hint.HEADCODE_PC2, Hint.HEADCODE_PC5, Hint.HEADCODE_TB1, Hint.LIGHTS_OFF]
## The door permit preset switch (Train.cpp:11853) and its preset of no doors (DoorPermitList=)
const DOOR_PERMIT_PRESET:StringName = &"doorpermitpreset_sw"
const NO_DOORS_PERMITTED:int = 0
## The universal brake buttons' cab controls, by their number 1-3 (Train.cpp:11838)
const UNIVERSAL_BRAKE_BUTTON:String = "universalbrake%d_bt"
## Releasing an EP brake: the handle down to its EP releasing position, below the driving one,
## which only holds the EP brake applied (TFVel6 bh_EPN = bh_RP, hamulce.cpp:34)
const EP_BRAKE_RELEASE_CONTROL:Array = [TRAIN_BRAKE, CabinLogic.Gesture.DECREASE]
const INDEPENDENT_BRAKE:StringName = &"localbrake"

## ManualBrakePosNo (MOVER.h:111): the hand brake's wheel turned all the way
const MANUAL_BRAKE_POSITIONS:int = 20
## HandleUnlock with no position the pipe is unlocked at (HandlePipeUnlockPos= absent, Mover.cpp:10507)
const PIPE_UNLOCK_NONE:float = -3.0
## The light level the compartment lights are wanted under, and kept on under (driverhints.cpp:1158,
## 1171; control_compartment_lights(), Driver.cpp:6530-6535)
const COMPARTMENT_LIGHTS_ON_LEVEL:float = 0.35
const COMPARTMENT_LIGHTS_OFF_LEVEL:float = 0.40
## The horn's hint lasts this much longer than the horn is to sound [s], and goes once the time is
## this close to gone (fWarningDuration + 5.0 < 0.05, driverhints.cpp:1002)
const HORN_HINT_EXTRA_TIME:float = 5.0
const HORN_HINT_END:float = 0.05
## WarningSignal's horns (MaszynaMoverRailVehicleHorns): the low and the high tone
const HORN_LOW:int = 1
const HORN_HIGH:int = 2
## The departure signal no longer matters past this speed [km/h] (driverhints.cpp:1040)
const DEPARTURE_SIGNAL_MAX_SPEED:float = 5.0
## No power comes from an EIM controller at or under this share (IsPower, Mover.cpp:7273)
const NO_POWER_EIMIC:float = 0.005
## The train brake handle counts as at a position within this (is_equal(..., 0.2),
## driverhints.cpp:805, 856, 868)
const HANDLE_TOLERANCE:float = 0.2
## A handle held by time counts as running once its control pressure is this close under the
## pipe's highest (HighPipePress - 0.05, driverhints.cpp:806)
const HANDLE_CONTROL_MARGIN:float = 0.05
## The share of the tractive or braking force a decrease is to take off, and what it takes at least
## [N] (driverhints.cpp:557-561, 834); an increase is to add BRAKING_INCREASE_SHARE or at least
## BRAKING_INCREASE_MIN [N] (driverhints.cpp:851-855)
const DECREASE_SHARE:float = 0.95
const DECREASE_MIN:float = 5.0
const BRAKING_INCREASE_SHARE:float = 1.05
const BRAKING_INCREASE_MIN:float = 5.0
## The acceleration still missing that keeps the tractive force's hint [m/s2] (driverhints.cpp:582)
const TRACTIVE_ACCELERATION_MARGIN:float = 0.05
## An EIM controller asks for its full power at this (eimic_real >= 1.0, driverhints.cpp:583)
const EIM_FULL_POWER:float = 1.0
## Pressing the buffers is done once the force is over this [N] (driverhints.cpp:591)
const PRESSED_BUFFERS_FORCE:float = 30.0
## The train's brakes released: no cylinder over this [bar] (fReady < 0.4, driverhints.cpp:868)
const RELEASED_BRAKE_PRESSURE:float = 0.4
## The local brake counts as released under this share (LocalBrakePosA < 0.05, driverhints.cpp:908)
const RELEASED_LOCAL_BRAKE:float = 0.05
## The main reservoir counts as full over this [bar] (ScndPipePress > 4.5, driverhints.cpp:744)
const FULL_MAIN_RESERVOIR:float = 4.5
## The pantographs' tank counts as full at this [bar], an EMU's at EMU_FULL_PANTOGRAPH_TANK
## (driverhints.cpp:752; PantPressLockActive's 4.6 of an EMU is not published - TODO.md)
const FULL_PANTOGRAPH_TANK:float = 4.2
const EMU_FULL_PANTOGRAPH_TANK:float = 2.6


## One hint in the driver's list: what it is and its parameter - the speed over which it no
## longer matters, a position or a channel to show, the force to reach
class Queued:
    var hint:Hint
    var parameter:float

    func _init(p_hint:Hint, p_parameter:float) -> void:
        hint = p_hint
        parameter = p_parameter


## A vehicle command the driver gives, sent only when the vehicle has it; null when it has not.
## The original's driver calls the Mover, where a device the vehicle lacks does nothing
## (Sandbox() switches nothing on without sand, Mover.cpp:3070); here the component that registers
## the command is missing (an EN96 has no RailVehicleSwitches, so no "sand").
static func send(vehicle:RID, command:StringName, p1:Variant = null, p2:Variant = null) -> Variant:
    if not VehicleServer.vehicle_has_command(vehicle, command):
        return null
    return VehicleServer.vehicle_send_command(vehicle, command, p1, p2)


## cue_action() (driverhints.cpp:79-1350): a driver the computer is takes the step - by `action`
## when the step is the driver's own traction's or braking's, else by the hint's control or
## command - and the step is kept in the driver's list until the vehicle shows it done, the hints
## it rules out taken away. `parameter`: the original's Actionparameter. True when it is done.
## A switch, a button or a command is given only while the step is not done: the original sets the
## Mover's value again on every cue, here a command would renew the vehicle's state for nothing.
static func cue(situation:MaszynaDriverTraction.Situation, hint:Hint, parameter:float = 0.0,
        action:Callable = Callable()) -> bool:
    var vehicle:RID = situation.vehicle
    var cabin:RID = situation.cabin
    var acting:bool = DriverServer.vehicle_is_control_active(vehicle)
    if hint in DOOR_OPERATIONS:
        var doors:RailVehicleDoors = VehicleServer.vehicle_component_get(
                vehicle, VehicleComponentType.COMPONENT_DOORS) as RailVehicleDoors
        acting = acting or (doors != null and doors.open_method == RailVehicleDoors.CONTROLS_CONDUCTOR)
    if acting and action.is_valid():
        action.call()
    elif acting:
        # the device where the step wants it - the hint's own check, but for the checks that look
        # past the device: a pantograph to raise wanted whatever the speed, the oil pump whatever
        # the engine, the sand whatever the wheels, the battery whatever feeds the low voltage
        var done:bool = is_done(situation, hint, 0.0 if hint in PANTOGRAPH_VALVES else parameter)
        match hint:
            Hint.BATTERY_OFF:
                var power_supply:RailVehiclePowerSupply = _power_supply(vehicle)
                done = power_supply == null or not power_supply.get_battery_enabled()
            Hint.OIL_PUMP_ON:
                # a pump that starts on its own takes no switching (start_type != manual,
                # driverhints.cpp:171)
                var diesel:RailVehicleDieselEngine = _diesel(vehicle)
                done = diesel == null or not diesel.oil_pump_start_mode == RailVehicleController.START_MODE_MANUAL \
                        or diesel.get_oil_pump_enabled()
            Hint.SANDING_ON:
                var switches:RailVehicleSwitches = _switches(situation.controlling)
                done = switches == null or switches.get_sand_active()
            Hint.WATER_PUMP_ON:
                var diesel:RailVehicleDieselEngine = _diesel(situation.controlling)
                done = diesel == null or diesel.get_water_pump_enabled()
            Hint.WATER_CIRCUITS_LINK_ON, Hint.WATER_CIRCUITS_LINK_OFF:
                var diesel:RailVehicleDieselEngine = _diesel(situation.controlling)
                done = diesel == null or diesel.get_water_circuits_link() == (hint == Hint.WATER_CIRCUITS_LINK_ON)
            Hint.CONSIST_LIGHTS_ON, Hint.CONSIST_LIGHTS_OFF:
                done = (VehicleServer.vehicle_get_controller(vehicle) as RailVehicleController) \
                        .get_compartment_lights_enabled() == (hint == Hint.CONSIST_LIGHTS_ON)
            Hint.DEPARTURE_SIGNAL_ON:
                var doors:RailVehicleDoors = _doors(vehicle)
                done = doors == null or doors.get_departure_signal()
        if not done and SWITCHES.has(hint):
            # a cab activated only with the low voltage on (driverhints.cpp:107)
            if not hint == Hint.CAB_ACTIVATION or _power24_available(vehicle):
                CabinSystem.act(cabin, SWITCHES[hint][0], &"toggle", SWITCHES[hint][1])
        elif not done and BUTTONS.has(hint):
            CabinSystem.act(cabin, BUTTONS[hint], &"hold")
            CabinSystem.act(cabin, BUTTONS[hint], &"release")
        elif not done and PANTOGRAPH_VALVES.has(hint):
            send(situation.trainset.pantograph_unit, &"pantograph_valve_operate",
                    PANTOGRAPH_VALVES[hint][0], PANTOGRAPH_VALVES[hint][1])
        elif not done and COMMANDS.has(hint):
            send(device(situation, COMMANDS[hint][0]), COMMANDS[hint][1], COMMANDS[hint][2])
        match hint:
            Hint.FRONT_MOTOR_BLOWERS_ON, Hint.REAR_MOTOR_BLOWERS_ON:
                if not done:
                    send(vehicle, MOTOR_BLOWERS[hint][2], false)
                    send(vehicle, MOTOR_BLOWERS[hint][1], true)
            # the hand brake's wheel turned all the way (IncManualBrakeLevel(ManualBrakePosNo),
            # driverhints.cpp:466-487)
            Hint.MANUAL_BRAKE_ON, Hint.MANUAL_BRAKE_OFF:
                if not done:
                    for _turn:int in MANUAL_BRAKE_POSITIONS:
                        send(vehicle, &"manual_brake_increase" if hint == Hint.MANUAL_BRAKE_ON else &"manual_brake_decrease")
            # the switch and its "off" switch (driverhints.cpp:1148-1173)
            Hint.CONSIST_LIGHTS_ON, Hint.CONSIST_LIGHTS_OFF:
                if not done:
                    var on:bool = hint == Hint.CONSIST_LIGHTS_ON
                    send(vehicle, &"compartment_lights", on)
                    send(vehicle, &"compartment_lights_switch_off", not on)
            # the horns of WarningSignal's bits (driverhints.cpp:993-1004)
            Hint.HORN_ON:
                send(vehicle, &"horn_low", bool(int(parameter) & HORN_LOW))
                send(vehicle, &"horn_high", bool(int(parameter) & HORN_HIGH))
            Hint.HORN_OFF:
                send(vehicle, &"horn_low", false)
                send(vehicle, &"horn_high", false)
            # main_on_bt held down on one update and let go on the next - the cab closes the breaker
            # after InitialCtrlDelay of holding, or on the release (MaszynaCabinMainSwitch), and a
            # driver's update comes after its reaction time, longer than the delay (PrepareTime,
            # Driver.cpp:158)
            Hint.LINE_BREAKER_CLOSE:
                if CabinSystem.get_control(cabin, LINE_BREAKER_CLOSE):
                    CabinSystem.act(cabin, LINE_BREAKER_CLOSE, &"release")
                elif not _main_switch_enabled(vehicle):
                    CabinSystem.act(cabin, LINE_BREAKER_CLOSE, &"hold")
            Hint.LINE_BREAKER_OPEN:
                if _main_switch_enabled(vehicle):
                    CabinSystem.act(cabin, LINE_BREAKER_OPEN, &"hold")
                    CabinSystem.act(cabin, LINE_BREAKER_OPEN, &"release")
            # the vigilance's button pressed while the system flashes - also for a cab signal that
            # has no button of its own (driverhints.cpp:1198-1218)
            Hint.SECURITY_SYSTEM_RESET:
                var security:RailVehicleSecuritySystem = _security(vehicle)
                if security and security.get_blinking():
                    CabinSystem.act(cabin, SECURITY_RESET, &"hold")
                    CabinSystem.act(cabin, SECURITY_RESET, &"release")
            Hint.SHP_SYSTEM_RESET:
                if not done:
                    CabinSystem.act(cabin, CABSIGNAL_RESET, &"hold")
                    CabinSystem.act(cabin, CABSIGNAL_RESET, &"release")
            Hint.TRAIN_BRAKE_APPLY:
                situation.braking.apply_train_brake()
            Hint.INDEPENDENT_BRAKE_RELEASE:
                situation.braking.release_local_brake(vehicle, cabin)
            Hint.RELEASER_ON:
                CabinSystem.act(cabin, RELEASER, &"hold")
            Hint.RELEASER_OFF:
                CabinSystem.act(cabin, RELEASER, &"release")
            Hint.MASTER_CONTROLLER_SET_ZERO_SPEED:
                situation.traction.zero(situation)
            Hint.MASTER_CONTROLLER_SET_SERIES_MODE:
                situation.traction.set_series_mode(situation)
            # a diesel's master controller up to its first position with the clutch in (RList[].Mn),
            # so that it does not stall - SN61's idle (driverhints.cpp:489-501)
            Hint.MASTER_CONTROLLER_SET_IDLE:
                var configuration:MaszynaMoverDieselConfiguration = MaszynaDriverTraction.diesel_configuration(
                        VehicleServer.vehicle_component_get(situation.controlling, VehicleComponentType.COMPONENT_ENGINE) as RailVehicleEngine)
                var positions:Array = configuration.throttle_table_positions if configuration else []
                while MaszynaDriverTraction.main_controller_position(situation) < positions.size() \
                        and (positions[MaszynaDriverTraction.main_controller_position(situation)] \
                            as MaszynaMoverThrottlePositionItem).clutch_behavior == MaszynaMoverThrottlePositionItem.CLUTCH_BEHAVIOR_NONE \
                        and MaszynaDriverTraction.step_main(situation, 1):
                    pass
            # the master controller down until the reverser may move (driverhints.cpp:534-547)
            Hint.MASTER_CONTROLLER_SET_REVERSER_UNLOCK:
                var master:RailVehicleMasterController = MaszynaDriverTraction.master_controller(situation.controlling)
                while master and master.get_main_position() > master.direction_change_max_position \
                        and MaszynaDriverTraction.step_main(situation, -1):
                    pass
            # the reverser, relative to the cab, stepped to where it is wanted (OrderDirectionChange(),
            # ZeroDirection(), Driver.cpp:5756-5791); a step the vehicle refuses ends the stepping
            Hint.DIRECTION_FORWARD, Hint.DIRECTION_BACKWARD, Hint.DIRECTION_OTHER, Hint.DIRECTION_NONE:
                var cab:int = _active_cab(vehicle)
                var wanted:int = 0
                match hint:
                    Hint.DIRECTION_FORWARD:
                        wanted = cab
                    Hint.DIRECTION_BACKWARD:
                        wanted = -cab
                    Hint.DIRECTION_OTHER:
                        wanted = situation.state.direction_order * cab
                var controller:VehicleController = VehicleServer.vehicle_get_controller(vehicle)
                var current:int = controller.get_direction()
                while not current == wanted:
                    CabinSystem.act(cabin, REVERSER, &"increase" if wanted > current else &"decrease")
                    var stepped:int = controller.get_direction()
                    if stepped == current:
                        break
                    current = stepped
    var hints:Array[Queued] = situation.state.hints
    # the hint's own parameter, where the original works it out (driverhints.cpp:557-561, 834,
    # 851-855, 897, 546) - the forces read only for the hints that take them: cue() runs dozens of
    # times on every update of every driver
    match hint:
        # the horn's hint keeps no parameter of its own (driverhints.cpp:998)
        Hint.HORN_ON:
            parameter = 0.0
        # quirk kept: min(0, ...) makes the force to reach 0 - the hint stays until no force is left
        Hint.TRACTIVE_FORCE_DECREASE:
            var tractive_force:float = absf(_tractive_force(situation.controlling))
            parameter = minf(0.0, maxf(tractive_force * DECREASE_SHARE, tractive_force - DECREASE_MIN))
        Hint.BRAKING_FORCE_DECREASE:
            var braking_force:float = absf(_braking_force(situation.controlling))
            parameter = minf(0.0, DECREASE_SHARE * braking_force)
        Hint.BRAKING_FORCE_INCREASE:
            var braking_force:float = absf(_braking_force(situation.controlling))
            parameter = maxf(0.0, maxf(braking_force * BRAKING_INCREASE_SHARE, braking_force + BRAKING_INCREASE_MIN))
        Hint.INDEPENDENT_BRAKE_APPLY:
            var configuration:MaszynaMoverEngineConfiguration = MaszynaDriverTraction.engine_configuration(
                    VehicleServer.vehicle_component_get(vehicle, VehicleComponentType.COMPONENT_ENGINE) as RailVehicleEngine)
            var positions:float = MaszynaDriverBraking.LOCAL_BRAKE_POSITIONS
            parameter = (positions - (1.0 if configuration and configuration.cntrl_eim_control_emergency else 0.0)) / positions
        Hint.MASTER_CONTROLLER_SET_REVERSER_UNLOCK:
            var master:RailVehicleMasterController = MaszynaDriverTraction.master_controller(situation.controlling)
            parameter = master.direction_change_max_position if master else 0.0
    var unkept:bool = hint in UNKEPT
    if not unkept and is_done(situation, hint, parameter):
        return true
    var ruled_out:Array = GROUPS.get(hint, []) + OPPOSITES.get(hint, [])
    # the list keeps the order the steps came in, which is the order a player follows it: a hint
    # rules out the others of its group, not itself, and a kept one only when it is listed itself.
    # The original removes the whole group, the hint with it, before its check
    # (remove_master_controller_hints(), remove_reverser_hints(), driverhints.cpp): every update
    # put the idle and the reverser behind the line breaker, which a player following the list
    # closes with an SN61's controller at 0, where its engine does not start
    for index:int in range(hints.size() - 1, -1, -1):
        if hints[index].hint in ruled_out and not hints[index].hint == hint:
            hints.remove_at(index)
    if unkept:
        return true
    for queued:Queued in hints:
        if queued.hint == hint:
            queued.parameter = parameter
            return false
    var preceded:Array = PRECEDING.get(hint, [])
    for index:int in hints.size():
        if hints[index].hint in preceded:
            hints.insert(index, Queued.new(hint, parameter))
            return false
    hints.append(Queued.new(hint, parameter))
    return false


## A hint whose reason has gone leaves the list undone. The original has no such step: a cued hint
## stays until the vehicle shows it done or a hint of its group replaces it (driverhints.cpp:30-35).
static func withdraw(situation:MaszynaDriverTraction.Situation, hint:Hint) -> void:
    var hints:Array[Queued] = situation.state.hints
    for index:int in range(hints.size() - 1, -1, -1):
        if hints[index].hint == hint:
            hints.remove_at(index)


## update_hints() (driverhints.cpp:30-35): the hints the vehicle shows done leave the list
static func update(situation:MaszynaDriverTraction.Situation) -> void:
    var hints:Array[Queued] = situation.state.hints
    for index:int in range(hints.size() - 1, -1, -1):
        if is_done(situation, hints[index].hint, hints[index].parameter):
            hints.remove_at(index)


## The driver's list as it reads now, in the order the hints came: each hint, its text, its
## parameter and whether the vehicle already shows it done (shown green until the next update,
## driveruipanels.cpp:280-294)
static func get_list(situation:MaszynaDriverTraction.Situation) -> Array[Dictionary]:
    var listed:Array[Dictionary] = []
    # the reverser hints count along the vehicle (DirActive * CabActive, driverhints.cpp:921, 932),
    # the reverser and its keys from the cab: from a rear cab the vehicle's backward is the
    # reverser's forward, so the player is shown that one - its words and its key
    var rear_cab:bool = RailVehicleServer.cabin_get_kind(RailVehicleServer.vehicle_get_driver_cabin(situation.vehicle)) \
            == RailVehicleCabinKind.RAIL_VEHICLE_CABIN_REAR
    # the lamp codes hinted at once are one turn of the light selector: towards the preset that shows
    # them all - each towards its own nearest one, an EP09 alone was shown T for Pc5 and Shift+T for
    # Pc1, the preset of T putting out the Pc1 its own Shift+T lit (reports#45)
    var lamp_codes:Array[Hint] = []
    for queued:Queued in situation.state.hints:
        if queued.hint in LIGHT_CODES:
            lamp_codes.append(queued.hint)
    for queued:Queued in situation.state.hints:
        var shown:Hint = queued.hint
        if rear_cab and shown in REVERSER_SIDES:
            shown = REVERSER_SIDES[shown]
        var control:Array = CONTROLS[shown] if CONTROLS.has(shown) else [&"", CabinLogic.Gesture.PRESS]
        # a cab with the pantograph selector raises a pantograph by its preset and the valves lever,
        # its own switch's key doing nothing there (Train.cpp:3150), and a cab without the switch
        # not at all outside the machine room (Train.cpp:3195) - an ED78 and an ET41 were shown O
        # and P (reports#72, #290)
        if shown in PANTOGRAPH_VALVES:
            var cab_logic:MaszynaCabinLogic = CabinSystem.vehicle_get_cab_logic(situation.vehicle) as MaszynaCabinLogic
            var cab_control:Array = cab_logic.pantograph_control(PANTOGRAPH_VALVES[shown][0], PANTOGRAPH_VALVES[shown][1]) \
                    if cab_logic else []
            if cab_control:
                control = cab_control
        var text:String = TEXTS[shown]
        if control[0] == MaszynaCabinPantographPresets.SELECTOR:
            text = PANTOGRAPH_SELECTOR_TEXTS.get(shown, text)
        elif control[0] == MaszynaCabinPantographPresets.VALVES_LEVER:
            text = PANTOGRAPH_VALVES_LEVER_TEXTS[shown]
        # releasing the train brakes releases the independent one too (DecBrake(),
        # driverhints.cpp:863-871): once the handle stands released, the cylinders the independent
        # brake keeps filled are what is left - its key, not the handle's that no longer moves
        if shown == Hint.BRAKING_FORCE_SET_ZERO:
            var ep:bool = _released_by_ep(situation.vehicle)
            var brake:RailVehicleBrake = _brake(situation.vehicle)
            if brake and brake.get_local_position_normalized() > 0.0 and absf(brake.get_controller_position()
                    - brake.get_handle_position(RailVehicleBrake.HANDLE_POSITION_EP_RELEASE if ep
                        else RailVehicleBrake.HANDLE_POSITION_DRIVE)) <= HANDLE_TOLERANCE:
                control = CONTROLS[Hint.INDEPENDENT_BRAKE_RELEASE]
            elif ep:
                control = EP_BRAKE_RELEASE_CONTROL
        # a permit the preset switch gave is taken by it (ChangeDoorPermitPreset(), Mover.cpp:7762-7777):
        # towards the nearest preset of no doors - the switch applies a preset only as it moves, so
        # from that very preset through its neighbour (the permits the cab's deactivation gave,
        # InactiveCabFlag doorpermition, Mover.cpp:2690-2694)
        if shown in [Hint.DOOR_LEFT_PERMIT_OFF, Hint.DOOR_RIGHT_PERMIT_OFF]:
            var doors:RailVehicleDoors = _doors(situation.vehicle)
            if doors and doors.permit_list:
                var current:int = doors.get_permit_preset()
                var target:int = current
                for index:int in doors.permit_list.size():
                    if int(doors.permit_list[index]) == NO_DOORS_PERMITTED \
                            and (target == current or absi(index - current) < absi(target - current)):
                        target = index
                var upwards:bool = target > current or (target == current and current < doors.permit_list.size() - 1)
                control = [DOOR_PERMIT_PRESET, CabinLogic.Gesture.INCREASE if upwards else CabinLogic.Gesture.DECREASE]
        # the all-close button closes doors that may already be shut just the same, revoking the
        # permit with them (Mover.cpp:8745-8749) - its key, not the dedicated button's, even where
        # the all-close button itself does nothing (operator, 2026-11-24: shown Ctrl+/ regardless)
        if shown == Hint.DOOR_PERMIT_REVOKE_ALL:
            control = [MaszynaCabinDoors.ALL_CLOSE, CabinLogic.Gesture.PRESS]
        # a lamp code set by the light selector, where the vehicle has one (LightsList): its key
        # towards the preset that shows it - in an active cab: an inactive one shows its red
        # markers whatever the preset (InactiveCabFlag redmarkers, SetLights(), DynObj.cpp:7324)
        if shown in LIGHT_CODES and not _active_cab(situation.vehicle) == 0:
            var preset:int = MaszynaDriverLights.light_preset(situation, lamp_codes)
            if preset < 0:
                var own:Array[Hint] = [shown]
                preset = MaszynaDriverLights.light_preset(situation, own)
            var lighting:RailVehicleLighting = VehicleServer.vehicle_component_get(
                    situation.vehicle, VehicleComponentType.COMPONENT_LIGHTING) as RailVehicleLighting
            if preset >= 0:
                control = [LIGHT_SELECTOR, CabinLogic.Gesture.INCREASE if preset > lighting.get_position() - 1
                        else CabinLogic.Gesture.DECREASE]
        # the universal brake button the vehicle unlocks its main pipe with (UniversalBrakeButtonFlag,
        # ub_UnlockPipe)
        if shown == Hint.MAIN_PIPE_UNLOCK:
            var brake:RailVehicleBrake = _brake(situation.vehicle)
            var buttons:Array[int] = [brake.universal_brake_button_1, brake.universal_brake_button_2,
                    brake.universal_brake_button_3]
            for index:int in buttons.size():
                if buttons[index] & MaszynaDriverBraking.UNIVERSAL_UNLOCK_PIPE:
                    control = [StringName(UNIVERSAL_BRAKE_BUTTON % (index + 1)), CabinLogic.Gesture.PRESS]
                    break
        listed.append({
            "hint": queued.hint,
            "text": text,
            "parameter": queued.parameter,
            "done": is_done(situation, queued.hint, queued.parameter),
            "control": control[0],
            "gesture": control[1],
        })
    return listed


## A hint's check (the predicates of cue_action(), driverhints.cpp:79-1350): true when the vehicle
## shows the step done, or has nothing it is about - MaszynaDriverHintsCore's, in C++: the match of a
## hundred hints here was taken in turn, a check of one of the last cost as much as twenty of the first
static func is_done(situation:MaszynaDriverTraction.Situation, hint:Hint, parameter:float) -> bool:
    return MaszynaDriverHintsCore.is_done(situation, hint, parameter)


## The vehicle of the trainset a hint's device belongs to
static func device(situation:MaszynaDriverTraction.Situation, which:Device) -> RID:
    match which:
        Device.CONTROLLING:
            return situation.controlling
        Device.PANTOGRAPH_UNIT:
            return situation.trainset.pantograph_unit
    return situation.vehicle


## The cab's master controller - a joint controller where the cab has one in its place (SM42's)
static func master_controller(cabin:RID) -> StringName:
    return (MASTER_CONTROLLER if CabinSystem.has_control(cabin, MASTER_CONTROLLER)
            else MaszynaCabinJointController.CONTROL)


## The line breaker of the vehicle's engine closed; a vehicle without an engine has none
static func _main_switch_enabled(vehicle:RID) -> bool:
    var engine:RailVehicleEngine = _engine(vehicle)
    return engine != null and engine.get_main_switch_enabled()


## The vehicle's active cab (CabActive) - none on a vehicle without a master controller
static func _active_cab(vehicle:RID) -> int:
    var master:RailVehicleMasterController = MaszynaDriverTraction.master_controller(vehicle)
    return master.get_cabin() if master else 0


static func _power24_available(vehicle:RID) -> bool:
    var power_supply:RailVehiclePowerSupply = _power_supply(vehicle)
    return power_supply != null and power_supply.get_power24_available()


## Ft and Fb of a vehicle [N], none without the engine or the brake
static func _tractive_force(vehicle:RID) -> float:
    var engine:RailVehicleEngine = _engine(vehicle)
    return engine.get_tractive_force() if engine else 0.0


static func _braking_force(vehicle:RID) -> float:
    var brake:RailVehicleBrake = _brake(vehicle)
    return brake.get_force() if brake else 0.0


## The train brake is released at its EP releasing position: an EP brake, but an induction motor's,
## which its handle releases at the driving position (DecBrake(), Driver.cpp:3300-3325)
static func _released_by_ep(vehicle:RID) -> bool:
    var brake:RailVehicleBrake = _brake(vehicle)
    var engine:RailVehicleEngine = _engine(vehicle)
    return brake and brake.cntrl_brake_system == RailVehicleBrake.BRAKE_SYSTEM_ELECTRO_PNEUMATIC \
            and not (engine and engine.get_type() == RailVehicleEngine.ELECTRIC_INDUCTION_MOTOR)


static func _engine(vehicle:RID) -> RailVehicleEngine:
    return VehicleServer.vehicle_component_get(vehicle, VehicleComponentType.COMPONENT_ENGINE) as RailVehicleEngine


static func _diesel(vehicle:RID) -> RailVehicleDieselEngine:
    return _engine(vehicle) as RailVehicleDieselEngine


static func _brake(vehicle:RID) -> RailVehicleBrake:
    return RailVehicleServer.vehicle_component_get(vehicle, RailVehicleComponentType.COMPONENT_BRAKES) as RailVehicleBrake


static func _power_supply(vehicle:RID) -> RailVehiclePowerSupply:
    return RailVehicleServer.vehicle_component_get(
            vehicle, RailVehicleComponentType.COMPONENT_POWER_SUPPLY) as RailVehiclePowerSupply


static func _switches(vehicle:RID) -> RailVehicleSwitches:
    return RailVehicleServer.vehicle_component_get(
            vehicle, RailVehicleComponentType.COMPONENT_SWITCHES) as RailVehicleSwitches


static func _doors(vehicle:RID) -> RailVehicleDoors:
    return VehicleServer.vehicle_component_get(vehicle, VehicleComponentType.COMPONENT_DOORS) as RailVehicleDoors


static func _security(vehicle:RID) -> RailVehicleSecuritySystem:
    return RailVehicleServer.vehicle_component_get(
            vehicle, RailVehicleComponentType.COMPONENT_SECURITY) as RailVehicleSecuritySystem
