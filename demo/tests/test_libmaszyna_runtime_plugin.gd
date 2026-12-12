extends MaszynaGutTest

## libmaszyna's part of the game (MaszynaPlugin's runtime_script) is held by the core's
## ReloadedPlugins, which enters the tree before the main scene: the catalogue's provider of MaSzyna's
## vehicles is its child, registered as "maszyna" - there for a scene's vehicles as they enter the tree
## (libreloaded#3: an autoload registered in _ready() came after them).

const RUNTIME_SCRIPT:GDScript = preload("res://addons/libmaszyna/libmaszyna_runtime.gd")
## The materials' fixtures, a game directory of their own, and one material of theirs
const MATERIALS_GAME_DIR:String = "res://tests/materials"
const MATERIAL:String = "default_shader_manager"
## Between a material name's scheme and its path (ReloadedMaterialServer)
const SCHEME_SEPARATOR:String = "://"


func _runtime_plugin() -> ReloadedRuntimePlugin:
    for child:Node in ReloadedPlugins.get_children():
        if child.get_script() == RUNTIME_SCRIPT:
            return child as ReloadedRuntimePlugin
    return null


func test_the_plugin_names_its_runtime_part() -> void:
    var scripts:PackedStringArray = []
    for plugin:ReloadedPlugin in ReloadedPluginServer.plugin_get_list():
        scripts.append(plugin.runtime_script)
    assert_has(scripts, RUNTIME_SCRIPT.resource_path)


func test_the_vehicle_provider_is_the_runtime_plugin_s() -> void:
    var runtime:ReloadedRuntimePlugin = _runtime_plugin()
    assert_not_null(runtime, "ReloadedPlugins holds libmaszyna's runtime plugin")
    if not runtime:
        return
    var provider:Object = instance_from_id(VehicleCatalogServer.provider_get(MaszynaVehicleData.VEHICLE_PROVIDER))
    assert_true(provider is MaszynaVehicleCatalogProvider, "the provider of MaSzyna's vehicles is registered")
    assert_eq((provider as Node).get_parent(), runtime, "made by the runtime plugin, not an autoload")


func test_the_material_provider_is_the_runtime_plugin_s() -> void:
    assert_not_null(_runtime_plugin(), "made as the runtime plugin enters the tree, not an autoload")
    var provider:Object = instance_from_id(ReloadedMaterialServer.provider_get(MaszynaMaterialProvider.NAME))
    assert_true(provider is MaszynaMaterialProvider, "the provider of MaSzyna's materials is registered")


func test_a_material_of_the_game_s_data_by_its_uri() -> void:
    var previous_game_dir:String = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(MATERIALS_GAME_DIR)
    MaszynaMaterialManager.clear_cache()
    var uri:String = String(MaszynaMaterialProvider.NAME) + SCHEME_SEPARATOR + MATERIAL
    var material:ShaderMaterial = ReloadedMaterialServer.material_get(uri) as ShaderMaterial
    assert_not_null(material, "maszyna://<name> is the game's material of the name")
    assert_same(material, MaszynaMaterialManager.get_material("", MATERIAL, _weather_exposed()), "the manager's own")
    assert_same(ReloadedMaterialServer.material_get(uri), material, "one instance of the name")
    assert_true(ReloadedMaterialServer.material_get_weathered(uri), "it lays the weather itself: no snow over it")
    MaszynaGameDirectory.save_game_dir(previous_game_dir)
    MaszynaMaterialManager.clear_cache()


## The options the world's materials are made with: exposed to the weather
func _weather_exposed() -> MaszynaMaterialManager.MaterialOptions:
    var options:MaszynaMaterialManager.MaterialOptions = MaszynaMaterialManager.MaterialOptions.new()
    options.weather_exposed = true
    return options
