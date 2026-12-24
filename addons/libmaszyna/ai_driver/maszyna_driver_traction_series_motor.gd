@tool
extends MaszynaDriverSeriesMotorTractionCore
class_name MaszynaDriverSeriesMotorTraction

## The traction of an electric series motor (EU07, EP07, ET22...; IncSpeed(), DecSpeed(),
## control_handles(), Driver.cpp:3415-3561, 3702-3707, 6441-6464): the master controller up the
## resistors while the current allows, series to parallel, the field shunt on the last resistorless
## position; the high threshold of the motor overload relay for a heavy start; series mode when the
## line's voltage sags.

## Series mode is used up to these [km/h] of a passenger and goods train, 5 more on the field shunt
## and 10 less uphill; parallel mode's field shunt up to its own (Driver.cpp:3470-3485)
const SERIES_VELOCITY:float = 30.0
const GOODS_SERIES_VELOCITY:float = 40.0
const PARALLEL_VELOCITY:float = 50.0
const GOODS_PARALLEL_VELOCITY:float = 60.0
const SHUNTING_VELOCITY_BONUS:float = 5.0
const UPHILL_VELOCITY_PENALTY:float = 10.0
const SERIES_UPHILL_GRAVITY:float = -0.025
## A start is heavy enough for the high threshold under these [km/h], the threshold on or off, when
## the power over the trainset's weight along the slope makes less than this [m/s]
## (Driver.cpp:3432-3445)
const HIGH_THRESHOLD_VELOCITY:float = 30.0
const LOW_THRESHOLD_VELOCITY:float = 20.0
const HIGH_THRESHOLD_GRAVITY:float = 0.025
const HIGH_THRESHOLD_GRAVITY_FLAT:float = -0.01
const HIGH_THRESHOLD_SPEED:float = -2.8
## Enough force per engine [N] and acceleration [m/s2] to stay in series mode, of a passenger, a
## goods and a heavy goods train (Driver.cpp:3450-3451)
const SUFFICIENT_FORCE:float = 50000.0
const HEAVY_SUFFICIENT_FORCE:float = 75000.0
const SUFFICIENT_ACCELERATION:float = 0.09
const GOODS_SUFFICIENT_ACCELERATION:float = 0.06
const HEAVY_SUFFICIENT_ACCELERATION:float = 0.03
## Parallel mode and the field shunt want this much [V] per engine over series mode's voltage
## (Driver.cpp:3520, 3536-3541)
const POWER_MARGIN:float = 75.0
const HEAVY_POWER_MARGIN:float = 100.0
## A position with less resistance than this [ohm] is resistorless (Driver.cpp:3481)
const RESISTORLESS:float = 0.01
## Under this highest brake cylinder pressure [bar] the driver steps on at Imin, else at IminLo
## (Driver.cpp:3512)
const RELEASED_BRAKE_PRESSURE:float = 0.4
## Not a notch is safe below any speed (Vs = 99999, Driver.cpp:3504)
const ANY_VELOCITY:float = 99999.0
