extends RefCounted
class_name MaszynaCabinConverterOverload

## The converter's overload relay tripped by starting the converter while the compressor runs:
## TTrain::Update()'s "hunter-261211" (Train.cpp:7501-7525), ported from the original cab layer. For
## as long as the controlled vehicle's converter has run under RELAY_DELAY_SEC, with its compressor
## running, fed from the converter and switched by hand, a series-motor vehicle or a multiple unit
## trips the relay - its lamp lights and, but on a multiple unit, the line breaker opens - while no
## computer drives the vehicle (AIControllFlag: DriverServer.vehicle_is_control_active()). The
## player then switches the compressor off, resets the relay (converterfuse_bt) and closes the line
## breaker again. Past RELAY_DELAY_SEC the compressor switches of the cars under control follow the
## vehicle's own (CompressorSwitch(CompressorAllow), Train.cpp:7518-7521) - sent once a run of the
## converter, as the vehicle's switch is the one value it sends and the train only follows it.
##
## Only RELAY_DELAY_SEC after each start of the converter (RailVehiclePowerSupply.converter_changed)
## is it looked at a tick - the compressor, switched on in that time, says nothing - and never else.

## fConverterPrzekaznik (Train.h:30): how long after the converter starts its relay may trip [s]
const RELAY_DELAY_SEC:float = 1.5

var _vehicle_rid:RID
var _cabin:RID
var _power_supply:RailVehiclePowerSupply
var _brake:RailVehicleBrake
var _engine:RailVehicleElectricEngine
## fConverterTimer: how long the controlled vehicle's converter has run [s], while under
## RELAY_DELAY_SEC
var _converter_running_sec:float = 0.0
## The tick is registered: the converter started under RELAY_DELAY_SEC ago
var _watching:bool = false


func control_ids() -> Array[StringName]:
    return []


func register(vehicle_rid:RID, cabin:RID) -> void:
    _vehicle_rid = vehicle_rid
    _cabin = cabin
    var controlled:RID = CabinState.vehicle_of(vehicle_rid, CabinState.Target.CONTROLLED)
    _power_supply = RailVehicleServer.vehicle_component_get(
            controlled, RailVehicleComponentType.COMPONENT_POWER_SUPPLY) as RailVehiclePowerSupply
    _brake = RailVehicleServer.vehicle_component_get(
            controlled, RailVehicleComponentType.COMPONENT_BRAKES) as RailVehicleBrake
    _engine = VehicleServer.vehicle_component_get(
            controlled, VehicleComponentType.COMPONENT_ENGINE) as RailVehicleElectricEngine
    var train_type:int = int(CabinSystem.vehicle_config(controlled).get(
            "train_type", MaszynaMoverRailVehicleController.TRAIN_TYPE_DEFAULT))
    # (EngineType == ElectricSeriesMotor) || (TrainType == dt_EZT) (Train.cpp:7507-7508): a relay
    # only these have, and only on a vehicle with a traction circuit to trip it
    var trips:bool = _engine != null and (_engine.get_type() == RailVehicleEngine.ELECTRIC_SERIES_MOTOR
            or train_type == MaszynaMoverRailVehicleController.TRAIN_TYPE_EZT)
    if not trips or not _power_supply or not _brake:
        _engine = null
        return
    _power_supply.converter_changed.connect(_on_converter_changed)
    # fConverterTimer is the player's train's, counting on whoever drives (Train.cpp:7503-7505): a
    # converter running as the cab is taken - back from the AI, or a vehicle started running - did
    # not start under it, and its train follows the vehicle's compressor switch at once
    if _power_supply.get_converter_enabled():
        _follow_compressor_switch(CabinSystem.get_cabin_state(cabin))


func unregister() -> void:
    if _engine:
        _power_supply.converter_changed.disconnect(_on_converter_changed)
        _stop_watching()
    _engine = null
    _power_supply = null
    _brake = null


func _on_converter_changed(running:bool) -> void:
    if not running:
        _stop_watching()
        return
    _converter_running_sec = 0.0
    if not _watching:
        _watching = true
        CabinSystem.register_process(_cabin, _process)


func _stop_watching() -> void:
    if _watching:
        _watching = false
        CabinSystem.unregister_process(_cabin, _process)


func _process(state:CabinState, delta:float) -> void:
    _converter_running_sec += delta
    if _converter_running_sec >= RELAY_DELAY_SEC:
        _stop_watching()
        _follow_compressor_switch(state)
        return
    if _engine.get_converter_overload() or not _compressor_trips() \
            or DriverServer.vehicle_is_control_active(_vehicle_rid):
        return
    state.send_vehicle_command("converter_overload_trip", null, null, CabinState.Target.CONTROLLED)


## CompressorPower == 1 (Train.cpp:7506, "hunter-091012"): the compressor runs, fed from the
## converter and switched by hand
func _compressor_trips() -> bool:
    return _brake.get_compressor_enabled() \
            and _brake.compressor_power == RailVehicleBrake.COMPRESSOR_POWER_CONVERTER_MANUAL


func _follow_compressor_switch(state:CabinState) -> void:
    if not _compressor_trips() or DriverServer.vehicle_is_control_active(_vehicle_rid):
        return
    state.send_vehicle_command("compressor", _brake.get_compressor_allowed(), null, CabinState.Target.CONTROLLED)
