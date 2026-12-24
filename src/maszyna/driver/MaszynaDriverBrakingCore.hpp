#pragma once

#include "macros.hpp"
#include "maszyna/vehicles/MaszynaMoverRailVehicleBrake.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {
    class MaszynaDriverRouteCore;
    class MaszynaDriverSituation;
    class MaszynaDriverSpeedCore;
    class MaszynaDriverTrainsetCore;

    /// The original driver's brakes (TController::control_braking_force(), IncBrake(), DecBrake(),
    /// Driver.cpp:3014-3366, 8065-8190) - MaszynaDriverBraking (ai_driver/maszyna_driver_braking.gd),
    /// which keeps the constants the rest of the AI and its tests read, ported to C++ from GDScript as
    /// it was: a decision about the brakes on every one of the AI's updates.
    ///
    /// Operated through the cab as a player does (CabinSystem.act()). One per driver: it keeps the
    /// driver's own position of the train brake handle (BrakeCtrlPosition, the gbh_* scale,
    /// Driver.h:196-200) and the delay before the next adjustment (fBrakeTime); the position reaches
    /// the vehicle's handle the way its type takes it (SetTimeControllers(), Driver.cpp:4047-4097).
    /// The braking table (fBrake_a0/a1) is worked out of the trainset's own brakes as the original does
    /// (CheckVehicles(), Driver.cpp:2154-2340).
    class MaszynaDriverBrakingCore : public RefCounted {
            GDCLASS(MaszynaDriverBrakingCore, RefCounted)

        public:
            /// MaszynaAIDriver.Order, the bits the braking reads
            static constexpr int64_t ORDER_CHANGE_DIRECTION = 4;
            static constexpr int64_t ORDER_CONNECT = 8;
            static constexpr int64_t ORDER_DISCONNECT = 16;
            static constexpr int64_t ORDER_SHUNT = 32;
            static constexpr int64_t ORDER_LOOSE_SHUNT = 64;
            static constexpr int64_t ORDER_OBEY_TRAIN = 128;
            static constexpr int64_t ORDER_BANK = 256;

            /// MaszynaDriverBraking's constants, see there
            static constexpr double POSITION_LAP = -2.0;
            static constexpr double POSITION_CHARGING = -1.0;
            static constexpr double POSITION_RUNNING = 0.0;
            static constexpr double POSITION_MIN = -2.0;
            static constexpr double POSITION_MAX = 6.0;
            static constexpr double POSITION_UNCOUPLING = 3.0;
            static constexpr double BRAKING_INITIAL_LEVEL = 1.0;
            static constexpr double CARGO_INITIAL_LEVEL = 1.25;
            static constexpr double BRAKING_LEVEL_INCREASE = 0.25;
            static constexpr int TABLE_SIZE = 20;
            static constexpr double TABLE_SPEED_SHARE = 0.5;
            static constexpr double TABLE_LOW_PRESSURE = 0.25;
            static constexpr double TABLE_FULL_PRESSURE = 1.0;
            static constexpr double TABLE_ROLLING = 0.001;
            static constexpr double TABLE_FULL_STEPS = 12.0;
            static constexpr double SHUNT_THRESHOLD = -0.2;
            static constexpr double EMU_SHUNT_THRESHOLD = -0.55;
            static constexpr double DMU_SHUNT_THRESHOLD = -0.45;
            static constexpr double INDUCTION_EMU_EARLIER = 0.10;
            static constexpr double PASSENGER_THRESHOLD_STEPS = 4.0;
            static constexpr double GOODS_THRESHOLD_STEPS = 1.0;
            static constexpr double EMU_THRESHOLD_STEPS = 4.0;
            static constexpr double EP_THRESHOLD_STEPS = 8.0;
            static constexpr double DMU_THRESHOLD_STEPS = 8.0;
            static constexpr double EMU_THRESHOLD_MAX = -0.75;
            static constexpr double INDUCTION_EMU_THRESHOLD_MAX = -0.60;
            static constexpr double MULTIPLE_UNIT_SPEED_SHARE = 0.015;
            static constexpr double MULTIPLE_UNIT_SPEED_MIN = 0.5;
            static constexpr double BRAKE_REACTION = 1.0;
            static constexpr double MULTIPLE_UNIT_REACTION = 0.25;
            static constexpr double PASSENGER_REACTION_PER_METRE = 0.004;
            static constexpr double GOODS_REACTION_PER_METRE = 0.005;
            static constexpr double HEAVY_CARGO_A0 = 0.4;
            static constexpr double HEAVY_CARGO_MASS = 50000.0;
            static constexpr double FACTOR_RELEASED_POSITION = 0.5;
            static constexpr double FACTOR_RELEASED_REACTION = 1.5;
            static constexpr double FAST_TARGET = 65.0;
            static constexpr double STOP_TARGET = 5.0;
            static constexpr double DOWNHILL_GRAVITY = 0.025;
            static constexpr double MULTIPLIER_A0 = 0.2;
            static constexpr double STOP_MULTIPLIER = 2.0;
            static constexpr double MOST_MULTIPLIER = 3.0;
            static constexpr double MULTIPLIER_SPAN = 60.0;
            static constexpr double DMU_MULTIPLIER_PER_VEHICLE = 0.5;
            static constexpr double DMU_MULTIPLIER_MIN = 2.0;
            static constexpr double DMU_MULTIPLIER_MAX = 4.0;
            static constexpr double DMU_EASING_SPEED = 40.0;
            static constexpr double RUNNING_RETURN_POSITION = 0.74;
            static constexpr double RELEASE_STEP = -0.25;
            static constexpr double EMERGENCY_ACCELERATION = -1.5;
            static constexpr double DEEPEST_DOUBLE_STEP = 5.0;
            static constexpr const char *LOCAL_BRAKE = "localbrake";
            static constexpr double LOCAL_BRAKE_POSITIONS = 10.0;
            static constexpr double LOCAL_BRAKE_RELEASED = 0.0;
            static constexpr double LOCAL_BRAKE_APPLIED = 1.0;
            static constexpr int LOCAL_RELEASE_STEPS = 2;
            static constexpr const char *TRAIN_BRAKE = "brakectrl";
            static constexpr double HANDLE_TOLERANCE = 0.2;
            static constexpr double BRAKING_MARGIN = 0.1;
            static constexpr double SUDDEN_BRAKING_MARGIN = 0.5;
            static constexpr double RELEASING_MARGIN = 0.05;
            static constexpr double RELEASING_TABLE_FACTOR = 0.51;
            static constexpr double RELEASING_EXCESS = 0.05;
            static constexpr double ROLLING_BACK_GRAVITY = -0.05;
            static constexpr double ROLLING_BACK_SPEED = -0.1;
            static constexpr double FLAT_GRAVITY = 0.01;
            static constexpr double BRAKE_DELAY_BASE = 3.0;
            static constexpr double BRAKE_DELAY_SHARE = 0.5;
            static constexpr double RELEASE_DELAY_SHARE = 3.0;
            static constexpr int DELAY_SETTING_G = 1;
            static constexpr int DELAY_RELEASE_P = 0;
            static constexpr int DELAY_APPLY_P = 1;
            static constexpr int DELAY_RELEASE_G = 2;
            static constexpr int DELAY_APPLY_G = 3;
            static constexpr double EMPTY_PIPE_PRESSURE = 3.0;
            static constexpr double RELEASED_BRAKE_PRESSURE = 0.4;
            static constexpr double CHARGED_CONTROL_RESERVOIR = 4.9;
            static constexpr double PRESSING_BRAKE_PRESSURE = 0.1;
            static constexpr double OVERCHARGED_PIPE_PRESSURE = 5.2;
            static constexpr double PIPE_LOCK_PRESSURE = 2.75;
            static constexpr double K8P_FULL_POSITION = 10.0;
            static constexpr double K8P_FULL_FROM = 4.5;
            static constexpr double K8P_STRONG_POSITION = 9.0;
            static constexpr double K8P_STRONG_FROM = 3.70;
            static constexpr double K8P_SCALE = 0.4;
            static constexpr double K8P_OFFSET = 0.1;
            static constexpr double K8P_STEP = 0.15;
            static constexpr double POWERED = 1.0;
            static constexpr double FULL_CONTROL_RESERVOIR = 5.0;
            static constexpr double POSITION_CORRECTION_SCALE = 2.5;
            static constexpr double FV4A_CONTROL_PRESSURE_SHARE = 0.2;
            static constexpr double TABLE_STEPS = 4.0;
            static constexpr double EMU_DOWNHILL_THRESHOLD = -0.2;
            static constexpr double EMU_BRAKING_MARGIN = 0.05;
            static constexpr double EMU_MARGIN_SHARE = 1.1;
            static constexpr double DMU_POSITION_STEP = 0.25;
            static constexpr double DMU_STOP_DISTANCE = 200.0;
            static constexpr double DMU_EARLY_SHARE = 0.8;
            static constexpr double DMU_HALF_STEP = 0.5;
            static constexpr double EP_SWITCHED = 0.1;
            static constexpr double NO_MED_DECELERATION = 9.81;
            static constexpr double DEFAULT_LOCAL_BRAKE_FACTOR = 1.05;
            static constexpr double EIM_MAX_DECELERATION = 0.8;
            static constexpr double EIM_BRAKE_LIMIT_FACTOR = 2.2;
            static constexpr double EMERGENCY_LOCAL_BRAKE = 0.9;
            static constexpr int RAMP_BRAKE_OFF_POSITION = 2;
            static constexpr int RAMP_DELAYED_BRAKE_OFF_POSITION = 3;
            static constexpr double INTEGRATED_BRAKE_FULL = 0.95;
            static constexpr double TIME_HANDLE_TOLERANCE = 0.05;
            static constexpr int64_t UNIVERSAL_HIGH_PRESSURE = 0x04;
            static constexpr int64_t UNIVERSAL_OVERLOAD = 0x08;
            static constexpr double CHARGING_TOLERANCE = 0.5;
            static constexpr int64_t UNIVERSAL_UNLOCK_PIPE = 0x02;
            static constexpr double PIPE_UNLOCK_ACCELERATION = -0.03;
            static constexpr double BRAKING_FROM = 0.1;
            /// MaszynaDriverSpeed.NO_ACCELERATION, MaszynaDriverTrainset's speeds [km/h]
            static constexpr double NO_ACCELERATION = -0.05;
            static constexpr double NO_MOVEMENT_SPEED = 0.05;
            static constexpr double MOVEMENT_SPEED = 1.0;
            /// MaszynaDriverHints.PIPE_UNLOCK_NONE
            static constexpr double PIPE_UNLOCK_NONE = -3.0;
            /// MaszynaAutoRewident's limits of a train's length [m] and mass [kg], the vehicles next to
            /// the locomotive kept on G, and the power a locomotive has over a wagon (Driver.cpp:2156-2230)
            static constexpr double SHORT_TRAIN_LENGTH = 300.0;
            static constexpr double SHORT_TRAIN_MASS = 600000.0;
            static constexpr double MEDIUM_TRAIN_LENGTH = 500.0;
            static constexpr double MEDIUM_TRAIN_MASS = 1300000.0;
            static constexpr int64_t VEHICLES_ON_G_NEXT_TO_LOCOMOTIVE = 5;
            static constexpr double LOCOMOTIVE_POWER = 1.0;

        private:
            /// The cab's controls and the vehicle's commands the braking takes
            struct Names {
                    StringName local_brake = LOCAL_BRAKE;
                    StringName train_brake = TRAIN_BRAKE;
                    StringName set = "set";
                    StringName ep_brake = "ep_brake";
                    StringName brake_releaser = "brake_releaser";
                    StringName brake_operation_mode_increase = "brake_operation_mode_increase";
                    StringName universal_brake_button = "universal_brake_button";
                    StringName manual_brake_increase = "manual_brake_increase";
                    StringName manual_brake_decrease = "manual_brake_decrease";
            };
            /// The original's setting of a train's brakes (ustaw, Driver.cpp:2166-2186): a passenger
            /// train on R or P, a goods train on P, GP or G
            enum BrakeSetting {
                BRAKE_SETTING_PASSENGER_R,
                BRAKE_SETTING_PASSENGER_P,
                BRAKE_SETTING_GOODS_P,
                BRAKE_SETTING_GOODS_GP,
                BRAKE_SETTING_GOODS_G,
            };

            /// BrakeCtrlPosition
            double position = POSITION_RUNNING;
            /// UniversalBrakeButtons' ub_UnlockPipe: the main pipe's lock held open
            bool unlocking_pipe = false;
            /// The releaser hinted for the old main pipe lock, standing (control_releaser())
            bool releasing_locked_pipe = false;
            /// fBrakeTime [s]
            double delay = 0.0;
            /// fAccThreshold [m/s2]: braking starts past it
            double acceleration_threshold = SHUNT_THRESHOLD;
            /// IsHeavyCargoTrain: a goods train braking poorly and heavy behind its engines
            bool heavy_cargo = false;
            /// fBrake_a0[0], fBrake_a1[0] - the braking table at the current speed
            double table_a0 = 0.0;
            double table_a1 = 0.0;
            /// fBrake_a0[1..], fBrake_a1[1..]
            double a0[TABLE_SIZE + 1] = {};
            double a1[TABLE_SIZE + 1] = {};
            /// fNominalAccThreshold, fBrakeReaction
            double nominal_threshold = SHUNT_THRESHOLD;
            double reaction = BRAKE_REACTION;
            /// The trainset and the kind of order the table was worked out for; a DMU (its gearbox)
            bool checked = false;
            TypedArray<RID> checked_vehicles;
            bool checked_train = false;
            bool checked_shunt = false;
            bool dmu = false;

            static const Names &_names();
            /// CheckVehicles() (Driver.cpp:2154-2340) on a trainset or a kind of order the braking was
            /// not worked out for: the brake settings, the threshold of shunting, and of a train its
            /// table, its threshold and the reaction of its brakes
            void _work_out_brakes(
                    const RID &p_vehicle, const MaszynaDriverTrainsetCore &p_trainset, bool p_emu, bool p_induction,
                    double p_velocity_max, bool p_train, bool p_shunt, bool p_in_control);
            /// fAccThreshold of shunting (Driver.cpp:2266-2276): an EMU's earlier, one with induction
            /// motors earlier still, a DMU's between
            double _shunt_threshold(bool p_emu, bool p_induction) const;
            /// IsHeavyCargoTrain (Driver.cpp:2304): a goods train braking poorly and heavy behind its
            /// engines
            bool _is_heavy_cargo(const RID &p_vehicle, const MaszynaDriverTrainsetCore &p_trainset) const;
            /// The deceleration [m/s2] the table's top speed gives at `p_steps` full positions
            double _threshold_at_steps(double p_steps) const;
            /// fNominalAccThreshold and fBrakeReaction of a train out of its table (Driver.cpp:2315-2338)
            void _set_train_threshold(
                    const RID &p_vehicle, const MaszynaDriverTrainsetCore &p_trainset, bool p_emu, bool p_induction,
                    bool p_passenger);
            /// The table at `p_speed` [km/h] (UpdateSituation(), Driver.cpp:6023-6031), an EMU's or DMU's
            /// threshold moving with its speed
            void _read_table_at(double p_speed, double p_velocity_max, bool p_multiple_unit);
            /// braking_distance_multiplier()'s targets under STOP_TARGET (Driver.cpp:1740-1760), without
            /// the weather
            double _stop_multiplier(
                    double p_vehicle_speed, double p_target, const MaszynaDriverTrainsetCore &p_trainset,
                    RailVehicleServer::TrainsetType p_trainset_type) const;
            /// control_braking_force() of an EMU (Driver.cpp:8078-8110): the EP brake answers at once
            void _control_emu(
                    MaszynaDriverSituation &p_situation, double p_acceleration, double p_gravity, bool p_disconnecting);
            /// LapBrake() (Driver.cpp:3344-3353): an EP brake applied by time held where it is
            static void _lap(const RID &p_vehicle, const RID &p_cabin);
            /// control_braking_force() of a train (Driver.cpp:8112-8155): braking past the gravity,
            /// with the delay of its brakes, released once it brakes more than wanted
            void _control_train(
                    MaszynaDriverSituation &p_situation, double p_acceleration, double p_gravity, bool p_disconnecting);
            /// fBrakeTime after braking more, and after releasing (Driver.cpp:8121-8130, 8144-8149)
            static double _apply_delay(const RID &p_vehicle);
            static double _release_delay(const RID &p_vehicle);
            /// At a stop: the locomotive held by its own brake on the flat, the train released
            /// (Driver.cpp:8166-8180)
            void _hold_at_stop(MaszynaDriverSituation &p_situation, double p_acceleration, double p_gravity);
            /// IncBrake() of the pneumatic brake (Driver.cpp:3036-3158); true when a control moved
            bool _increase_pneumatic(
                    MaszynaDriverSituation &p_situation, const MaszynaMoverRailVehicleBrake &p_brake,
                    double p_acceleration, double p_brake_factor);
            /// A trainset of engines alone braked with their own brake (Driver.cpp:3088-3099)
            bool _increase_standalone(MaszynaDriverSituation &p_situation, double p_acceleration);
            /// The positions more the wagons whose control reservoir is overcharged need
            /// (Driver.cpp:3107-3124)
            static double _overcharge_correction(
                    const MaszynaDriverTrainsetCore &p_trainset, const MaszynaMoverRailVehicleBrake &p_brake);
            /// A level of braking more, `p_excess` [m/s2] short of the deceleration wanted
            /// (Driver.cpp:3126-3152)
            bool _add_braking_level(MaszynaDriverSituation &p_situation, double p_excess);
            /// BrakingInitialLevel, and SA134's stronger braking to a stop (Driver.cpp:3131-3144)
            bool _add_initial_level(MaszynaDriverSituation &p_situation);
            void _build_table(const MaszynaDriverTrainsetCore &p_trainset, double p_velocity_max);
            void _release(MaszynaDriverSituation &p_situation);
            bool _increase(MaszynaDriverSituation &p_situation, double p_brake_factor = 1.0);
            bool _decrease(MaszynaDriverSituation &p_situation, double p_brake_factor);
            double _ep_share(const MaszynaDriverSituation &p_situation) const;
            bool _increase_eim(MaszynaDriverSituation &p_situation);
            bool _decrease_eim(MaszynaDriverSituation &p_situation);
            void _apply_handle(const RID &p_vehicle, const RID &p_cabin, const MaszynaMoverRailVehicleBrake &p_brake);
            void _hold_universal_controller(const MaszynaDriverSituation &p_situation);
            bool _add_position(double p_change);
            bool _is_standalone(const MaszynaDriverSituation &p_situation) const;
            static bool _step_local_brake(const RID &p_vehicle, const RID &p_cabin, int64_t p_steps);
            static bool _set_local_brake(const RID &p_vehicle, const RID &p_cabin, double p_value);
            static bool _step_manual_brake(const RID &p_vehicle, int64_t p_steps);
            static bool _set_handle(const RID &p_vehicle, const RID &p_cabin, double p_handle_position);
            static double _brake_delay(const RID &p_vehicle, int p_past_g, int p_at_g);
            static bool _waits_for_pipe(MaszynaDriverSituation &p_situation);
            static bool _induction(const RID &p_vehicle);
            static double _med_max_deceleration(const RID &p_vehicle);
            static double _local_brake_factor(const RID &p_vehicle);
            static bool _takes_delay(const RID &p_vehicle, RailVehicleBrake::BrakeDelaySetting p_delay);

        protected:
            static void _bind_methods();

        public:
            MAKE_GS_NR(double, position);
            MAKE_GS_NR(double, delay);
            MAKE_GS_NR(double, acceleration_threshold);
            MAKE_GS_NR(bool, heavy_cargo);
            MAKE_GS_NR(double, table_a0);
            MAKE_GS_NR(double, table_a1);

            /// MaszynaDriverBraking.read_trainset() (CheckVehicles(), Driver.cpp:2154-2340;
            /// UpdateSituation(), Driver.cpp:6023-6031)
            void read_trainset(
                    const RID &p_vehicle, int64_t p_order, const Ref<MaszynaDriverTrainsetCore> &p_trainset,
                    bool p_in_control);
            /// BrakeAccFactor() (Driver.cpp:2716-2733)
            double
            factor(const Ref<MaszynaDriverSpeedCore> &p_speed, const Ref<MaszynaDriverRouteCore> &p_route,
                   const Ref<MaszynaDriverTrainsetCore> &p_trainset, double p_vehicle_speed) const;
            double factor_of(
                    const MaszynaDriverSpeedCore &p_speed, const MaszynaDriverRouteCore &p_route,
                    const MaszynaDriverTrainsetCore &p_trainset, double p_vehicle_speed) const;
            /// braking_distance_multiplier() (Driver.cpp:1731-1771)
            double distance_multiplier(
                    double p_target, double p_vehicle_speed, const Ref<MaszynaDriverTrainsetCore> &p_trainset,
                    RailVehicleServer::TrainsetType p_trainset_type) const;
            double multiplier_of(
                    double p_target, double p_vehicle_speed, const MaszynaDriverTrainsetCore &p_trainset,
                    RailVehicleServer::TrainsetType p_trainset_type) const;
            /// One decision of the driver about the brakes, `p_elapsed` [s] after the last one
            /// (control_braking_force(), Driver.cpp:8065-8177)
            void control(MaszynaDriverSituation &p_situation, double p_elapsed);
            /// brakingforcedecrease's action as the wheels slip (control_wheelslip(), Driver.cpp:6205)
            void ease(MaszynaDriverSituation &p_situation);
            /// CheckTimeControllers() 1. (Driver.cpp:4264-4278)
            void check_time_controllers(MaszynaDriverSituation &p_situation);
            /// SetTimeControllers() 1., 3., 6. (Driver.cpp:4047-4102, 4104-4112, 4248-4258)
            void set_time_controllers(MaszynaDriverSituation &p_situation);
            /// trainbrakeapply's action (driverhints.cpp:810-825)
            void apply_train_brake();
            /// trainbrakerelease's action (driverhints.cpp:796-800)
            void release_train_brake();
            /// control_main_pipe() (Driver.cpp:8252-8261), see MaszynaDriverBraking
            void control_main_pipe(MaszynaDriverSituation &p_situation);
            /// mainpipeunlock's action
            void unlock_main_pipe();
            /// The driver's own level taken from the handle where the handle stands at running, lap or
            /// charging (Driver.cpp:2867-2878)
            void take_handle_position(const RID &p_vehicle);
            /// independentbrakerelease's action (driverhints.cpp:901-910)
            void release_local_brake(const RID &p_vehicle, const RID &p_cabin);
            /// The train brake of a cab the driver leaves cut off (BrakeLevelSet(bh_NP), Driver.cpp:2469)
            void cut_off_handle(const RID &p_vehicle, const RID &p_cabin);
            /// control_releaser() (Driver.cpp:8191-8250), see MaszynaDriverBraking
            void control_releaser(MaszynaDriverSituation &p_situation);
            /// apply_independent_brake_only() (Driver.cpp:8178-8189)
            void apply_independent_brake_only(MaszynaDriverSituation &p_situation);
            /// is_emu() (Driver.h:259)
            static bool is_emu(const RID &p_vehicle);
            /// TController::AutoRewident() (Driver.cpp:2146-2246) - MaszynaAutoRewident.set_brake_delays(),
            /// which calls it: the brake setting the train needs - a passenger train P or R, a goods
            /// train P, GP or G by its length and mass - put on every vehicle of `p_trainset`, from the
            /// head of the train, by the crew (`auto_rewident`); the driver's own vehicle only while the
            /// driver drives it. True for a passenger train.
            static bool set_brake_delays(const RID &p_vehicle, const TypedArray<RID> &p_trainset, bool p_in_control);

            /// The situation's methods for GDScript (MaszynaDriverTraction.Situation)
            void control_situation(Object *p_situation, double p_elapsed);
            void ease_situation(Object *p_situation);
            void check_time_controllers_situation(Object *p_situation);
            void set_time_controllers_situation(Object *p_situation);
            void control_main_pipe_situation(Object *p_situation);
            void control_releaser_situation(Object *p_situation);
            void apply_independent_brake_only_situation(Object *p_situation);
    };
} // namespace godot
