@tool
extends RefCounted
class_name MaszynaDriverPantographs

## The original driver's pantographs (the pantograph part of TController::PrepareEngine(),
## control_pantographs(), Driver.cpp:2782-2811, 6219-6345): the air for them from the small
## compressor until the main reservoir takes over, and the one at the rear the way it drives - or
## the vehicle's suggested setup (the pantograph selector) - raised from the start, the other one
## only once the first no longer carries the current. Every step is cued (MaszynaDriverHints): a
## driver the computer is takes it, a player is hinted.
##
## Differs from the original: PrepareEngine() there raises both to start and lowers the front one
## only once rolling (Driver.cpp:2782-2811, 2812-2813) - here only the one actually wanted is
## raised from the start, whoever drives (operator, 2026-11-20).
##
## Not ported: running without current or with the pantographs down where the track says so
## (fOverhead2, iOverheadDown), and the front one raised too when standing long at a stop
## (AIHintPantUpIfIdle, IdleTime) - see TODO.md, "Drivers".

## The pantographs rise from this tank pressure [bar], an EMU's from EMU_RAISING_PRESSURE, with
## RAISING_MARGIN to spare (Driver.cpp:2786-2790)
const RAISING_PRESSURE:float = 3.5
const EMU_RAISING_PRESSURE:float = 2.5
const RAISING_MARGIN:float = 0.1
## The main reservoir feeds the pantographs once it holds this [bar] (Driver.cpp:6226)
const MAIN_FEEDING_PRESSURE:float = 4.3
## Moving faster than this [km/h] the front pantograph comes down and the suggested setup is used,
## and the second pantograph's hint of the start no longer matters (Driver.cpp:2812-2813, 6280, 6311)
const SETUP_SPEED:float = 5.0


## PrepareEngine()'s pantographs (Driver.cpp:2782-2811): the small compressor while the tank is
## short of air - its three-way valve turned to it first, unless it turns by itself - and off once
## the tank has enough or the main reservoir feeds it; the one the pantograph selector wants raised,
## or the one at the back of the way the train drives, raised - never the other one as well
static func prepare(situation:MaszynaDriverSituation, emu:bool) -> void:
    MaszynaDriverPantographsCore.prepare(situation, emu)


## control_pantographs() (Driver.cpp:6219-6345), on every update of a driver with its engine ready:
## the main reservoir to the pantographs once it holds enough; on the move the rear one up, the
## front one down when both carry the current, or the vehicle's suggested setup
static func control(situation:MaszynaDriverSituation, emu:bool, waiting:bool) -> void:
    MaszynaDriverPantographsCore.control(situation, emu, waiting)
