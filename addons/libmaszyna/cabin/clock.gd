extends RefCounted
class_name MaszynaCabinClock

## The cab's clock (clock: analog and clock_seconds:) shows the simulation's time of day: the
## seconds and the minutes hands by the whole second and minute, the hours hand by the hour and
## its minutes (TTrain::Update, Train.cpp:9180-9187)

const SECONDS:String = "clock_seconds"
const MINUTES:String = "clock_minutes"
const HOURS:String = "clock_hours"

var _vehicle_rid:RID


func control_ids() -> Array[StringName]:
    return []


func register(vehicle_rid:RID, _cabin:RID) -> void:
    _vehicle_rid = vehicle_rid
    CabinSystem.state_computed_value_register(vehicle_rid, SECONDS, _seconds)
    CabinSystem.state_computed_value_register(vehicle_rid, MINUTES, _minutes)
    CabinSystem.state_computed_value_register(vehicle_rid, HOURS, _hours)


func unregister() -> void:
    CabinSystem.state_computed_value_unregister(_vehicle_rid, SECONDS)
    CabinSystem.state_computed_value_unregister(_vehicle_rid, MINUTES)
    CabinSystem.state_computed_value_unregister(_vehicle_rid, HOURS)


func _time_seconds() -> int:
    return int(SimulationServer.time_of_day * Units.SECONDS_PER_HOUR)


# wSecond
func _seconds() -> int:
    return _time_seconds() % Units.SECONDS_PER_MINUTE


# wMinute
func _minutes() -> int:
    return _time_seconds() / Units.SECONDS_PER_MINUTE % Units.MINUTES_PER_HOUR


# wHour + wMinute / 60
func _hours() -> float:
    return _time_seconds() / Units.SECONDS_PER_HOUR + _minutes() / float(Units.MINUTES_PER_HOUR)
