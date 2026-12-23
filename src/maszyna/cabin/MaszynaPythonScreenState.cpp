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
    namespace {
        /// Original key -> key of the occupied vehicle's state holding the same Mover field
        /// (Train.cpp:711-805; every pair checked against the getter behind the state key)
        const char *const STATE_KEYS[][2] = {
                {"cabactive", "cabin"},                            // CabActive
                {"battery", "power24_available"},                  // Power24vIsAvailable
                {"converter", "power110_available"},               // Power110vIsAvailable
                {"direction", "direction"},                        // DirActive
                {"speedctrl", "speed_control_selected_velocity"},  // SpeedCtrlValue
                {"speedctrlpower", "speed_control_desired_power"}, // SpeedCtrlUnit.DesiredPower
                {"speedctrlactive", "speed_control_active"},       // SpeedCtrlUnit.IsActive
                {"speedctrlstandby", "speed_control_standby"},     // SpeedCtrlUnit.Standby
                {"new_speed", "speed_control_set_velocity"},       // NewSpeed
                {"brake_delay_flag", "brake_delay_setting"},       // BrakeDelayFlag
                {"brake_op_mode_flag", "brake_operation_mode"},    // BrakeOpModeFlag
                {"emergency_brake", "alarm_chain_pulled"},         // AlarmChainFlag
                {"ca", "vigilance_blinking"},                      // SecuritySystem.is_vigilance_blinking()
                {"shp", "cabsignal_blinking"},                     // SecuritySystem.is_cabsignal_blinking()
                {"radio", "radio_enabled"},                        // Radio
                {"radio_channel", "radio_channel"},                //
                {"radio_volume", "radio_volume"},                  // TTrain::m_radiovolume
                {"distance_counter", "distance_counter"},          // TTrain::m_distancecounter
                {"pipelock", "main_pipe_locked"},                  // LockPipe
                {"door_lock", "doors_lock_enabled"},               // Doors.lock_enabled
                {"door_step", "doors_step_enabled"},               // Doors.step_enabled
                {"door_permit_left", "doors_left_open_permit"},    // Doors.instances[left].open_permit
                {"door_permit_right", "doors_right_open_permit"},  // Doors.instances[right].open_permit
                {"slipping_wheels", "slipping_wheels"},            // SlippingWheels
                {"sanding", "sand_active"},                        // SandDose
                {"odometer", "total_distance"},                    // DistCounter
                {"epfuse", "dcemued_ep_fuse"},                     // EpFuse
        };
        /// Original key -> key of the controlled vehicle's state (mvControlled - the powered car of a
        /// multiple unit, TDynamicObject::FindPowered(), DynObj.cpp:7772)
        const char *const CONTROLLED_STATE_KEYS[][2] = {
                {"linebreaker", "main_switch_enabled"},                        // Mains
                {"converter_overload", "converter_overload"},                  // ConvOvldFlag
                {"compress", "compressor_enabled"},                            // CompressorFlag
                {"mainctrl_pos", "controller_main_position"},                  // MainCtrlPos
                {"main_ctrl_actual_pos", "controller_main_actual_position"},   // MainCtrlActualPos
                {"scndctrl_pos", "controller_second_position"},                // ScndCtrlPos
                {"scnd_ctrl_actual_pos", "controller_second_actual_position"}, // ScndCtrlActualPos
                {"brakectrl_pos", "brake_controller_position"},                // fBrakeCtrlPos
                {"localbrake_pos", "brake_local_position_normalized"},         // LocalBrakePosA
                {"fuse", "fuse_active"},                                       // FuseFlag
        };
        /// TMoverParameters::light bits (MOVER.h:188) of the lamps the state carries
        struct LightBit {
                const char *lamp;
                int64_t bit;
        };
        const LightBit LIGHT_BITS[] = {
                {"headlight_left_enabled", 1 << 0},  {"redmarker_left_enabled", 1 << 1},
                {"headlight_upper_enabled", 1 << 2}, {"headlight_right_enabled", 1 << 4},
                {"redmarker_right_enabled", 1 << 5},
        };
        /// Train.cpp:765 dir_brake / :772 indir_brake - a control pressure that counts as braking
        constexpr double BRAKE_PRESSURE_THRESHOLD = 0.2;
        /// Train.cpp:762 dir_brake - the share of electrodynamic braking (fEIMParams[0][5]) that counts
        constexpr double ED_BRAKE_SHARE_THRESHOLD = 0.01;
        /// Train.cpp:8699 - a compressor that turns
        constexpr double COMPRESSOR_SPEED_THRESHOLD = 0.00001;
        /// Train.cpp:858, 8707 eimc[eimc_p_Pmax] > 1 - an induction motor car with power of its own
        constexpr double INDUCTION_POWER_THRESHOLD = 1.0;
        /// A pantograph carrier publishes its collector (EnginePowerSource.SourceType == CurrentCollector)
        const char *const COLLECTOR_KEY = "current_collector_pantograph_first_active";
        /// The train of a trainset running no timetable (PythonScreenState.NO_TRAIN)
        const char *const NO_TRAIN = "none";
        /// The precision a planned time's minutes are given with (PythonScreenState.MINUTE_PRECISION)
        constexpr double MINUTE_PRECISION = 0.001;
        /// MaszynaDriverTimetable.HOURS_PER_DAY and MINUTES_PER_HOUR
        constexpr double HOURS_PER_DAY = 24.0;
        constexpr double MINUTES_PER_HOUR = 60.0;
        /// TMTableLine's defaults (PythonScreenState.STATION_FIELDS "ah" and "am", mtable.h:28-38)
        constexpr int64_t NO_HOUR = -1;
        constexpr double NO_MINUTE = -1.0;
        /// MaszynaTimetableFactory.EXTRA_FACILITIES
        const char *const EXTRA_FACILITIES = "facilities";
    } // namespace

    /// MaszynaDriverTimetable.shifted(): a planned time [h] moved by the run's offset, within the day
    static double shifted(const double p_hours, const double p_offset) {
        return p_hours < 0.0 ? p_hours : Math::fposmod(p_hours + p_offset, HOURS_PER_DAY);
    }

    /// A Variant operator as GDScript applies it: the types of the values decide the result's
    static Variant evaluate(const Variant::Operator p_operator, const Variant &p_left, const Variant &p_right) {
        Variant result;
        bool valid = false;
        Variant::evaluate(p_operator, p_left, p_right, result, valid);
        return result;
    }

    /// The value of a key as the composed state has it so far: the change, else the neutral one
    static Variant current(const Dictionary &p_changes, const Dictionary &p_neutral, const String &p_key) {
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
        if (!p_vehicle.is_valid() || cabins == nullptr || vehicles == nullptr || rail_vehicles == nullptr ||
            simulation == nullptr) {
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
        for (const auto &pair: STATE_KEYS) {
            if (state.has(pair[1])) {
                result[pair[0]] = state[pair[1]];
            }
        }
        for (const auto &pair: CONTROLLED_STATE_KEYS) {
            if (controlled.has(pair[1])) {
                result[pair[0]] = controlled[pair[1]];
            }
        }
        result["master"] = state.get("cabin_master", false);
        const RID driver_cabin = rail_vehicles->vehicle_get_driver_cabin(p_vehicle);
        const RailVehicleCabinKind::Kind cabin_kind = rail_vehicles->cabin_get_kind(driver_cabin);
        // Train.cpp:8684 - CabOccupied: 1 the front cab, -1 the rear one, 0 the machine room or nobody
        int64_t cab = 0;
        if (cabin_kind == RailVehicleCabinKind::RAIL_VEHICLE_CABIN_FRONT) {
            cab = 1;
        } else if (cabin_kind == RailVehicleCabinKind::RAIL_VEHICLE_CABIN_REAR) {
            cab = -1;
        }
        result["cab"] = cab;
        // Train.cpp:783-790 - the cab's generic toggles, with universal3 standing for the instrument light
        if (driver_cabin.is_valid()) {
            const Ref<CabinState> cab_state = cabins->get_cabin_state(driver_cabin);
            if (cab_state.is_valid()) {
                for (int index = 0; index < UNIVERSAL_COUNT; ++index) {
                    const String key = vformat("universal%d", index);
                    result[key] = cab_state->get_value(StringName(key), false).booleanize();
                }
            }
        }
        result["universal3"] = cabins->cabin_get_instrument_light_enabled(driver_cabin); // InstrumentLightActive
        result["mainctrl_pos_count"] = config.get("main_controller_position_max", 0);    // MainCtrlPosNo
        result["velocity"] = Math::abs(double(state.get("speed", 0.0)));                 // abs(Vel), km/h
        result["manual_brake"] = double(state.get("brake_manual_position", 0)) > 0;
        result["tractionforce"] = Math::abs(double(state.get("tractive_force", 0.0))); // abs(mvOccupied->Ft)
        result["voltage"] = Math::abs(double(controlled.get("engine_voltage", 0.0)));  // abs(EngineVoltage)
        result["im"] = Math::abs(double(controlled.get("motor_current", 0.0)));        // abs(Im)
        // Train.cpp:717-718 and fHVoltage (Train.cpp:8617-8626)
        const double main_countdown = controlled.get("main_switch_time", 0.0); // MainsInitTimeCountdown
        result["main_init"] =
                main_countdown < double(controlled_config.get("main_init_time", 0.0)) && main_countdown > 0.0;
        result["main_ready"] = !controlled.get("main_switch_enabled", false).booleanize() &&
                               double(controlled.get("high_voltage_gauge", 0.0)) > 0.0 && main_countdown <= 0.0;
        // the train row (Train.cpp:8778-8787): the occupied vehicle's power, the controlled one's force
        const double power_share = state.get("eimic_real", 0.0);
        const double force_full = controlled.get("force_full", 0.0);
        const double traction_share = MAX(power_share, 0.0);
        const double braking_share = -MIN(power_share, 0.0);
        result["eimp_t_pd"] = power_share;
        result["eimp_t_pdt"] = traction_share;
        result["eimp_t_pdb"] = braking_share;
        result["eimp_t_fdt"] = traction_share * force_full;
        result["eimp_t_fdb"] = braking_share * force_full;
        result["eimp_t_fd"] = (traction_share * force_full) - (braking_share * force_full);
        result["dir_brake"] = double(controlled.get("brake_control_pressure", 0.0)) > BRAKE_PRESSURE_THRESHOLD ||
                              braking_share > ED_BRAKE_SHARE_THRESHOLD;
        // GetEDBCP() is 0 for every brake but TLSt and TEStED, which is the original's typeid test
        result["indir_brake"] = double(state.get("brake_edb_cylinder_pressure", 0.0)) > BRAKE_PRESSURE_THRESHOLD;
        result["pantpress"] = Math::abs(double(pantograph_unit.get("current_collector_pantograph_tank_pressure", 0.0)));
        result["pant_compressor"] = pantograph_unit.get("current_collector_pantograph_compressor_enabled", false);
        result["traction_voltage"] = Math::abs(double(pantograph_unit.get("current_collector_voltage", 0.0)));
        // mvOccupied->EnergyMeter (Train.cpp:810-811)
        result["power_drawn"] = state.get("power_drawn", 0.0);
        result["power_returned"] = state.get("power_returned", 0.0);
        result["lights_front"] = _light_bits(state, "front");
        result["lights_rear"] = _light_bits(state, "rear");

        // TTrain::Update(), Train.cpp:8644-8768 - the cars under control, from the end the occupied
        // cab faces (GetFirstDynamic(CabOccupied < 0 ? rear : front, control))
        const RailVehicleController::CouplerEnd cab_end = cabin_kind == RailVehicleCabinKind::RAIL_VEHICLE_CABIN_REAR
                                                                  ? RailVehicleController::COUPLER_END_REAR
                                                                  : RailVehicleController::COUPLER_END_FRONT;
        // Train.cpp:727-745 - the lamps at the outer ends of the train, its front the way the cab faces
        const TypedArray<RID> trainset =
                rail_vehicles->vehicle_get_coupled(p_vehicle, cab_end, RailVehicleController::COUPLING_FLAG_COUPLER);
        // Train.cpp:930 - the driver's fLength, its trainset's vehicles end to end (Driver.cpp:2771)
        const RID vehicle_trainset = rail_vehicles->vehicle_get_trainset(p_vehicle);
        if (vehicle_trainset.is_valid()) {
            result["train_length"] = rail_vehicles->trainset_get_length(vehicle_trainset);
        }
        if (!trainset.is_empty()) {
            result["lights_train_front"] = _outer_light_bits(trainset.front());
            result["lights_train_rear"] = _outer_light_bits(trainset.back());
        }
        const TypedArray<RID> cars =
                rail_vehicles->vehicle_get_coupled(p_vehicle, cab_end, RailVehicleController::COUPLING_FLAG_CONTROL);
        int powered = 0;
        int induction_cars = 0;
        int unit_number = 1;
        int compressors = 0;
        const int car_count = MIN(static_cast<int>(cars.size()), CAR_COUNT);
        for (int index = 0; index < car_count; ++index) {
            const RID car = cars[index];
            const Dictionary car_state = vehicles->vehicle_dump_state(car);
            const int car_number = index + 1;
            result[vformat("eimp_pn%d_bc", car_number)] = car_state.get("brake_air_pressure", 0.0); // BrakePress
            result[vformat("eimp_pn%d_bp", car_number)] = car_state.get("pipe_pressure", 0.0);      // PipePress
            result[vformat("eimp_pn%d_sp", car_number)] = car_state.get("feed_pipe_pressure", 0.0); // ScndPipePress
            result[vformat("eimp_pn%d_spring", car_number)] =
                    car_state.get("spring_brake_cylinder_pressure", 0.0); // SpringBrake.SBP
            result[vformat("eimp_pn%d_cp", car_number)] =
                    car_state.get("brake_control_pipe_pressure", 0.0); // CntrlPipePress
            result[vformat("eimp_pn%d_rp", car_number)] = car_state.get("brake_reservoir_pressure", 0.0); // GetBRP()
            // (TotalMass - Mred) * 0.001, in tonnes (Train.cpp:8679)
            result[vformat("eimp_pn%d_mass", car_number)] = evaluate(
                    Variant::OP_DIVIDE,
                    evaluate(
                            Variant::OP_SUBTRACT, car_state.get("mass_total", 0.0), car_state.get("mass_reduced", 0.0)),
                    Units::KILOGRAMS_PER_TONNE);
            result[vformat("brakes_%d_spring_active", car_number)] =
                    car_state.get("spring_brake_braking", false); // IsActive
            result[vformat("brakes_%d_spring_shutoff", car_number)] =
                    car_state.get("spring_brake_shut_off", false); // ShuttOff
            const bool doors_left = double(car_state.get("doors_left_position", 0.0)) > 0.0;
            const bool doors_right = double(car_state.get("doors_right_position", 0.0)) > 0.0;
            result[vformat("doors_%d", car_number)] = doors_left || doors_right;
            result[vformat("doors_l_%d", car_number)] = doors_left;
            result[vformat("doors_r_%d", car_number)] = doors_right;
            result[vformat("doorstep_l_%d", car_number)] = double(car_state.get("doors_left_step_position", 0.0)) > 0.0;
            result[vformat("doorstep_r_%d", car_number)] =
                    double(car_state.get("doors_right_step_position", 0.0)) > 0.0;
            result[vformat("car_name%d", car_number)] = vehicles->vehicle_get_name(car); // p->name(), Train.cpp:8688
            // the unit and the last letter of the vehicle's type (Train.cpp:895, 8687-8688)
            result[vformat("code_%d", car_number)] =
                    vformat("%d%s", unit_number, rail_vehicles->vehicle_get_type_name(car).right(1));
            result[vformat("slip_%d", car_number)] = car_state.get("slipping_wheels", false);
            if (unit_number <= EIM_CAR_COUNT) {
                if (car_state.has(COLLECTOR_KEY)) {
                    const String first = vformat("eimp_u%d_pf", unit_number);
                    const String second = vformat("eimp_u%d_pr", unit_number);
                    result[first] = current(result, p_neutral, first).booleanize() ||
                                    car_state.get("current_collector_pantograph_first_active", false).booleanize();
                    result[second] = current(result, p_neutral, second).booleanize() ||
                                     car_state.get("current_collector_pantograph_second_active", false).booleanize();
                }
                // CompressorStart is never automatic here - the wrapper does not set it
                const String allowed = vformat("eimp_u%d_comp_a", unit_number);
                result[allowed] = current(result, p_neutral, allowed).booleanize() ||
                                  car_state.get("compressor_allowed", false).booleanize();
            }
            const Ref<RailVehicleBrake> brake =
                    rail_vehicles->vehicle_component_get(car, RailVehicleComponentType::COMPONENT_BRAKES);
            if (brake.is_valid() && brake->get_compressor_speed() > COMPRESSOR_SPEED_THRESHOLD) {
                if (unit_number <= EIM_CAR_COUNT) {
                    const String working = vformat("eimp_u%d_comp_w", unit_number);
                    result[working] = current(result, p_neutral, working).booleanize() ||
                                      car_state.get("compressor_enabled", false).booleanize();
                }
                compressors += 1;
                result[vformat("compressors_%d_allow", compressors)] = car_state.get("compressor_allowed", false);
                result[vformat("compressors_%d_work", compressors)] = car_state.get("compressor_enabled", false);
                result[vformat("compressors_%d_car_no", compressors)] = index;
            }
            const int64_t engine_type = car_state.get("engine_type", RailVehicleEngine::NONE);
            const Ref<RailVehicleElectricInductionEngine> induction_engine =
                    vehicles->vehicle_component_get(car, VehicleComponentType::COMPONENT_ENGINE);
            const bool induction =
                    induction_engine.is_valid() && induction_engine->get_max_power() > INDUCTION_POWER_THRESHOLD;
            // an induction motor car with power (Train.cpp:8707); the diesels by their engine type (Train.cpp:8728)
            if (powered < EIM_CAR_COUNT && (induction || engine_type == RailVehicleEngine::DIESEL ||
                                            engine_type == RailVehicleEngine::DIESEL_ELECTRIC)) {
                const int powered_number = powered + 1;
                if (!induction) {
                    result[vformat("diesel_param_%d_enrot", powered_number)] = evaluate(
                            Variant::OP_MULTIPLY, car_state.get("engine_rpm_count", 0.0),
                            Units::SECONDS_PER_MINUTE); // enrot * 60
                    result[vformat("diesel_param_%d_nrot", powered_number)] =
                            car_state.get("wheel_rotation_speed_rps", 0.0); // nrot
                    result[vformat("diesel_param_%d_fill_real", powered_number)] =
                            car_state.get("diesel_fill", 0.0); // dizel_fill
                    result[vformat("diesel_param_%d_oil_press", powered_number)] =
                            car_state.get("oil_pump_pressure", 0.0); // OilPump.pressure
                    result[vformat("diesel_param_%d_fill_des", powered_number)] =
                            car_state.get("diesel_fill_desired", 0.0); // RList[MainCtrlPos].R
                    result[vformat("diesel_param_%d_clutch_des", powered_number)] =
                            car_state.get("diesel_clutch_desired", 0.0); // RList[MainCtrlPos].Mn
                    result[vformat("diesel_param_%d_clutch_real", powered_number)] =
                            car_state.get("diesel_clutch_engagement", 0.0); // dizel_engage
                    result[vformat("diesel_param_%d_water_temp", powered_number)] =
                            car_state.get("diesel_water_temperature", 0.0); // dizel_heat.Twy
                    result[vformat("diesel_param_%d_engine_temp", powered_number)] =
                            car_state.get("diesel_engine_temperature", 0.0); // dizel_heat.Ts
                    result[vformat("diesel_param_%d_retarder_fill", powered_number)] =
                            car_state.get("diesel_retarder_fill", 0.0); // hydro_R_Fill
                } else {
                    // Train.cpp:8712-8723 - an induction motor car's forces, currents and voltages
                    const double force = car_state.get("force_max", 0.0); // eimv[eimv_Fmax]
                    const double force_share = force / MAX(double(car_state.get("force_full", 0.0)), 1.0);
                    const double total_current = car_state.get("total_current", 0.0); // Itot
                    result[vformat("eimp_c%d_fr", powered_number)] = force;
                    result[vformat("eimp_c%d_frt", powered_number)] = MAX(force, 0.0);
                    result[vformat("eimp_c%d_frb", powered_number)] = -MIN(force, 0.0);
                    result[vformat("eimp_c%d_pr", powered_number)] = force_share;
                    result[vformat("eimp_c%d_prt", powered_number)] = MAX(force_share, 0.0);
                    result[vformat("eimp_c%d_prb", powered_number)] = -MIN(force_share, 0.0);
                    result[vformat("eimp_c%d_im", powered_number)] =
                            car_state.get("field_current", 0.0); // eimv[eimv_If]
                    result[vformat("eimp_c%d_vm", powered_number)] =
                            car_state.get("motor_voltage", 0.0); // eimv[eimv_U]
                    result[vformat("eimp_c%d_ihv", powered_number)] = total_current;
                    result[vformat("eimp_c%d_uhv", powered_number)] =
                            car_state.get("engine_voltage", 0.0); // EngineVoltage
                    result["eimp_t_itothv"] =
                            evaluate(Variant::OP_ADD, current(result, p_neutral, "eimp_t_itothv"), total_current);
                }
                result[vformat("eimp_c%d_ms", powered_number)] = car_state.get("main_switch_enabled", false); // Mains
                result[vformat("eimp_c%d_cv", powered_number)] =
                        car_state.get("battery_voltage", 0.0); // BatteryVoltage
                result[vformat("eimp_c%d_fuse", powered_number)] = car_state.get("fuse_active", false);     // FuseFlag
                result[vformat("eimp_c%d_batt", powered_number)] = car_state.get("battery_enabled", false); // Battery
                result[vformat("eimp_c%d_conv", powered_number)] =
                        car_state.get("converter_enabled", false); // ConverterFlag
                result[vformat("eimp_c%d_heat", powered_number)] = car_state.get("heating_enabled", false); // Heating
                powered = powered_number;
            }
            // Train.cpp:856-870 - the inverters of each induction motor car with power, numbered apart
            // from the diesels
            if (induction_cars < EIM_CAR_COUNT && induction) {
                induction_cars += 1;
                const Array inverters = car_state.get("inverters", Array());
                result[vformat("eimp_c%d_invno", induction_cars)] = inverters.size(); // InvertersNo
                for (int64_t inverter_index = 0; inverter_index < inverters.size(); ++inverter_index) {
                    const RailVehicleInverter *inverter =
                            Object::cast_to<RailVehicleInverter>(static_cast<Object *>(inverters[inverter_index]));
                    if (inverter == nullptr) {
                        continue;
                    }
                    const String prefix = vformat("eimp_c%d_inv%d_", induction_cars, inverter_index + 1);
                    result[prefix + String("act")] = inverter->get_active();  // IsActive
                    result[prefix + String("error")] = inverter->get_error(); // Error
                    result[prefix + String("allow")] = inverter->get_allow(); // Activate
                }
            }
            // a control coupling that is not a permanent one ends a unit (Train.cpp:8757)
            if (index + 1 < cars.size() && !rail_vehicles
                                                    ->vehicle_get_coupled(
                                                            car, RailVehicleController::COUPLER_END_FRONT,
                                                            RailVehicleController::COUPLING_FLAG_PERMANENT)
                                                    .has(cars[index + 1])) {
                unit_number += 1;
            }
        }
        result["car_no"] = car_count;
        result["power_no"] = powered;
        result["unit_no"] = unit_number;
        result["compressors_no"] = compressors;

        // world state data (Train.cpp:928-934)
        const auto seconds = static_cast<int64_t>(simulation->get_time_of_day() * Units::SECONDS_PER_HOUR);
        result["hours"] = seconds / Units::SECONDS_PER_HOUR;
        result["minutes"] = seconds / Units::SECONDS_PER_MINUTE % Units::MINUTES_PER_HOUR;
        result["seconds"] = seconds % Units::SECONDS_PER_MINUTE;
        result["air_temperature"] = simulation->get_air_temperature();
        result["light_level"] = simulation->get_light_level();
        return result;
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
            const String station = vformat("train_station%d_", entry + 1);
            const Dictionary extra = stations->timetable_entry_get_extra(timetable, entry);
            result[station + String("name")] =
                    stations->station_get_name(stations->timetable_entry_get_station(timetable, entry));
            result[station + String("fclt")] = _to_ascii(extra.get(EXTRA_FACILITIES, ""));
            result[station + String("lctn")] = stations->timetable_entry_get_kilometre(timetable, entry);
            result[station + String("vmax")] = stations->timetable_entry_get_speed_limit(timetable, entry);
            result[station + String("tracks")] = stations->timetable_entry_get_track_count(timetable, entry);
            for (const bool arrival: {true, false}) {
                const double hours =
                        shifted(arrival ? stations->timetable_entry_get_arrival(timetable, entry)
                                        : stations->timetable_entry_get_departure(timetable, entry),
                                offset);
                const double minutes = Math::snapped(hours * MINUTES_PER_HOUR, MINUTE_PRECISION);
                const auto hour = static_cast<int64_t>(Math::floor(minutes / MINUTES_PER_HOUR));
                const String time = arrival ? "a" : "d";
                result[station + time + String("h")] = hours >= 0.0 ? Variant(hour) : Variant(NO_HOUR);
                result[station + time + String("m")] =
                        hours >= 0.0 ? Variant(minutes - (static_cast<double>(hour) * MINUTES_PER_HOUR))
                                     : Variant(NO_MINUTE);
            }
        }
        return result;
    }
} // namespace godot
