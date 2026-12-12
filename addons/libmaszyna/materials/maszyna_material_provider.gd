@tool
extends ReloadedMaterialProvider
class_name MaszynaMaterialProvider

## MaSzyna's materials for the world (ReloadedMaterialServer), registered by libmaszyna's runtime plugin
## (libmaszyna_runtime.gd) as NAME: a material named maszyna://<name> is the one of the game's data of the name - its
## .mat or its texture - MaszynaMaterialManager holds, exposed to the weather: it lays the weather over itself
## (weathered)

## The scheme of MaSzyna's materials' names (MaszynaTrackRenderingBackend's MATERIAL_SCHEME)
const NAME: StringName = &"maszyna"


func _init() -> void:
    weathered = true


func _material_get(path: String, options: Dictionary) -> Material:
    var material_options: MaszynaMaterialManager.MaterialOptions = MaszynaMaterialManager.MaterialOptions.new()
    material_options.cull_disabled = bool(options.get(ReloadedMaterialServer.OPTION_CULL_DISABLED, false))
    material_options.weather_exposed = true
    return MaszynaMaterialManager.get_material("", path, material_options)


func _material_get_texture_size(path: String) -> Vector2i:
    return MaszynaMaterialManager.get_material_texture_size(path)


## The length its texture covers ("size:" of its .mat), -1 if it declares none
func _material_get_texture_length(path: String) -> float:
    return MaszynaMaterialManager.load_material("", path).size.y
