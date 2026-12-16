#pragma once
#include "maszyna/maszyna-mover/McZapkie/MOVER.h"
#include "maszyna/vehicles/MaszynaMoverComponent.hpp"
#include "vehicles/rail/RailVehicleSwitches.hpp"

namespace godot {
    /* RailVehicleSwitches on the vendored Mover - the only class here that knows TMoverParameters. */
    class MaszynaMoverRailVehicleSwitches : public RailVehicleSwitches, public MaszynaMoverComponent {
            GDCLASS(MaszynaMoverRailVehicleSwitches, RailVehicleSwitches);

        protected:
            /* The vehicle's Mover, taken when its simulation starts and dropped before it is freed */
            void _implementation_changed() override {
                take_mover(
                        get_implementation(),
                        train_controller_node != nullptr ? train_controller_node->get_rid() : RID());
            }

        private:
            static void _bind_methods();

        protected:
            void _apply_configuration() override;

            void _fill_config_dictionary(Dictionary &p_config) const override;

        public:
            void _fill_state_dictionary(Dictionary &p_state) const override;
            bool get_sand_active() const override;
            int get_pantograph_preset_position(RailVehicleController::CouplerEnd p_end) const override;
            PantographPreset get_pantograph_preset(RailVehicleController::CouplerEnd p_end) const override;
            void sand(bool p_active) override;
            void universal_relay_reset(RelayResetButton p_button) override;
            void next_pantograph_preset(RailVehicleController::CouplerEnd p_end) override;
            void previous_pantograph_preset(RailVehicleController::CouplerEnd p_end) override;

            /* The local overrides of the compressor and the converter (CompressorAllowLocal,
             * ConverterAllowLocal, OnCommand_compressortogglelocal/convertertogglelocal,
             * Train.cpp:4632, 4799) and the automatic sanding allowed (SandboxAutoAllow(),
             * OnCommand_autosandboxtoggle, Train.cpp:2306) */
            static constexpr const char *COMPRESSOR_ALLOW_LOCAL_COMMAND = "compressor_allow_local";
            static constexpr const char *CONVERTER_ALLOW_LOCAL_COMMAND = "converter_allow_local";
            static constexpr const char *SAND_AUTO_ALLOW_COMMAND = "sand_auto_allow";
            bool compressor_allow_local(bool p_allowed);
            bool converter_allow_local(bool p_allowed);
            void sand_auto_allow(bool p_allowed);

        protected:
            void _register_commands() override;
            void _unregister_commands() override;
    };
} // namespace godot
