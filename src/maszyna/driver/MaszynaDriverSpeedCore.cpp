#include "MaszynaDriverBrakingCore.hpp"
#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverRouteCore.hpp"
#include "MaszynaDriverSpeedCore.hpp"
#include "MaszynaDriverTrainsetCore.hpp"
#include "vehicles/rail/RailVehicleNeighbour.hpp"
#include <godot_cpp/core/math.hpp>

namespace godot {
    void MaszynaDriverSpeedCore::_bind_methods() {
        BIND_PROPERTY(MaszynaDriverSpeedCore, Variant::FLOAT, velocity_desired);
        BIND_PROPERTY(MaszynaDriverSpeedCore, Variant::INT, stop_reason);
        BIND_PROPERTY(MaszynaDriverSpeedCore, Variant::FLOAT, acceleration_desired);
        BIND_PROPERTY(MaszynaDriverSpeedCore, Variant::FLOAT, acceleration_preferred);
        BIND_PROPERTY(MaszynaDriverSpeedCore, Variant::FLOAT, velocity_next);
        BIND_PROPERTY(MaszynaDriverSpeedCore, Variant::FLOAT, proximity_distance);
        BIND_PROPERTY(MaszynaDriverSpeedCore, Variant::FLOAT, reaction_time);
        ClassDB::bind_method(
                D_METHOD(
                        "pick", "order", "active", "stop_here", "dispatch_step", "velocity", "shunt_velocity",
                        "timetable_velocity", "speed", "trainset", "route", "reaction", "braking", "trainset_type"),
                &MaszynaDriverSpeedCore::pick);
    }

    double MaszynaDriverSpeedCore::min_speed(const double p_left, const double p_right) {
        return driver_common::min_speed(p_left, p_right);
    }

    void MaszynaDriverSpeedCore::pick(
            const int64_t p_order, const bool p_active, const bool p_stop_here,
            const StationServer::DispatchStep p_dispatch_step, double p_velocity, const double p_shunt_velocity,
            const double p_timetable_velocity, const double p_speed, const Ref<MaszynaDriverTrainsetCore> &p_trainset,
            const Ref<MaszynaDriverRouteCore> &p_route, const double p_reaction,
            const Ref<MaszynaDriverBrakingCore> &p_braking, const RailVehicleServer::TrainsetType p_trainset_type) {
        ERR_FAIL_COND(p_trainset.is_null());
        ERR_FAIL_COND(p_route.is_null());
        ERR_FAIL_COND(p_braking.is_null());
        const MaszynaDriverTrainsetCore &trainset = *p_trainset.ptr();
        const MaszynaDriverRouteCore &route = *p_route.ptr();
        MaszynaDriverBrakingCore &braking = *p_braking.ptr();
        reaction_time = p_reaction;
        velocity_desired = trainset.get_velocity_max();
        stop_reason = DriverState::STOP_REASON_NONE;
        acceleration_preferred = EASY_ACCELERATION;
        acceleration_desired = acceleration_preferred;
        velocity_next = route.get_velocity_next();
        proximity_distance = route.get_proximity_distance();
        if ((p_order & ORDER_OBEY_TRAIN) != 0 && p_timetable_velocity > 0.0) {
            velocity_desired = min_speed(velocity_desired, p_timetable_velocity);
        }
        // shunting is calm
        if ((p_order & (ORDER_OBEY_TRAIN | ORDER_BANK)) == 0) {
            velocity_desired = min_speed(velocity_desired, p_shunt_velocity);
        }
        if (!p_active) {
            velocity_desired = 0.0;
            stop_reason = DriverState::STOP_REASON_NOT_READY;
            velocity_next = 0.0;
            acceleration_desired = MIN(acceleration_desired, NO_ACCELERATION);
            return;
        }
        // told to put the vehicle away or to turn: stop first
        if ((p_order & (ORDER_RELEASE_ENGINE | ORDER_CHANGE_DIRECTION)) != 0) {
            p_velocity = 0.0;
        }
        // the speed table's limit - the tracks the trainset is on, a stop close ahead (TableUpdate() fVelDes)
        velocity_desired = min_speed(velocity_desired, route.get_velocity_limit());
        if (route.get_obstacle().is_valid()) {
            _adjust_for_obstacle(p_order, p_speed, route);
        }
        // adjust_desired_speed_for_limits() (Driver.cpp:7516-7576)
        if (p_velocity >= 0.0) {
            velocity_desired = min_speed(velocity_desired, p_velocity);
        }
        constexpr int64_t DRIVING = ORDER_SHUNT | ORDER_LOOSE_SHUNT | ORDER_OBEY_TRAIN | ORDER_BANK;
        // while its train is dispatched it does not drive (Driver.cpp:7454-7457)
        if (p_dispatch_step != StationServer::DISPATCH_STEP_NONE) {
            velocity_desired = 0.0;
            stop_reason = DriverState::STOP_REASON_DISPATCH;
        } else if (
                ((p_order & DRIVING) != 0 && p_stop_here && Math::abs(p_speed) < NO_MOVEMENT_SPEED &&
                 route.get_signal_velocity_next() == 0.0) ||
                p_order == ORDER_WAIT_FOR_ORDERS) {
            velocity_desired = 0.0;
            stop_reason = p_order == ORDER_WAIT_FOR_ORDERS ? DriverState::STOP_REASON_WAITING_FOR_ORDERS
                                                           : DriverState::STOP_REASON_SIGNAL;
        }
        _adjust_for_target_speed(p_order, p_speed, route, braking, trainset, p_trainset_type);
        // adjust_desired_speed_for_current_speed() (Driver.cpp:7722-7760)
        if (p_speed > velocity_desired) {
            if (velocity_desired == 0.0) {
                acceleration_desired = MIN(acceleration_desired, STOP_ACCELERATION);
            } else if (p_speed > velocity_desired + route.get_velocity_plus()) {
                acceleration_desired =
                        MIN(acceleration_desired, NO_ACCELERATION + braking.get_acceleration_threshold());
            } else {
                acceleration_desired = MIN(acceleration_desired, MAX(0.0, acceleration_preferred));
            }
        }
        _adjust_for_slope_and_couplers(p_speed, trainset, route, braking, p_trainset_type);
        // pick_optimal_speed() (Driver.cpp:7383-7398)
        if (acceleration_desired > NO_ACCELERATION) {
            acceleration_average = (SMOOTHING_NEW * acceleration_desired) + (SMOOTHING_KEPT * acceleration_average);
            acceleration_desired = acceleration_average;
        }
        if (velocity_desired == 0.0) {
            acceleration_desired = MIN(acceleration_desired, NO_ACCELERATION);
        }
        acceleration_desired =
                CLAMP(MIN(acceleration_desired, acceleration_preferred), -MAX_ACCELERATION, MAX_ACCELERATION);
        if (velocity_desired == 0.0 && stop_reason == DriverState::STOP_REASON_NONE) {
            stop_reason = DriverState::STOP_REASON_AHEAD;
        }
    }

    void MaszynaDriverSpeedCore::_adjust_for_obstacle(
            const int64_t p_order, const double p_speed, const MaszynaDriverRouteCore &p_route) {
        const double other_speed = p_route.get_obstacle_speed();
        const double obstacle_distance = p_route.get_obstacle()->get_distance();
        if (other_speed - p_speed >= OBSTACLE_FASTER_SPEED) {
            return;
        }
        proximity_distance = MIN(proximity_distance, obstacle_distance);
        if (obstacle_distance <= OBSTACLE_NEAR) {
            // whatever it does, close up match its speed, or slow down behind one standing
            velocity_desired = min_speed(velocity_desired, MAX(other_speed, OBSTACLE_NEAR_SPEED));
            if (p_speed > velocity_desired + p_route.get_velocity_plus()) {
                acceleration_preferred = MIN(OBSTACLE_NEAR_ACCELERATION, acceleration_preferred);
            }
        }
        if (obstacle_distance - p_route.get_max_proximity() - (p_route.get_brake_distance() * OBSTACLE_BRAKE_SHARE) >=
            0.0) {
            if ((p_order & ORDER_CONNECT) != 0) {
                velocity_desired = min_speed(
                        velocity_desired,
                        obstacle_distance > OBSTACLE_FAR ? OBSTACLE_CONNECT_FAR_SPEED : OBSTACLE_CONNECT_NEAR_SPEED);
            }
            return;
        }
        // nearer than it could stop at a safe distance
        if (other_speed < OBSTACLE_SLOW_SPEED) {
            _close_up_to_slow_obstacle(p_order, other_speed, obstacle_distance, p_route);
        } else if (obstacle_distance < (2.0 * p_route.get_max_proximity()) + (OBSTACLE_SPEED_DISTANCE * p_speed)) {
            _slow_down_behind_obstacle(other_speed, obstacle_distance, p_route);
        }
        reaction_time = p_speed > NO_MOVEMENT_SPEED ? HURRIED_REACTION_TIME : PREPARE_TIME;
    }

    void MaszynaDriverSpeedCore::_close_up_to_slow_obstacle(
            const int64_t p_order, const double p_other_speed, const double p_obstacle_distance,
            const MaszynaDriverRouteCore &p_route) {
        constexpr int64_t COUPLING = ORDER_CONNECT | ORDER_LOOSE_SHUNT;
        const double approach_speed = p_obstacle_distance > OBSTACLE_FAR
                                              ? p_other_speed + OBSTACLE_FAR_MARGIN
                                              : MIN(OBSTACLE_CLOSE_SPEED, p_other_speed + OBSTACLE_CLOSE_MARGIN);
        velocity_desired = Math::floor(min_speed(velocity_desired, approach_speed));
        if ((p_order & COUPLING) != 0) {
            // coupling up: drive on to it, without braking
            acceleration_preferred = MIN(OBSTACLE_CONNECT_ACCELERATION, acceleration_preferred);
            velocity_next = Math::floor(MIN(OBSTACLE_CLOSE_SPEED, p_other_speed + OBSTACLE_CONNECT_MARGIN));
            return;
        }
        velocity_next = 0.0;
        if (p_obstacle_distance <= p_route.get_min_proximity()) {
            velocity_desired = 0.0;
        }
        // a train stops at a safe distance
        if ((p_order & ORDER_OBEY_TRAIN) != 0) {
            proximity_distance -= DRIVER_DISTANCE;
        }
    }

    void MaszynaDriverSpeedCore::_slow_down_behind_obstacle(
            const double p_other_speed, const double p_obstacle_distance, const MaszynaDriverRouteCore &p_route) {
        // both moving, and it is within the braking distance: slow down below its speed
        acceleration_preferred = MIN(OBSTACLE_BRAKE_ACCELERATION, acceleration_preferred);
        velocity_next = min_speed(Math::round(p_other_speed) - OBSTACLE_SPEED_MARGIN, velocity_desired);
        if (p_obstacle_distance <= 2.0 * p_route.get_max_proximity()) {
            velocity_desired = velocity_next;
        }
    }

    void MaszynaDriverSpeedCore::_adjust_for_target_speed(
            const int64_t p_order, const double p_speed, const MaszynaDriverRouteCore &p_route,
            MaszynaDriverBrakingCore &p_braking, const MaszynaDriverTrainsetCore &p_trainset,
            const RailVehicleServer::TrainsetType p_trainset_type) {
        acceleration_desired = velocity_desired != 0.0 ? acceleration_preferred : STANDING_ACCELERATION;
        const double next = velocity_next;
        const double distance = proximity_distance;
        if (next < 0.0 || distance > p_route.get_reach() || p_speed < next) {
            return;
        }
        if (p_speed <= NO_MOVEMENT_SPEED) {
            // standing: go if it may, or creep up to the stop while far from it and nothing is in the way
            if (next > 0.0) {
                acceleration_desired = acceleration_preferred;
            } else if (distance <= p_route.get_max_proximity() || acceleration_preferred <= 0.0) {
                velocity_desired = 0.0;
            }
            return;
        }
        if (!(distance > p_route.get_min_proximity())) {
            // closer than it keeps: stop, or go on over a small excess
            if (next == 0.0) {
                velocity_desired = next;
            } else if (p_speed <= next + p_route.get_velocity_plus()) {
                acceleration_desired = MAX(0.0, acceleration_preferred);
            }
            reaction_time = HURRIED_REACTION_TIME;
            return;
        }
        if (distance < p_route.get_max_proximity()) {
            if (next == 0.0) {
                _stop_within_proximity(p_order, p_speed, distance, p_route, p_braking);
            }
        } else {
            _brake_towards_next(p_order, p_speed, next, distance, p_route, p_braking, p_trainset, p_trainset_type);
        }
        acceleration_desired = MIN(acceleration_desired, acceleration_preferred);
    }

    void MaszynaDriverSpeedCore::_stop_within_proximity(
            const int64_t p_order, const double p_speed, const double p_distance, const MaszynaDriverRouteCore &p_route,
            const MaszynaDriverBrakingCore &p_braking) {
        constexpr int64_t SHUNTING = ORDER_SHUNT | ORDER_CONNECT;
        if ((p_order & SHUNTING) != 0 && p_route.get_obstacle().is_valid() &&
            p_route.get_obstacle()->get_distance() < OBSTACLE_COAST_DISTANCE) {
            // coast up to a vehicle ahead, to close up on a siding
            velocity_desired = min_speed(COAST_SPEED_NEAR, velocity_desired);
            return;
        }
        // brake to stop there
        const double next = velocity_next;
        velocity_desired = next;
        const double stopping_distance = p_distance + STOP_MARGIN - (STOP_MARGIN_SHARE * p_route.get_min_proximity());
        const double deceleration = ((next * next) - (p_speed * p_speed)) / (DECELERATION_FACTOR * stopping_distance);
        acceleration_desired = MIN(deceleration, p_braking.get_acceleration_threshold());
    }

    void MaszynaDriverSpeedCore::_brake_towards_next(
            const int64_t p_order, const double p_speed, const double p_next, const double p_distance,
            const MaszynaDriverRouteCore &p_route, const MaszynaDriverBrakingCore &p_braking,
            const MaszynaDriverTrainsetCore &p_trainset, const RailVehicleServer::TrainsetType p_trainset_type) {
        acceleration_desired = acceleration_preferred;
        const double coasting_speed = p_distance > COAST_DISTANCE ? COAST_SPEED_FAR : COAST_SPEED_NEAR;
        if (!(p_speed > min_speed(coasting_speed, velocity_desired))) {
            return;
        }
        // don't slow down while there is room to stop at a safe distance - a goods train and a slow
        // target need longer (braking_distance_multiplier(), Driver.cpp:7644-7654)
        const double multiplier = p_braking.multiplier_of(p_next, p_speed, p_trainset, p_trainset_type);
        const double braking_distance = p_route.get_brake_distance() * multiplier;
        const double slowdown =
                MAX((p_order & ORDER_CONNECT) != 0 ? SLOWDOWN_CONNECT : SLOWDOWN_DISTANCE, braking_distance);
        if (!(braking_distance + MAX(slowdown, p_route.get_max_proximity()) >=
              p_distance - p_route.get_max_proximity())) {
            return;
        }
        const double braking_point = p_next * multiplier;
        const double braking_room = MAX(p_distance - braking_point, MIN(p_distance, braking_point));
        const double deceleration =
                ((p_next * p_next) - (p_speed * p_speed)) / ((DECELERATION_FACTOR * braking_room) + STOP_MARGIN);
        acceleration_desired = MIN(acceleration_desired, deceleration);
    }

    void MaszynaDriverSpeedCore::_adjust_for_slope_and_couplers(
            const double p_speed, const MaszynaDriverTrainsetCore &p_trainset, const MaszynaDriverRouteCore &p_route,
            MaszynaDriverBrakingCore &p_braking, const RailVehicleServer::TrainsetType p_trainset_type) {
        const double gravity = p_trainset.get_gravity_acceleration();
        if (gravity > DOWNHILL_GRAVITY) {
            // the speed the train gains before the brakes work
            const double estimate =
                    p_speed + ((1.0 - p_braking.get_table_a0()) * DOWNHILL_REACTION * p_trainset.get_acceleration());
            if (estimate > velocity_desired) {
                if (velocity_desired == 0.0) {
                    acceleration_desired = MIN(acceleration_desired, STOP_ACCELERATION);
                } else {
                    acceleration_desired =
                            MIN(acceleration_desired, NO_ACCELERATION + p_braking.get_acceleration_threshold());
                    // a goods train braking late crosses its threshold
                    if (p_trainset_type == RailVehicleServer::TRAINSET_TYPE_CARGO &&
                        p_braking.get_table_a0() > CARGO_LATE_A0) {
                        acceleration_desired -= CLAMP(p_braking.get_table_a0() - CARGO_LATE_A0, 0.0, CARGO_LATE_EXTRA);
                    }
                }
            } else if (p_route.get_velocity_minus() > 0.0) {
                // ease off closing in on the speed wanted
                acceleration_desired =
                        MIN(acceleration_desired,
                            Math::lerp(
                                    NO_ACCELERATION, acceleration_preferred,
                                    CLAMP(velocity_desired - estimate, 0.0, p_route.get_velocity_minus()) /
                                            p_route.get_velocity_minus()));
            }
            if (p_speed > NO_MOVEMENT_SPEED) {
                acceleration_desired -= gravity;
                // over the speed allowed something went wrong: brake harder
                acceleration_desired -= OVERSPEED_BRAKING * CLAMP(p_speed - velocity_desired, 0.0, OVERSPEED_LIMIT);
            }
        }
        // to spare the couplers sudden jolts (Driver.cpp:7784-7789)
        if (p_trainset.get_mass() > 0.0) {
            double acceleration_max = COUPLER_SHARE * p_trainset.get_coupler_strength() / p_trainset.get_mass();
            if (p_trainset.get_vehicles().size() - p_trainset.get_controlled_engines() > 0) {
                acceleration_max *= CLAMP(p_speed * COUPLER_SPEED_SHARE, COUPLER_SPEED_MIN, 1.0);
            }
            acceleration_desired = MIN(
                    acceleration_desired, CLAMP(acceleration_max, HEAVY_CARGO_ACCELERATION, acceleration_preferred));
        }
        // not above the speed wanted: power it would brake off at once is not asked for (Driver.cpp:7826-7838)
        if (p_speed < velocity_desired) {
            const double limit = !p_trainset.get_ready() || velocity_next > p_speed - NEAR_NEXT_VELOCITY
                                         ? p_braking.get_table_a0() * NOT_READY_BRAKE_SHARE
                                         : -p_braking.get_acceleration_threshold();
            if (-acceleration_desired * p_braking.factor_of(*this, p_route, p_trainset, p_speed) <
                limit / (DISTANCE_MULTIPLIER_SHARE *
                         p_braking.multiplier_of(velocity_next, p_speed, p_trainset, p_trainset_type))) {
                acceleration_desired = MAX(NO_ACCELERATION, acceleration_desired);
            }
        }
    }
} // namespace godot
