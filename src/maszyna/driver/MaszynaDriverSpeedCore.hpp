#pragma once

#include "driver/DriverState.hpp"
#include "macros.hpp"
#include "station/StationServer.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>

namespace godot {
    class MaszynaDriverBrakingCore;
    class MaszynaDriverRouteCore;
    class MaszynaDriverTrainsetCore;

    /// The speed and the acceleration the original's driver wants on every update
    /// (TController::pick_optimal_speed(), Driver.cpp:7297-7400) - MaszynaDriverSpeed
    /// (ai_driver/maszyna_driver_speed.gd), which keeps the constants the rest of the AI reads, ported
    /// to C++ from GDScript as it was: picked on every one of the AI's updates.
    ///
    /// The trainset's limit, the timetable's, the shunting speed, the speed allowed by the orders, the
    /// track's limit; then the acceleration towards it (adjust_desired_speed_for_target_speed(),
    /// adjust_desired_speed_for_current_speed()). The tracks and the vehicles ahead come from the
    /// speed table (MaszynaDriverRouteCore), the braking characteristic from MaszynaDriverBrakingCore;
    /// it stands while its train is dispatched at a stop (StationServer, the original's fStopTime).
    class MaszynaDriverSpeedCore : public RefCounted {
            GDCLASS(MaszynaDriverSpeedCore, RefCounted)

        public:
            /// MaszynaAIDriver.Order, the bits the speed reads
            static constexpr int64_t ORDER_WAIT_FOR_ORDERS = 0;
            static constexpr int64_t ORDER_RELEASE_ENGINE = 2;
            static constexpr int64_t ORDER_CHANGE_DIRECTION = 4;
            static constexpr int64_t ORDER_CONNECT = 8;
            static constexpr int64_t ORDER_SHUNT = 32;
            static constexpr int64_t ORDER_LOOSE_SHUNT = 64;
            static constexpr int64_t ORDER_OBEY_TRAIN = 128;
            static constexpr int64_t ORDER_BANK = 256;
            /// MaszynaAIDriver.PREPARE_TIME [s]
            static constexpr double PREPARE_TIME = 2.0;
            /// MaszynaDriverTrainset.NO_MOVEMENT_SPEED [km/h]
            static constexpr double NO_MOVEMENT_SPEED = 0.05;

            /// MaszynaDriverSpeed's constants, see there
            static constexpr double EASY_ACCELERATION = 0.85;
            static constexpr double NO_ACCELERATION = -0.05;
            static constexpr double STANDING_ACCELERATION = -0.01;
            static constexpr double STOP_ACCELERATION = -0.85;
            static constexpr double SMOOTHING_NEW = 0.2;
            static constexpr double SMOOTHING_KEPT = 0.8;
            static constexpr double MAX_ACCELERATION = 0.9;
            static constexpr double NO_LIMIT = -1.0;
            static constexpr double DECELERATION_FACTOR = 25.92;
            static constexpr double STOP_MARGIN = 0.1;
            static constexpr double STOP_MARGIN_SHARE = 0.5;
            static constexpr double COAST_SPEED_FAR = 10.0;
            static constexpr double COAST_SPEED_NEAR = 5.0;
            static constexpr double COAST_DISTANCE = 10.0;
            static constexpr double SLOWDOWN_DISTANCE = 100.0;
            static constexpr double SLOWDOWN_CONNECT = 25.0;
            static constexpr double OBSTACLE_COAST_DISTANCE = 50.0;
            static constexpr double OBSTACLE_FASTER_SPEED = 5.0;
            static constexpr double OBSTACLE_NEAR = 250.0;
            static constexpr double OBSTACLE_NEAR_SPEED = 20.0;
            static constexpr double OBSTACLE_NEAR_ACCELERATION = -0.30;
            static constexpr double OBSTACLE_BRAKE_SHARE = 1.15;
            static constexpr double OBSTACLE_SLOW_SPEED = 10.0;
            static constexpr double OBSTACLE_FAR = 100.0;
            static constexpr double OBSTACLE_FAR_MARGIN = 20.0;
            static constexpr double OBSTACLE_CLOSE_MARGIN = 4.0;
            static constexpr double OBSTACLE_CLOSE_SPEED = 8.0;
            static constexpr double OBSTACLE_CONNECT_MARGIN = 2.0;
            static constexpr double OBSTACLE_CONNECT_ACCELERATION = 0.35;
            static constexpr double DRIVER_DISTANCE = 50.0;
            static constexpr double OBSTACLE_SPEED_DISTANCE = 2.0;
            static constexpr double OBSTACLE_BRAKE_ACCELERATION = -0.9;
            static constexpr double OBSTACLE_SPEED_MARGIN = 5.0;
            static constexpr double OBSTACLE_CONNECT_FAR_SPEED = 20.0;
            static constexpr double OBSTACLE_CONNECT_NEAR_SPEED = 4.0;
            static constexpr double DOWNHILL_GRAVITY = 0.025;
            static constexpr double DOWNHILL_REACTION = 30.0;
            static constexpr double CARGO_LATE_A0 = 0.2;
            static constexpr double CARGO_LATE_EXTRA = 0.15;
            static constexpr double OVERSPEED_BRAKING = 0.15;
            static constexpr double OVERSPEED_LIMIT = 5.0;
            static constexpr double COUPLER_SHARE = 0.5;
            static constexpr double COUPLER_SPEED_SHARE = 0.025;
            static constexpr double COUPLER_SPEED_MIN = 0.2;
            static constexpr double HEAVY_CARGO_ACCELERATION = 0.10;
            static constexpr double NOT_READY_BRAKE_SHARE = 0.8;
            static constexpr double NEAR_NEXT_VELOCITY = 40.0;
            static constexpr double DISTANCE_MULTIPLIER_SHARE = 1.2;
            static constexpr double HURRIED_REACTION_TIME = 0.1;

        private:
            /// VelDesired [km/h]
            double velocity_desired = 0.0;
            /// Why the driver wants to stand (velocity_desired 0), for whoever shows it
            DriverState::StopReason stop_reason = DriverState::STOP_REASON_NONE;
            /// AccDesired [m/s2]
            double acceleration_desired = 0.0;
            /// AccPreferred [m/s2]: a calm driver's, lower near a vehicle ahead
            double acceleration_preferred = EASY_ACCELERATION;
            /// VelNext [km/h] and ActualProximityDist [m]: the speed table's, the vehicle ahead
            /// taken in
            double velocity_next = NO_LIMIT;
            double proximity_distance = 0.0;
            /// How soon the driver looks again [s] (ReactionTime)
            double reaction_time = 0.0;
            /// fAccDesiredAv
            double acceleration_average = 0.0;

            void _adjust_for_obstacle(int64_t p_order, double p_speed, const MaszynaDriverRouteCore &p_route);
            void _adjust_for_target_speed(
                    int64_t p_order, double p_speed, const MaszynaDriverRouteCore &p_route,
                    MaszynaDriverBrakingCore &p_braking, const MaszynaDriverTrainsetCore &p_trainset,
                    RailVehicleServer::TrainsetType p_trainset_type);
            /// Nearer to a slow vehicle ahead than it could stop at a safe distance: up to it at a
            /// crawl, coupling up without braking, else stopping short of it
            void _close_up_to_slow_obstacle(
                    int64_t p_order, double p_other_speed, double p_obstacle_distance,
                    const MaszynaDriverRouteCore &p_route);
            /// Both moving and the vehicle ahead within the braking distance: slow down below its speed
            void _slow_down_behind_obstacle(
                    double p_other_speed, double p_obstacle_distance, const MaszynaDriverRouteCore &p_route);
            /// The next speed a stop within the distances kept: brake to stop there, or coast up to a
            /// vehicle ahead shunting
            void _stop_within_proximity(
                    int64_t p_order, double p_speed, double p_distance, const MaszynaDriverRouteCore &p_route,
                    const MaszynaDriverBrakingCore &p_braking);
            /// The next speed further than the distances kept: brake towards it only once the braking
            /// distance, longer for a goods train and a slow target, reaches it
            void _brake_towards_next(
                    int64_t p_order, double p_speed, double p_next, double p_distance,
                    const MaszynaDriverRouteCore &p_route, const MaszynaDriverBrakingCore &p_braking,
                    const MaszynaDriverTrainsetCore &p_trainset, RailVehicleServer::TrainsetType p_trainset_type);
            void _adjust_for_slope_and_couplers(
                    double p_speed, const MaszynaDriverTrainsetCore &p_trainset, const MaszynaDriverRouteCore &p_route,
                    MaszynaDriverBrakingCore &p_braking, RailVehicleServer::TrainsetType p_trainset_type);

        protected:
            static void _bind_methods();

        public:
            MAKE_GS_NR(double, velocity_desired);
            MAKE_GS_NR(DriverState::StopReason, stop_reason);
            MAKE_GS_NR(double, acceleration_desired);
            MAKE_GS_NR(double, acceleration_preferred);
            MAKE_GS_NR(double, velocity_next);
            MAKE_GS_NR(double, proximity_distance);
            MAKE_GS_NR(double, reaction_time);

            /// MaszynaDriverSpeed.pick(): `p_order` the current one; `p_dispatch_step` its train's
            /// dispatch at a stop; `p_velocity` the speed allowed (VelSignal), `p_timetable_velocity`
            /// the timetable's limit (TTVmax), `p_speed` the vehicle's along the way it drives
            /// (DirectionalVel()) [km/h]; `p_route` what it read of the tracks and the vehicles ahead;
            /// `p_reaction` the driver's own reaction time [s]
            void
            pick(int64_t p_order, bool p_active, bool p_stop_here, StationServer::DispatchStep p_dispatch_step,
                 double p_velocity, double p_shunt_velocity, double p_timetable_velocity, double p_speed,
                 const Ref<MaszynaDriverTrainsetCore> &p_trainset, const Ref<MaszynaDriverRouteCore> &p_route,
                 double p_reaction, const Ref<MaszynaDriverBrakingCore> &p_braking,
                 RailVehicleServer::TrainsetType p_trainset_type);
            /// min_speed() (utilities.h:284): the lower of two speeds, where NO_LIMIT is none
            static double min_speed(double p_left, double p_right);
    };
} // namespace godot
