@tool
extends MaszynaDriverTraction
class_name MaszynaDriverInductionMotorTraction

## The traction of an electric induction motor (Traxx, Elf, the new EMUs; IncSpeed(), DecSpeed(),
## SetTimeControllers() 4., Driver.cpp:3597-3620, 3714-3716, 4122-4136): the EIM controller to its
## driving position, the cruise control set to the speed wanted; a cruise control with an impulse
## lever of four positions pushed up or down until it holds the speed wanted, in tens.

## The impulse lever: its positions that raise and lower the speed set, how many it has, and the
## tens the speed is set in (Driver.cpp:4127-4135)
const IMPULSE_LEVER_POSITIONS:int = 4
const IMPULSE_LEVER_RAISE:int = 3
const IMPULSE_LEVER_LOWER:int = 1
const IMPULSE_LEVER_MIDDLE:int = 2
## The EIM controllers' holding positions: a ramp controller's driving and braking either side of
## its neutral one, a delayed ramp controller's (Driver.cpp:4283-4292)
const RAMP_HOLD_NEUTRAL:int = 3
const RAMP_DRIVING_HOLD:int = 5
const RAMP_BRAKING_HOLD:int = 1
const RAMP_DELAYED_DRIVING_HOLD:int = 3
const RAMP_DELAYED_BRAKING_HOLD:int = 2
const IMPULSE_LEVER_STEP:float = 10.0
## The speed set counts as reached within this [km/h]
const IMPULSE_LEVER_TOLERANCE:float = 0.1


func increase(situation:MaszynaDriverTraction.Situation) -> bool:
    if situation.trainset.motor_overload_relay_open:
        return false
    # or held by the trainset's holding brake (ShuntMode, Driver.cpp:4045): the ED/EP blending
    # keeps a standing unit braked until it is given power (MaszynaTrainsetBrakeBlending)
    if not (situation.trainset.ready or situation.pressing or _held(situation)):
        return false
    var moved:bool = increase_eim(situation)
    cruise(situation)
    return moved


## Whether the occupied vehicle stands held by its trainset's holding brake (mvOccupied->ShuntMode)
func _held(situation:MaszynaDriverTraction.Situation) -> bool:
    var engine:MaszynaMoverRailVehicleElectricInductionEngine = VehicleServer.vehicle_component_get(
            situation.vehicle, VehicleComponentType.COMPONENT_ENGINE) as MaszynaMoverRailVehicleElectricInductionEngine
    return engine != null and engine.get_holding_brake()


func decrease(situation:MaszynaDriverTraction.Situation, _force:bool = false) -> bool:
    return decrease_eim(situation)


## CheckTimeControllers() 3.-4. (Driver.cpp:4280-4299): a ramp controller to its holding driving
## or braking position, a delayed ramp one by what it asks for, the impulse lever back to its middle
func check_time_controllers(situation:MaszynaDriverTraction.Situation) -> void:
    var main:int = main_controller_position(situation)
    match eim_control_type(situation):
        MaszynaMoverEngineConfiguration.EIM_CONTROL_RAMP:
            if main > RAMP_HOLD_NEUTRAL:
                put_main_controller(situation, RAMP_DRIVING_HOLD)
            elif main < RAMP_HOLD_NEUTRAL:
                put_main_controller(situation, RAMP_BRAKING_HOLD)
        MaszynaMoverEngineConfiguration.EIM_CONTROL_RAMP_DELAYED:
            var engine:MaszynaMoverRailVehicleElectricInductionEngine = VehicleServer.vehicle_component_get(
                    situation.vehicle, VehicleComponentType.COMPONENT_ENGINE) as MaszynaMoverRailVehicleElectricInductionEngine
            var asked:float = engine.get_eimic_real() if engine else 0.0
            if asked > 0.0:
                put_main_controller(situation, RAMP_DELAYED_DRIVING_HOLD)
            elif asked < 0.0:
                put_main_controller(situation, RAMP_DELAYED_BRAKING_HOLD)
    if _impulse_lever(situation):
        set_second_controller(situation, IMPULSE_LEVER_MIDDLE)


func set_time_controllers(situation:MaszynaDriverTraction.Situation) -> void:
    if not _impulse_lever(situation):
        return
    var speed:MaszynaDriverSpeed = situation.speed
    var velocity:float = speed.velocity_desired \
            if speed.proximity_distance > maxf(SPEED_CONTROL_PROXIMITY, situation.route.max_proximity) \
            else MaszynaDriverSpeed.min_speed(speed.velocity_desired, speed.velocity_next)
    velocity = IMPULSE_LEVER_STEP * floorf(velocity / IMPULSE_LEVER_STEP)
    var control:RailVehicleSpeedControl = RailVehicleServer.vehicle_component_get(
            situation.vehicle, RailVehicleComponentType.COMPONENT_SPEED_CONTROL) as RailVehicleSpeedControl
    var set_velocity:float = control.get_set_velocity()
    if set_velocity + IMPULSE_LEVER_TOLERANCE < velocity:
        set_second_controller(situation, IMPULSE_LEVER_RAISE)
    if set_velocity - IMPULSE_LEVER_TOLERANCE > velocity:
        set_second_controller(situation, IMPULSE_LEVER_LOWER)


## A cruise control with an impulse lever of four positions (SpeedCtrlTypeTime)
func _impulse_lever(situation:MaszynaDriverTraction.Situation) -> bool:
    var control:RailVehicleSpeedControl = RailVehicleServer.vehicle_component_get(
            situation.vehicle, RailVehicleComponentType.COMPONENT_SPEED_CONTROL) as RailVehicleSpeedControl
    var master:RailVehicleMasterController = RailVehicleServer.vehicle_component_get(
            situation.vehicle, RailVehicleComponentType.COMPONENT_MASTER_CONTROLLER) as RailVehicleMasterController
    return control != null and control.impulse_lever and master != null \
            and master.second_position_count == IMPULSE_LEVER_POSITIONS
