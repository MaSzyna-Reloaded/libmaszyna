@tool
extends MaszynaDriverRouteCore
class_name MaszynaDriverRoute

## The constants and the enums of MaszynaDriverRouteCore, which reads the tracks ahead in C++, for
## the AI's GDScript (a GDExtension class binds whole numbers only); the core keeps the same values.
##
## The original driver's speed table (TController::TableTraceRoute(), TableUpdate(),
## TableUpdateEvent(), TSpeedPos, Driver.cpp:190-1727): what lies on the tracks ahead of the
## trainset - the track limits, the switches, the end of the line, and the passive events the
## scenery speaks to drivers with (a `putvalues`/`getvalues` of SetVelocity, ShuntVelocity,
## OutsideStation, ...; MaszynaScenarioEventServer.event_is_passive()) - and what it makes of them: the next
## speed and how far it is (VelNext, ActualProximityDist), the speed at the next signal
## (VelSignalNext), a limit of the speed wanted, and the orders the driver gives itself when it sees
## a signal (SetVelocity, ShuntVelocity) or reaches a memory's command.
##
## As the original, the table is kept between updates: traced once, moved as the trainset drives,
## traced on at its end as the reach needs, traced again from a switch thrown ahead, and the events
## the front reaches take effect once (TableCheck(), TableTraceRoute()). The passenger stops
## (`PassengerStopPoint:`) are driven by the timetable (TableUpdateStopPoint()). Behind the trainset
## it looks only for a signal to turn back to (backward_scan()). Not ported yet: the section and road
## speeds, stopping at an automatic block signal (spStopOnSBL), the crossings - see TODO.md, "Drivers".

## How far ahead it reads [m]: at least MIN_RANGE; moving, MOVING_RANGE past the braking distance;
## standing, STANDING_DRIVER_DISTANCES of its distance to keep (Driver.cpp:4984-4990, fDriverDist 50)
const MIN_RANGE:float = 750.0
## The vehicles ahead are looked for at least this far [m] (scan_obstacles(), Driver.cpp:6663)
const OBSTACLE_RANGE:float = 1000.0
## A vehicle ahead nearer than this [m] is measured between the couplers, not along the track between
## the primary axles (scan_obstacles(), Driver.cpp:6672)
const OBSTACLE_COUPLER_RANGE:float = 100.0
const MOVING_RANGE:float = 400.0
const STANDING_RANGE:float = 1500.0
## Moving faster than this [km/h] (EU07_AI_MOVEMENT)
const MOVEMENT_SPEED:float = 1.0
## A stop ahead is announced while it is this far [m] (Driver.cpp:1224-1225)
const APPROACH_ANNOUNCEMENT_MIN:float = 250.0
const APPROACH_ANNOUNCEMENT_MAX:float = 750.0
## determine_braking_distance() (Driver.cpp:6597-6618): fDriverBraking of a train, the speed floor,
## a heavy train, the G setting's reaction
const DRIVER_BRAKING:float = 0.06
const BRAKING_SPEED_FLOOR:float = 2.0
const BRAKING_SPEED_OFFSET:float = 40.0
const HEAVY_MASS:float = 1000000.0
const HEAVY_FACTOR:float = 2.0
const DECELERATION_FACTOR:float = 25.92
const G_REACTION_FACTOR:float = 2.0
## A braking threshold past this [m/s2] takes the braking distance from the deceleration instead
const THRESHOLD_BRAKING:float = 0.05
## determine_proximity_ranges() (Driver.cpp:6684-6812) [m]: shunting 5/10 plus a vehicle each, at
## most 25/50; train 5/10 plus a vehicle each within 10-15/15-40, a goods train 10 more, standing
## 50; coupling up 2/5 and, once coupling, right up to it; uncoupling 1/10; anything else 5/10
const SHUNT_MIN_BASE:float = 5.0
const SHUNT_MIN_MAX:float = 25.0
const SHUNT_MAX_BASE:float = 10.0
const SHUNT_MAX_MAX:float = 50.0
const TRAIN_MIN_BASE:float = 5.0
const TRAIN_MIN_LOW:float = 10.0
const TRAIN_MIN_HIGH:float = 15.0
const TRAIN_MAX_BASE:float = 10.0
const TRAIN_MAX_LOW:float = 15.0
const TRAIN_MAX_HIGH:float = 40.0
const CARGO_PROXIMITY:float = 10.0
## A vehicle braking by an EIM controller keeps this much further when shunting (Driver.cpp:6717-6721),
## and a trainset of more than one vehicle under rain or snow this much further (Driver.cpp:6722-6727,
## 6759-6764) [m]
const MODERN_PROXIMITY:float = 5.0
const WEATHER_PROXIMITY:float = 5.0
## A late train's speed margins (moveLate, Driver.cpp:6772-6777) [km/h]
const LATE_VELOCITY_MINUS:float = 1.0
const LATE_VELOCITY_PLUS:float = 5.0
const STANDING_MAX_PROXIMITY:float = 50.0
const STANDING_SPEED:float = 0.1
const CONNECT_MIN_PROXIMITY:float = 2.0
const CONNECT_MAX_PROXIMITY:float = 5.0
const COUPLING_MIN_PROXIMITY:float = -1.0
const COUPLING_MAX_PROXIMITY:float = 0.0
const DISCONNECT_MIN_PROXIMITY:float = 1.0
const DISCONNECT_MAX_PROXIMITY:float = 10.0
const OTHER_MIN_PROXIMITY:float = 5.0
const OTHER_MAX_PROXIMITY:float = 10.0
## ... and the speed [km/h] run over a limit before braking (fVelPlus) and under it before adding
## power (fVelMinus): shunting 2 and a tenth of the shunting speed, at most 3; a train 5% of the
## speed wanted, 2-5 over and 1-5 under; coupling up 2/1, once coupling and uncoupling 1/0.5;
## anything else 2/5
const SHUNT_VELOCITY_PLUS:float = 2.0
const SHUNT_VELOCITY_MINUS_SHARE:float = 0.1
const SHUNT_VELOCITY_MINUS_MAX:float = 3.0
const TRAIN_VELOCITY_SHARE:float = 0.05
const TRAIN_VELOCITY_PLUS_LOW:float = 2.0
const TRAIN_VELOCITY_MINUS_LOW:float = 1.0
const TRAIN_VELOCITY_HIGH:float = 5.0
const CONNECT_VELOCITY_PLUS:float = 2.0
const CONNECT_VELOCITY_MINUS:float = 1.0
const CLOSE_VELOCITY_PLUS:float = 1.0
const CLOSE_VELOCITY_MINUS:float = 0.5
const OTHER_VELOCITY_PLUS:float = 2.0
const OTHER_VELOCITY_MINUS:float = 5.0
## TableUpdate() (Driver.cpp:940-960): the target's acceleration is eased towards the preferred one
## while further than this share of the braking distance
const EASING_BRAKING_SHARE:float = 1.2
## Standing, an event behind asks for this [m/s2] (Driver.cpp:988)
const BEHIND_ACCELERATION:float = -2.0
## -1 is no limit (min_speed())
const NO_LIMIT:float = -1.0
## No current limit read, or no switch under the trainset (VelLimitLastDist, SwitchClearDist,
## Driver.cpp:7247-7248)
const NO_DISTANCE:float = -1.0
## A current limit unbroken through the whole reading lasts at least this far [m]
## (EU07_AI_SPEEDLIMITEXTENDSBEYONDSCANRANGE, Driver.h:27)
const LIMIT_BEYOND_RANGE:float = 10000.0
## A speed the driver takes as an order to go (TableUpdateEvent(), Driver.cpp:1680)
const GO_SPEED:float = 1.0
## A human driver drops a signal passed further than the trainset's length plus the margin, and at
## least the distance [m] (TableUpdateEvent(), Driver.cpp:1551)
const HUMAN_PASSED_SIGNAL_MARGIN:float = 100.0
const HUMAN_PASSED_SIGNAL_DISTANCE:float = 250.0
## A signal speaks to a driver only while it drives - shunting, as a train, banking - or waits for
## orders; an order with anything else in it hears nothing (check_route_ahead(), Driver.cpp:8321-8335)
const TAKES_SPEED:int = (MaszynaAIDriver.Order.SHUNT | MaszynaAIDriver.Order.LOOSE_SHUNT
        | MaszynaAIDriver.Order.OBEY_TRAIN | MaszynaAIDriver.Order.BANK)
## Sends a memory's command only nearly standing (check_route_ahead(), Driver.cpp:8340)
const COMMAND_SPEED:float = 0.1
## TableUpdateStopPoint() (Driver.cpp:866, 1093-1380): a passenger stop is reached within this [m] of
## the front of the trainset, passed without stopping within PASSING_SHARE of it; another station's
## stop nearer than REWIND_BRAKE_SHARE of the braking distance plus REWIND_DISTANCE [m] is where the
## timetable goes on from
const PASSENGER_STOP_MAX_DISTANCE:float = 400.0
const PASSING_SHARE:float = 0.5
const REWIND_BRAKE_SHARE:float = 1.15
const REWIND_DISTANCE:float = 300.0
## The next station is shown as current this far [m] past a stop left, or past one passed at
## speed, plus the trainset's length (fLastStopExpDist, Driver.cpp:1131, 1281)
const NEXT_STATION_AFTER_DEPARTURE:float = 50.0
const NEXT_STATION_AFTER_PASSING:float = 250.0
## No next station waiting to be shown (fLastStopExpDist = -1, Driver.cpp:6487)
const NEXT_STATION_SHOWN:float = -1.0
## No signal read yet (d_to_next_sem, Driver.cpp:877)
const NO_SIGNAL_DISTANCE:float = 10000.0
## The entries ahead a diagnostic line describes (describe_ahead())
const DESCRIBED_ENTRIES:int = 6
## Standing still [km/h] (Driver.cpp:921, 1080)
const STOPPED_SPEED:float = 0.01
## An odd first number of a stop keeps the train there until the way is clear (Driver.cpp:1317)
const HOLD_PARITY:int = 2
## The event lists of a track, by the way it is driven (CheckTrackEvent(), Driver.cpp:459-470)
const EVENTS_TOWARD_END:int = MaszynaScenarioEventServer.TRACK_EVENT2
const EVENTS_TOWARD_START:int = MaszynaScenarioEventServer.TRACK_EVENT1
## An event's position closest to its track's end within this [m] may stand on the next track: the
## original walks the track in steps of about a metre and goes on to the next one from the last step
## (GetDistanceToEvent(), Driver.cpp:64-80)
const EVENT_TRACK_END_MARGIN:float = 1.0
## How many tracks past its own an event's position is looked for (GetDistanceToEvent(),
## Driver.cpp:80 - iter < 3)
const EVENT_NEXT_TRACKS:int = 3
## How far behind the trainset a signal to turn back to is looked for [m] (check_route_behind( 1000 ),
## Driver.cpp:7298 - "legacy scan range value")
const BACKWARD_RANGE:float = 1000.0
## What a signal behind the trainset asks of it (BackwardScan(), TCommandType, Driver.cpp:5407-5579);
## MaszynaDriverRouteCore.BackwardCommand, in its order
enum BackwardCommand { NONE, SET_VELOCITY, SHUNT_VELOCITY, COMMAND }
## The orders a driver looks behind in - shunting, coupling up, or none at all (Driver.cpp:5413)
const SHUNTING_ORDERS:int = MaszynaAIDriver.Order.SHUNT | MaszynaAIDriver.Order.LOOSE_SHUNT \
        | MaszynaAIDriver.Order.CONNECT

## How far past a cab signalling magnet it still acts [m] (magnetrange, Driver.cpp:1423)
const MAGNET_RANGE:float = 1.0
## What a passenger stop asks of the driver's orders, in the order asked (TableUpdateStopPoint();
## MaszynaDriverRouteCore.StopOrder, in its order):
## HOLD and GO set whether it waits for the way to be clear (moveStopHere); OBEY_TRAIN drives on as
## a train; TURN_THEN_TRAIN and TURN_THEN_SHUNT turn a push-pull train by its cab, then drive on;
## NEXT_ORDER takes the next order; GUARD_SIGNAL - it left a stop, the guard's message is due
## (moveGuardSignal, Driver.cpp:1313-1316); LOAD_EXCHANGE - it arrived at a platform, on the side of
## `exchange_platform`, and its passengers get off and on (Driver.cpp:1233-1241); DEPART - the train
## is let go from the stop with no departure time to wait for: at a `@` of the timetable and at its
## last station the original only waits out the exchange (WaitingSet(), Driver.cpp:1249) and drives on
## to its next order (Driver.cpp:1256-1288), with no guard's message
## START_HORN / NO_START_HORN: the horn before moving off due, or not, after this stop
## (moveStartHorn, Driver.cpp:1240, 1375)
enum StopOrder {
    HOLD, GO, OBEY_TRAIN, TURN_THEN_TRAIN, TURN_THEN_SHUNT, NEXT_ORDER, GUARD_SIGNAL, LOAD_EXCHANGE, START_HORN,
    NO_START_HORN, DEPART,
}
## The platform's digit of a passenger stop's second number - its last one (`% 10`,
## Driver.cpp:1236): 1 on the left of the way the train drives, 2 on the right, 3 both; any other
## is no platform, and nothing is exchanged (TDynamicObject::LoadExchange(), DynObj.cpp:2828)
const PLATFORM_DIGITS:int = 10
const PLATFORM_SIDES:Dictionary[int, RailVehicleLoad.PlatformSide] = {
    1: RailVehicleLoad.PLATFORM_SIDE_LEFT,
    2: RailVehicleLoad.PLATFORM_SIDE_RIGHT,
    3: RailVehicleLoad.PLATFORM_SIDE_BOTH,
}
