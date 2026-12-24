#include "MaszynaPythonScreenState.hpp"
#include "cabin/CabinState.hpp"
#include "cabin/CabinSystem.hpp"
#include "maszyna/parsers/windows1250.hpp"
#include "simulation/SimulationServer.hpp"
#include "station/StationServer.hpp"
#include "utils/Units.hpp"
#include "vehicles/base/VehicleComponentType.hpp"
#include "vehicles/base/VehicleServer.hpp"
#include "vehicles/rail/RailVehicleBrake.hpp"
#include "vehicles/rail/RailVehicleCabinKind.hpp"
#include "vehicles/rail/RailVehicleComponentType.hpp"
#include "vehicles/rail/RailVehicleController.hpp"
#include "vehicles/rail/RailVehicleElectricInductionEngine.hpp"
#include "vehicles/rail/RailVehicleEngine.hpp"
#include "vehicles/rail/RailVehicleInverter.hpp"
#include "vehicles/rail/RailVehicleServer.hpp"
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {
    double MaszynaPythonScreenState::_shifted(const double p_hours, const double p_offset) {
        return p_hours < 0.0 ? p_hours : Math::fposmod(p_hours + p_offset, HOURS_PER_DAY);
    }

    Variant MaszynaPythonScreenState::_evaluate(
            const Variant::Operator p_operator, const Variant &p_left, const Variant &p_right) {
        Variant result;
        bool valid = false;
        Variant::evaluate(p_operator, p_left, p_right, result, valid);
        return result;
    }

    Variant
    MaszynaPythonScreenState::_current(const Dictionary &p_changes, const Dictionary &p_neutral, const String &p_key) {
        return p_changes.has(p_key) ? p_changes[p_key] : p_neutral.get(p_key, Variant());
    }

    void MaszynaPythonScreenState::_bind_methods() {
        ClassDB::bind_static_method(
                "MaszynaPythonScreenState", D_METHOD("compose_changes", "vehicle", "parameters", "neutral"),
                &MaszynaPythonScreenState::compose_changes);
        ClassDB::bind_static_method(
                "MaszynaPythonScreenState", D_METHOD("timetable_state", "vehicle"),
                &MaszynaPythonScreenState::timetable_state);
    }

    Dictionary MaszynaPythonScreenState::compose_changes(
            const RID &p_vehicle, const Dictionary &p_parameters, const Dictionary &p_neutral) {
        Dictionary result = p_parameters.duplicate();
        CabinSystem *cabins = CabinSystem::get_instance();
        VehicleServer *vehicles = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        const SimulationServer *simulation = SimulationServer::get_instance();
        const bool servers =
                cabins != nullptr && vehicles != nullptr && rail_vehicles != nullptr && simulation != nullptr;
        if (!p_vehicle.is_valid() || !servers) {
            return result;
        }
        const Dictionary state = cabins->vehicle_state(p_vehicle);
        const Dictionary config = cabins->vehicle_config(p_vehicle);

        // mvControlled (FindPowered(), DynObj.cpp:7772) and mvPantographUnit (FindPantographCarrier(),
        // DynObj.cpp:7798) - the controlled vehicle's own collector when nothing carries one
        const RID controlled_vehicle = rail_vehicles->vehicle_find_powered(p_vehicle);
        const Dictionary controlled = vehicles->vehicle_dump_state(controlled_vehicle);
        const Dictionary controlled_config = vehicles->vehicle_dump_config(controlled_vehicle);
        const RID carrier = rail_vehicles->vehicle_find_pantograph_carrier(p_vehicle);
        const Dictionary pantograph_unit = carrier.is_valid() ? vehicles->vehicle_dump_state(carrier) : controlled;

        // DynamicObject->asName (Train.cpp:710) - the name as the scenery writes it
        result["name"] = vehicles->vehicle_get_name(p_vehicle);
        // the driver's timetable (Train.cpp:910) - the run of the vehicle's trainset
        result.merge(timetable_state(p_vehicle), true);
        _copy_keys(result, state, STATE_KEYS);
        _copy_keys(result, controlled, CONTROLLED_STATE_KEYS);
        result["master"] = state.get("cabin_master", false);
        const RID driver_cabin = rail_vehicles->vehicle_get_driver_cabin(p_vehicle);
        const RailVehicleCabinKind::Kind cabin_kind = rail_vehicles->cabin_get_kind(driver_cabin);
        result["cab"] = _cab_occupied(cabin_kind);
        // Train.cpp:783-790 - the cab's generic toggles, with universal3 standing for the instrument light
        _compose_universals(result, cabins, driver_cabin);
        result["universal3"] = cabins->cabin_get_instrument_light_enabled(driver_cabin); // InstrumentLightActive
        _compose_gauges(result, state, config, controlled, controlled_config, pantograph_unit);
        _compose_trainset(result, p_neutral, p_vehicle, cabin_kind);
        _compose_world(result, simulation);
        return result;
    }

    int64_t MaszynaPythonScreenState::_cab_occupied(const RailVehicleCabinKind::Kind p_kind) {
        if (p_kind == RailVehicleCabinKind::RAIL_VEHICLE_CABIN_FRONT) {
            return 1;
        }
        if (p_kind == RailVehicleCabinKind::RAIL_VEHICLE_CABIN_REAR) {
            return -1;
        }
        return 0;
    }

    void
    MaszynaPythonScreenState::_compose_universals(Dictionary &p_r_result, CabinSystem *p_cabins, const RID &p_cabin) {
        if (!p_cabin.is_valid()) {
            return;
        }
        const Ref<CabinState> cab_state = p_cabins->get_cabin_state(p_cabin);
        if (cab_state.is_null()) {
            return;
        }
        for (int index = 0; index < UNIVERSAL_COUNT; ++index) {
            const String key = vformat("universal%d", index);
            p_r_result[key] = cab_state->get_value(StringName(key), false).booleanize();
        }
    }

    void MaszynaPythonScreenState::_compose_gauges(
            Dictionary &p_r_result, const Dictionary &p_state, const Dictionary &p_config,
            const Dictionary &p_controlled, const Dictionary &p_controlled_config,
            const Dictionary &p_pantograph_unit) {
        p_r_result["mainctrl_pos_count"] = p_config.get("main_controller_position_max", 0); // MainCtrlPosNo
        p_r_result["velocity"] = Math::abs(double(p_state.get("speed", 0.0)));              // abs(Vel), km/h
        p_r_result["manual_brake"] = double(p_state.get("brake_manual_position", 0)) > 0;
        p_r_result["tractionforce"] = Math::abs(double(p_state.get("tractive_force", 0.0))); // abs(mvOccupied->Ft)
        p_r_result["voltage"] = Math::abs(double(p_controlled.get("engine_voltage", 0.0)));  // abs(EngineVoltage)
        p_r_result["im"] = Math::abs(double(p_controlled.get("motor_current", 0.0)));        // abs(Im)
        // Train.cpp:717-718 and fHVoltage (Train.cpp:8617-8626)
        const double main_countdown = p_controlled.get("main_switch_time", 0.0); // MainsInitTimeCountdown
        p_r_result["main_init"] =
                main_countdown < double(p_controlled_config.get("main_init_time", 0.0)) && main_countdown > 0.0;
        p_r_result["main_ready"] = !p_controlled.get("main_switch_enabled", false).booleanize() &&
                                   double(p_controlled.get("high_voltage_gauge", 0.0)) > 0.0 && main_countdown <= 0.0;
        // the train row (Train.cpp:8778-8787): the occupied vehicle's power, the controlled one's force
        const double power_share = p_state.get("eimic_real", 0.0);
        const double force_full = p_controlled.get("force_full", 0.0);
        const double traction_share = MAX(power_share, 0.0);
        const double braking_share = -MIN(power_share, 0.0);
        p_r_result["eimp_t_pd"] = power_share;
        p_r_result["eimp_t_pdt"] = traction_share;
        p_r_result["eimp_t_pdb"] = braking_share;
        p_r_result["eimp_t_fdt"] = traction_share * force_full;
        p_r_result["eimp_t_fdb"] = braking_share * force_full;
        p_r_result["eimp_t_fd"] = (traction_share * force_full) - (braking_share * force_full);
        p_r_result["dir_brake"] = double(p_controlled.get("brake_control_pressure", 0.0)) > BRAKE_PRESSURE_THRESHOLD ||
                                  braking_share > ED_BRAKE_SHARE_THRESHOLD;
        // GetEDBCP() is 0 for every brake but TLSt and TEStED, which is the original's typeid test
        p_r_result["indir_brake"] = double(p_state.get("brake_edb_cylinder_pressure", 0.0)) > BRAKE_PRESSURE_THRESHOLD;
        p_r_result["pantpress"] =
                Math::abs(double(p_pantograph_unit.get("current_collector_pantograph_tank_pressure", 0.0)));
        p_r_result["pant_compressor"] = p_pantograph_unit.get("current_collector_pantograph_compressor_enabled", false);
        p_r_result["traction_voltage"] = Math::abs(double(p_pantograph_unit.get("current_collector_voltage", 0.0)));
        // mvOccupied->EnergyMeter (Train.cpp:810-811)
        p_r_result["power_drawn"] = p_state.get("power_drawn", 0.0);
        p_r_result["power_returned"] = p_state.get("power_returned", 0.0);
        p_r_result["lights_front"] = _light_bits(p_state, "front");
        p_r_result["lights_rear"] = _light_bits(p_state, "rear");
    }

    void MaszynaPythonScreenState::_compose_trainset(
            Dictionary &p_r_result, const Dictionary &p_neutral, const RID &p_vehicle,
            const RailVehicleCabinKind::Kind p_cabin_kind) {
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        // TTrain::Update(), Train.cpp:8644-8768 - the cars under control, from the end the occupied
        // cab faces (GetFirstDynamic(CabOccupied < 0 ? rear : front, control))
        const RailVehicleController::CouplerEnd cab_end = p_cabin_kind == RailVehicleCabinKind::RAIL_VEHICLE_CABIN_REAR
                                                                  ? RailVehicleController::COUPLER_END_REAR
                                                                  : RailVehicleController::COUPLER_END_FRONT;
        // Train.cpp:727-745 - the lamps at the outer ends of the train, its front the way the cab faces
        const TypedArray<RID> trainset =
                rail_vehicles->vehicle_get_coupled(p_vehicle, cab_end, RailVehicleController::COUPLING_FLAG_COUPLER);
        // Train.cpp:930 - the driver's fLength, its trainset's vehicles end to end (Driver.cpp:2771)
        const RID vehicle_trainset = rail_vehicles->vehicle_get_trainset(p_vehicle);
        if (vehicle_trainset.is_valid()) {
            p_r_result["train_length"] = rail_vehicles->trainset_get_length(vehicle_trainset);
        }
        if (!trainset.is_empty()) {
            p_r_result["lights_train_front"] = _outer_light_bits(trainset.front());
            p_r_result["lights_train_rear"] = _outer_light_bits(trainset.back());
        }
        const TypedArray<RID> cars =
                rail_vehicles->vehicle_get_coupled(p_vehicle, cab_end, RailVehicleController::COUPLING_FLAG_CONTROL);
        CarCounts counts;
        const int car_count = MIN(static_cast<int>(cars.size()), CAR_COUNT);
        for (int index = 0; index < car_count; ++index) {
            _compose_car_under_control(p_r_result, p_neutral, cars[index], index, counts);
            // a control coupling that is not a permanent one ends a unit (Train.cpp:8757)
            if (index + 1 < cars.size() && !_coupled_for_good(cars[index], cars[index + 1])) {
                counts.unit_number += 1;
            }
        }
        p_r_result["car_no"] = car_count;
        p_r_result["power_no"] = counts.powered;
        p_r_result["unit_no"] = counts.unit_number;
        p_r_result["compressors_no"] = counts.compressors;
    }

    void MaszynaPythonScreenState::_compose_car_under_control(
            Dictionary &p_r_result, const Dictionary &p_neutral, const RID &p_car, const int p_index,
            CarCounts &p_r_counts) {
        VehicleServer *vehicles = VehicleServer::get_instance();
        const Dictionary car_state = vehicles->vehicle_dump_state(p_car);
        _compose_car(p_r_result, p_car, car_state, p_index + 1, p_r_counts.unit_number);
        if (p_r_counts.unit_number <= EIM_CAR_COUNT) {
            _compose_unit(p_r_result, p_neutral, car_state, p_r_counts.unit_number);
        }
        _compose_compressor(p_r_result, p_neutral, p_car, car_state, p_index, p_r_counts);
        const int64_t engine_type = car_state.get("engine_type", RailVehicleEngine::NONE);
        const bool induction = _is_induction_car(p_car);
        const bool diesel =
                engine_type == RailVehicleEngine::DIESEL || engine_type == RailVehicleEngine::DIESEL_ELECTRIC;
        // an induction motor car with power (Train.cpp:8707); the diesels by their engine type (Train.cpp:8728)
        if (p_r_counts.powered < EIM_CAR_COUNT && (induction || diesel)) {
            p_r_counts.powered += 1;
            _compose_powered_car(p_r_result, p_neutral, car_state, p_r_counts.powered, induction);
        }
        // Train.cpp:856-870 - the inverters of each induction motor car with power, numbered apart
        // from the diesels
        if (p_r_counts.induction_cars < EIM_CAR_COUNT && induction) {
            p_r_counts.induction_cars += 1;
            _compose_inverters(p_r_result, car_state, p_r_counts.induction_cars);
        }
    }

    void MaszynaPythonScreenState::_compose_car(
            Dictionary &p_r_result, const RID &p_car, const Dictionary &p_car_state, const int p_car_number,
            const int p_unit_number) {
        VehicleServer *vehicles = VehicleServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        p_r_result[vformat("eimp_pn%d_bc", p_car_number)] = p_car_state.get("brake_air_pressure", 0.0); // BrakePress
        p_r_result[vformat("eimp_pn%d_bp", p_car_number)] = p_car_state.get("pipe_pressure", 0.0);      // PipePress
        p_r_result[vformat("eimp_pn%d_sp", p_car_number)] = p_car_state.get("feed_pipe_pressure", 0.0); // ScndPipePress
        p_r_result[vformat("eimp_pn%d_spring", p_car_number)] =
                p_car_state.get("spring_brake_cylinder_pressure", 0.0); // SpringBrake.SBP
        p_r_result[vformat("eimp_pn%d_cp", p_car_number)] =
                p_car_state.get("brake_control_pipe_pressure", 0.0); // CntrlPipePress
        p_r_result[vformat("eimp_pn%d_rp", p_car_number)] =
                p_car_state.get("brake_reservoir_pressure", 0.0); // GetBRP()
        // (TotalMass - Mred) * 0.001, in tonnes (Train.cpp:8679)
        p_r_result[vformat("eimp_pn%d_mass", p_car_number)] = _evaluate(
                Variant::OP_DIVIDE,
                _evaluate(
                        Variant::OP_SUBTRACT, p_car_state.get("mass_total", 0.0), p_car_state.get("mass_reduced", 0.0)),
                Units::KILOGRAMS_PER_TONNE);
        p_r_result[vformat("brakes_%d_spring_active", p_car_number)] =
                p_car_state.get("spring_brake_braking", false); // IsActive
        p_r_result[vformat("brakes_%d_spring_shutoff", p_car_number)] =
                p_car_state.get("spring_brake_shut_off", false); // ShuttOff
        const bool doors_left = double(p_car_state.get("doors_left_position", 0.0)) > 0.0;
        const bool doors_right = double(p_car_state.get("doors_right_position", 0.0)) > 0.0;
        p_r_result[vformat("doors_%d", p_car_number)] = doors_left || doors_right;
        p_r_result[vformat("doors_l_%d", p_car_number)] = doors_left;
        p_r_result[vformat("doors_r_%d", p_car_number)] = doors_right;
        p_r_result[vformat("doorstep_l_%d", p_car_number)] =
                double(p_car_state.get("doors_left_step_position", 0.0)) > 0.0;
        p_r_result[vformat("doorstep_r_%d", p_car_number)] =
                double(p_car_state.get("doors_right_step_position", 0.0)) > 0.0;
        p_r_result[vformat("car_name%d", p_car_number)] =
                vehicles->vehicle_get_name(p_car); // p->name(), Train.cpp:8688
        // the unit and the last letter of the vehicle's type (Train.cpp:895, 8687-8688)
        p_r_result[vformat("code_%d", p_car_number)] =
                vformat("%d%s", p_unit_number, rail_vehicles->vehicle_get_type_name(p_car).right(1));
        p_r_result[vformat("slip_%d", p_car_number)] = p_car_state.get("slipping_wheels", false);
    }

    void MaszynaPythonScreenState::_compose_unit(
            Dictionary &p_r_result, const Dictionary &p_neutral, const Dictionary &p_car_state,
            const int p_unit_number) {
        if (p_car_state.has(COLLECTOR_KEY)) {
            const String first = vformat("eimp_u%d_pf", p_unit_number);
            const String second = vformat("eimp_u%d_pr", p_unit_number);
            p_r_result[first] = _current(p_r_result, p_neutral, first).booleanize() ||
                                p_car_state.get("current_collector_pantograph_first_active", false).booleanize();
            p_r_result[second] = _current(p_r_result, p_neutral, second).booleanize() ||
                                 p_car_state.get("current_collector_pantograph_second_active", false).booleanize();
        }
        // CompressorStart is never automatic here - the wrapper does not set it
        const String allowed = vformat("eimp_u%d_comp_a", p_unit_number);
        p_r_result[allowed] = _current(p_r_result, p_neutral, allowed).booleanize() ||
                              p_car_state.get("compressor_allowed", false).booleanize();
    }

    void MaszynaPythonScreenState::_compose_compressor(
            Dictionary &p_r_result, const Dictionary &p_neutral, const RID &p_car, const Dictionary &p_car_state,
            const int p_index, CarCounts &p_r_counts) {
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        const Ref<RailVehicleBrake> brake =
                rail_vehicles->vehicle_component_get(p_car, RailVehicleComponentType::COMPONENT_BRAKES);
        if (brake.is_null() || !(brake->get_compressor_speed() > COMPRESSOR_SPEED_THRESHOLD)) {
            return;
        }
        if (p_r_counts.unit_number <= EIM_CAR_COUNT) {
            const String working = vformat("eimp_u%d_comp_w", p_r_counts.unit_number);
            p_r_result[working] = _current(p_r_result, p_neutral, working).booleanize() ||
                                  p_car_state.get("compressor_enabled", false).booleanize();
        }
        p_r_counts.compressors += 1;
        const int compressors = p_r_counts.compressors;
        p_r_result[vformat("compressors_%d_allow", compressors)] = p_car_state.get("compressor_allowed", false);
        p_r_result[vformat("compressors_%d_work", compressors)] = p_car_state.get("compressor_enabled", false);
        p_r_result[vformat("compressors_%d_car_no", compressors)] = p_index;
    }

    void MaszynaPythonScreenState::_compose_powered_car(
            Dictionary &p_r_result, const Dictionary &p_neutral, const Dictionary &p_car_state,
            const int p_powered_number, const bool p_induction) {
        if (p_induction) {
            _compose_induction_car(p_r_result, p_neutral, p_car_state, p_powered_number);
        } else {
            _compose_diesel_car(p_r_result, p_car_state, p_powered_number);
        }
        p_r_result[vformat("eimp_c%d_ms", p_powered_number)] = p_car_state.get("main_switch_enabled", false); // Mains
        p_r_result[vformat("eimp_c%d_cv", p_powered_number)] =
                p_car_state.get("battery_voltage", 0.0); // BatteryVoltage
        p_r_result[vformat("eimp_c%d_fuse", p_powered_number)] = p_car_state.get("fuse_active", false);     // FuseFlag
        p_r_result[vformat("eimp_c%d_batt", p_powered_number)] = p_car_state.get("battery_enabled", false); // Battery
        p_r_result[vformat("eimp_c%d_conv", p_powered_number)] =
                p_car_state.get("converter_enabled", false); // ConverterFlag
        p_r_result[vformat("eimp_c%d_heat", p_powered_number)] = p_car_state.get("heating_enabled", false); // Heating
    }

    void MaszynaPythonScreenState::_compose_diesel_car(
            Dictionary &p_r_result, const Dictionary &p_car_state, const int p_powered_number) {
        p_r_result[vformat("diesel_param_%d_enrot", p_powered_number)] = _evaluate(
                Variant::OP_MULTIPLY, p_car_state.get("engine_rpm_count", 0.0),
                Units::SECONDS_PER_MINUTE); // enrot * 60
        p_r_result[vformat("diesel_param_%d_nrot", p_powered_number)] =
                p_car_state.get("wheel_rotation_speed_rps", 0.0); // nrot
        p_r_result[vformat("diesel_param_%d_fill_real", p_powered_number)] =
                p_car_state.get("diesel_fill", 0.0); // dizel_fill
        p_r_result[vformat("diesel_param_%d_oil_press", p_powered_number)] =
                p_car_state.get("oil_pump_pressure", 0.0); // OilPump.pressure
        p_r_result[vformat("diesel_param_%d_fill_des", p_powered_number)] =
                p_car_state.get("diesel_fill_desired", 0.0); // RList[MainCtrlPos].R
        p_r_result[vformat("diesel_param_%d_clutch_des", p_powered_number)] =
                p_car_state.get("diesel_clutch_desired", 0.0); // RList[MainCtrlPos].Mn
        p_r_result[vformat("diesel_param_%d_clutch_real", p_powered_number)] =
                p_car_state.get("diesel_clutch_engagement", 0.0); // dizel_engage
        p_r_result[vformat("diesel_param_%d_water_temp", p_powered_number)] =
                p_car_state.get("diesel_water_temperature", 0.0); // dizel_heat.Twy
        p_r_result[vformat("diesel_param_%d_engine_temp", p_powered_number)] =
                p_car_state.get("diesel_engine_temperature", 0.0); // dizel_heat.Ts
        p_r_result[vformat("diesel_param_%d_retarder_fill", p_powered_number)] =
                p_car_state.get("diesel_retarder_fill", 0.0); // hydro_R_Fill
    }

    void MaszynaPythonScreenState::_compose_induction_car(
            Dictionary &p_r_result, const Dictionary &p_neutral, const Dictionary &p_car_state,
            const int p_powered_number) {
        const double force = p_car_state.get("force_max", 0.0); // eimv[eimv_Fmax]
        const double force_share = force / MAX(double(p_car_state.get("force_full", 0.0)), 1.0);
        const double total_current = p_car_state.get("total_current", 0.0); // Itot
        p_r_result[vformat("eimp_c%d_fr", p_powered_number)] = force;
        p_r_result[vformat("eimp_c%d_frt", p_powered_number)] = MAX(force, 0.0);
        p_r_result[vformat("eimp_c%d_frb", p_powered_number)] = -MIN(force, 0.0);
        p_r_result[vformat("eimp_c%d_pr", p_powered_number)] = force_share;
        p_r_result[vformat("eimp_c%d_prt", p_powered_number)] = MAX(force_share, 0.0);
        p_r_result[vformat("eimp_c%d_prb", p_powered_number)] = -MIN(force_share, 0.0);
        p_r_result[vformat("eimp_c%d_im", p_powered_number)] = p_car_state.get("field_current", 0.0); // eimv[eimv_If]
        p_r_result[vformat("eimp_c%d_vm", p_powered_number)] = p_car_state.get("motor_voltage", 0.0); // eimv[eimv_U]
        p_r_result[vformat("eimp_c%d_ihv", p_powered_number)] = total_current;
        p_r_result[vformat("eimp_c%d_uhv", p_powered_number)] = p_car_state.get("engine_voltage", 0.0); // EngineVoltage
        p_r_result["eimp_t_itothv"] =
                _evaluate(Variant::OP_ADD, _current(p_r_result, p_neutral, "eimp_t_itothv"), total_current);
    }

    void MaszynaPythonScreenState::_compose_inverters(
            Dictionary &p_r_result, const Dictionary &p_car_state, const int p_induction_car) {
        const Array inverters = p_car_state.get("inverters", Array());
        p_r_result[vformat("eimp_c%d_invno", p_induction_car)] = inverters.size(); // InvertersNo
        for (int64_t index = 0; index < inverters.size(); ++index) {
            const RailVehicleInverter *inverter =
                    Object::cast_to<RailVehicleInverter>(static_cast<Object *>(inverters[index]));
            if (inverter == nullptr) {
                continue;
            }
            const String prefix = vformat("eimp_c%d_inv%d_", p_induction_car, index + 1);
            p_r_result[prefix + String("act")] = inverter->get_active();  // IsActive
            p_r_result[prefix + String("error")] = inverter->get_error(); // Error
            p_r_result[prefix + String("allow")] = inverter->get_allow(); // Activate
        }
    }

    bool MaszynaPythonScreenState::_is_induction_car(const RID &p_car) {
        VehicleServer *vehicles = VehicleServer::get_instance();
        const Ref<RailVehicleElectricInductionEngine> induction_engine =
                vehicles->vehicle_component_get(p_car, VehicleComponentType::COMPONENT_ENGINE);
        return induction_engine.is_valid() && induction_engine->get_max_power() > INDUCTION_POWER_THRESHOLD;
    }

    bool MaszynaPythonScreenState::_coupled_for_good(const RID &p_car, const RID &p_next) {
        const RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        return rail_vehicles
                ->vehicle_get_coupled(
                        p_car, RailVehicleController::COUPLER_END_FRONT, RailVehicleController::COUPLING_FLAG_PERMANENT)
                .has(p_next);
    }

    void MaszynaPythonScreenState::_compose_world(Dictionary &p_r_result, const SimulationServer *p_simulation) {
        const auto seconds = static_cast<int64_t>(p_simulation->get_time_of_day() * Units::SECONDS_PER_HOUR);
        p_r_result["hours"] = seconds / Units::SECONDS_PER_HOUR;
        p_r_result["minutes"] = seconds / Units::SECONDS_PER_MINUTE % Units::MINUTES_PER_HOUR;
        p_r_result["seconds"] = seconds % Units::SECONDS_PER_MINUTE;
        p_r_result["air_temperature"] = p_simulation->get_air_temperature();
        p_r_result["light_level"] = p_simulation->get_light_level();
    }

    int64_t MaszynaPythonScreenState::_light_bits(const Dictionary &p_state, const String &p_end) {
        int64_t bits = 0;
        for (const LightBit &light: LIGHT_BITS) {
            if (p_state.get(vformat("lights_%s_%s", p_end, light.lamp), false).booleanize()) {
                bits |= light.bit;
            }
        }
        return bits;
    }

    /// The lamps at the end of an outermost vehicle of the train that has nothing coupled to it
    /// (iLights[] of the train's end vehicle, by its own direction, Train.cpp:735-740)
    int64_t MaszynaPythonScreenState::_outer_light_bits(const RID &p_end_vehicle) {
        VehicleServer *vehicles = VehicleServer::get_instance();
        const RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        const TypedArray<RID> beyond_front = rail_vehicles->vehicle_get_coupled(
                p_end_vehicle, RailVehicleController::COUPLER_END_FRONT, RailVehicleController::COUPLING_FLAG_COUPLER);
        const String outer = !beyond_front.is_empty() && RID(beyond_front.front()) == p_end_vehicle ? "front" : "rear";
        return _light_bits(vehicles->vehicle_dump_state(p_end_vehicle), outer);
    }

    String MaszynaPythonScreenState::_to_ascii(const String &p_text) {
        String ascii = p_text;
        for (int64_t index = 0; index < ascii.length(); ++index) {
            ascii[index] = windows1250::to_ascii_letter(ascii[index]);
        }
        return ascii;
    }

    Dictionary MaszynaPythonScreenState::timetable_state(const RID &p_vehicle) {
        Dictionary result;
        result["trainnumber"] = NO_TRAIN;
        result["traincategory"] = "";
        result["trainname"] = "";
        result["train_brakingmassratio"] = 0.0;
        result["train_enginetype"] = "";
        result["train_engineload"] = 0.0;
        result["train_stationfrom"] = "";
        result["train_stationto"] = "";
        result["train_stationindex"] = 0;
        result["train_stationcount"] = 0;
        result["train_stationstart"] = 0;
        const RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        const StationServer *stations = StationServer::get_instance();
        if (rail_vehicles == nullptr || stations == nullptr) {
            return result;
        }
        const RID trainset = p_vehicle.is_valid() ? rail_vehicles->vehicle_get_trainset(p_vehicle) : RID();
        const RID run = trainset.is_valid() ? stations->run_find_by_trainset(trainset) : RID();
        if (!run.is_valid()) {
            return result;
        }
        const RID timetable = stations->run_get_timetable(run);
        const double offset = stations->run_get_offset(run);
        const int count = stations->timetable_get_entry_count(timetable);
        const int current_entry = stations->run_get_current_entry(run);
        const RID origin = stations->timetable_get_origin(timetable);
        const RID destination = stations->timetable_get_destination(timetable);
        const bool reached = current_entry < count &&
                             (stations->run_entry_get_actual_arrival(run, current_entry) != StationServer::NO_TIME ||
                              stations->run_entry_get_actual_departure(run, current_entry) != StationServer::NO_TIME);
        result["trainnumber"] = stations->timetable_get_train_name(timetable);
        result["traincategory"] = stations->timetable_get_train_category(timetable);
        result["trainname"] = stations->timetable_get_train_label(timetable);
        result["train_brakingmassratio"] = stations->timetable_get_required_brake_ratio(timetable);
        result["train_enginetype"] = stations->timetable_get_required_locomotive(timetable);
        result["train_engineload"] = stations->timetable_get_required_mass(timetable);
        result["train_stationfrom"] = origin.is_valid() ? stations->station_get_name(origin) : String();
        result["train_stationto"] = destination.is_valid() ? stations->station_get_name(destination) : String();
        result["train_stationcount"] = count;
        result["train_stationstart"] = current_entry + 1;
        result["train_stationindex"] = current_entry + 1 + (reached ? 1 : 0);
        for (int entry = 0; entry < count; ++entry) {
            _compose_station(result, timetable, offset, entry);
        }
        return result;
    }

    void MaszynaPythonScreenState::_compose_station(
            Dictionary &p_r_result, const RID &p_timetable, const double p_offset, const int p_entry) {
        const StationServer *stations = StationServer::get_instance();
        const String station = vformat("train_station%d_", p_entry + 1);
        const Dictionary extra = stations->timetable_entry_get_extra(p_timetable, p_entry);
        p_r_result[station + String("name")] =
                stations->station_get_name(stations->timetable_entry_get_station(p_timetable, p_entry));
        p_r_result[station + String("fclt")] = _to_ascii(extra.get(EXTRA_FACILITIES, ""));
        p_r_result[station + String("lctn")] = stations->timetable_entry_get_kilometre(p_timetable, p_entry);
        p_r_result[station + String("vmax")] = stations->timetable_entry_get_speed_limit(p_timetable, p_entry);
        p_r_result[station + String("tracks")] = stations->timetable_entry_get_track_count(p_timetable, p_entry);
        for (const bool arrival: {true, false}) {
            const double hours = _shifted(
                    arrival ? stations->timetable_entry_get_arrival(p_timetable, p_entry)
                            : stations->timetable_entry_get_departure(p_timetable, p_entry),
                    p_offset);
            const double minutes = Math::snapped(hours * MINUTES_PER_HOUR, MINUTE_PRECISION);
            const auto hour = static_cast<int64_t>(Math::floor(minutes / MINUTES_PER_HOUR));
            const String time = arrival ? "a" : "d";
            p_r_result[station + time + String("h")] = hours >= 0.0 ? Variant(hour) : Variant(NO_HOUR);
            p_r_result[station + time + String("m")] =
                    hours >= 0.0 ? Variant(minutes - (static_cast<double>(hour) * MINUTES_PER_HOUR))
                                 : Variant(NO_MINUTE);
        }
    }
} // namespace godot
