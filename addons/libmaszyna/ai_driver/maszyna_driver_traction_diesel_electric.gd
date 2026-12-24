@tool
extends MaszynaDriverDieselElectricTractionCore
class_name MaszynaDriverDieselElectricTraction

## The traction of a diesel-electric engine (SM42, ST44...; IncSpeed(), DecSpeed(),
## control_handles(), SetTimeControllers() 5.5, Driver.cpp:3580-3594, 3708-3713, 6465-6477,
## 4217-4246): the master controller up once the line contactors closed, then the second
## controller; power off the second controller first; an engine with the universal controller
## (EIMCtrlType 3) held at the position that keeps, adds or takes power.

## The acceleration off the one wanted a universal controller moves at [m/s2] (Driver.cpp:4236-4237)
const UNIVERSAL_HYSTERESIS:float = 0.05
