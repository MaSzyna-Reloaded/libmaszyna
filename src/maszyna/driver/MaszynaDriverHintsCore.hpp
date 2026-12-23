#pragma once

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/rid.hpp>

namespace godot {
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
            /// MaszynaDriverSpeed.NO_ACCELERATION
            static constexpr double NO_ACCELERATION = -0.05;
            /// MaszynaAIDriver.Order.DISCONNECT
            static constexpr int64_t ORDER_DISCONNECT = 16;

        protected:
            static void _bind_methods();

        public:
            /// MaszynaDriverHints.is_done(): whether the vehicle of `p_situation` (a
            /// MaszynaDriverTraction.Situation) shows the hint done, with its `p_parameter`
            static bool is_done(Object *p_situation, int64_t p_hint, double p_parameter);
            /// The names of Hint, in its order
            static PackedStringArray hint_names();
    };
} // namespace godot
