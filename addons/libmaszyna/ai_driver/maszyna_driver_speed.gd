@tool
extends MaszynaDriverSpeedCore
class_name MaszynaDriverSpeed

## The constants of MaszynaDriverSpeedCore, which picks the speed in C++, for the AI's GDScript (a
## GDExtension class binds whole numbers only). The speed and the acceleration the original's
## driver wants on every update
## (TController::pick_optimal_speed(), Driver.cpp:7297-7400): the trainset's limit, the timetable's,
## the shunting speed, the speed allowed by the orders, the track's limit; then the acceleration
## towards it (adjust_desired_speed_for_target_speed(), adjust_desired_speed_for_current_speed()).
##
## The tracks and the vehicles ahead come from the speed table (MaszynaDriverRoute), the
## braking characteristic from MaszynaDriverBraking; it stands while its train is dispatched
## at a stop (StationServer, the original's fStopTime).

## AccPreferred of a calm driver [m/s2] (EasyAcceleration, Driver.cpp:152)
const EASY_ACCELERATION:float = 0.85
## Below this [m/s2] the driver does not ask for power (EU07_AI_NOACCELERATION, Driver.h:23)
const NO_ACCELERATION:float = -0.05
## Standing, it holds itself back this much (Driver.cpp:7425)
const STANDING_ACCELERATION:float = -0.01
## Too fast where it should stand: brake firmly (Driver.cpp:7730)
const STOP_ACCELERATION:float = -0.85
## The acceleration asked for is smoothed, braking is not (Driver.cpp:7383-7387)
const SMOOTHING_NEW:float = 0.2
const SMOOTHING_KEPT:float = 0.8
## A train's acceleration asked for stays within this [m/s2] (Driver.cpp:7395-7398)
const MAX_ACCELERATION:float = 0.9
## -1 is no limit (min_speed(), utilities.h:284)
const NO_LIMIT:float = -1.0
## adjust_desired_speed_for_target_speed() (Driver.cpp:7440-7500): the speed that brakes a train to
## a stop over a distance, and the margins of stopping short of it [m]
const DECELERATION_FACTOR:float = 25.92
const STOP_MARGIN:float = 0.1
const STOP_MARGIN_SHARE:float = 0.5
## Coasting towards a far stop at up to these [km/h], further than COAST_DISTANCE [m] the higher
const COAST_SPEED_FAR:float = 10.0
const COAST_SPEED_NEAR:float = 5.0
const COAST_DISTANCE:float = 10.0
## Slowing down starts no nearer than this before a stop [m], coupling up closer
const SLOWDOWN_DISTANCE:float = 100.0
const SLOWDOWN_CONNECT:float = 25.0
## Shunting or coupling up this close to a vehicle ahead [m], a train coasts up to it at up to
## COAST_SPEED_NEAR (Driver.cpp:7621-7625)
const OBSTACLE_COAST_DISTANCE:float = 50.0
## adjust_desired_speed_for_obstacles() (Driver.cpp:7405-7527): a vehicle ahead is minded unless it
## runs this [km/h] faster; closer than OBSTACLE_NEAR [m] the speed follows its, at least
## OBSTACLE_NEAR_SPEED, braking with OBSTACLE_NEAR_ACCELERATION [m/s2] when faster
const OBSTACLE_FASTER_SPEED:float = 5.0
const OBSTACLE_NEAR:float = 250.0
const OBSTACLE_NEAR_SPEED:float = 20.0
const OBSTACLE_NEAR_ACCELERATION:float = -0.30
## The safe distance takes this much of the braking distance
const OBSTACLE_BRAKE_SHARE:float = 1.15
## A vehicle ahead slower than this [km/h] is driven up to at no more than OBSTACLE_FAR_MARGIN over
## its speed further than OBSTACLE_FAR [m], OBSTACLE_CLOSE_MARGIN at most OBSTACLE_CLOSE_SPEED nearer;
## coupling up to it, at up to OBSTACLE_CONNECT_MARGIN over, at most OBSTACLE_CLOSE_SPEED, without
## braking harder than OBSTACLE_CONNECT_ACCELERATION [m/s2]
const OBSTACLE_SLOW_SPEED:float = 10.0
const OBSTACLE_FAR:float = 100.0
const OBSTACLE_FAR_MARGIN:float = 20.0
const OBSTACLE_CLOSE_MARGIN:float = 4.0
const OBSTACLE_CLOSE_SPEED:float = 8.0
const OBSTACLE_CONNECT_MARGIN:float = 2.0
const OBSTACLE_CONNECT_ACCELERATION:float = 0.35
## A train stops this far short of a vehicle ahead [m] (fDriverDist, Driver.cpp:1884)
const DRIVER_DISTANCE:float = 50.0
## Both moving, it slows down within twice the distance kept plus OBSTACLE_SPEED_DISTANCE [m] per
## km/h, braking with OBSTACLE_BRAKE_ACCELERATION to OBSTACLE_SPEED_MARGIN under the other's speed
const OBSTACLE_SPEED_DISTANCE:float = 2.0
const OBSTACLE_BRAKE_ACCELERATION:float = -0.9
const OBSTACLE_SPEED_MARGIN:float = 5.0
## Coupling up, near a vehicle ahead it runs at most OBSTACLE_CONNECT_FAR_SPEED further than
## OBSTACLE_FAR, OBSTACLE_CONNECT_NEAR_SPEED nearer [km/h]
const OBSTACLE_CONNECT_FAR_SPEED:float = 20.0
const OBSTACLE_CONNECT_NEAR_SPEED:float = 4.0
## Downhill past this [m/s2] the brakes' reaction is reckoned with: the speed gained over this many
## seconds (Driver.cpp:7747-7750); a goods train's a0 over CARGO_LATE_A0 brakes up to CARGO_LATE_EXTRA
## more (Driver.cpp:7762-7765); over the speed allowed OVERSPEED_BRAKING per km/h, up to
## OVERSPEED_LIMIT km/h of it (Driver.cpp:7779)
const DOWNHILL_GRAVITY:float = 0.025
const DOWNHILL_REACTION:float = 30.0
const CARGO_LATE_A0:float = 0.2
const CARGO_LATE_EXTRA:float = 0.15
const OVERSPEED_BRAKING:float = 0.15
const OVERSPEED_LIMIT:float = 5.0
## Half the coupler's strength over the train's mass, of a train with wagons the more the faster up
## to 40 km/h, never under a heavy goods train's HeavyCargoTrainAcceleration (Driver.cpp:157,
## 7784-7788)
const COUPLER_SHARE:float = 0.5
const COUPLER_SPEED_SHARE:float = 0.025
const COUPLER_SPEED_MIN:float = 0.2
const HEAVY_CARGO_ACCELERATION:float = 0.10
## The final check (Driver.cpp:7829-7836): a0 of this share unless ready and the next speed not
## within NEAR_NEXT_VELOCITY [km/h]; the braking distance's multiplier taken this many times
const NOT_READY_BRAKE_SHARE:float = 0.8
const NEAR_NEXT_VELOCITY:float = 40.0
const DISTANCE_MULTIPLIER_SHARE:float = 1.2
## Close to a vehicle ahead or a stop, the driver reacts this often [s] (Driver.cpp:7501, 7684)
const HURRIED_REACTION_TIME:float = 0.1

## min_speed() (utilities.h:284): the lower of two speeds, where NO_LIMIT is none
static func min_speed(left:float, right:float) -> float:
    if left == NO_LIMIT:
        return right
    if right == NO_LIMIT:
        return left
    return minf(left, right)
