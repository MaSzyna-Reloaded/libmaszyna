extends RefCounted
class_name MaszynaCabinInverters

## The inverters' buttons of an induction motor cab (invertertoggleN_bt, inverterenableN_bt,
## inverterdisableN_bt): the N-th inverter of the train, counted from the vehicle at the cab's end
## along the inverters' control line (InverterControlCouplerFlag), is let work or switched off in
## the vehicle that has it (OnCommand_invertertoggle/enable/disable, Train.cpp:7221-7330). A toggle
## shows whether its inverter may work.

const BUTTON_COUNT:int = 12
const TOGGLE_FORMAT:String = "invertertoggle%d_bt"
const ENABLE_FORMAT:String = "inverterenable%d_bt"
const DISABLE_FORMAT:String = "inverterdisable%d_bt"
## the toggle's state key: its inverter may work (Inverters[].Activate)
const ALLOWED_FORMAT:String = "inverter_allowed_%d"
const COMMAND:String = "inverter_activate"

var _vehicle_rid:RID
var _cabin:RID
var _handlers:Dictionary[StringName, Callable] = {}


func control_ids() -> Array[StringName]:
    var ids:Array[StringName] = []
    for number:int in range(1, BUTTON_COUNT + 1):
        ids.append(StringName(TOGGLE_FORMAT % number))
        ids.append(StringName(ENABLE_FORMAT % number))
        ids.append(StringName(DISABLE_FORMAT % number))
    return ids


func register(vehicle_rid:RID, cabin:RID) -> void:
    _vehicle_rid = vehicle_rid
    _cabin = cabin
    for number:int in range(1, BUTTON_COUNT + 1):
        _handlers[StringName(TOGGLE_FORMAT % number)] = _toggle.bind(number - 1)
        _handlers[StringName(ENABLE_FORMAT % number)] = _set_allowed.bind(number - 1, true, StringName(ENABLE_FORMAT % number))
        _handlers[StringName(DISABLE_FORMAT % number)] = _set_allowed.bind(number - 1, false, StringName(DISABLE_FORMAT % number))
        CabinSystem.state_computed_value_register(vehicle_rid, ALLOWED_FORMAT % number, _allowed.bind(number - 1))
    for control_id:StringName in _handlers:
        CabinSystem.register_control(cabin, control_id, _handlers[control_id])


func unregister() -> void:
    for control_id:StringName in _handlers:
        CabinSystem.unregister_control(_cabin, control_id, _handlers[control_id])
    _handlers.clear()
    for number:int in range(1, BUTTON_COUNT + 1):
        CabinSystem.state_computed_value_unregister(_vehicle_rid, ALLOWED_FORMAT % number)


## The inverter's vehicle and its index there, or an empty array without that many inverters
func _find(index:int) -> Array:
    var engine:MaszynaMoverRailVehicleElectricInductionEngine = _engine(_vehicle_rid)
    var flags:int = engine.inverter_control_coupler_flag if engine \
            else RailVehicleController.COUPLING_FLAG_CONTROL
    var cab_end:RailVehicleController.CouplerEnd = (
            RailVehicleController.COUPLER_END_REAR
            if RailVehicleServer.cabin_get_kind(_cabin) == RailVehicleCabinKind.RAIL_VEHICLE_CABIN_REAR
            else RailVehicleController.COUPLER_END_FRONT)
    var other_end:RailVehicleController.CouplerEnd = (
            RailVehicleController.COUPLER_END_FRONT if cab_end == RailVehicleController.COUPLER_END_REAR
            else RailVehicleController.COUPLER_END_REAR)
    # from the vehicle at the cab's end of the line to the one at the other end (GetFirstDynamic(),
    # Next()/Prev(), Train.cpp:7306-7327)
    var vehicles:Array = RailVehicleServer.vehicle_get_coupled(_vehicle_rid, cab_end, flags)
    vehicles.reverse()
    var behind:Array = RailVehicleServer.vehicle_get_coupled(_vehicle_rid, other_end, flags)
    if not vehicles.has(_vehicle_rid):
        vehicles.append(_vehicle_rid)
    for vehicle:RID in behind:
        if not vehicles.has(vehicle):
            vehicles.append(vehicle)
    for vehicle:RID in vehicles:
        var vehicle_engine:MaszynaMoverRailVehicleElectricInductionEngine = _engine(vehicle)
        if vehicle_engine == null:
            continue
        var count:int = vehicle_engine.get_inverters().size()
        if index < count:
            return [vehicle, index, vehicle_engine]
        index -= count
    return []


func _engine(vehicle:RID) -> MaszynaMoverRailVehicleElectricInductionEngine:
    return VehicleServer.vehicle_component_get(
            vehicle, VehicleComponentType.COMPONENT_ENGINE) as MaszynaMoverRailVehicleElectricInductionEngine


func _allowed(index:int) -> bool:
    var found:Array = _find(index)
    if found.is_empty():
        return false
    var inverters:Array = (found[2] as MaszynaMoverRailVehicleElectricInductionEngine).get_inverters()
    return (inverters[found[1]] as RailVehicleInverter).allow


# OnCommand_invertertoggle: the press flips the inverter
func _toggle(_state:CabinState, action:StringName, _value:Variant, index:int) -> Variant:
    # a press - or a flip of a two-state switch, each of which is one
    if not (action == &"hold" or action == &"toggle"):
        return null
    var found:Array = _find(index)
    if found.is_empty():
        return null
    return VehicleServer.vehicle_send_command(found[0], COMMAND, found[1], not _allowed(index))


# OnCommand_inverterenable/disable: the press sets the inverter, the button springs back
func _set_allowed(state:CabinState, action:StringName, value:Variant, index:int, allowed:bool, control_id:StringName) -> Variant:
    var pressed:bool = state.is_pressed(control_id, action, value)
    state.set_value(control_id, pressed)
    if not pressed:
        return null
    var found:Array = _find(index)
    if found.is_empty():
        return null
    return VehicleServer.vehicle_send_command(found[0], COMMAND, found[1], allowed)
