@tool
extends MaszynaDriverControlCarTractionCore
class_name MaszynaDriverControlCarTraction

## The traction of an EMU's control car (EN57; IncSpeed(), DecSpeed(), SpeedSet(),
## Driver.cpp:3411-3414, 3693-3701, 3851-3913): no engine of its own - the driver only decides to
## drive (moveIncSpeed), and the master controller is set on every update to the position the
## speed wanted takes, one whole group of positions at a time, and held a while after each.

## The speeds wanted [km/h] each further position takes - series, parallel, the three field
## shunts; the first position (przetok) is always taken (Driver.cpp:3880-3900)
const POSITION_VELOCITIES:Array[float] = [0.0, 20.0, 50.0, 80.0, 90.0, 100.0]
## How long the driver holds a position it set [s] (fActionTime = -5.0, Driver.cpp:3863, 3909)
const HOLD_TIME:float = 5.0
