#pragma once
#include "maszyna/maszyna-mover/McZapkie/MOVER.h"
#include "maszyna/vehicles/MaszynaMoverComponent.hpp"
#include "vehicles/rail/RailVehicleLighting.hpp"

namespace godot {
    /* RailVehicleLighting on the vendored Mover - the only class here that knows TMoverParameters. */
    class MaszynaMoverRailVehicleLighting : public RailVehicleLighting, public MaszynaMoverComponent {
            GDCLASS(MaszynaMoverRailVehicleLighting, RailVehicleLighting);

        protected:
            /* The vehicle's Mover, taken when its simulation starts and dropped before it is freed */
            void _implementation_changed() override {
                take_mover(
                        get_implementation(),
                        train_controller_node != nullptr ? train_controller_node->get_rid() : RID());
            }

        private:
            static void _bind_methods();

        public:
            void _fill_state_dictionary(Dictionary &p_state) const override;
            int get_position() const override;
            double get_power() const override;
            int get_power_source() const override;
            bool get_front_headlight_upper_enabled() const override;
            bool get_front_headlight_left_enabled() const override;
            bool get_front_headlight_right_enabled() const override;
            bool get_front_redmarker_left_enabled() const override;
            bool get_front_redmarker_right_enabled() const override;
            bool get_rear_headlight_upper_enabled() const override;
            bool get_rear_headlight_left_enabled() const override;
            bool get_rear_headlight_right_enabled() const override;
            bool get_rear_redmarker_left_enabled() const override;
            bool get_rear_redmarker_right_enabled() const override;
            bool get_active_headlight_upper_enabled() const override;
            bool get_active_headlight_left_enabled() const override;
            bool get_active_headlight_right_enabled() const override;
            bool get_active_redmarker_left_enabled() const override;
            bool get_active_redmarker_right_enabled() const override;
            bool get_opposite_headlight_upper_enabled() const override;
            bool get_opposite_headlight_left_enabled() const override;
            bool get_opposite_headlight_right_enabled() const override;
            bool get_opposite_redmarker_left_enabled() const override;
            bool get_opposite_redmarker_right_enabled() const override;

        private:
            /* Lights[2][17] - readLightsList refuses a row past index 16 (Mover.cpp:8566) */
            static constexpr int LIGHTS_LIST_CAPACITY = 17;
            /* the preset that lights both ends of every vehicle (DynObj.cpp:7337) */
            static constexpr int LIGHTS_POSITION_ALL_ENDS = 18;
            static constexpr const char *LIGHTS_SET_COMMAND = "lights_set";
            /* The custom preset lightsset writes, the original's Lights[front][17] and Lights[rear][17]
             * (Train.cpp:5522) - the vendored Mover's table holds 17 rows only (MOVER.h:1233) */
            int custom_front_lights = 0;
            int custom_rear_lights = 0;
            TypedArray<RailVehicleLightListItem> light_position_list;
            const std::unordered_map<LightEnd, Maszyna::end> light_end_map = {
                    {LIGHT_END_FRONT, Maszyna::end::front},
                    {LIGHT_END_REAR, Maszyna::end::rear},
            };
            const std::unordered_map<LightType, int> light_type_mask_map = {
                    {LIGHT_TYPE_HEADLIGHT_UPPER, Maszyna::light::headlight_upper},
                    {LIGHT_TYPE_HEADLIGHT_LEFT, Maszyna::light::headlight_left},
                    {LIGHT_TYPE_HEADLIGHT_RIGHT, Maszyna::light::headlight_right},
                    {LIGHT_TYPE_REDMARKER_LEFT, Maszyna::light::redmarker_left},
                    {LIGHT_TYPE_REDMARKER_RIGHT, Maszyna::light::redmarker_right},
            };
            bool _light_enabled(const TMoverParameters *p_mover, LightEnd p_end, LightType p_type) const;
            static LightEnd _active_end(const TMoverParameters *p_mover);
            static LightEnd _opposite_end(const TMoverParameters *p_mover);

        protected:
            void _apply_configuration() override;
            void _fill_config_dictionary(Dictionary &p_config) const override;
            void _register_commands() override;
            void _unregister_commands() override;

        public:
            /* The occupied cab's light preset lit along the vehicles joined to it by control
             * (TDynamicObject::SetLights(), DynObj.cpp:7322) */
            void apply_light_preset() const;
            /* Lights both ends with a preset that is not in the list, in the Mover's light bits (enum
             * light, MOVER.h:192) - TTrain::OnCommand_lightsset (Train.cpp:5522) */
            void lights_set(int p_front_lights, int p_rear_lights);
            TypedArray<RailVehicleLightListItem> get_lights_list() override {
                return light_position_list;
            };
            void set_lights_list(const TypedArray<RailVehicleLightListItem> &p_list) override {
                light_position_list.clear();
                light_position_list.append_array(p_list);
            };
            void increase_light_selector_position() override;
            void decrease_light_selector_position() override;
            void light(const String &p_light, bool p_enabled) override;
            bool light_is_enabled(const String &p_light) const override;
            void light_switch(const String &p_light, bool p_enabled) override;
            void redmarkers_toggle(RailVehicleController::CouplerEnd p_end) override;
            bool get_any_light_enabled() const override;

        private:
            RailVehicleEngine::EngineType source_generator_engine = RailVehicleEngine::EngineType::MAIN;
            double source_accumulator_max_voltage = 0.0;
            /* TPowerParameters defaults (MOVER.h:1032, the accumulator's MaxCapacity MOVER.h:950) */
            double light_alternative_max_voltage = 0.0;
            double light_alternative_capacity = 0.0;
            RailVehicleController::TrainPowerSource light_source =
                    RailVehicleController::TrainPowerSource::POWER_SOURCE_GENERATOR;
            RailVehicleController::TrainPowerSource light_alternative_source =
                    RailVehicleController::TrainPowerSource::POWER_SOURCE_ACCUMULATOR;
            RailVehicleController::TrainPowerSource source_accumulator_recharge_source =
                    RailVehicleController::TrainPowerSource::POWER_SOURCE_GENERATOR;

        public:
            MAKE_GS_NR(RailVehicleEngine::EngineType, source_generator_engine);
            MAKE_GS(double, source_accumulator_max_voltage);
            MAKE_GS(double, light_alternative_max_voltage);
            MAKE_GS(double, light_alternative_capacity);
            MAKE_GS_NR(RailVehicleController::TrainPowerSource, light_source);
            MAKE_GS_NR(RailVehicleController::TrainPowerSource, light_alternative_source);
            MAKE_GS_NR(RailVehicleController::TrainPowerSource, source_accumulator_recharge_source);
    };
} // namespace godot
