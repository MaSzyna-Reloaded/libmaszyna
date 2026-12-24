#pragma once

#include "vehicles/rail/RailVehicleEnginePowerSource.hpp"
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/templates/local_vector.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <type_traits>

namespace godot {
    class MaszynaDriverSituation;

    /// A step a hint's cue takes for a driver the computer is (MaszynaDriverHintsCore::cue()'s
    /// action): any callable, referred to - not kept - for the time of the cue, which calls it at once
    class MaszynaDriverHintAction {
            void *target = nullptr;
            void (*invoke)(void *) = nullptr;

        public:
            MaszynaDriverHintAction() = default;
            template<typename F, typename = std::enable_if_t<!std::is_same_v<std::decay_t<F>, MaszynaDriverHintAction>>>
            // NOLINTNEXTLINE(google-explicit-constructor): a lambda passed as it is
            MaszynaDriverHintAction(const F &p_action) :
                target(const_cast<void *>(static_cast<const void *>(&p_action))),
                invoke([](void *p_target) { (*static_cast<const F *>(p_target))(); }) {}

            explicit operator bool() const {
                return invoke != nullptr;
            }

            void operator()() const {
                invoke(target);
            }
    };

    /// The checks of MaszynaDriverHints (ai_driver/maszyna_driver_hints.gd), which keeps the hints,
    /// their texts and the driver's list: whether the vehicle already shows a hint done
    /// (driverhints.cpp, each hint's check). Ported from GDScript as it is: its match of a hundred
    /// hints was taken in turn, and a check of one of the last cost as much as twenty of the first -
    /// the checks were a fifth of the AI's time on Wrzosy.
    class MaszynaDriverHintsCore : public Object {
            GDCLASS(MaszynaDriverHintsCore, Object)

        public:
            /// MaszynaDriverHints.Hint, in its order (hint_names() gives the names, for the check that
            /// the two are alike)
            enum Hint {
                BATTERY_ON,
                BATTERY_OFF,
                RADIO_ON,
                RADIO_OFF,
                RADIO_CHANNEL,
                OIL_PUMP_ON,
                OIL_PUMP_OFF,
                FUEL_PUMP_ON,
                FUEL_PUMP_OFF,
                PANTOGRAPH_AIR_SOURCE_SET_MAIN,
                PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY,
                PANTOGRAPH_COMPRESSOR_ON,
                PANTOGRAPH_COMPRESSOR_OFF,
                PANTOGRAPHS_VALVE_ON,
                PANTOGRAPHS_VALVE_OFF,
                FRONT_PANTOGRAPH_VALVE_ON,
                FRONT_PANTOGRAPH_VALVE_OFF,
                REAR_PANTOGRAPH_VALVE_ON,
                REAR_PANTOGRAPH_VALVE_OFF,
                CONVERTER_ON,
                CONVERTER_OFF,
                PRIMARY_CONVERTER_OVERLOAD_RESET,
                MAIN_CIRCUIT_GROUND_RESET,
                TRACTION_MOTOR_OVERLOAD_RESET,
                LINE_BREAKER_CLOSE,
                LINE_BREAKER_OPEN,
                COMPRESSOR_ON,
                COMPRESSOR_OFF,
                FRONT_MOTOR_BLOWERS_ON,
                FRONT_MOTOR_BLOWERS_OFF,
                REAR_MOTOR_BLOWERS_ON,
                REAR_MOTOR_BLOWERS_OFF,
                SPRING_BRAKE_ON,
                SPRING_BRAKE_OFF,
                MANUAL_BRAKE_ON,
                MANUAL_BRAKE_OFF,
                MASTER_CONTROLLER_SET_IDLE,
                MASTER_CONTROLLER_SET_SERIES_MODE,
                WATER_HEATER_ON,
                WATER_HEATER_OFF,
                WATER_HEATER_BREAKER_ON,
                WATER_HEATER_BREAKER_OFF,
                WATER_PUMP_ON,
                WATER_PUMP_OFF,
                WATER_PUMP_BREAKER_ON,
                WATER_PUMP_BREAKER_OFF,
                WATER_CIRCUITS_LINK_ON,
                WATER_CIRCUITS_LINK_OFF,
                WAIT_TEMPERATURE_TOO_LOW,
                MASTER_CONTROLLER_SET_ZERO_SPEED,
                MASTER_CONTROLLER_SET_REVERSER_UNLOCK,
                TRAIN_BRAKE_SET_PIPE_UNLOCK,
                MAIN_PIPE_UNLOCK,
                TRAIN_BRAKE_RELEASE,
                TRAIN_BRAKE_APPLY,
                DIRECTION_FORWARD,
                DIRECTION_BACKWARD,
                DIRECTION_OTHER,
                DIRECTION_NONE,
                WAIT_PRESSURE_TOO_LOW,
                WAIT_PANTOGRAPH_PRESSURE_TOO_LOW,
                SANDING_ON,
                SANDING_OFF,
                CONSIST_DOOR_LOCKS_ON,
                DEPARTURE_SIGNAL_ON,
                DEPARTURE_SIGNAL_OFF,
                DOOR_RIGHT_OPEN,
                DOOR_RIGHT_CLOSE,
                DOOR_LEFT_OPEN,
                DOOR_LEFT_CLOSE,
                DOOR_RIGHT_PERMIT_ON,
                DOOR_RIGHT_PERMIT_OFF,
                DOOR_LEFT_PERMIT_ON,
                DOOR_LEFT_PERMIT_OFF,
                DOOR_PERMIT_REVOKE_ALL,
                HORN_ON,
                HORN_OFF,
                CONSIST_LIGHTS_ON,
                CONSIST_LIGHTS_OFF,
                CONSIST_HEATING_ON,
                CONSIST_HEATING_OFF,
                SECURITY_SYSTEM_RESET,
                SHP_SYSTEM_RESET,
                COUPLING_ADAPTER_ATTACH,
                COUPLING_ADAPTER_REMOVE,
                SECOND_CONTROLLER_SET_ZERO,
                TRACTIVE_FORCE_DECREASE,
                TRACTIVE_FORCE_INCREASE,
                BRAKING_FORCE_DECREASE,
                BRAKING_FORCE_INCREASE,
                BRAKING_FORCE_SET_ZERO,
                BRAKING_FORCE_LAP,
                INDEPENDENT_BRAKE_APPLY,
                INDEPENDENT_BRAKE_RELEASE,
                INDEPENDENT_BRAKE_RELEASE_OTHER_END,
                ANTISLIP,
                WAIT_LOAD_EXCHANGE,
                WAIT_DEPARTURE_TIME,
                HEADCODE_PC1,
                HEADCODE_PC2,
                HEADCODE_PC5,
                HEADCODE_TB1,
                LIGHTS_OFF,
                RELEASER_ON,
                RELEASER_OFF,
                BUFFERS_COMPRESS,
                CAB_ACTIVATION,
                CAB_DEACTIVATION,
                CAB_DEACTIVATION_OTHER_END,
                HINT_MAX,
            };

            /// The vehicle of the trainset a hint's command goes to: the occupied one, the one the
            /// controls drive, or the one carrying the pantographs
            enum Device {
                DEVICE_OCCUPIED,
                DEVICE_CONTROLLING,
                DEVICE_PANTOGRAPH_UNIT,
            };

            /// MaszynaDriverHints' thresholds of the checks
            static constexpr int MANUAL_BRAKE_POSITIONS = 20;
            static constexpr double PIPE_UNLOCK_NONE = -3.0;
            static constexpr double COMPARTMENT_LIGHTS_ON_LEVEL = 0.35;
            static constexpr double COMPARTMENT_LIGHTS_OFF_LEVEL = 0.40;
            static constexpr double HORN_HINT_EXTRA_TIME = 5.0;
            static constexpr double HORN_HINT_END = 0.05;
            static constexpr double DEPARTURE_SIGNAL_MAX_SPEED = 5.0;
            static constexpr double NO_POWER_EIMIC = 0.005;
            static constexpr double HANDLE_TOLERANCE = 0.2;
            static constexpr double HANDLE_CONTROL_MARGIN = 0.05;
            static constexpr double TRACTIVE_ACCELERATION_MARGIN = 0.05;
            static constexpr double EIM_FULL_POWER = 1.0;
            static constexpr double PRESSED_BUFFERS_FORCE = 30.0;
            static constexpr double RELEASED_BRAKE_PRESSURE = 0.4;
            static constexpr double RELEASED_LOCAL_BRAKE = 0.05;
            static constexpr double FULL_MAIN_RESERVOIR = 4.5;
            static constexpr double FULL_PANTOGRAPH_TANK = 4.2;
            static constexpr double EMU_FULL_PANTOGRAPH_TANK = 2.6;
            /// The share of the tractive or braking force a decrease is to take off, and what it takes
            /// at least [N]; an increase is to add BRAKING_INCREASE_SHARE or at least
            /// BRAKING_INCREASE_MIN [N] (driverhints.cpp:557-561, 834, 851-855)
            static constexpr double DECREASE_SHARE = 0.95;
            static constexpr double DECREASE_MIN = 5.0;
            static constexpr double BRAKING_INCREASE_SHARE = 1.05;
            static constexpr double BRAKING_INCREASE_MIN = 5.0;
            /// WarningSignal's horns: the low and the high tone
            static constexpr int64_t HORN_LOW = 1;
            static constexpr int64_t HORN_HIGH = 2;
            /// MaszynaDriverBraking.LOCAL_BRAKE_POSITIONS
            static constexpr double LOCAL_BRAKE_POSITIONS = 10.0;
            /// MaszynaDriverSpeed.NO_ACCELERATION
            static constexpr double NO_ACCELERATION = -0.05;
            /// MaszynaAIDriver.Order.DISCONNECT
            static constexpr int64_t ORDER_DISCONNECT = 16;

        private:
            /// The names of Hint, in its order (hint_names())
            static constexpr const char *HINT_NAMES[HINT_MAX] = {
                    "BATTERY_ON",
                    "BATTERY_OFF",
                    "RADIO_ON",
                    "RADIO_OFF",
                    "RADIO_CHANNEL",
                    "OIL_PUMP_ON",
                    "OIL_PUMP_OFF",
                    "FUEL_PUMP_ON",
                    "FUEL_PUMP_OFF",
                    "PANTOGRAPH_AIR_SOURCE_SET_MAIN",
                    "PANTOGRAPH_AIR_SOURCE_SET_AUXILIARY",
                    "PANTOGRAPH_COMPRESSOR_ON",
                    "PANTOGRAPH_COMPRESSOR_OFF",
                    "PANTOGRAPHS_VALVE_ON",
                    "PANTOGRAPHS_VALVE_OFF",
                    "FRONT_PANTOGRAPH_VALVE_ON",
                    "FRONT_PANTOGRAPH_VALVE_OFF",
                    "REAR_PANTOGRAPH_VALVE_ON",
                    "REAR_PANTOGRAPH_VALVE_OFF",
                    "CONVERTER_ON",
                    "CONVERTER_OFF",
                    "PRIMARY_CONVERTER_OVERLOAD_RESET",
                    "MAIN_CIRCUIT_GROUND_RESET",
                    "TRACTION_MOTOR_OVERLOAD_RESET",
                    "LINE_BREAKER_CLOSE",
                    "LINE_BREAKER_OPEN",
                    "COMPRESSOR_ON",
                    "COMPRESSOR_OFF",
                    "FRONT_MOTOR_BLOWERS_ON",
                    "FRONT_MOTOR_BLOWERS_OFF",
                    "REAR_MOTOR_BLOWERS_ON",
                    "REAR_MOTOR_BLOWERS_OFF",
                    "SPRING_BRAKE_ON",
                    "SPRING_BRAKE_OFF",
                    "MANUAL_BRAKE_ON",
                    "MANUAL_BRAKE_OFF",
                    "MASTER_CONTROLLER_SET_IDLE",
                    "MASTER_CONTROLLER_SET_SERIES_MODE",
                    "WATER_HEATER_ON",
                    "WATER_HEATER_OFF",
                    "WATER_HEATER_BREAKER_ON",
                    "WATER_HEATER_BREAKER_OFF",
                    "WATER_PUMP_ON",
                    "WATER_PUMP_OFF",
                    "WATER_PUMP_BREAKER_ON",
                    "WATER_PUMP_BREAKER_OFF",
                    "WATER_CIRCUITS_LINK_ON",
                    "WATER_CIRCUITS_LINK_OFF",
                    "WAIT_TEMPERATURE_TOO_LOW",
                    "MASTER_CONTROLLER_SET_ZERO_SPEED",
                    "MASTER_CONTROLLER_SET_REVERSER_UNLOCK",
                    "TRAIN_BRAKE_SET_PIPE_UNLOCK",
                    "MAIN_PIPE_UNLOCK",
                    "TRAIN_BRAKE_RELEASE",
                    "TRAIN_BRAKE_APPLY",
                    "DIRECTION_FORWARD",
                    "DIRECTION_BACKWARD",
                    "DIRECTION_OTHER",
                    "DIRECTION_NONE",
                    "WAIT_PRESSURE_TOO_LOW",
                    "WAIT_PANTOGRAPH_PRESSURE_TOO_LOW",
                    "SANDING_ON",
                    "SANDING_OFF",
                    "CONSIST_DOOR_LOCKS_ON",
                    "DEPARTURE_SIGNAL_ON",
                    "DEPARTURE_SIGNAL_OFF",
                    "DOOR_RIGHT_OPEN",
                    "DOOR_RIGHT_CLOSE",
                    "DOOR_LEFT_OPEN",
                    "DOOR_LEFT_CLOSE",
                    "DOOR_RIGHT_PERMIT_ON",
                    "DOOR_RIGHT_PERMIT_OFF",
                    "DOOR_LEFT_PERMIT_ON",
                    "DOOR_LEFT_PERMIT_OFF",
                    "DOOR_PERMIT_REVOKE_ALL",
                    "HORN_ON",
                    "HORN_OFF",
                    "CONSIST_LIGHTS_ON",
                    "CONSIST_LIGHTS_OFF",
                    "CONSIST_HEATING_ON",
                    "CONSIST_HEATING_OFF",
                    "SECURITY_SYSTEM_RESET",
                    "SHP_SYSTEM_RESET",
                    "COUPLING_ADAPTER_ATTACH",
                    "COUPLING_ADAPTER_REMOVE",
                    "SECOND_CONTROLLER_SET_ZERO",
                    "TRACTIVE_FORCE_DECREASE",
                    "TRACTIVE_FORCE_INCREASE",
                    "BRAKING_FORCE_DECREASE",
                    "BRAKING_FORCE_INCREASE",
                    "BRAKING_FORCE_SET_ZERO",
                    "BRAKING_FORCE_LAP",
                    "INDEPENDENT_BRAKE_APPLY",
                    "INDEPENDENT_BRAKE_RELEASE",
                    "INDEPENDENT_BRAKE_RELEASE_OTHER_END",
                    "ANTISLIP",
                    "WAIT_LOAD_EXCHANGE",
                    "WAIT_DEPARTURE_TIME",
                    "HEADCODE_PC1",
                    "HEADCODE_PC2",
                    "HEADCODE_PC5",
                    "HEADCODE_TB1",
                    "LIGHTS_OFF",
                    "RELEASER_ON",
                    "RELEASER_OFF",
                    "BUFFERS_COMPRESS",
                    "CAB_ACTIVATION",
                    "CAB_DEACTIVATION",
                    "CAB_DEACTIVATION_OTHER_END",
            };

            /// What a hint's cue does and takes away (MaszynaDriverHints' SWITCHES, BUTTONS,
            /// PANTOGRAPH_VALVES, COMMANDS, MOTOR_BLOWERS, GROUPS, OPPOSITES, PRECEDING, UNKEPT,
            /// DOOR_OPERATIONS), by hint
            struct HintTable {
                    /// A command's value: none, or a switch's position
                    enum Value {
                        VALUE_NONE,
                        VALUE_FALSE,
                        VALUE_TRUE,
                    };
                    struct Switch {
                            StringName control;
                            bool position = false;
                    };
                    struct Valve {
                            bool valid = false;
                            RailVehicleEnginePowerSource::PantographSelector pantograph =
                                    RailVehicleEnginePowerSource::PANTOGRAPH_FIRST;
                            RailVehicleEnginePowerSource::ValveOperation operation =
                                    RailVehicleEnginePowerSource::VALVE_OPERATION_ENABLE;
                    };
                    struct Command {
                            Device device = DEVICE_OCCUPIED;
                            StringName command;
                            Value value = VALUE_NONE;
                    };
                    struct Blowers {
                            StringName on;
                            StringName switch_off;
                    };
                    Switch switches[HINT_MAX];
                    StringName buttons[HINT_MAX];
                    Valve valves[HINT_MAX];
                    Command commands[HINT_MAX];
                    Blowers blowers[HINT_MAX];
                    /// GROUPS and OPPOSITES, in that order: the hints a hint's cue takes away
                    LocalVector<Hint> ruled_out[HINT_MAX];
                    LocalVector<Hint> preceding[HINT_MAX];
                    bool unkept[HINT_MAX] = {};
                    bool door_operations[HINT_MAX] = {};
            };

            /// The cab controls cue() operates (MaszynaDriverHints' constants)
            struct HintControls {
                    StringName line_breaker_close = "main_on_bt";
                    StringName line_breaker_open = "main_off_bt";
                    StringName reverser = "dirkey";
                    StringName security_reset = "security_reset_bt";
                    StringName cabsignal_reset = "shp_reset_bt";
                    StringName releaser = "releaser_bt";
                    StringName toggle = "toggle";
                    StringName hold = "hold";
                    StringName release = "release";
                    StringName increase = "increase";
                    StringName decrease = "decrease";
                    StringName pantograph_valve_operate = "pantograph_valve_operate";
                    StringName horn_low = "horn_low";
                    StringName horn_high = "horn_high";
                    StringName compartment_lights = "compartment_lights";
                    StringName compartment_lights_switch_off = "compartment_lights_switch_off";
                    StringName manual_brake_increase = "manual_brake_increase";
                    StringName manual_brake_decrease = "manual_brake_decrease";
            };

            /// The table, built once on its first use (its StringNames need the engine up)
            static const HintTable &_hint_table();
            static const HintControls &_hint_controls();

        protected:
            static void _bind_methods();

        public:
            /// MaszynaDriverHints.is_done(): whether the vehicle of `p_situation` (a
            /// MaszynaDriverSituation) shows the hint done, with its `p_parameter`
            static bool is_done(Object *p_situation, int64_t p_hint, double p_parameter);
            static bool done(MaszynaDriverSituation &p_situation, Hint p_hint, double p_parameter);
            /// MaszynaDriverHints.cue() (cue_action(), driverhints.cpp:79-1350): a driver the
            /// computer is takes the step - by `p_action` when the step is the driver's own traction's
            /// or braking's, else by the hint's control or command - and the step is kept in the
            /// driver's list until the vehicle shows it done, the hints it rules out taken away. True
            /// when it is done.
            static bool
            cue(MaszynaDriverSituation &p_situation, Hint p_hint, double p_parameter = 0.0,
                const MaszynaDriverHintAction &p_action = MaszynaDriverHintAction());
            /// cue() for GDScript, its action a Callable
            static bool cue_callable(Object *p_situation, int64_t p_hint, double p_parameter, const Callable &p_action);
            /// MaszynaDriverHints.withdraw(): a hint whose reason has gone leaves the list undone
            static void withdraw(MaszynaDriverSituation &p_situation, Hint p_hint);
            static void withdraw_hint(Object *p_situation, int64_t p_hint);
            /// MaszynaDriverHints.update() (update_hints(), driverhints.cpp:30-35): the hints the
            /// vehicle shows done leave the list
            static void update(MaszynaDriverSituation &p_situation);
            static void update_hints(Object *p_situation);
            /// The names of Hint, in its order
            static PackedStringArray hint_names();
            /// The Device a hint's command goes to (cue()'s table of commands), -1 for a hint that
            /// gives no command
            static int64_t command_device(int64_t p_hint);
    };
} // namespace godot

VARIANT_ENUM_CAST(MaszynaDriverHintsCore::Device)
