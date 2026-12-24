@tool
extends MaszynaDriverBrakingCore
class_name MaszynaDriverBraking

## The constants of MaszynaDriverBrakingCore, which brakes in C++, for the AI's GDScript (a
## GDExtension class binds whole numbers only). The original driver's brakes (TController::control_braking_force(), IncBrake(), DecBrake(),
## Driver.cpp:3014-3366, 8065-8190), operated through the cab as a player does (CabinSystem.act()).
## One per driver: it keeps the driver's own position of the train brake handle (BrakeCtrlPosition,
## the gbh_* scale, Driver.h:196-200) and the delay before the next adjustment (fBrakeTime); the
## position reaches the vehicle's handle the way its type takes it (SetTimeControllers(),
## Driver.cpp:4047-4097).
##
## The braking table (fBrake_a0/a1) is worked out of the trainset's own brakes as the original does
## (CheckVehicles(), Driver.cpp:2154-2340): the deceleration of the whole train at a quarter and at
## full pressure over its speeds, the threshold braking starts at (fAccThreshold), the reaction of
## its brakes and the brake setting each vehicle gets (G, P, R).
##
## Not ported yet: the electro-pneumatic and the EMU/DMU braking, the time-controlled handles
## (MHZ_K5P, MHZ_6P, M394, H14K1, St113, H1405 - moved every frame in the original), the manual
## brake and the spring brake let off by the crew - see TODO.md, "Drivers".

## BrakeCtrlPosition: lap, charging, running, and the range (gbh_*, Driver.h:196-200)
const POSITION_LAP:float = -2.0
const POSITION_CHARGING:float = -1.0
const POSITION_RUNNING:float = 0.0
const POSITION_MIN:float = -2.0
const POSITION_MAX:float = 6.0
## Uncoupling brakes the train at this position before it presses the buffers (trainbrakeapply,
## driverhints.cpp:810-817)
const POSITION_UNCOUPLING:float = 3.0
## BrakingInitialLevel, BrakingLevelIncrease (Driver.h:449-450): of a goods train 1.25 to start
## (Driver.cpp:2306-2314)
const BRAKING_INITIAL_LEVEL:float = 1.0
const CARGO_INITIAL_LEVEL:float = 1.25
const BRAKING_LEVEL_INCREASE:float = 0.25
## The braking table (BrakeAccTableSize, Driver.h:194; CheckVehicles(), Driver.cpp:2284-2300):
## steps of half the top speed, the brake force at a quarter and at full pressure, the rolling
## resistance per km/h, and the full positions the handle's twelve quarter steps make
const TABLE_SIZE:int = 20
const TABLE_SPEED_SHARE:float = 0.5
const TABLE_LOW_PRESSURE:float = 0.25
const TABLE_FULL_PRESSURE:float = 1.0
const TABLE_ROLLING:float = 0.001
const TABLE_FULL_STEPS:float = 12.0
## fAccThreshold of shunting (Driver.cpp:2266-2276) - an EMU earlier, and one with induction motors
## earlier still; of a train out of the table with the passenger's 4 and the goods' 1 full step
## (Driver.cpp:2315-2338), an EMU's or DMU's at most these
const SHUNT_THRESHOLD:float = -0.2
const EMU_SHUNT_THRESHOLD:float = -0.55
const DMU_SHUNT_THRESHOLD:float = -0.45
const INDUCTION_EMU_EARLIER:float = 0.10
const PASSENGER_THRESHOLD_STEPS:float = 4.0
const GOODS_THRESHOLD_STEPS:float = 1.0
const EMU_THRESHOLD_STEPS:float = 4.0
const EP_THRESHOLD_STEPS:float = 8.0
const DMU_THRESHOLD_STEPS:float = 8.0
const EMU_THRESHOLD_MAX:float = -0.75
const INDUCTION_EMU_THRESHOLD_MAX:float = -0.60
## An EMU's or DMU's threshold moves with its speed (Driver.cpp:6028-6031)
const MULTIPLE_UNIT_SPEED_SHARE:float = 0.015
const MULTIPLE_UNIT_SPEED_MIN:float = 0.5
## fBrakeReaction [s per km/h]: 1 plus this per metre of a passenger's or goods train; an EMU's
## or DMU's 0.25 (Driver.cpp:2325-2337)
const BRAKE_REACTION:float = 1.0
const MULTIPLE_UNIT_REACTION:float = 0.25
const PASSENGER_REACTION_PER_METRE:float = 0.004
const GOODS_REACTION_PER_METRE:float = 0.005
## IsHeavyCargoTrain (Driver.cpp:2304): past this a0 of the first step and mass per vehicle [kg]
const HEAVY_CARGO_A0:float = 0.4
const HEAVY_CARGO_MASS:float = 50000.0
## BrakeAccFactor() (Driver.cpp:2716-2733): the reaction counts 1.5 times with the handle under this
const FACTOR_RELEASED_POSITION:float = 0.5
const FACTOR_RELEASED_REACTION:float = 1.5
## braking_distance_multiplier() (Driver.cpp:1731-1771): above FAST_TARGET [km/h] none; under
## STOP_TARGET a goods train or one downhill past DOWNHILL_GRAVITY, braking harder than
## MULTIPLIER_A0, up to twice; between, up to MOST times for the slowest
const FAST_TARGET:float = 65.0
const STOP_TARGET:float = 5.0
const DOWNHILL_GRAVITY:float = 0.025
const MULTIPLIER_A0:float = 0.2
const STOP_MULTIPLIER:float = 2.0
const MOST_MULTIPLIER:float = 3.0
const MULTIPLIER_SPAN:float = 60.0
## A DMU's automatic gearbox brakes the last leg to a stop earlier: 1 + half per vehicle, 2-4
## times, easing out towards DMU_EASING_SPEED [km/h]
const DMU_MULTIPLIER_PER_VEHICLE:float = 0.5
const DMU_MULTIPLIER_MIN:float = 2.0
const DMU_MULTIPLIER_MAX:float = 4.0
const DMU_EASING_SPEED:float = 40.0
## Below this BrakeCtrlPosition the handle goes back to running (Driver.cpp:3283)
const RUNNING_RETURN_POSITION:float = 0.74
## A step of the handle that releases (Driver.cpp:3279)
const RELEASE_STEP:float = -0.25
## Harder than this [m/s2] at the last position is an emergency: one more (Driver.cpp:3101)
const EMERGENCY_ACCELERATION:float = -1.5
## The deepest position a second step of braking still goes to (Driver.cpp:3151)
const DEEPEST_DOUBLE_STEP:float = 5.0
## The local brake: its positions (LocalBrakePosNo, hamulce.h:39) and a step of one
const LOCAL_BRAKE:StringName = &"localbrake"
const LOCAL_BRAKE_POSITIONS:float = 10.0
const LOCAL_BRAKE_RELEASED:float = 0.0
const LOCAL_BRAKE_APPLIED:float = 1.0
## Released below this local brake position (independentbrakerelease, driverhints.cpp)
const LOCAL_BRAKE_OFF:float = 0.05
## DecLocalBrakeLevel(2) of the pneumatic release (Driver.cpp:3286)
const LOCAL_RELEASE_STEPS:int = 2
const TRAIN_BRAKE:StringName = &"brakectrl"
## The vehicle's handle counts as at a position this close (is_equal(..., 0.2), Driver.cpp:8182)
const HANDLE_TOLERANCE:float = 0.2
## control_braking_force() (Driver.cpp:8116-8155): braking starts past the gravity by these
## [m/s2]; standing uphill and rolling back faster than ROLLING_BACK_SPEED [km/h] brakes too
const BRAKING_MARGIN:float = 0.1
const SUDDEN_BRAKING_MARGIN:float = 0.5
const RELEASING_MARGIN:float = 0.05
const RELEASING_TABLE_FACTOR:float = 0.51
const RELEASING_EXCESS:float = 0.05
const ROLLING_BACK_GRAVITY:float = -0.05
const ROLLING_BACK_SPEED:float = -0.1
## Flat enough for the independent brake alone at a stop (Driver.cpp:8176)
const FLAT_GRAVITY:float = 0.01
## The brake's reaction the next adjustment waits for [s] (Driver.cpp:8121-8130, 8144-8149)
const BRAKE_DELAY_BASE:float = 3.0
const BRAKE_DELAY_SHARE:float = 0.5
const RELEASE_DELAY_SHARE:float = 3.0
## The goods delay setting (bdelay_G, hamulce.h:49), and which of BrakeDelay[] the original reads
## for applying and releasing past it (P, R) and at it
const DELAY_SETTING_G:int = 1
const DELAY_RELEASE_P:int = 0
const DELAY_APPLY_P:int = 1
const DELAY_RELEASE_G:int = 2
const DELAY_APPLY_G:int = 3
## The releaser (control_releaser(), Driver.cpp:8191-8250): the handles that have one, and the
## pressures [bar] it is pressed at - an empty pipe, a released cylinder, a charged control
## reservoir - and never past an overcharged pipe
const RELEASER_HANDLES:Array[int] = [
    MaszynaMoverRailVehicleBrake.BRAKE_HANDLE_TYPE_FV4A, MaszynaMoverRailVehicleBrake.BRAKE_HANDLE_TYPE_MHZ_6P, MaszynaMoverRailVehicleBrake.BRAKE_HANDLE_TYPE_MHZ_K5P,
    MaszynaMoverRailVehicleBrake.BRAKE_HANDLE_TYPE_MHZ_K8P, MaszynaMoverRailVehicleBrake.BRAKE_HANDLE_TYPE_M394,
]
const EMPTY_PIPE_PRESSURE:float = 3.0
const RELEASED_BRAKE_PRESSURE:float = 0.4
const CHARGED_CONTROL_RESERVOIR:float = 4.9
## Pressing the buffers, its own brake is released over this [bar] (Driver.cpp:8226)
const PRESSING_BRAKE_PRESSURE:float = 0.1
const OVERCHARGED_PIPE_PRESSURE:float = 5.2
## The old main pipe lock (lock_old, Mover.cpp:4034-4036): an FV4a handle over an LSt or EStED
## distributor (ss_LSt, BrakeSubsystemDecode()) feeds the pipe no more under this [bar] unless the releaser is
## held - its handle at running fills nothing from the main reservoir
const PIPE_LOCK_PRESSURE:float = 2.75
const PIPE_LOCK_VALVES:Array[int] = [
    MaszynaMoverRailVehicleBrake.BRAKE_VALVE_LST, MaszynaMoverRailVehicleBrake.BRAKE_VALVE_ESTED]
## The positions of MHZ_K8P and MHZ_EN57 (Driver.cpp:4072-4092)
const K8P_FULL_POSITION:float = 10.0
const K8P_FULL_FROM:float = 4.5
const K8P_STRONG_POSITION:float = 9.0
const K8P_STRONG_FROM:float = 3.70
const K8P_SCALE:float = 0.4
const K8P_OFFSET:float = 0.1
const K8P_STEP:float = 0.15
## A powered vehicle (Power > 1, Driver.cpp:3076-3081)
const POWERED:float = 1.0
## The control reservoir a vehicle charges to (Driver.cpp:3114)
const FULL_CONTROL_RESERVOIR:float = 5.0
const POSITION_CORRECTION_SCALE:float = 2.5
const FV4A_CONTROL_PRESSURE_SHARE:float = 0.2
## deltaAcc of the braking table positions: 4 x per full position (Driver.cpp:3126)
const TABLE_STEPS:float = 4.0

## An EMU's braking (control_braking_force(), Driver.cpp:8081-8092): downhill it starts no later
## than this [m/s2]; within EMU_BRAKING_MARGIN when its brakes can do more than EMU_MARGIN_SHARE of
## what is wanted
const EMU_DOWNHILL_THRESHOLD:float = -0.2
const EMU_BRAKING_MARGIN:float = 0.05
const EMU_MARGIN_SHARE:float = 1.1
## A DMU's handle releases a quarter at a time (Driver.cpp:3275)
const DMU_POSITION_STEP:float = 0.25
## SA134's stronger braking to a stop nearer than DMU_STOP_DISTANCE [m]: half a position more while
## the braking distance is under DMU_EARLY_SHARE of the distance (Driver.cpp:3137-3144)
const DMU_STOP_DISTANCE:float = 200.0
const DMU_EARLY_SHARE:float = 0.8
const DMU_HALF_STEP:float = 0.5
## EP releasing and holding this close are one position: the EP brake works by a switch
## (Driver.cpp:3192, 3326, 3348)
const EP_SWITCHED:float = 0.1
## MED_amax of a vehicle without the blended brake (MOVER.h:1403) - its EIM brakes by the local brake
const NO_MED_DECELERATION:float = 9.81
## AIHintLocalBrakeAccFactor's default (MOVER.h:1796)
const DEFAULT_LOCAL_BRAKE_FACTOR:float = 1.05
## IncBrakeEIM() of an EIM controller 0 (Driver.cpp:3210-3215): the driver's fMedAmax (Driver.h:377),
## the extra limit's factor, and an emergency controller's local brake short of full
const EIM_MAX_DECELERATION:float = 0.8
const EIM_BRAKE_LIMIT_FACTOR:float = 2.2
const EMERGENCY_LOCAL_BRAKE:float = 0.9
## DecBrakeEIM() of a ramp and a delayed ramp EIM controller: the positions the braking ends at
## (Driver.cpp:3383-3394)
const RAMP_BRAKE_OFF_POSITION:int = 2
const RAMP_DELAYED_BRAKE_OFF_POSITION:int = 3
## The integrated local brake counts as full past this (Driver.cpp:4104-4106)
const INTEGRATED_BRAKE_FULL:float = 0.95
## A time-controlled handle holds within this [bar] of the pressure wanted (Driver.cpp:4057-4060)
const TIME_HANDLE_TOLERANCE:float = 0.05
## The universal brake buttons' flags pressed while charging (ub_HighPressure, ub_Overload,
## hamulce.h) and the position counting as charging (Driver.cpp:4250)
const UNIVERSAL_HIGH_PRESSURE:int = 0x04
const UNIVERSAL_OVERLOAD:int = 0x08
const CHARGING_TOLERANCE:float = 0.5
## The universal brake button's flag that unlocks the main pipe (ub_UnlockPipe, hamulce.h:151),
## pressed while the driver wants more than this [m/s2] (control_main_pipe(), Driver.cpp:8254)
const UNIVERSAL_UNLOCK_PIPE:int = 0x02
const PIPE_UNLOCK_ACCELERATION:float = -0.03

## The driver brakes from this BrakeCtrlPosition on (Driver.cpp:3131, 4188, 4313)
const BRAKING_FROM:float = 0.1


## is_emu() (Driver.h:259)
static func is_emu(vehicle:RID) -> bool:
    return (VehicleServer.vehicle_get_controller(vehicle) as RailVehicleController).train_type \
            == MaszynaMoverRailVehicleController.TRAIN_TYPE_EZT
