extends MaszynaGutTest

const MATERIALS_GAME_DIR = "res://tests/materials"
## The falloff cone of the declared lights below [deg]
const DECLARED_CONE: float = 30.0
## MaszynaE3DLightFactory::MIN_DECLARED_SPOT_ANGLE_ATTENUATION
const HARDEST_SPOT_ANGLE_ATTENUATION: float = 0.05
const EPSILON: float = 0.001

var _previous_game_dir: String = ""


func before_each() -> void:
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(MATERIALS_GAME_DIR)


func after_each() -> void:
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


func test_model_instance_synchronizes_lights_state_with_model() -> void:
    var instance: MaszynaE3DModelInstance = MaszynaE3DModelInstance.new()
    instance.instancer = MaszynaE3DModelInstance.Instancer.OPTIMIZED
    instance.model = _create_model_with_lights(["front", "rear"])
    add_child_autoqfree(instance)

    instance.lights_state = {
        "front": true,
        "stale": true,
    }

    assert_eq(instance.lights_state.size(), 2, "Only lights declared by the model should remain in state")
    assert_true(instance.lights_state["front"], "Existing state value should be preserved")
    assert_false(instance.lights_state["rear"], "Missing light should be initialized as disabled")


func test_nodes_instancer_maps_light_on_prefix_family() -> void:
    var target_node: MaszynaE3DModelInstance = MaszynaE3DModelInstance.new()
    var model: MaszynaE3DModel = MaszynaE3DModel.new()
    var light_on: MaszynaE3DSubModel = _create_transform_submodel("light_on00", false)
    var light_off: MaszynaE3DSubModel = _create_transform_submodel("light_off00", true)
    var spotlight: MaszynaE3DSubModel = _create_spotlight_submodel("spotlight", false)
    var light_definition: MaszynaE3DModelLightDefinition = MaszynaE3DModelLightDefinition.new()

    light_on.submodels = [spotlight]
    model.submodels = [light_on, light_off]
    light_definition.on_submodel_path = NodePath("light_on00")
    light_definition.off_submodel_path = NodePath("light_off00")
    model.register_light("00", light_definition)

    target_node.model = model
    target_node.lights_state = {"00": false}
    add_child_autoqfree(target_node)

    var light_on_node: Node3D = target_node.get_node(NodePath("light_on00"))
    var light_off_node: Node3D = target_node.get_node(NodePath("light_off00"))
    var spotlight_node: SpotLight3D = target_node.get_node(NodePath("light_on00/spotlight"))

    assert_false(light_on_node.visible, "On node should start hidden when light is disabled")
    assert_true(light_off_node.visible, "Off node should start visible when light is disabled")
    assert_false(spotlight_node.visible, "Spotlight should start hidden when light is disabled")
    assert_eq(spotlight_node.light_specular, 0.0, "A lamp's real light is not reflected")

    target_node.lights_state = {"00": true}

    assert_true(light_on_node.visible, "On node should become visible when light is enabled")
    assert_false(light_off_node.visible, "Off node should become hidden when light is enabled")
    assert_true(spotlight_node.visible, "Spotlight should become visible when light is enabled")


## A declared light is full inside its hotspot cone and fades to nothing at its falloff cone, as
## the original lights it: a hotspot as wide as the cone is a hard edge, a cone with no hotspot the
## softest (Godot's straight fall, 1.0). The mapping was the other way round: 2.0 for a hard hotspot,
## 0 - a disc of full light - for a cone all penumbra.
func test_a_declared_lights_cone_edge_hardens_as_its_hotspot_widens() -> void:
    var all_hotspot: float = _declared_spot_angle_attenuation(cos(deg_to_rad(DECLARED_CONE)))
    var half_hotspot: float = _declared_spot_angle_attenuation(cos(deg_to_rad(0.5 * DECLARED_CONE)))
    var no_hotspot: float = _declared_spot_angle_attenuation(1.0)

    assert_lt(all_hotspot, half_hotspot, "a wider hotspot gives a harder edge")
    assert_lt(half_hotspot, no_hotspot)
    assert_almost_eq(all_hotspot, HARDEST_SPOT_ANGLE_ATTENUATION, EPSILON, "hard, but no bare 0")
    # the hotspot's rim on Godot's (1 - cos) / (1 - cos(cone)): sin^2(7.5) / sin^2(15) = 0.254
    assert_almost_eq(half_hotspot, (1.0 - 0.254) / (1.0 + 0.254), EPSILON)
    assert_almost_eq(no_hotspot, 1.0, EPSILON)


## Regression: a moving model re-applied its whole lights state once per frame, which wiped the
## visibility of every light submodel another owner had set - the cabin's own MMD indicators show
## and hide exactly those submodels, so the instrument backlight and the cab lamp blinked on for
## one frame in ten and were dark in between (see FINDINGS.md, 2026-09-23).
func test_moving_a_model_does_not_reapply_its_lights_state() -> void:
    var target_node: MaszynaE3DModelInstance = MaszynaE3DModelInstance.new()
    var model: MaszynaE3DModel = MaszynaE3DModel.new()
    var light_on: MaszynaE3DSubModel = _create_transform_submodel("light_on00", false)
    var light_off: MaszynaE3DSubModel = _create_transform_submodel("light_off00", true)
    var light_definition: MaszynaE3DModelLightDefinition = MaszynaE3DModelLightDefinition.new()

    model.submodels = [light_on, light_off]
    light_definition.on_submodel_path = NodePath("light_on00")
    light_definition.off_submodel_path = NodePath("light_off00")
    model.register_light("00", light_definition)

    target_node.model = model
    target_node.lights_state = {"00": true}
    add_child_autoqfree(target_node)

    # what the cabin's indicator widget does with the very same submodels
    var light_on_node: Node3D = target_node.get_node(NodePath("light_on00"))
    light_on_node.visible = false

    target_node.position = Vector3(0.0, 0.0, 1.0)
    await wait_idle_frames(2)

    assert_false(light_on_node.visible, "moving the model must leave its light submodels alone")


## Regression: the E3D submodel material override (now MaszynaMaterialManager.get_submodel_material())
## never populated MaterialOptions.diffuse_color from the real parsed submodel (left as a TODO, silently leaving
## every textured/named-material submodel's albedo at the shader's default white) - unlike
## test_material_manager_variants.gd's MaszynaMaterialFactory-level coverage, which only ever built
## MaterialOptions by hand and so never exercised this real instancing call path, this test goes
## through the actual material resolver entry point a real model load uses. Confirmed real: EP07's
## "wylszybki_on"/"_off" main-breaker indicator lamp submodels, diffuse (0, 0.749, 0) over a
## textured material, rendered white in-game despite the model file's own diffuse being green.
func test_get_material_override_uses_real_submodel_diffuse_color() -> void:
    var submodel: MaszynaE3DSubModel = MaszynaE3DSubModel.new()
    submodel.resource_name = "wylszybki_on"
    submodel.submodel_type = MaszynaE3DSubModel.SUBMODEL_GL_TRIANGLES
    submodel.material_name = "nontransparent_manager"
    submodel.diffuse_color = Color(0.0, 0.749, 0.0, 1.0)

    var material: ShaderMaterial = MaszynaMaterialManager.get_submodel_material(
        submodel, "test", [], MaszynaE3DRenderingServer.TRANSLUCENCY_CUTOUT,
        MaszynaMaterialManager.MAX_TEXTURE_SIZE_PROJECT_DEFAULT
    ) as ShaderMaterial

    assert_not_null(material, "a submodel with material_name should get a material override")
    if material:
        assert_eq(material.get_shader_parameter("albedo"), submodel.diffuse_color)


func _create_model_with_lights(light_names: Array[String]) -> MaszynaE3DModel:
    var model: MaszynaE3DModel = MaszynaE3DModel.new()

    for light_name: String in light_names:
        model.register_light(light_name, MaszynaE3DModelLightDefinition.new())

    return model


func _create_transform_submodel(name: String, visible: bool) -> MaszynaE3DSubModel:
    var submodel: MaszynaE3DSubModel = MaszynaE3DSubModel.new()
    submodel.resource_name = name
    submodel.submodel_type = MaszynaE3DSubModel.SUBMODEL_TRANSFORM
    submodel.visible = visible
    return submodel


func _create_spotlight_submodel(name: String, visible: bool) -> MaszynaE3DSubModel:
    var submodel: MaszynaE3DSubModel = MaszynaE3DSubModel.new()
    submodel.resource_name = name
    submodel.submodel_type = MaszynaE3DSubModel.SUBMODEL_FREE_SPOTLIGHT
    submodel.visible = visible
    return submodel


func _declared_spot_angle_attenuation(cos_hotspot: float) -> float:
    var target_node: MaszynaE3DModelInstance = MaszynaE3DModelInstance.new()
    var model: MaszynaE3DModel = MaszynaE3DModel.new()
    var light_on: MaszynaE3DSubModel = _create_transform_submodel("light_on00", true)
    var spotlight: MaszynaE3DSubModel = _create_spotlight_submodel("spotlight", true)
    var light_definition: MaszynaE3DModelLightDefinition = MaszynaE3DModelLightDefinition.new()

    spotlight.light_angle = DECLARED_CONE
    spotlight.cos_hotspot_angle = cos_hotspot
    light_on.submodels = [spotlight]
    model.submodels = [light_on]
    light_definition.on_submodel_path = NodePath("light_on00")
    model.register_light("00", light_definition)
    target_node.model = model
    add_child_autoqfree(target_node)

    var spotlight_node: SpotLight3D = target_node.get_node(NodePath("light_on00/spotlight"))
    return spotlight_node.spot_angle_attenuation
