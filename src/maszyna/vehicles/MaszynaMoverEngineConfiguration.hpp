#pragma once
#include "macros.hpp"
#include "maszyna/vehicles/MaszynaMoverMotorParameter.hpp"
#include "vehicles/rail/RailVehicleEngine.hpp"

#include <godot_cpp/classes/resource.hpp>

namespace godot {
    /* What the Mover's model of any engine is configured with beyond the engine's facts: the motors' parameter table,
     * the blowers' speed and the EIM controller's and the series controller's settings (LoadFIZ_Engine, LoadFIZ_Cntrl).
     * Shared by every engine adapter and read by MaszynaMoverDriveUnit. */
    class MaszynaMoverEngineConfiguration : public Resource {
            GDCLASS(MaszynaMoverEngineConfiguration, Resource);

        public:
            /* EIMCtrlType= : how the master controller of an EIM-style vehicle sets its power
             * (TMoverParameters::CheckEIMIC(), Mover.cpp:6609-6720) */
            enum EimControlType {
                /* 0: the position is the power itself (MainCtrlPos / MainCtrlPosNo); braking by the
                 * local brake lever */
                EIM_CONTROL_DIRECT,
                /* 1: eight positions; the setpoint rises or falls at a fixed rate while the controller
                 * stands at a position that adds or takes it, and stays between them */
                EIM_CONTROL_RAMP,
                /* 2: five positions; the setpoint moves at CtrlDelay once the controller has stood at
                 * a position for InitialCtrlDelay, and the lowest one brakes in full at once */
                EIM_CONTROL_RAMP_DELAYED,
                /* 3: the positions, their setpoints and rates from the universal controller's table
                 * (UniCtrlList) */
                EIM_CONTROL_UNIVERSAL,
            };

        protected:
            static void _bind_methods();

        private:
            /* Cntrl. (the fields of the master controller and the starter every engine has) */
            bool cntrl_eim_control_additional_zeros = false;
            bool cntrl_eim_control_emergency = false;
            EimControlType cntrl_eim_control_type = EIM_CONTROL_DIRECT;
            bool cntrl_series_shunt_on_series_position = false;
            bool cntrl_fast_series_circuit = false;
            double motor_blowers_speed = 0.0;

        public:
            MAKE_GS(bool, cntrl_eim_control_additional_zeros);
            MAKE_GS(bool, cntrl_eim_control_emergency);
            MAKE_GS_NR(EimControlType, cntrl_eim_control_type);
            MAKE_GS(bool, cntrl_series_shunt_on_series_position);
            MAKE_GS(bool, cntrl_fast_series_circuit);
            MAKE_GS(double, motor_blowers_speed);

        private:
            TypedArray<MaszynaMoverMotorParameter> motor_param_table;

        public:
            TypedArray<MaszynaMoverMotorParameter> get_motor_param_table() const {
                return motor_param_table;
            }

            void set_motor_param_table(const TypedArray<MaszynaMoverMotorParameter> &p_motor_param_table) {
                motor_param_table.clear();
                motor_param_table.append_array(p_motor_param_table);
            }
    };
} // namespace godot

VARIANT_ENUM_CAST(MaszynaMoverEngineConfiguration::EimControlType);
