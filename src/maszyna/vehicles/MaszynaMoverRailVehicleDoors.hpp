#pragma once
#include "maszyna/maszyna-mover/McZapkie/MOVER.h"
#include "maszyna/vehicles/MaszynaMoverComponent.hpp"
#include "vehicles/rail/RailVehicleDoors.hpp"
#include <map>

namespace godot {
    /* RailVehicleDoors on the vendored Mover - the only class here that knows TMoverParameters. */
    class MaszynaMoverRailVehicleDoors : public RailVehicleDoors, public MaszynaMoverComponent {
            GDCLASS(MaszynaMoverRailVehicleDoors, RailVehicleDoors);

        protected:
            /* The vehicle's Mover, taken when its simulation starts and dropped before it is freed */
            void _implementation_changed() override {
                take_mover(
                        get_implementation(),
                        train_controller_node != nullptr ? train_controller_node->get_rid() : RID());
            }

        private:
            static void _bind_methods();

            /// What each side's doors were on the last step, to report the change once
            bool left_open = false;
            bool left_closed = true;
            bool right_open = false;
            bool right_closed = true;
            /* dMirrorMoveL/dMirrorMoveR of the original (DynObj.h) - the vehicle's, not the
             * simulation's: 0 folded .. 1 out */
            double mirror_left_position = 0.0;
            double mirror_right_position = 0.0;

            /* The mirrors moved on by a step */
            void _process_mirrors(double p_delta);

        protected:
            void _apply_configuration() override;
            void _do_process_component(double p_delta) override;

        public:
            void _fill_state_dictionary(Dictionary &p_state) const override;
            void _fill_config_dictionary(Dictionary &p_config) const override;
            int get_permit_preset() const override;
            bool get_locked() const override;
            bool get_lock_enabled() const override;
            bool get_step_enabled() const override;
            int get_open_control() const override;
            bool get_left_open() const override;
            bool get_left_closed() const override;
            bool get_left_door_closed() const override;
            bool get_left_open_permit() const override;
            bool get_left_local_open() const override;
            bool get_left_remote_open() const override;
            double get_left_position() const override;
            double get_left_position_normalized() const override;
            bool get_left_operating() const override;
            double get_left_step_position() const override;
            bool get_left_step_operating() const override;
            bool get_right_open() const override;
            bool get_right_closed() const override;
            bool get_right_door_closed() const override;
            bool get_right_open_permit() const override;
            bool get_right_local_open() const override;
            bool get_right_remote_open() const override;
            double get_right_position() const override;
            double get_right_position_normalized() const override;
            bool get_right_operating() const override;
            double get_right_step_position() const override;
            bool get_right_step_operating() const override;
            /* Which way a side's door and its step move (is_opening, is_closing, step_unfolding,
             * step_folding of Doors.instances[]) */
            bool get_left_opening() const;
            bool get_left_closing() const;
            bool get_left_step_unfolding() const;
            bool get_left_step_folding() const;
            bool get_right_opening() const;
            bool get_right_closing() const;
            bool get_right_step_unfolding() const;
            bool get_right_step_folding() const;
            void permit_step(bool p_state) override;
            void permit_doors(bool p_state, RailVehicleController::Side p_side) override;
            void operate_doors(bool p_state, RailVehicleController::Side p_side) override;
            void operate_doors_locally(bool p_state, RailVehicleController::Side p_side) override;
            /* A request to open waits for the side's permit where the doors need one, then opens
             * them as a passenger's handle does; one to close closes them so at once */
            void request_doors(bool p_open, RailVehicleController::Side p_side) override;

        protected:
            void _register_commands() override;
            void _unregister_commands() override;

        public:
            void door_lock(bool p_state) override;
            void door_remote_control(bool p_state) override;
            void signal_departure(bool p_state) override;
            bool get_departure_signal() const override;
            bool get_departure_signal_sounding() const override;
            bool get_remote_only() const override;
            void next_permit_preset() override;
            void previous_permit_preset() override;
            /* DynObj.cpp:4207-4236 */
            double get_mirror_left_position() const override;
            double get_mirror_right_position() const override;
            bool get_mirrors_forbidden() const override;
            void forbid_mirrors(bool p_state) override;

        private:
            /* The levels of a side's door parts, of doors worked by hand alone - what its side's
             * state is then; false of doors the Mover works */
            bool _hand_levels(RailVehicleController::Side p_side, double &p_lowest, double &p_highest) const;
            /* A door command sent along the control line both ways (RailVehicleServer) */
            void _line_send(
                    const StringName &p_command, const Variant &p_p1 = Variant(),
                    const Variant &p_p2 = Variant()) const;
            static Maszyna::side _mover_side(RailVehicleController::Side p_side);
            /* A door command come along the control line, of the side the trainset sees */
            void _on_line_operate(bool p_state, int64_t p_trainset_side);
            void _on_line_permit(bool p_state, int64_t p_trainset_side);
            void _on_line_lock(bool p_state);
            void _on_line_step(bool p_state);
            void _on_line_mode(bool p_state);
            /* A request to open each side's doors waiting for its permit (request_doors()), by
             * RailVehicleController::Side */
            bool open_requested[2] = {false, false};

            const std::map<Voltage, float> voltage_map = {
                    {VOLTAGE_0, 0.0f}, {VOLTAGE_12, 12.0f}, {VOLTAGE_24, 24.0f}, {VOLTAGE_110, 110.0f}};
            const std::map<Type, int> door_type_map = {
                    {TYPE_SHIFT, 1}, {TYPE_ROTATE, 2}, {TYPE_FOLD, 3}, {TYPE_PLUG, 4}};
            const std::map<PlatformType, int> door_platform_type_map = {
                    {PLATFORM_TYPE_SHIFT, 1}, {PLATFORM_TYPE_ROTATE, 2}};
            const std::map<PermitLight, int> door_permit_light_map = {
                    {PERMIT_LIGHT_CONTINUOUS, 0},
                    {PERMIT_LIGHT_FLASHING_ON_PERMISSION_WITH_STEP, 1},
                    {PERMIT_LIGHT_FLASHING_ON_PERMISSION, 2},
                    {PERMIT_LIGHT_FLASHING_ALWAYS, 3}};
            const std::unordered_map<Controls, Maszyna::control_t> door_controls_map = {
                    {Controls::CONTROLS_PASSENGER, Maszyna::control_t::passenger},
                    {Controls::CONTROLS_AUTOMATIC, Maszyna::control_t::autonomous},
                    {Controls::CONTROLS_DRIVER, Maszyna::control_t::driver},
                    {Controls::CONTROLS_CONDUCTOR, Maszyna::control_t::conductor},
                    {Controls::CONTROLS_MIXED, Maszyna::control_t::mixed},
            };
    };
} // namespace godot
