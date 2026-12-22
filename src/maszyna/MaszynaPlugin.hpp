#pragma once
#include "maszyna/e3d/MaszynaE3DResourceFormatLoader.hpp"
#include "plugins/ReloadedPlugin.hpp"

namespace godot {
    class MaszynaCarDriver;
    class MaszynaVehicleSoundServer;
    class MaszynaE3DParser;
    class MaszynaGameDirectory;
    class MaszynaFileIndexer;
    class MaszynaFizManager;
    class MaszynaVehicleMmdManager;
    class MaszynaE3DRailVehicleRenderingServer;
    class MaszynaE3DRenderingServer;
    class MaszynaE3DRoadVehicleRenderingServer;
    class MaszynaMoverVehicleServer;
    class MaszynaTrackRenderingBackend;
    class MaszynaTractionServer;
    class MaszynaScenarioEventServer;
    class MaszynaTurntableServer;
    class MaszynaHeightmapTerrainRenderingServer;
    class PythonScreenServer;

    /* MaSzyna's vehicles and sceneries for Rails Reloaded: the vehicles simulated on the vendored
     * Mover, the E3D models, the original's scenery, scenario, signalling and cab formats */
    class MaszynaPlugin : public ReloadedPlugin {
            GDCLASS(MaszynaPlugin, ReloadedPlugin)

        private:
            /* The name a plugin taken at run time requires it by (RuntimePluginServer) */
            static constexpr const char *COMPONENT_NAME = "libmaszyna";
            static constexpr const char *LOGO_PATH = "res://addons/libmaszyna/logo.png";
            /* The plugin's part of the game: the providers it gives the core (ReloadedRuntimePlugin) */
            static constexpr const char *RUNTIME_SCRIPT_PATH = "res://addons/libmaszyna/libmaszyna_runtime.gd";

            /* Owned: created by create_servers(), freed by free_servers() */
            MaszynaGameDirectory *game_directory = nullptr;
            MaszynaFileIndexer *file_indexer = nullptr;
            MaszynaFizManager *fiz_manager = nullptr;
            MaszynaVehicleMmdManager *vehicle_mmd_manager = nullptr;
            MaszynaE3DParser *e3d_parser = nullptr;
            MaszynaE3DRenderingServer *e3d_rendering_server = nullptr;
            MaszynaE3DRailVehicleRenderingServer *rail_vehicle_rendering_server = nullptr;
            MaszynaE3DRoadVehicleRenderingServer *road_vehicle_rendering_server = nullptr;
            MaszynaTractionServer *traction_server = nullptr;
            MaszynaScenarioEventServer *scenario_event_server = nullptr;
            MaszynaTurntableServer *turntable_server = nullptr;
            MaszynaHeightmapTerrainRenderingServer *heightmap_terrain_rendering_server = nullptr;
            MaszynaCarDriver *car_driver = nullptr;
            MaszynaVehicleSoundServer *vehicle_sound_server = nullptr;
            MaszynaMoverVehicleServer *mover_vehicle_server = nullptr;
            MaszynaTrackRenderingBackend *track_rendering_backend = nullptr;
            PythonScreenServer *python_screen_server = nullptr;
            Ref<MaszynaE3DResourceFormatLoader> e3d_resource_format_loader;

        protected:
            static void _bind_methods() {}

        public:
            MaszynaPlugin();

            void register_classes() override;
            void create_servers() override;
            void free_servers() override;
            /* The scenery's memory cells, as the scenario waits on them (memory_dump()) */
            Dictionary dump_state() const override;
    };
} // namespace godot
