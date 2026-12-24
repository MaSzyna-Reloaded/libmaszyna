@tool
extends MaszynaDriverInductionMotorTractionCore
class_name MaszynaDriverInductionMotorTraction

## The traction of an electric induction motor (Traxx, Elf, the new EMUs; IncSpeed(), DecSpeed(),
## SetTimeControllers() 4., Driver.cpp:3597-3620, 3714-3716, 4122-4136): the EIM controller to its
## driving position, the cruise control set to the speed wanted; a cruise control with an impulse
## lever of four positions pushed up or down until it holds the speed wanted, in tens.

## The impulse lever: its positions that raise and lower the speed set, how many it has, and the
## tens the speed is set in (Driver.cpp:4127-4135)
const IMPULSE_LEVER_POSITIONS:int = 4
const IMPULSE_LEVER_RAISE:int = 3
const IMPULSE_LEVER_LOWER:int = 1
const IMPULSE_LEVER_MIDDLE:int = 2
## The EIM controllers' holding positions: a ramp controller's driving and braking either side of
## its neutral one, a delayed ramp controller's (Driver.cpp:4283-4292)
const RAMP_HOLD_NEUTRAL:int = 3
const RAMP_DRIVING_HOLD:int = 5
const RAMP_BRAKING_HOLD:int = 1
const RAMP_DELAYED_DRIVING_HOLD:int = 3
const RAMP_DELAYED_BRAKING_HOLD:int = 2
const IMPULSE_LEVER_STEP:float = 10.0
## The speed set counts as reached within this [km/h]
const IMPULSE_LEVER_TOLERANCE:float = 0.1
