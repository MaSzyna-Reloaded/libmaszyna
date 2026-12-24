@tool
extends RefCounted
class_name MaszynaDriverLights

## The original driver's lights (TController::CheckVehicles(), control_lights(), Driver.cpp:2349-2525,
## 6389-6428; the headcode hints, driverhints.cpp:1238-1308): every vehicle of the trainset put out,
## then the headcode of the order lit on the front vehicle's leading end and the last vehicle's
## trailing end. A lamp is lit by the vehicle's `light` command on its own end, as RaLightsSet()
## writes iLights (DynObj.cpp:7261-7355); the end signal plates, no lamp, are hung by its
## `end_signals` command (RailVehicleController).
##
## An end shows only the red markers and plates it has (RailVehicleLighting's and
## RailVehicleController's front_/rear_*_fitted, the original's iInventory read off its model,
## DynObj.cpp:2421-2428); its head lights are not checked against the model. A vehicle without
## RailVehicleLighting has no lamps.
##
## What the trainset shows and lighting it are MaszynaDriverLightsCore's, in C++: every headcode hint
## checked walked the trainset three times here, a fifth of the AI's checks on Wrzosy.

## The original's lamp bits (light::, MOVER.h:299-323), each a lamp of the `light` command
## (MaszynaDriverLightsCore); REAR_END_SIGNALS is the plates, the other bits have no lamp here
const HEADLIGHT_LEFT:int = 1
const REDMARKER_LEFT:int = 2
const HEADLIGHT_UPPER:int = 4
const HEADLIGHT_RIGHT:int = 16
const REDMARKER_RIGHT:int = 32
const REAR_END_SIGNALS:int = 64
## Pc1, the train's head (headcodepc1, driverhints.cpp:1239)
const PC1:int = HEADLIGHT_LEFT | HEADLIGHT_RIGHT | HEADLIGHT_UPPER
## Pc2, a train on the wrong track (headcodepc2, driverhints.cpp:1259)
const PC2:int = REDMARKER_LEFT | HEADLIGHT_RIGHT | HEADLIGHT_UPPER
## Pc5, the end of the train: red markers or plates, whichever the vehicle shows (headcodepc5,
## driverhints.cpp:1284; RaLightsSet(), DynObj.cpp:7266-7288)
const PC5:int = REDMARKER_LEFT | REDMARKER_RIGHT | REAR_END_SIGNALS
const RED_MARKERS:int = REDMARKER_LEFT | REDMARKER_RIGHT
## No pattern asked for (m_lighthints, Driver.h)
const NO_HINT:int = -1
## An end left as it is (RaLightsSet()'s -1, DynObj.cpp:7261)
const KEEP:int = -1
## The orders that light a headcode (TOrders, Driver.h:29-45)
const SHUNTING_ORDERS:int = (MaszynaAIDriver.Order.SHUNT | MaszynaAIDriver.Order.LOOSE_SHUNT
        | MaszynaAIDriver.Order.CONNECT)
## What MaszynaDriverLightsCore.shows() checks for each lamp code hint; any other shows no lamp
const PATTERNS:Dictionary[MaszynaDriverHints.Hint, MaszynaDriverLightsCore.Pattern] = {
    MaszynaDriverHints.Hint.HEADCODE_PC1: MaszynaDriverLightsCore.PATTERN_PC1,
    MaszynaDriverHints.Hint.HEADCODE_PC2: MaszynaDriverLightsCore.PATTERN_PC2,
    MaszynaDriverHints.Hint.HEADCODE_PC5: MaszynaDriverLightsCore.PATTERN_PC5,
    MaszynaDriverHints.Hint.HEADCODE_TB1: MaszynaDriverLightsCore.PATTERN_TB1,
}


## CheckVehicles()'s lights for a driver the computer is (AIControllFlag): every vehicle put out
## (RaLightsSet(0, 0), Driver.cpp:2451), then those of the order (control())
static func check_vehicles(situation:MaszynaDriverSituation) -> void:
    MaszynaDriverLightsCore.check_vehicles(situation)


## control_lights() (Driver.cpp:6486-6520): Pc1 or Pc2 at the head of a train and Pc5 at its end,
## or the patterns the scenery asked for (SetLights) - those set only by a driver the computer is;
## Tb1 shunting, one white lamp at each end, diagonally. Any other order lights nothing.
static func control(situation:MaszynaDriverSituation) -> void:
    MaszynaDriverLightsCore.control(situation)


## The lightsoff hint's action (Lights(0, 0), driverhints.cpp:1306): the trainset's head and tail
## put out
static func off(situation:MaszynaDriverSituation) -> void:
    MaszynaDriverLightsCore.off(situation)


## The light selector's preset (0-based) nearest to the one it stands at whose lamps show every
## lamp code hint of `hints` - the first column at the end driven from, the second at the other,
## whichever the cab (SetLights(), RaLightsSet(), DynObj.cpp:7322-7380); -1 on a vehicle without a
## selector or without such a preset
static func light_preset(situation:MaszynaDriverSituation, hints:Array[MaszynaDriverHints.Hint]) -> int:
    return MaszynaDriverLightsCore.light_preset(situation, hints)


## Whether the trainset shows a lamp code hint's lamps and no other (has_signal_pc1_on(),
## has_signal_on(): iLights == pattern, DynObj.cpp:7507-7553) - a wrong signal is no lamp code
static func shows(situation:MaszynaDriverSituation, hint:MaszynaDriverHints.Hint) -> bool:
    return MaszynaDriverLightsCore.shows(situation.vehicle, situation.state.direction, PATTERNS.get(hint,
            MaszynaDriverLightsCore.PATTERN_OFF))


## One end of a vehicle showing `pattern` (the original's bits): only the lamps and plates that
## differ are switched, and only the red markers and plates the end has (rear & iInventory[end],
## DynObj.cpp:7293). A vehicle without lamps lights none.
static func set_end(vehicle:RID, end:RailVehicleController.CouplerEnd, pattern:int) -> void:
    MaszynaDriverLightsCore.set_end(vehicle, end, pattern)


## Pc5 resolved at a vehicle's `end` (RaLightsSet(), DynObj.cpp:7266-7288): an engine with no
## direction set shows plates, any other vehicle its red markers when the end has them, else plates
static func end_of_train(vehicle:RID, end:RailVehicleController.CouplerEnd, pattern:int) -> int:
    return MaszynaDriverLightsCore.end_of_train(vehicle, end, pattern)
