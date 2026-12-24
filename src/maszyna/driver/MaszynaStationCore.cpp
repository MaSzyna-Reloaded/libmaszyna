#include "MaszynaDriverCommon.hpp"
#include "MaszynaDriverTrainsetCore.hpp"
#include "MaszynaStationCore.hpp"
#include "station/StationServer.hpp"
#include "vehicles/base/VehicleComponent.hpp"
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
    void MaszynaStationCore::_bind_methods() {
        ClassDB::bind_static_method(
                "MaszynaStationCore", D_METHOD("update_load", "trainset", "timetable", "platform"),
                &MaszynaStationCore::update_load);
        ClassDB::bind_static_method(
                "MaszynaStationCore", D_METHOD("opposite_side", "side"), &MaszynaStationCore::opposite_side);
    }

    void MaszynaStationCore::update_load(
            const Ref<MaszynaDriverTrainsetCore> &p_trainset, const Ref<RefCounted> &p_timetable,
            const RailVehicleLoad::PlatformSide p_platform) {
        ERR_FAIL_COND(p_trainset.is_null());
        ERR_FAIL_COND(p_timetable.is_null());
        StationServer *stations = StationServer::get_instance();
        RailVehicleServer *rail_vehicles = RailVehicleServer::get_instance();
        ERR_FAIL_NULL(stations);
        ERR_FAIL_NULL(rail_vehicles);
        // the timetable is GDScript (MaszynaDriverTimetable), unknown at build time: read by name
        const int64_t index = p_timetable->get("station_index");
        const int64_t entries = p_timetable->call("get_entry_count");
        if (index >= entries) {
            return;
        }
        const RID timetable = p_timetable->get("timetable");
        const bool first_stop = index == 0;
        const bool last_stop = index == entries - 1;
        // a small stop and a technical one as the timetable says (station.cpp:31-34)
        const bool small_stop =
                stations->station_get_type(stations->timetable_entry_get_station(timetable, static_cast<int>(index))) ==
                StationServer::STATION_TYPE_PASSENGER_STOP;
        const bool maintenance = stations->timetable_entry_is_technical_stop(timetable, static_cast<int>(index));
        const double group = GROUP_SHARE * (small_stop ? STOP_GROUP : STATION_GROUP);
        const TypedArray<RID> vehicles = p_trainset->get_vehicles();
        const TypedArray<int64_t> directions = p_trainset->get_directions();
        const String passengers = PASSENGERS;
        for (int64_t vehicle_index = 0; vehicle_index < vehicles.size(); ++vehicle_index) {
            const RID vehicle = vehicles[vehicle_index];
            const Ref<RailVehicleLoad> load =
                    driver_common::component<RailVehicleLoad>(vehicle, VehicleComponentType::COMPONENT_LOAD);
            if (load.is_null() ||
                driver_common::component<VehicleComponent>(vehicle, VehicleComponentType::COMPONENT_DOORS).is_null()) {
                continue;
            }
            const String load_name = load->get_load_name();
            if (!(load_name == passengers || (load_name.is_empty() && load->get_accepted_loads().has(passengers)))) {
                continue;
            }
            const double amount = load->get_load_amount();
            const Ref<RailVehicleController> controller = driver_common::controller_of<RailVehicleController>(vehicle);
            ERR_CONTINUE(controller.is_null());
            const bool derailed = (controller->get_train_damage() & DERAILED) > 0;
            int64_t getting_off = 0;
            if (derailed || last_stop) {
                getting_off = static_cast<int64_t>(amount);
            } else if (!(first_stop || maintenance)) {
                getting_off = static_cast<int64_t>(
                        MIN(amount, UtilityFunctions::randf_range(0.0, load->get_max_load() * group)));
            }
            int64_t getting_on = 0;
            if (!(derailed || last_stop || maintenance)) {
                getting_on = static_cast<int64_t>(UtilityFunctions::randf_range(0.0, load->get_max_load() * group));
                if (first_stop) {
                    getting_on *= FIRST_STATION_BOARDING;
                }
            }
            if (getting_off == 0 && getting_on == 0) {
                continue;
            }
            // the platform is on the train's side; a car the other way round has it on its other side
            // (TDynamicObject::LoadExchangeSpeed(), DynObj.cpp:2859-2860)
            const RailVehicleLoad::PlatformSide side =
                    static_cast<int64_t>(directions[vehicle_index]) > 0 ? p_platform : opposite_side(p_platform);
            if (getting_off > 0) {
                rail_vehicles->load_remove(vehicle, static_cast<double>(getting_off), side);
            }
            if (getting_on > 0) {
                rail_vehicles->load_add(vehicle, static_cast<double>(getting_on), side, passengers);
            }
        }
    }

    RailVehicleLoad::PlatformSide MaszynaStationCore::opposite_side(const RailVehicleLoad::PlatformSide p_side) {
        switch (p_side) {
            case RailVehicleLoad::PLATFORM_SIDE_LEFT:
                return RailVehicleLoad::PLATFORM_SIDE_RIGHT;
            case RailVehicleLoad::PLATFORM_SIDE_RIGHT:
                return RailVehicleLoad::PLATFORM_SIDE_LEFT;
            default:
                return p_side;
        }
    }
} // namespace godot
