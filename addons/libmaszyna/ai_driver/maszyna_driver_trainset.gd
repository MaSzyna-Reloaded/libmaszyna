@tool
extends MaszynaDriverTrainsetCore
class_name MaszynaDriverTrainset

## The constants of MaszynaDriverTrainsetCore, which reads the trainset in C++, for the AI's
## GDScript (a GDExtension class binds whole numbers only). What the original's driver reads of its
## trainset on every update (TController::UpdateSituation(), Driver.cpp:6033-6190): the vehicles from the front the way it drives, whether their brakes let
## it start (Ready, fReady, IsConsistBraked), the pull of the slope along the track (fAccGravity)
## and the acceleration of the whole trainset (AbsAccS). The original sums every vehicle with the
## sign of its orientation; here each vehicle's front is taken along the way the driver drives,
## which is what those signs mean.
##
## Not read yet: the doors, the light, the relays other than the motor overload relay; the
## individual release of an overcharged vehicle (Driver.cpp:6059-6078) - see TODO.md, "Drivers".

## Original engine: MOVER.h:87 g [m/s2]
const GRAVITY:float = 9.81
## A vehicle slower than this [km/h] is starting, and its brake must be released below
## RELEASED_BRAKE_PRESSURE; a moving one only must not brake harder than MOVING_BRAKE_FORCE
## (Driver.cpp:6053-6055)
const STARTING_SPEED:float = 1.0
const RELEASED_BRAKE_PRESSURE:float = 0.4
## [kN]
const MOVING_BRAKE_FORCE:float = 10.0
const NEWTONS_PER_KILONEWTON:float = 1000.0
## The train brake counts as applied below this pipe pressure [bar] (Driver.cpp:6038)
const BRAKED_PIPE_PRESSURE:float = 3.9
const BRAKED_PIPE_MARGIN:float = 0.1
## A train that would roll back uphill starts with its brakes not quite released (Driver.cpp:6168)
const ROLLING_BACK_GRAVITY:float = -0.05
const ROLLING_BACK_BRAKE_PRESSURE:float = 0.8
## A diesel engine counts as started past this share of its idle speed, a vehicle moving faster
## than MOVEMENT_SPEED [km/h] as running (EU07_AI_MOVEMENT, Driver.cpp:6185-6189)
const ENGINE_STARTED_RATIO:float = 0.8
const MOVEMENT_SPEED:float = 1.0
## A vehicle slower than this [km/h] stands (EU07_AI_NOMOVEMENT, Driver.h:25)
const NO_MOVEMENT_SPEED:float = 0.05
## A vehicle with more power than this [kW] is an engine (Power > 1.0, Driver.cpp:2470-2489)
const POWERED:float = 1.0
## ... and one whose line breaker counts in the consist's state (Power > 0.01, Driver.cpp:6055)
const LINE_BREAKER_POWER:float = 0.01
