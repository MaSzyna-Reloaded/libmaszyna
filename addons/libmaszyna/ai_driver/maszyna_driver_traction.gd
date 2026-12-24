@tool
extends MaszynaDriverTractionCore
class_name MaszynaDriverTraction

## The original driver's tractive force (TController::control_tractive_force(),
## increase_tractive_force(), control_handles(), Driver.cpp:7996-8063, 6438-6482): power added
## while the trainset accelerates less than wanted and runs slower than wanted, taken off when it
## runs too fast or accelerates too much. Every change is a step of the cab's controllers, as a
## player makes it (CabinSystem.act()).
##
## How a step of power is made depends on the engine of the driver's vehicle (IncSpeed(),
## DecSpeed(), SpeedSet(), Driver.cpp:3406-3827, 3846-4010): one subclass per engine type,
## chosen by create(). This base class is the vehicle without an engine of its own to drive.
##
## The doors are closed before adding power by the driver (MaszynaAIDriver). Not ported: the
## no-current sections of the track (fOverhead2, iOverheadZero) - see TODO.md, "Drivers".

const MASTER_CONTROLLER:StringName = MaszynaDriverHints.MASTER_CONTROLLER
const SECOND_CONTROLLER:StringName = MaszynaDriverHints.SECOND_CONTROLLER
const MOTOR_OVERLOAD_RESET:StringName = &"fuse_bt"
## A limit of exactly this [km/h] is driven up to without the margin - under it a train would never
## move off (Driver.cpp:8008-8010)
const CRAWL_VELOCITY:float = 1.0
## Within the distance kept to the next speed, power is added only this much [km/h] under it
## (Driver.cpp:8016)
const NEXT_VELOCITY_MARGIN:float = 1.0
## Going uphill harder than this [m/s2], power is taken off only when the driver wants to slow down
## (Driver.cpp:8036)
const UPHILL_GRAVITY:float = -0.01
## The acceleration over the one wanted that takes power off on the flat (Driver.cpp:8037)
const EXCESS_ACCELERATION:float = 10.05
## With the cruise control on and a target over SPEED_CONTROL_FROM [km/h], power comes off only
## SPEED_CONTROL_MARGIN over it (Driver.cpp:8027)
const SPEED_CONTROL_MARGIN:float = 3.0
const SPEED_CONTROL_FROM:float = 5.0
## The cruise control follows the next speed within this distance [m] at least (Driver.cpp:3605)
const SPEED_CONTROL_PROXIMITY:float = 50.0
## A target speed over this [km/h] is one the cruise control is set to (Driver.cpp:3613)
const SPEED_CONTROL_TARGET_FROM:float = 0.1
## fVoltage: the line's voltage the driver reckons with is the mean of the last one and the one read
## now; under the collector's lowest the driver waits WAIT_MIN plus up to WAIT_SPREAD [s]
## (Driver.cpp:6232-6240)
const VOLTAGE_SMOOTHING:float = 0.5
const LOW_VOLTAGE_WAIT_MIN:float = 2.0
const LOW_VOLTAGE_WAIT_SPREAD:float = 10.0
## Pressing the buffers to uncouple, power is added while the force is under this [N]
## (bufferscompress, driverhints.cpp:584)
const PRESSING_FORCE:float = 50000.0
## The sand used below this share of the high threshold of the motor overload relay
## (control_wheelslip(), Driver.cpp:6209)
const SANDING_CURRENT_SHARE:float = 0.75

## The positions of a ramp EIM controller (EIM_CONTROL_RAMP) and of a delayed ramp one
## (EIM_CONTROL_RAMP_DELAYED): driving, and the neutral one past which it brakes
## (Driver.cpp:3767-3780, 3801-3818)
const RAMP_DRIVING_POSITION:int = 6
const RAMP_NEUTRAL_POSITION:int = 4
const RAMP_DELAYED_DRIVING_POSITION:int = 4
const RAMP_DELAYED_NEUTRAL_POSITION:int = 2

## A universal controller's position takes power off faster than this (UniCtrlList[].SpeedDown,
## Driver.cpp:4152, 4232)
const UNIVERSAL_DECREASING_SPEED:float = 0.01

## Series mode is kept under this share of the collector's range of voltage, of a heavy goods train
## the lower (Driver.cpp:3456-3461, 6450-6454)
const SERIES_VOLTAGE_SHARE:float = 0.40
const HEAVY_SERIES_VOLTAGE_SHARE:float = 0.35


## What one decision of the driver works with: the driver's state, its vehicle and cab, the engine
## its controls drive (MaszynaDriverTrainset.controlling) and what the driver made of its
## situation on this update - read afresh for every decision, never kept
class Situation extends MaszynaDriverSituation:
    pass
