@tool
extends Node

## Texture slots of a shader, in the order of the "#texture (name, index)" declarations of its
## original mat_*.frag: a numbered "textureN:" key of a .mat binds slot N-1 (material.cpp:76-81),
## so which texture it is depends on the shader. A texture outside of the slots is not read.
class TextureMap:
    var albedo: String = "diffuse"
    var normalmap: String = "normalmap"
    var detail_normalmap: String = "detailnormalmap"
    var dudvmap: String = "dudvmap"
    var specgloss: String = "specgloss"
    var reflmap: String = "reflmap"
    var raindropsatlas: String = "raindropsatlas"
    var wipermask: String = "wipermask"
    var slots: Array[String]

    func _init(slots: Array[String]):
        self.slots = slots

class MaszynaShaderMeta:
    var base_material: Material
    var factory: Callable
    var texture_map: TextureMap
    ## The base material's shader parameters by property name ("shader_parameter/<name>"), read
    ## once. A ShaderMaterial's property list and a parameter it does not set come from the
    ## RenderingServer (shader_get_parameter_list, shader_get_parameter_default), and each such
    ## read waits for the rendering thread when it runs on its own - for every material a
    ## scenery streams in, that held the main thread a thousand times and more a run.
    var shader_parameters: Dictionary[String, Variant] = {}

    func _init(factory: Callable, base_material: Material, texture_map: TextureMap) -> void:
        self.factory = factory
        self.texture_map = texture_map
        self.base_material = base_material
        if base_material is ShaderMaterial:
            for property: Dictionary in base_material.get_property_list():
                var property_name: String = property.get("name", "")
                if property_name.begins_with("shader_parameter/"):
                    shader_parameters[property_name] = base_material.get(property_name)

    ## A material of the type, as base_material.duplicate(true) made it: the type's files hold the
    ## shader, the render priority and the shader parameters, and no resource of their own
    func instantiate() -> Material:
        if not base_material is ShaderMaterial:
            return base_material.duplicate(true)
        var material: ShaderMaterial = ShaderMaterial.new()
        apply_base(material, (base_material as ShaderMaterial).shader)
        return material

    ## `shader` - the base material's or a variant of it - and the base material's render priority
    ## and shader parameters on `target`, in the order its property list gives them
    func apply_base(target: ShaderMaterial, shader: Shader) -> void:
        target.shader = shader
        target.render_priority = (base_material as ShaderMaterial).render_priority
        for property_name: String in shader_parameters:
            target.set(property_name, shader_parameters[property_name])

# Named texture keys of a material without "shader:" (texture_bindings, material.cpp:60-65)
const LEGACY_TEXTURE_BINDINGS: Dictionary[int, String] = {
    0: "diffuse",
    1: "normalmap",
}

## The types a material without "shader:" is drawn with, picked by its bound textures
## (_get_shader_meta()), and every type by the name a .mat's "shader:" gives; built as the factory
## enters the tree (_enter_tree())
var DEFAULT_SHADER:MaszynaShaderMeta
var COLORED_SHADER:MaszynaShaderMeta
var REFLMAP_SHADER:MaszynaShaderMeta
var MATERIAL_SHADER_FACTORIES:Dictionary[String, MaszynaShaderMeta] = {}

## How much farther from the camera a vehicle's low-poly interior is drawn [m]
## (MaterialOptions.low_poly_interior, types/draw_behind.gdshaderinc)
const LOW_POLY_INTERIOR_DEPTH_BEHIND: float = 0.02

## What makes a type shader's variant: alpha-blended (MaterialOptions.force_transparent), two-sided
## (MaterialOptions.cull_disabled), its specgloss texture bound (types/specgloss.gdshaderinc, in the
## types that offer it as a variant)
const VARIANT_BLEND: int = 1
const VARIANT_CULL: int = 2
const VARIANT_SPECGLOSS: int = 4
## Nothing falls: a type shader whose rain reads the screen draws without it (rain_windscreen_dry)
const VARIANT_DRY: int = 8
## The variants of the type shaders by their base shader's path, by their VARIANT_* flags: each a
## file of its own (the type's code in types/<type>.gdshaderinc, the render_mode and the defines the
## variant's), so that the export's shader baker bakes them - built from the code at run time, every
## one was compiled from its source on every cold start (#340). A combination the type's code does
## not tell from another is that one; one it does not tell from the base is not here. An
## alpha-blended and a specgloss variant draw specular_schlick_ggx where the type has
## specular_disabled: a blended surface mirrors the sky (types/blended_reflection.gdshaderinc), the
## specgloss texture scales the specular term; loaded as the factory enters the tree (_enter_tree())
var SHADER_VARIANTS:Dictionary[String, Dictionary] = {}
## The image formats with an alpha channel - what the original's has_alpha is (_texture_has_alpha())
const ALPHA_FORMATS: Array[Image.Format] = [
    Image.FORMAT_DXT3, Image.FORMAT_DXT5, Image.FORMAT_LA8, Image.FORMAT_RGBA8, Image.FORMAT_RGBA4444,
    Image.FORMAT_RGBAF, Image.FORMAT_RGBAH, Image.FORMAT_BPTC_RGBA, Image.FORMAT_ETC2_RGBA8,
]


## The types and their shaders' variants, loaded as the factory enters the tree - not as its script
## is loaded, with every autoload, before the project's shader globals a type's shader reads exist
func _enter_tree() -> void:
    DEFAULT_SHADER = MaszynaShaderMeta.new(
        _apply_default_material,
        load("res://addons/libmaszyna/materials/types/default.tres"),
        TextureMap.new(["diffuse", "normalmap"]),
    )

    # mat_colored.frag - untextured, the color comes from "param_color:" or the submodel
    COLORED_SHADER = MaszynaShaderMeta.new(
        _apply_colored,
        load("res://addons/libmaszyna/materials/types/default.tres"),
        TextureMap.new([]),
    )

    # mat_reflmap.frag - the alpha of the reflmap texture scales the reflection
    REFLMAP_SHADER = MaszynaShaderMeta.new(
        _apply_reflmap,
        load("res://addons/libmaszyna/materials/types/reflmap.tres"),
        TextureMap.new(["diffuse", "reflmap"]),
    )

    MATERIAL_SHADER_FACTORIES = {
        # mat_default.frag - the plain textured material
        "default": DEFAULT_SHADER,
        # mat_default_0/1/2.frag only include mat_colored, mat_default and mat_reflmap
        "default_0": COLORED_SHADER,
        "default_1": DEFAULT_SHADER,
        "default_2": REFLMAP_SHADER,
        "colored": COLORED_SHADER,
        "reflmap": REFLMAP_SHADER,
        "reflmap_specgloss": MaszynaShaderMeta.new(
            _apply_reflmap,
            load("res://addons/libmaszyna/materials/types/reflmap_specgloss.tres"),
            TextureMap.new(["diffuse", "reflmap", "specgloss"]),
        ),
        # mat_default_detail.frag: the detail normal map alone, there is no base normal map
        "default_detail": MaszynaShaderMeta.new(
            _apply_detail_normalmap,
            load("res://addons/libmaszyna/materials/types/detail_normalmap.tres"),
            TextureMap.new(["diffuse", "detailnormalmap"]),
        ),
        "detail_normalmap": MaszynaShaderMeta.new(
            _apply_detail_normalmap,
            load("res://addons/libmaszyna/materials/types/detail_normalmap.tres"),
            TextureMap.new(["diffuse", "normalmap", "detailnormalmap"]),
        ),
        "shadowlessnormalmap": MaszynaShaderMeta.new(
            _apply_default_material,
            load("res://addons/libmaszyna/materials/types/shadowlessnormalmap.tres"),
            TextureMap.new(["diffuse", "normalmap"]),
        ),
        "sunlessnormalmap": MaszynaShaderMeta.new(
            _apply_default_material,
            load("res://addons/libmaszyna/materials/types/sunlessnormalmap.tres"),
            TextureMap.new(["diffuse", "normalmap"]),
        ),
        "normalmap": MaszynaShaderMeta.new(
            _apply_default_material,
            load("res://addons/libmaszyna/materials/types/normalmap.tres"),
            TextureMap.new(["diffuse", "normalmap"]),
        ),
        "normalmap_specgloss": MaszynaShaderMeta.new(
            _apply_default_material,
            load("res://addons/libmaszyna/materials/types/normalmap_specgloss.tres"),
            TextureMap.new(["diffuse", "normalmap", "specgloss"]),
        ),
        # The *_specgloss types below take specular/gloss/metal from the specgloss texture as in the
        # original: their plain shader built with MASZYNA_SPECGLOSS (types/specgloss.gdshaderinc).
        "default_specgloss": MaszynaShaderMeta.new(
            _apply_default_material,
            load("res://addons/libmaszyna/materials/types/normalmap_specgloss.tres"),
            TextureMap.new(["diffuse", "specgloss"]),
        ),
        "detail_normalmap_specgloss": MaszynaShaderMeta.new(
            _apply_detail_normalmap,
            load("res://addons/libmaszyna/materials/types/detail_normalmap.tres"),
            TextureMap.new(["diffuse", "normalmap", "detailnormalmap", "specgloss"]),
        ),
        "shadowlessnormalmap_specgloss": MaszynaShaderMeta.new(
            _apply_default_material,
            load("res://addons/libmaszyna/materials/types/shadowlessnormalmap.tres"),
            TextureMap.new(["diffuse", "normalmap", "specgloss"]),
        ),
        "sunlessnormalmap_specgloss": MaszynaShaderMeta.new(
            _apply_default_material,
            load("res://addons/libmaszyna/materials/types/sunlessnormalmap.tres"),
            TextureMap.new(["diffuse", "normalmap", "specgloss"]),
        ),
        "parallax": MaszynaShaderMeta.new(
            _apply_parallax,
            load("res://addons/libmaszyna/materials/types/parallax.tres"),
            TextureMap.new(["diffuse", "normalmap"]),
        ),
        "detail_parallax": MaszynaShaderMeta.new(
            _apply_parallax,
            load("res://addons/libmaszyna/materials/types/parallax.tres"),
            TextureMap.new(["diffuse", "normalmap", "detailnormalmap"]),
        ),
        "parallax_specgloss": MaszynaShaderMeta.new(
            _apply_parallax,
            load("res://addons/libmaszyna/materials/types/parallax_specgloss.tres"),
            TextureMap.new(["diffuse", "normalmap", "specgloss"]),
        ),
        "detail_parallax_specgloss": MaszynaShaderMeta.new(
            _apply_parallax,
            load("res://addons/libmaszyna/materials/types/parallax_specgloss.tres"),
            TextureMap.new(["diffuse", "normalmap", "specgloss", "detailnormalmap"]),
        ),
        "water": MaszynaShaderMeta.new(
            _apply_water,
            load("res://addons/libmaszyna/materials/types/water.tres"),
            TextureMap.new(["normalmap", "dudvmap", "diffuse"]),
        ),
        "water_specgloss": MaszynaShaderMeta.new(
            _apply_water,
            load("res://addons/libmaszyna/materials/types/water_specgloss.tres"),
            TextureMap.new(["normalmap", "dudvmap", "diffuse", "specgloss"]),
        ),
        "rain_windscreen": MaszynaShaderMeta.new(
            _apply_rain_windscreen,
            load("res://addons/libmaszyna/materials/types/rain_windscreen.tres"),
            TextureMap.new(["diffuse", "raindropsatlas", "wipermask"]),
        ),
    }

    SHADER_VARIANTS = {
        "res://addons/libmaszyna/materials/types/default.gdshader": {
            VARIANT_BLEND: load("res://addons/libmaszyna/materials/types/default_blend.gdshader"),
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/default_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/default_blend_cull.gdshader"),
        },
        "res://addons/libmaszyna/materials/types/detail_normalmap.gdshader": {
            VARIANT_BLEND: load("res://addons/libmaszyna/materials/types/detail_normalmap_blend.gdshader"),
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/detail_normalmap_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/detail_normalmap_blend_cull.gdshader"),
            VARIANT_SPECGLOSS: load("res://addons/libmaszyna/materials/types/detail_normalmap_specgloss.gdshader"),
            VARIANT_BLEND | VARIANT_SPECGLOSS: load("res://addons/libmaszyna/materials/types/detail_normalmap_blend_specgloss.gdshader"),
            VARIANT_SPECGLOSS | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/detail_normalmap_specgloss_cull.gdshader"),
            VARIANT_BLEND | VARIANT_SPECGLOSS | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/detail_normalmap_blend_specgloss_cull.gdshader"),
        },
        "res://addons/libmaszyna/materials/types/normalmap.gdshader": {
            VARIANT_BLEND: load("res://addons/libmaszyna/materials/types/normalmap_blend.gdshader"),
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/normalmap_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/normalmap_blend_cull.gdshader"),
        },
        "res://addons/libmaszyna/materials/types/normalmap_specgloss.gdshader": {
            VARIANT_BLEND: load("res://addons/libmaszyna/materials/types/normalmap_specgloss_blend.gdshader"),
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/normalmap_specgloss_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/normalmap_specgloss_blend_cull.gdshader"),
            VARIANT_SPECGLOSS: load("res://addons/libmaszyna/materials/types/normalmap_specgloss_specgloss.gdshader"),
            VARIANT_BLEND | VARIANT_SPECGLOSS: load("res://addons/libmaszyna/materials/types/normalmap_specgloss_blend_specgloss.gdshader"),
            VARIANT_SPECGLOSS | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/normalmap_specgloss_specgloss_cull.gdshader"),
            VARIANT_BLEND | VARIANT_SPECGLOSS | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/normalmap_specgloss_blend_specgloss_cull.gdshader"),
        },
        "res://addons/libmaszyna/materials/types/parallax.gdshader": {
            VARIANT_BLEND: load("res://addons/libmaszyna/materials/types/parallax_blend.gdshader"),
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/parallax_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/parallax_blend_cull.gdshader"),
        },
        "res://addons/libmaszyna/materials/types/parallax_specgloss.gdshader": {
            VARIANT_BLEND: load("res://addons/libmaszyna/materials/types/parallax_specgloss_blend.gdshader"),
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/parallax_specgloss_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/parallax_specgloss_blend_cull.gdshader"),
        },
        "res://addons/libmaszyna/materials/types/rain_windscreen.gdshader": {
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/rain_windscreen_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/rain_windscreen_cull.gdshader"),
            VARIANT_DRY: load("res://addons/libmaszyna/materials/types/rain_windscreen_dry.gdshader"),
            VARIANT_BLEND | VARIANT_DRY: load("res://addons/libmaszyna/materials/types/rain_windscreen_dry.gdshader"),
            VARIANT_CULL | VARIANT_DRY: load("res://addons/libmaszyna/materials/types/rain_windscreen_dry_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL | VARIANT_DRY: load("res://addons/libmaszyna/materials/types/rain_windscreen_dry_cull.gdshader"),
        },
        "res://addons/libmaszyna/materials/types/shadowlessnormalmap.gdshader": {
            VARIANT_BLEND: load("res://addons/libmaszyna/materials/types/shadowlessnormalmap_blend.gdshader"),
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/shadowlessnormalmap_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/shadowlessnormalmap_blend_cull.gdshader"),
            VARIANT_SPECGLOSS: load("res://addons/libmaszyna/materials/types/shadowlessnormalmap_specgloss.gdshader"),
            VARIANT_BLEND | VARIANT_SPECGLOSS: load("res://addons/libmaszyna/materials/types/shadowlessnormalmap_blend_specgloss.gdshader"),
            VARIANT_SPECGLOSS | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/shadowlessnormalmap_specgloss_cull.gdshader"),
            VARIANT_BLEND | VARIANT_SPECGLOSS | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/shadowlessnormalmap_blend_specgloss_cull.gdshader"),
        },
        "res://addons/libmaszyna/materials/types/sunlessnormalmap.gdshader": {
            VARIANT_BLEND: load("res://addons/libmaszyna/materials/types/sunlessnormalmap_blend.gdshader"),
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/sunlessnormalmap_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/sunlessnormalmap_blend_cull.gdshader"),
            VARIANT_SPECGLOSS: load("res://addons/libmaszyna/materials/types/sunlessnormalmap_specgloss.gdshader"),
            VARIANT_BLEND | VARIANT_SPECGLOSS: load("res://addons/libmaszyna/materials/types/sunlessnormalmap_blend_specgloss.gdshader"),
            VARIANT_SPECGLOSS | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/sunlessnormalmap_specgloss_cull.gdshader"),
            VARIANT_BLEND | VARIANT_SPECGLOSS | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/sunlessnormalmap_blend_specgloss_cull.gdshader"),
        },
        "res://addons/libmaszyna/materials/types/water.gdshader": {
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/water_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/water_cull.gdshader"),
        },
        "res://addons/libmaszyna/materials/types/water_specgloss.gdshader": {
            VARIANT_CULL: load("res://addons/libmaszyna/materials/types/water_specgloss_cull.gdshader"),
            VARIANT_BLEND | VARIANT_CULL: load("res://addons/libmaszyna/materials/types/water_specgloss_cull.gdshader"),
        },
    }


func create(
    mmat: MaszynaMaterial,
    model_path: String = "",
    season: SimulationServer.Season = SimulationServer.SEASON_SUMMER,
    weather: SimulationServer.Weather = SimulationServer.WEATHER_CLEAR,
    options: MaszynaMaterialManager.MaterialOptions = MaszynaMaterialManager.MaterialOptions.new(),
) -> Material:
    var variant: MaszynaMaterial.MaszynaMaterialVariant = mmat.get_variant(season, weather)
    var shader_meta:MaszynaShaderMeta = _get_shader_meta(variant)
    var material: Material = shader_meta.instantiate()
    _apply(
        material,
        mmat,
        variant,
        shader_meta,
        shader_meta.texture_map,
        model_path,
        weather,
        options,
    )
    return material


func apply(
    material: Material,
    mmat: MaszynaMaterial,
    model_path: String,
    season: SimulationServer.Season,
    weather: SimulationServer.Weather,
    options: MaszynaMaterialManager.MaterialOptions = MaszynaMaterialManager.MaterialOptions.new(),
) -> void:
    var variant: MaszynaMaterial.MaszynaMaterialVariant = mmat.get_variant(season, weather)
    var shader_meta:MaszynaShaderMeta = _get_shader_meta(variant)
    _apply(
        material,
        mmat,
        variant,
        shader_meta,
        shader_meta.texture_map,
        model_path,
        weather,
        options,
    )


func _get_shader_meta(variant: MaszynaMaterial.MaszynaMaterialVariant) -> MaszynaShaderMeta:
    if not variant.shader:
        # No "shader:" - picked by the bound textures (material.cpp:117-134); the second texture of
        # such a material is a reflection map, not a normal map.
        if not _texture_path(variant, REFLMAP_SHADER.texture_map, "diffuse"):
            return COLORED_SHADER
        if not _texture_path(variant, REFLMAP_SHADER.texture_map, "reflmap"):
            return DEFAULT_SHADER
        return REFLMAP_SHADER
    if not variant.shader in MATERIAL_SHADER_FACTORIES:
        push_warning("Shader is not supported: " + variant.shader)
    return MATERIAL_SHADER_FACTORIES.get(variant.shader, DEFAULT_SHADER)


## Path of the texture bound to a slot of the shader: by its name ("texture_<slot>:"), else by its
## number ("texture<index + 1>:"), as in opengl_material::finalize() (material.cpp:67-108).
func _texture_path(
    variant: MaszynaMaterial.MaszynaMaterialVariant,
    texture_map: TextureMap,
    slot: String,
) -> String:
    var index: int = texture_map.slots.find(slot)
    if index < 0:
        return ""
    var path: String = variant.get_texture_path(slot)
    if not path:
        path = variant.get_texture_path("tex%d" % (index + 1))
    if not path and not variant.shader:
        path = variant.get_texture_path(LEGACY_TEXTURE_BINDINGS.get(index, ""))
    return path


func _apply(
    material: Material,
    mmat: MaszynaMaterial,
    variant: MaszynaMaterial.MaszynaMaterialVariant,
    shader_meta: MaszynaShaderMeta,
    texture_map: TextureMap,
    model_path: String,
    weather: SimulationServer.Weather,
    options: MaszynaMaterialManager.MaterialOptions,
) -> void:

    if not material is ShaderMaterial or not shader_meta.base_material is ShaderMaterial:
        return
    var target_shader_material: ShaderMaterial = material as ShaderMaterial
    var source_shader_material: ShaderMaterial = shader_meta.base_material as ShaderMaterial
    shader_meta.apply_base(
        target_shader_material, _get_shader_variant(source_shader_material.shader, variant, texture_map, weather, options)
    )

    shader_meta.factory.call(mmat, variant, material, texture_map, model_path, options)
    # The original's opaque pass keeps the texels at the material's "opacity:" and above
    # (opengl33renderer.cpp:2247-2258): a material that gives one is cut out there - a vehicle's
    # skin with its glass painted in, which a translucent submodel then draws
    var has_opacity: bool = mmat.opacity > 0.0 and mmat.opacity < 1.0
    var transparency: MaszynaMaterialManager.Transparency = MaszynaMaterialManager.Transparency.Disabled
    if options.force_transparent:
        transparency = MaszynaMaterialManager.Transparency.Alpha
    elif (mmat.transparent or has_opacity) and not options.force_opaque:
        transparency = MaszynaMaterialManager.Transparency.AlphaScissor
    target_shader_material.set_shader_parameter("transparency", transparency)
    # and its blended pass draws only the texels below it (blended_cutout.gdshaderinc)
    target_shader_material.set_shader_parameter(
        "blended_opacity", mmat.opacity if options.force_transparent and has_opacity else 0.0)
    target_shader_material.set_shader_parameter(
        "alpha_scissor_threshold", mmat.opacity if has_opacity else options.alpha_scissor_threshold)
    # a low-poly interior is drawn behind the body where they meet (draw_behind.gdshaderinc)
    target_shader_material.set_shader_parameter(
        "draw_behind_depth", LOW_POLY_INTERIOR_DEPTH_BEHIND if options.low_poly_interior else 0.0)
    target_shader_material.set_shader_parameter("emission_enabled", options.selfillum_enabled)
    target_shader_material.set_shader_parameter("emission_color", options.selfillum_color if options.selfillum_color else Color(1.0, 1.0, 1.0, 1.0))
    target_shader_material.set_shader_parameter("emission_energy", options.selfillum_energy)
    target_shader_material.set_shader_parameter("lights_on_threshold", options.lights_on_threshold)
    if options.force_transparent:
        # mat_default has no reflection unless its .mat gives one; the shaders with a normal map
        # or a reflmap reflect in full ("#param (reflection, 1, 2, 1, zero)" against "one")
        var masked: bool = (
            not _texture_path(variant, texture_map, texture_map.normalmap) == ""
            or not _texture_path(variant, texture_map, texture_map.reflmap) == "")
        var default_reflection: float = 1.0 if masked else 0.0
        target_shader_material.set_shader_parameter(
            "blended_reflection", variant.get_parameter("reflection", default_reflection))


## The type shader's variant the material's options and textures make (SHADER_VARIANTS): a type
## shader that offers the specgloss texture as a variant (parallax_specgloss and water_specgloss read
## it unconditionally) takes it only when the material binds one
func _get_shader_variant(
    base_shader: Shader,
    variant: MaszynaMaterial.MaszynaMaterialVariant,
    texture_map: TextureMap,
    weather: SimulationServer.Weather,
    options: MaszynaMaterialManager.MaterialOptions,
) -> Shader:
    var variants: Dictionary = SHADER_VARIANTS.get(base_shader.resource_path, {})
    var flags: int = 0
    if options.force_transparent:
        flags |= VARIANT_BLEND
    if options.cull_disabled:
        flags |= VARIANT_CULL
    if variants.has(VARIANT_SPECGLOSS) and not _texture_path(variant, texture_map, texture_map.specgloss) == "":
        flags |= VARIANT_SPECGLOSS
    # MaszynaMaterialManager's weather is rain whenever anything falls (_on_weather_changed())
    if variants.has(VARIANT_DRY) and not weather == SimulationServer.WEATHER_RAIN:
        flags |= VARIANT_DRY
    return variants.get(flags, base_shader)


## Whether the material changes with the weather although it declares no variant for it: its
## type shader has a dry variant (VARIANT_DRY)
func follows_weather(mmat: MaszynaMaterial) -> bool:
    for variant: MaszynaMaterial.MaszynaMaterialVariant in [mmat.default] + mmat.variants.values():
        var shader_meta: MaszynaShaderMeta = _get_shader_meta(variant)
        if shader_meta.base_material is ShaderMaterial:
            var base_shader: Shader = (shader_meta.base_material as ShaderMaterial).shader
            if SHADER_VARIANTS.get(base_shader.resource_path, {}).has(VARIANT_DRY):
                return true
    return false


func _apply_default_material(
    mmat: MaszynaMaterial,
    variant: MaszynaMaterial.MaszynaMaterialVariant,
    material: ShaderMaterial,
    texture_map: TextureMap,
    model_path: String,
    options: MaszynaMaterialManager.MaterialOptions,
) -> void:
    var diffuse_texture: String = _texture_path(variant, texture_map, texture_map.albedo)
    var normalmap_texture: String = _texture_path(variant, texture_map, texture_map.normalmap)

    # albedo defaults to this submodel's own parsed E3D diffuse color (e.g. a lamp lens'
    # green/yellow tint over a neutral texture) - a .mat variant's own "diffuse:" override, when
    # present, takes precedence, matching the untextured branch below. Previously this was only
    # ever set for untextured submodels, leaving every textured one (including colored indicator
    # lamps like EP07's wylszybki_on/off, confirmed real: diffuse (0, 0.749, 0) over texture
    # "kran_zasadniczy") stuck at the shader's default white regardless of the model's own color.
    material.set_shader_parameter("albedo", options.diffuse_color)
    if diffuse_texture:
        var albedo_texture: Texture = MaszynaMaterialManager.load_texture(model_path, diffuse_texture, false, options.max_texture_size)
        if albedo_texture is Texture2D and _texture_has_alpha(albedo_texture, model_path, diffuse_texture):
            mmat.transparent = true
        material.set_shader_parameter("texture_albedo", albedo_texture)
        if variant.has_parameter("diffuse"):
            material.set_shader_parameter("albedo", Color(
                variant.get_parameter("diffuse"),
                variant.get_parameter("diffuse"),
                variant.get_parameter("diffuse"),
                1.0
            ))

    if normalmap_texture:
        # normal_scale stays at the 1.0 of the material types: the original applies the normal map
        # as it is (mat_normalmap.frag:46-48), and a factor here also amplifies the DXT
        # quantisation bias of the lower mips into a fixed tilt of the whole distant surface
        material.set_shader_parameter("texture_normal", MaszynaMaterialManager.load_texture(model_path, normalmap_texture, true, options.max_texture_size))

    if variant.has_parameter("specular"):
        material.set_shader_parameter("specular", variant.get_parameter("specular"))

    if variant.has_parameter("glossiness"):
        material.set_shader_parameter("roughness", _roughness_from_glossiness(variant.get_parameter("glossiness")))

    if variant.has_parameter("reflection"):
        material.set_shader_parameter("metallic", variant.get_parameter("reflection"))

    # the specgloss variant (see _apply()) reads the raw params the way parallax_specgloss does
    var specgloss_texture: String = _texture_path(variant, texture_map, texture_map.specgloss)
    if specgloss_texture:
        material.set_shader_parameter(
            "specgloss_texture", MaszynaMaterialManager.load_texture(model_path, specgloss_texture, true, options.max_texture_size))
        material.set_shader_parameter("specular_strength", variant.get_parameter("specular", 0.5))
        material.set_shader_parameter("reflection_strength", variant.get_parameter("reflection", 0.0))
        material.set_shader_parameter("glossiness", variant.get_parameter("glossiness", 10.0))
    material.set_shader_parameter("emission_enabled", options.selfillum_enabled)
    material.set_shader_parameter("emission_color", options.selfillum_color if options.selfillum_color else Color(1.0, 1.0, 1.0, 1.0))
    material.set_shader_parameter("emission_energy", options.selfillum_energy)
    material.set_shader_parameter("lights_on_threshold", options.lights_on_threshold)

## mat_colored.frag: no texture, the color is "param_color:" (the submodel's own diffuse without it)
func _apply_colored(
    mmat: MaszynaMaterial,
    variant: MaszynaMaterial.MaszynaMaterialVariant,
    material: ShaderMaterial,
    texture_map: TextureMap,
    model_path: String,
    options: MaszynaMaterialManager.MaterialOptions,
) -> void:
    _apply_default_material(mmat, variant, material, texture_map, model_path, options)
    if variant.has_parameter_vec4("color"):
        var color: Vector4 = variant.get_parameter_vec4("color")
        material.set_shader_parameter("albedo", Color(color.x, color.y, color.z, color.w))


## mat_reflmap.frag:47 - reflectivity = param_reflection * reflmap.a, param_reflection defaults to
## one (the 1.0 "metallic" of reflmap.tres); the alpha channel is picked by the material type.
func _apply_reflmap(
    mmat: MaszynaMaterial,
    variant: MaszynaMaterial.MaszynaMaterialVariant,
    material: ShaderMaterial,
    texture_map: TextureMap,
    model_path: String,
    options: MaszynaMaterialManager.MaterialOptions,
) -> void:
    _apply_default_material(mmat, variant, material, texture_map, model_path, options)
    var reflmap_texture: String = _texture_path(variant, texture_map, texture_map.reflmap)
    if reflmap_texture:
        material.set_shader_parameter(
            "texture_metallic", MaszynaMaterialManager.load_texture(model_path, reflmap_texture, true, options.max_texture_size))


## mat_detail_normalmap.frag: the default material plus a tiled detail normal map
## (texture_detailnormalmap, param_detail_scale, param_detail_height_scale - both default to 1.0).
func _apply_detail_normalmap(
    mmat: MaszynaMaterial,
    variant: MaszynaMaterial.MaszynaMaterialVariant,
    material: ShaderMaterial,
    texture_map: TextureMap,
    model_path: String,
    options: MaszynaMaterialManager.MaterialOptions,
) -> void:
    _apply_default_material(mmat, variant, material, texture_map, model_path, options)
    var detail_normalmap_texture: String = _texture_path(variant, texture_map, texture_map.detail_normalmap)
    if detail_normalmap_texture:
        material.set_shader_parameter(
            "texture_detail_normal", MaszynaMaterialManager.load_texture(model_path, detail_normalmap_texture, true, options.max_texture_size))
    material.set_shader_parameter("detail_scale", variant.get_parameter("detail_scale", 1.0))
    material.set_shader_parameter("detail_height_scale", variant.get_parameter("detail_height_scale", 1.0))


func _apply_parallax(
    mmat: MaszynaMaterial,
    variant: MaszynaMaterial.MaszynaMaterialVariant,
    material: ShaderMaterial,
    texture_map: TextureMap,
    model_path: String,
    options: MaszynaMaterialManager.MaterialOptions,
) -> void:
    var diffuse_texture_path: String = _texture_path(variant, texture_map, texture_map.albedo)
    var normalmap_texture_path: String = _texture_path(variant, texture_map, texture_map.normalmap)
    var detail_normalmap_texture_path: String = _texture_path(variant, texture_map, texture_map.detail_normalmap)

    var albedo_texture:Texture = MaszynaMaterialManager.UNKNOWN_TEXTURE
    if diffuse_texture_path:
        albedo_texture = MaszynaMaterialManager.load_texture(model_path, diffuse_texture_path, false, options.max_texture_size)
        if albedo_texture is Texture2D and _texture_has_alpha(albedo_texture, model_path, diffuse_texture_path):
            mmat.transparent = true

    var normal_texture:Texture = MaszynaMaterialManager.UNKNOWN_TEXTURE
    if normalmap_texture_path:
        normal_texture = MaszynaMaterialManager.load_texture(model_path, normalmap_texture_path, true, options.max_texture_size)

    var detail_normal_texture:Texture = MaszynaMaterialManager.UNKNOWN_TEXTURE
    var use_detail_normal:bool = false
    if detail_normalmap_texture_path:
        detail_normal_texture = MaszynaMaterialManager.load_texture(model_path, detail_normalmap_texture_path, true, options.max_texture_size)
        use_detail_normal = true

    var albedo_multiplier:Color = Color(1.0, 1.0, 1.0, 1.0)
    if not diffuse_texture_path:
        albedo_multiplier = options.diffuse_color

    if variant.has_parameter("diffuse"):
        albedo_multiplier = Color(
            variant.get_parameter("diffuse"),
            variant.get_parameter("diffuse"),
            variant.get_parameter("diffuse"),
            1.0
        )

    var alpha_scissor_threshold:float = 0.5
    var use_alpha_scissor := false

    if mmat.transparent:
        alpha_scissor_threshold = 0.70
        use_alpha_scissor = true

    material.set_shader_parameter("diffuse_texture", albedo_texture)
    material.set_shader_parameter("normal_texture", normal_texture)
    material.set_shader_parameter("detail_normal_texture", detail_normal_texture)
    material.set_shader_parameter("use_detail_normal", use_detail_normal)
    material.set_shader_parameter("albedo_multiplier", albedo_multiplier)
    material.set_shader_parameter("specular_strength", variant.get_parameter("specular", 0.5))
    material.set_shader_parameter("reflection_strength", variant.get_parameter("reflection", 0.0))
    material.set_shader_parameter("glossiness", variant.get_parameter("glossiness", 10.0))
    material.set_shader_parameter("detail_scale", variant.get_parameter("detail_scale", 1.0))
    material.set_shader_parameter("detail_height_scale", variant.get_parameter("detail_height_scale", 1.0))
    material.set_shader_parameter("height_scale", variant.get_parameter("height_scale", 0.0))
    material.set_shader_parameter("height_offset", variant.get_parameter("height_offset", 0.0))
    material.set_shader_parameter("texture_size", mmat.size)
    material.set_shader_parameter("use_alpha_scissor", use_alpha_scissor)
    material.set_shader_parameter("alpha_scissor_threshold", alpha_scissor_threshold)

    var specgloss_texture_path: String = _texture_path(variant, texture_map, texture_map.specgloss)
    if specgloss_texture_path:
        material.set_shader_parameter(
            "specgloss_texture", MaszynaMaterialManager.load_texture(model_path, specgloss_texture_path, true, options.max_texture_size))

func _apply_water(
    mmat: MaszynaMaterial,
    variant: MaszynaMaterial.MaszynaMaterialVariant,
    material: ShaderMaterial,
    texture_map: TextureMap,
    model_path: String,
    options: MaszynaMaterialManager.MaterialOptions,
) -> void:
    var diffuse_texture_path: String = _texture_path(variant, texture_map, texture_map.albedo)
    var normalmap_texture_path: String = _texture_path(variant, texture_map, texture_map.normalmap)
    var dudvmap_texture_path: String = _texture_path(variant, texture_map, texture_map.dudvmap)
    var specgloss_texture_path: String = _texture_path(variant, texture_map, texture_map.specgloss)

    var diffuse_texture: Texture = MaszynaMaterialManager.UNKNOWN_TEXTURE
    if diffuse_texture_path:
        diffuse_texture = MaszynaMaterialManager.load_texture(model_path, diffuse_texture_path, false, options.max_texture_size)
        if diffuse_texture is Texture2D and _texture_has_alpha(diffuse_texture, model_path, diffuse_texture_path):
            mmat.transparent = true

    var normal_texture: Texture = MaszynaMaterialManager.UNKNOWN_TEXTURE
    if normalmap_texture_path:
        normal_texture = MaszynaMaterialManager.load_texture(model_path, normalmap_texture_path, true, options.max_texture_size)

    var dudv_texture: Texture = MaszynaMaterialManager.UNKNOWN_TEXTURE
    if dudvmap_texture_path:
        dudv_texture = MaszynaMaterialManager.load_texture(model_path, dudvmap_texture_path, false, options.max_texture_size)

    var material_color := Vector4(1.0, 1.0, 1.0, 0.0)
    if variant.has_parameter_vec4("color"):
        material_color = variant.get_parameter_vec4("color")

    material.set_shader_parameter("diffuse_texture", diffuse_texture)
    material.set_shader_parameter("normal_texture", normal_texture)
    material.set_shader_parameter("dudv_texture", dudv_texture)
    material.set_shader_parameter("material_color", Color(
        material_color.x,
        material_color.y,
        material_color.z,
        material_color.w
    ))
    material.set_shader_parameter("reflection_strength", variant.get_parameter("reflection", 0.0))
    material.set_shader_parameter("glossiness", variant.get_parameter("glossiness", 10.0))
    material.set_shader_parameter("wave_strength", variant.get_parameter("wave_strength", 0.05))
    material.set_shader_parameter("wave_speed", variant.get_parameter("wave_speed", 0.02))

    if variant.shader == "water_specgloss":
        var specgloss_texture: Texture = MaszynaMaterialManager.UNKNOWN_TEXTURE
        if specgloss_texture_path:
            specgloss_texture = MaszynaMaterialManager.load_texture(model_path, specgloss_texture_path, true, options.max_texture_size)
        material.set_shader_parameter("specgloss_texture", specgloss_texture)


## mat_rain_windscreen.frag: cab glass with raindrops wiped by the wipermask. Rain and wiper state
## come in as global shader uniforms.
func _apply_rain_windscreen(
    mmat: MaszynaMaterial,
    variant: MaszynaMaterial.MaszynaMaterialVariant,
    material: ShaderMaterial,
    texture_map: TextureMap,
    model_path: String,
    options: MaszynaMaterialManager.MaterialOptions,
) -> void:
    var textures: Dictionary[String, String] = {
        "diffuse_texture": texture_map.albedo,
        "raindrops_atlas": texture_map.raindropsatlas,
        "wiper_mask": texture_map.wipermask,
    }
    for parameter: String in textures:
        var texture_path: String = _texture_path(variant, texture_map, textures[parameter])
        if texture_path:
            material.set_shader_parameter(parameter, MaszynaMaterialManager.load_texture(model_path, texture_path, false, options.max_texture_size))
    material.set_shader_parameter("raindrop_grid_size", variant.get_parameter("raindrop_grid_size", 1.0))
    if variant.has_parameter("specular"):
        material.set_shader_parameter("specular", variant.get_parameter("specular"))
    if variant.has_parameter("glossiness"):
        material.set_shader_parameter("roughness", _roughness_from_glossiness(variant.get_parameter("glossiness")))


func _roughness_from_glossiness(glossiness: float) -> float:
    if glossiness == NAN:
        return 1.0

    var g := abs(glossiness)

    if g < 0.0001:
        return 1.0

    var max_glossiness := 3500.0
    var min_roughness := 0.18
    var max_roughness := 0.75

    var t := log(g + 1.0) / log(max_glossiness + 1.0)

    return lerp(max_roughness, min_roughness, clamp(t, 0.0, 1.0))

## The original's texture has_alpha: its data has an alpha channel - a .dds is DXT3 or DXT5, never
## DXT1 (Texture.cpp:276, 618-621), another image has four channels. Told by the format alone: the
## image's pixels are on the GPU, and reading them back stalled every frame in flight. A streamed
## .dds (RuntimeStreamedTexture2D) tells a script no format: its file's header does
func _texture_has_alpha(texture:Texture2D, model_path:String, texture_path:String) -> bool:
    var format:Image.Format = Image.FORMAT_MAX
    if texture is ImageTexture:
        format = (texture as ImageTexture).get_format()
    elif texture is CompressedTexture2D:
        format = (texture as CompressedTexture2D).get_format()
    else:
        return MaszynaMaterialManager.texture_file_has_alpha(model_path, texture_path)
    return format in ALPHA_FORMATS
