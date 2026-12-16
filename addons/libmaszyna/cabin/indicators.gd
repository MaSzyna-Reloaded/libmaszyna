extends RefCounted
class_name MaszynaCabinIndicators

## The cab's lamps and gauges that TTrain::Update works out of several values of the vehicles
## (Train.cpp:9307-9489, 9712, 9248-9254), each read from its owner: the occupied or the
## controlled vehicle's state, the cab's own controls. The low voltage puts the lamps out in the
## widget itself (CabinIndicator3D), as the original's lamps go out without it (Train.cpp:9495).

const VOLTBRAKE_LAMP:String = "indicators_voltbrake"
const BRAKING_LAMP:String = "indicators_braking"
const BRAKING_OFF_LAMP:String = "indicators_braking_off"
const EMU_BRAKING_LAMP:String = "indicators_emu_braking"
const SHUNT_LAMP:String = "indicators_shunt"
const SHUNT_STEP_LAMPS:Array[String] = [
    "indicators_shunt1", "indicators_shunt2", "indicators_shunt3", "indicators_shunt4"
]
const GEAR_LAMPS:Array[String] = ["indicators_gear1", "indicators_gear2"]
const MOTOR_BLOWERS_LAMP:String = "indicators_motor_blowers"
const COOLING_FANS_LAMP:String = "indicators_cooling_fans"
const MAX_FORCE_LAMP:String = "indicators_max_force"
const MAX_FORCE_EXCEEDED_LAMP:String = "indicators_max_force_exceeded"
const NO_RESISTORS_LAMP:String = "indicators_no_resistors"
const TRAIN_CONTROL_LAMP:String = "indicators_train_control"
const SECURITY_LAMP:String = "indicators_security_aware_cabsignal"
const BRAKE_DELAY_R_LAMP:String = "indicators_brake_delay_r"
## i-universal0..9 (btUniversals, Train.cpp:9486-9490)
const UNIVERSAL_LAMP_FORMAT:String = "indicators_universal%d"
const UNIVERSAL_LAMP_COUNT:int = 10
## mainctrlact: (ggMainCtrlAct, main_ctrl_act::position(), Train.cpp:9712)
const MAIN_CONTROLLER_ACTUAL:String = "controller_main_actual_marker"
## maingearstatus: (ggMainGearStatus, Train.cpp:9248-9254)
const MAIN_GEAR_STATUS:String = "diesel_main_gear_status"
## radiovolume_sw: the radio's volume in the selector's steps (m_radiovolume, Train.cpp:8534)
const RADIO_VOLUME_STEP:String = "radio_volume_step"
const RADIO_VOLUME_STEP_SIZE:float = 0.125

## The braking lamp of an EMU lights at this cylinder pressure of the occupied vehicle and goes out
## below the other of the controlled one (btLampkaHamowanie1zes, Train.cpp:9370-9385) [MPa]
const EMU_BRAKING_ON_PRESSURE:float = 1.45
const EMU_BRAKING_OFF_PRESSURE:float = 0.75
## btLampkaHamienie of an EMU, and of any other vehicle (Train.cpp:9392, 9407) [MPa]
const EMU_BRAKING_PRESSURE:float = 0.2
const BRAKING_PRESSURE:float = 0.1
## KURS90's force lamps, by the motor current (Train.cpp:9413-9414) [A]
const MAX_FORCE_CURRENT:float = 350.0
const MAX_FORCE_EXCEEDED_CURRENT:float = 450.0
## The resistor fans turn (RventRot, Train.cpp:9482)
const COOLING_FANS_ROTATION:float = 1.0
## A universal control is on past half its travel (ggUniversals[].GetValue() > 0.5)
const UNIVERSAL_ON:float = 0.5
## the main gear status gauge with the circuit closed (Train.cpp:9251)
const MAIN_GEAR_STATUS_BASE:float = 1.1
## the second stage of the distributor (GetBrakeStatus() & 1, Train.cpp:9344)
const BRAKE_STATUS_SECOND_STAGE:int = 1

var _vehicle_rid:RID
var _cabin:RID
## btLampkaHamowanie1zes keeps its state between the two pressures
var _emu_braking:bool = false


func control_ids() -> Array[StringName]:
    return []


func register(vehicle_rid:RID, cabin:RID) -> void:
    _vehicle_rid = vehicle_rid
    _cabin = cabin
    var computed:Dictionary = _computed()
    for key:String in computed:
        CabinSystem.state_computed_value_register(vehicle_rid, key, computed[key])


func unregister() -> void:
    for key:String in _computed():
        CabinSystem.state_computed_value_unregister(_vehicle_rid, key)


func _computed() -> Dictionary:
    var computed:Dictionary = {
        VOLTBRAKE_LAMP: _voltbrake,
        BRAKING_LAMP: _braking,
        BRAKING_OFF_LAMP: _braking_off,
        EMU_BRAKING_LAMP: _emu_braking_lamp,
        SHUNT_LAMP: _shunt,
        MOTOR_BLOWERS_LAMP: _motor_blowers,
        COOLING_FANS_LAMP: _cooling_fans,
        MAX_FORCE_LAMP: _motor_current_over.bind(MAX_FORCE_CURRENT),
        MAX_FORCE_EXCEEDED_LAMP: _motor_current_over.bind(MAX_FORCE_EXCEEDED_CURRENT),
        NO_RESISTORS_LAMP: _no_resistors,
        TRAIN_CONTROL_LAMP: _train_control,
        SECURITY_LAMP: _security,
        BRAKE_DELAY_R_LAMP: _brake_delay_r,
        MAIN_CONTROLLER_ACTUAL: _main_controller_actual,
        MAIN_GEAR_STATUS: _main_gear_status,
        RADIO_VOLUME_STEP: _radio_volume_step,
    }
    for index:int in SHUNT_STEP_LAMPS.size():
        computed[SHUNT_STEP_LAMPS[index]] = _shunt_step.bind(index)
    for index:int in GEAR_LAMPS.size():
        computed[GEAR_LAMPS[index]] = _gear.bind(index + 1)
    for index:int in UNIVERSAL_LAMP_COUNT:
        computed[UNIVERSAL_LAMP_FORMAT % index] = _universal.bind(index)
    return computed


func _value(key:String, default:Variant, target:CabinState.Target = CabinState.Target.OCCUPIED) -> Variant:
    return CabinSystem.vehicle_state_value(CabinState.vehicle_of(_vehicle_rid, target), key, default)


func _controlled(key:String, default:Variant) -> Variant:
    return _value(key, default, CabinState.Target.CONTROLLED)


func _train_type() -> int:
    var controlled:RID = CabinState.vehicle_of(_vehicle_rid, CabinState.Target.CONTROLLED)
    return int(CabinSystem.vehicle_config(controlled).get("train_type", MaszynaMoverRailVehicleController.TRAIN_TYPE_DEFAULT))


# btLampkaNapNastHam: a direction set and the EP fuse on (Train.cpp:9438)
func _voltbrake() -> bool:
    var controlled:VehicleController = VehicleServer.vehicle_get_controller(
            CabinState.vehicle_of(_vehicle_rid, CabinState.Target.CONTROLLED))
    return controlled != null and not int(controlled.get_direction()) == 0 \
            and bool(_value("dcemued_ep_fuse", false))


# btLampkaHamienie by the vehicle's type (Train.cpp:9388-9410) - the ET41's shows its second unit,
# which no cab here reads (a vehicle of the second unit's state is not there yet)
func _braking() -> bool:
    var train_type:int = _train_type()
    if train_type == MaszynaMoverRailVehicleController.TRAIN_TYPE_EZT:
        return float(_controlled("brake_air_pressure", 0.0)) >= EMU_BRAKING_PRESSURE \
                and bool(_controlled("brake_signalling", false))
    if train_type == MaszynaMoverRailVehicleController.TRAIN_TYPE_ET41:
        return false
    return float(_value("brake_air_pressure", 0.0)) >= BRAKING_PRESSURE \
            or bool(_controlled("dynamic_brake_active", false))


func _braking_off() -> bool:
    var train_type:int = _train_type()
    if train_type == MaszynaMoverRailVehicleController.TRAIN_TYPE_EZT \
            or train_type == MaszynaMoverRailVehicleController.TRAIN_TYPE_ET41:
        return false
    return float(_value("brake_air_pressure", 0.0)) < BRAKING_PRESSURE \
            and not bool(_controlled("dynamic_brake_active", false))


# btLampkaHamowanie1zes (Train.cpp:9370-9385)
func _emu_braking_lamp() -> bool:
    if not bool(_controlled("brake_signalling", false)):
        _emu_braking = false
    elif float(_value("brake_air_pressure", 0.0)) >= EMU_BRAKING_ON_PRESSURE:
        _emu_braking = true
    elif float(_controlled("brake_air_pressure", 0.0)) < EMU_BRAKING_OFF_PRESSURE:
        _emu_braking = false
    return _emu_braking


# the shunt step the main controller's position switches on (scp, Train.cpp:9357-9358)
func _shunt_step_of_main() -> int:
    return int(_controlled("controller_main_shunt_step", 0))


# btLampkaBoczniki (Train.cpp:9359)
func _shunt() -> bool:
    return (not bool(_controlled("controller_main_delayed", false))
            and int(_controlled("controller_second_actual_position", 0)) > 0) \
            or _shunt_step_of_main() > 0


# btLampkaBocznik1..4 (Train.cpp:9360-9363)
func _shunt_step(step:int) -> bool:
    return (not bool(_controlled("controller_main_delayed", false))
            and int(_controlled("controller_second_position", 0)) > step) \
            or int(_controlled("controller_second_actual_position", 0)) > step \
            or _shunt_step_of_main() > step


# btLampkaGear1/2: the gear engaged with the clutch (Train.cpp:9366-9367)
func _gear(gear:int) -> bool:
    return int(_controlled("controller_second_actual_position", 0)) == gear \
            and float(_controlled("diesel_engage_state", 0.0)) > 0.0


# btLampkaMotorBlowers: both ends' blowers working (Train.cpp:9481)
func _motor_blowers() -> bool:
    return bool(_controlled("motor_blowers_front_active", false)) \
            and bool(_controlled("motor_blowers_rear_active", false))


# btLampkaCoolingFans (Train.cpp:9482)
func _cooling_fans() -> bool:
    return float(_controlled("resistor_fan_rotation", 0.0)) > COOLING_FANS_ROTATION


# btLampkaMaxSila, btLampkaPrzekrMaxSila (Train.cpp:9413-9414)
func _motor_current_over(current:float) -> bool:
    return absf(float(_controlled("motor_current", 0.0))) >= current


# btLampkaBezoporowa (Train.cpp:9339)
func _no_resistors() -> bool:
    return bool(_controlled("resistors_in_circuit", false)) \
            or int(_controlled("controller_main_actual_position", 0)) == 0


# btLampkaUkrotnienie: the controlled vehicle coupled by the control line on the side away from the
# cab - behind a front cab, ahead of any other (Train.cpp:9343)
func _train_control() -> bool:
    var controlled:RailVehicleController = VehicleServer.vehicle_get_controller(
            CabinState.vehicle_of(_vehicle_rid, CabinState.Target.CONTROLLED)) as RailVehicleController
    if controlled == null:
        return false
    var end:RailVehicleController.CouplerEnd = (
            RailVehicleController.COUPLER_END_REAR
            if RailVehicleServer.cabin_get_kind(_cabin) == RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT
            else RailVehicleController.COUPLER_END_FRONT)
    return controlled.is_coupled_by(end, RailVehicleController.COUPLING_FLAG_CONTROL)


# btLampkaCzuwakaSHP: either of the security system's lamps (Train.cpp:9326)
func _security() -> bool:
    return bool(_value("cabsignal_blinking", false)) or bool(_value("blinking", false))


# btLampkaHamPosp (Train.cpp:9344)
func _brake_delay_r() -> bool:
    return (int(_value("brake_status", 0)) & BRAKE_STATUS_SECOND_STAGE) != 0


# btUniversals[]: the universal control past half its travel (Train.cpp:9486-9490)
func _universal(index:int) -> bool:
    var state:CabinState = CabinSystem.get_cabin_state(_cabin)
    return state != null and float(state.get_value(&"universal%d" % index, 0.0)) > UNIVERSAL_ON


# main_ctrl_act::position() without a scaletable: the actual positions, the shunt steps counted on
# with a coupled controller (mainctrlact.h:27-32)
func _main_controller_actual() -> float:
    var controlled:RID = CabinState.vehicle_of(_vehicle_rid, CabinState.Target.CONTROLLED)
    var master_controller:RailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            controlled, RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as RailVehicleMasterController
    var main:int = int(_controlled("controller_main_actual_position", 0))
    if master_controller and master_controller.get_coupled_controllers():
        return main + int(_controlled("controller_second_actual_position", 0))
    return main


# Train.cpp:9248-9254
func _main_gear_status() -> float:
    if not bool(_controlled("main_switch_enabled", false)):
        return 0.0
    return MAIN_GEAR_STATUS_BASE - absf(float(_controlled("diesel_automatic_gear_status", 0.0)))


func _radio_volume_step() -> int:
    return roundi(float(_value("radio_volume", 0.0)) / RADIO_VOLUME_STEP_SIZE)
