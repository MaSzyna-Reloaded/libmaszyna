@tool
extends ReloadedRuntimePlugin

## libmaszyna's part of the game (MaszynaPlugin's runtime_script): the readers of the vehicles' FIZ
## and MMD files handed to their managers, MaSzyna's materials for the world and its rolling stock for the
## catalogue, made and
## registered as the plugin enters the tree - before the main scene, whose vehicles
## ask for it as they enter it (MaszynaRailVehicle3D._enter_tree()) - and unregistered as it leaves

var _vehicle_catalog_provider:MaszynaVehicleCatalogProvider = null
var _material_provider:MaszynaMaterialProvider = null


## libmaszyna's project settings read in GDScript registered as the game starts - this part is made
## by the ReloadedPlugins autoload, the first, before anything of the game reads them
func _init() -> void:
    MaszynaProjectSettings.register()


func _enter_tree() -> void:
    # what reads the vehicles' FIZ and MMD files, whose results the managers keep
    MaszynaFizManager.set_description_reader(
            FizVehicleBuilder.create_description, FizVehicleBuilder.FIZ_PARSER_FORMAT_VERSION)
    MaszynaVehicleMmdManager.set_mmd_data_reader(
            MaszynaRailVehicle3DInstancer.read_mmd_data, MaszynaRailVehicle3DInstancer.MMD_DATA_FORMAT_VERSION)
    _vehicle_catalog_provider = MaszynaVehicleCatalogProvider.new()
    add_child(_vehicle_catalog_provider)
    VehicleCatalogServer.provider_register(MaszynaVehicleData.VEHICLE_PROVIDER, _vehicle_catalog_provider.get_instance_id())
    # MaSzyna's materials, maszyna://<name>, for whatever the world names by them
    _material_provider = MaszynaMaterialProvider.new()
    ReloadedMaterialServer.provider_register(MaszynaMaterialProvider.NAME, _material_provider.get_instance_id())
    # the controls the cabs of the MMD files have, for whoever builds or edits a cab
    CabinSystem.implementation_register(MaszynaCabinImplementation.NAME, MaszynaCabinImplementation.new())


func _exit_tree() -> void:
    ReloadedMaterialServer.provider_unregister(MaszynaMaterialProvider.NAME, _material_provider.get_instance_id())
    _material_provider = null
    CabinSystem.implementation_unregister(MaszynaCabinImplementation.NAME)
    VehicleCatalogServer.provider_unregister(MaszynaVehicleData.VEHICLE_PROVIDER)
    _vehicle_catalog_provider.queue_free()
    _vehicle_catalog_provider = null
