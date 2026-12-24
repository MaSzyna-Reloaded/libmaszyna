@tool
extends MaszynaDriverDieselTractionCore
class_name MaszynaDriverDieselTraction

## The traction of a diesel engine with a mechanical or hydraulic transmission (SN61, SA134, SA1xx;
## IncSpeed(), DecSpeed(), SpeedSet(), SetTimeControllers() 5.1-5.2, Driver.cpp:3629-3680,
## 3724-3757, 3964-4001, 4140-4214):
## * a gearbox shifted by hand: the master controller to idle past the clutch's full engagement,
##   up a gear past three quarters of the gear's top speed, down under its lowest;
## * an analog controller (a vehicle faster than ANALOG_CONTROLLER_VELOCITY): the position from
##   the difference to the speed wanted;
## * a DMU's universal controller (EIMCtrlType 3): the share of power wanted (DizelPercentage),
##   reached by holding the controller at the position that adds power or the one that takes it.

## A diesel faster than this [km/h] has an analog controller (Driver.cpp:4198)
const ANALOG_CONTROLLER_VELOCITY:float = 30.0
## The analog controller's position: the speed difference [km/h] over a factor of this times the
## top speed over the top and current speeds (Driver.cpp:4203)
const ANALOG_FACTOR:float = 5.0
## A gear up past this share of its top speed (Driver.cpp:3975)
const GEAR_UP_SHARE:float = 0.75
## DizelPercentage: all the power, a start's 1 % (Driver.cpp:3636-3639)
const FULL_POWER:int = 100
const STARTING_POWER:int = 1
## The last position kept at a start under the cruise control (Driver.cpp:4146)
const HOLD_POWER:int = 101
## The DMU's power: the lowest speed [km/h] it is shared out above is the converter's lock-up or a
## sixth of the top speed; the factor of the difference to the speed wanted; under half the top
## speed and within LOW_VELOCITY_MARGIN of it at most LOW_VELOCITY_SHARE (Driver.cpp:4140-4163)
const MIN_VELOCITY_SHARE:float = 1.0 / 6.0
const DIFFERENCE_FACTOR:float = 10.0
const DIFFERENCE_SPEED_WEIGHT:float = 3.0
const LOW_VELOCITY_SHARE:float = 0.75
const LOW_VELOCITY_LIMIT:float = 0.5
const LOW_VELOCITY_MARGIN:float = 10.0
const CREEPING_SHARE:float = 0.99
## eimic_real to percent, and the gaps that take the fast position down (Driver.cpp:4169, 4180-4185)
const PERCENT_SCALE:float = 100.4
const FAST_DECREASE_GAP:int = 50
const FAST_DECREASE_FROM:int = 10
