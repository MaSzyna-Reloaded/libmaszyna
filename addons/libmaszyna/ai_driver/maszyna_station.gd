extends RefCounted
class_name MaszynaStation

## The passengers of a station (basic_station::update_load(), station.cpp:25-88): at a stop of its
## timetable a train's passenger cars let a random group off and take one on at the platform; the
## train's dispatch (StationServer) waits for them. Only cars with doors and passengers, or empty
## ones that take passengers, exchange anything.

const PASSENGERS:String = "passengers"
## Up to this share of a car's capacity gets off, and as much gets on (station.cpp:62-66)
const GROUP_SHARE:float = 0.15
## A station exchanges twice the group of a small stop (station.cpp:35)
const STATION_GROUP:float = 2.0
const STOP_GROUP:float = 1.0
## Twice as many get on at the first station (station.cpp:71-74)
const FIRST_STATION_BOARDING:int = 2
## TMoverParameters::DamageFlag dtrain_out, a derailed car (MOVER.h:151)
const DERAILED:int = 128


## The exchange at the station `timetable` stands at, on the `platform` side of the way `trainset`
## drives: its cars told what to let off and take on
static func update_load(
    trainset:MaszynaDriverTrainset, timetable:MaszynaDriverTimetable, platform:RailVehicleLoad.PlatformSide
) -> void:
    MaszynaStationCore.update_load(trainset, timetable, platform)


## The platform seen from a car the other way round
static func opposite_side(side:RailVehicleLoad.PlatformSide) -> RailVehicleLoad.PlatformSide:
    return MaszynaStationCore.opposite_side(side)
