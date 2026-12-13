extends MaszynaGutTest

## A scenery model placement that declares a light gets a real RenderingServer light: registered
## with MaszynaE3DRenderingServer, streamed in by SceneryStreamingServer around the camera, switched by
## the light level. This is the whole path a street lamp in a scenery takes, with a model loader
## of its own instead of the game directory.

const NIGHT_LIGHT_LEVEL: float = 0.1
const DAY_LIGHT_LEVEL: float = 1.0
const MIDDAY: float = 12.0
## maszyna/scenery/lights/mode
const LIGHTS_OFF: int = 0
const ECONOMY: int = 1
const HIGH_QUALITY: int = 2
## Long enough for a planning pass (SceneryStreamingServer.INTERVAL_MSEC) plus the build budget
const STREAM_TIMEOUT: float = 3.0
const FIXTURES_GAME_DIR: String = "res://tests/fixtures"
## A shunting signal dwarf: its lamps declare cones of 22.5 degrees reaching 40 m
const SIGNAL_MODEL: String = "models/sem/karzelki/ktmnb"
## MaszynaE3DLightFactory::DEFAULT_SIGNAL_LIGHT_ENERGY, DEFAULT_SIGNAL_LIGHT_RANGE,
## DEFAULT_SIGNAL_LIGHT_CONE
const SIGNAL_LIGHT_ENERGY: float = 0.2
const SIGNAL_LIGHT_RANGE: float = 3.0
const SIGNAL_LIGHT_CONE: float = 80.0
## The settings are registered from the C++ float constants
const EPSILON: float = 0.0001

var _camera: Camera3D
var _instance: RID
var _previous_game_dir: String = ""


func before_each() -> void:
    ProjectSettings.set_setting("maszyna/scenery/lights/mode", HIGH_QUALITY)
    _camera = Camera3D.new()
    add_child_autoqfree(_camera)
    _camera.global_position = Vector3.ZERO
    SceneryStreamingServer.streaming_set_camera(_camera.get_instance_id())
    MaszynaE3DRenderingServer.model_set_loader(_load_model)
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(FIXTURES_GAME_DIR)


func after_each() -> void:
    if _instance.is_valid():
        MaszynaE3DRenderingServer.instance_free(_instance)
        _instance = RID()
    SceneryStreamingServer.streaming_set_camera(0)
    MaszynaE3DRenderingServer.model_set_loader(MaszynaE3DModelManager.load_model)
    MaszynaE3DRenderingServer.environment_set_time(MIDDAY)
    MaszynaE3DRenderingServer.environment_set_light_level(DAY_LIGHT_LEVEL)
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


func test_declared_spotlight_is_streamed_in_and_follows_the_light_level() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    _instance = _register_lamp()
    MaszynaE3DRenderingServer.instance_set_lights_modes(_instance, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])

    var statistics: Dictionary = await _await_lights()
    assert_eq(statistics["spot"], 1, "the model's FREE_SPOTLIGHT became a real spot light")
    assert_eq(statistics["omni"], 0)
    assert_eq(statistics["lit"], 1, "and it is lit, because it is dark")

    MaszynaE3DRenderingServer.environment_set_light_level(DAY_LIGHT_LEVEL)
    assert_eq(MaszynaE3DRenderingServer.light_get_statistics()["lit"], 0, "unlit again in daylight")


## The lamp's arm (_load_model()): its cone's reach, and where it stands in the model
const LAMP_RANGE: float = 40.0
const LAMP_ARM_ORIGIN: Vector3 = Vector3(-2.0, 8.0, 0.0)
const LAMP_PLACE: Vector3 = Vector3(5.0, 0.0, 0.0)
## The name the server is registered by as a backend of ModelRenderingServer (MaszynaE3DRenderingServer::BACKEND_NAME)
const BACKEND_NAME: String = "maszyna"


func test_a_streamed_in_lamp_is_listed_as_its_light_was_built() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    _instance = MaszynaE3DRenderingServer.instance_register(
        "models/test/test_lamp_40_1", [], Transform3D(Basis(), LAMP_PLACE), 0.0, 100.0,
        _camera.get_world_3d().scenario,
    )
    MaszynaE3DRenderingServer.instance_set_lights_modes(_instance, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])
    # its light object made as the placement is built, its RenderingServer light as the light streams in
    var listed: Array[Dictionary] = await _await_listed_lights()
    assert_eq(listed.size(), 1, "its one spot light")
    var lamp: Dictionary = listed[0] if listed else {}
    assert_eq(lamp.get("backend"), BACKEND_NAME, "of the server's backend")
    assert_eq(lamp.get("model"), "test_lamp_40_1", "of its model")
    assert_eq(lamp.get("light"), "00", "the model's light 00")
    assert_eq(lamp.get("type"), RenderingServer.LIGHT_SPOT, "a spot")
    assert_eq(lamp.get("scenario"), _camera.get_world_3d().scenario, "in the placement's scenario")
    assert_eq(lamp.get("position"), LAMP_PLACE + LAMP_ARM_ORIGIN, "where its arm stands")
    assert_true(lamp.get("visible", false), "lit, because it is dark")
    assert_eq(lamp.get("shadow"), ProjectSettings.get_setting("maszyna/scenery/lights/cast_shadows"),
            "casting shadows as the scenery's lights do")
    assert_gt(float(lamp.get("energy", 0.0)), 0.0, "of an energy")
    assert_almost_eq(float(lamp.get("range", 0.0)), LAMP_RANGE, EPSILON, "reaching as its cone declares")

    MaszynaE3DRenderingServer.environment_set_light_level(DAY_LIGHT_LEVEL)
    listed = _listed_lights()
    assert_false(listed[0].get("visible", true) if listed else true, "out in daylight")


func test_wide_cone_becomes_an_omni_light() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    # elektryczne/lampa_parkowa01 declares 117 degrees, past Godot's spot limit
    _instance = _register_lamp(117.2)
    MaszynaE3DRenderingServer.instance_set_lights_modes(_instance, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])

    var statistics: Dictionary = await _await_lights()
    assert_eq(statistics["omni"], 1, "a cone wider than 90 degrees cannot be a spot")
    assert_eq(statistics["spot"], 0)


func test_economy_mode_merges_a_multi_armed_lamp_into_one_light() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    ProjectSettings.set_setting("maszyna/scenery/lights/mode", ECONOMY)
    _instance = _register_lamp(40.0, 5)
    MaszynaE3DRenderingServer.instance_set_lights_modes(_instance, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])

    var statistics: Dictionary = await _await_lights()
    assert_eq(statistics["spot"] + statistics["omni"], 1, "five arms become one light")
    assert_eq(statistics["lit"], 1)


func test_lamps_cast_their_shadows_within_a_distance_of_their_own() -> void:
    # their shadows end long before the lights do, so the lamps near the camera share the atlas
    assert_eq(ProjectSettings.get_setting("maszyna/scenery/lights/shadow_distance"), 50.0)
    assert_lt(float(ProjectSettings.get_setting("maszyna/scenery/lights/shadow_distance")),
            float(ProjectSettings.get_setting("reloaded/scenery/lights/distance")))


func test_a_lamps_cone_covers_the_patch_its_model_draws() -> void:
    # the cone reaches past the patch: the pool fades towards its edge, so a cone only as wide as
    # the patch would leave the patch's edge dark
    assert_eq(ProjectSettings.get_setting("maszyna/scenery/lights/lamp_cone_scale"), 1.5)


func test_a_lamps_pool_fades_towards_the_edge_of_its_cone() -> void:
    # above Godot's 1.0 a spot's light falls from its axis on, not only at the rim of its cone
    assert_eq(ProjectSettings.get_setting("maszyna/scenery/lights/lamp_angle_attenuation"), 3.0)


func test_lights_off_creates_no_real_lights() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    ProjectSettings.set_setting("maszyna/scenery/lights/mode", LIGHTS_OFF)
    _instance = _register_lamp(40.0, 5)
    MaszynaE3DRenderingServer.instance_set_lights_modes(_instance, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])

    await wait_seconds(1.0)
    var statistics: Dictionary = MaszynaE3DRenderingServer.light_get_statistics()
    assert_eq(statistics["spot"] + statistics["omni"], 0, "only the lit submodels, no real lights")


func test_high_quality_keeps_every_arm() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    ProjectSettings.set_setting("maszyna/scenery/lights/mode", HIGH_QUALITY)
    _instance = _register_lamp(40.0, 5)
    MaszynaE3DRenderingServer.instance_set_lights_modes(_instance, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])

    var statistics: Dictionary = await _await_lights()
    assert_eq(statistics["spot"] + statistics["omni"], 5, "one light per arm")


func test_a_lamp_without_a_spotlight_is_lit_from_its_halo_over_its_patch() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    # elektryczne/latarnie_cnodax/slup_betonowy_6m_wysiegnik_k_oprawa-orz7: a halo and a patch,
    # named after its fixture
    _instance = _register_model("models/test/halo_lamp_patch")
    MaszynaE3DRenderingServer.instance_set_lights_modes(_instance, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])

    var statistics: Dictionary = await _await_lights()
    assert_eq(statistics["spot"], 1, "the halo became a spot light over the patch")
    assert_eq(statistics["lit"], 1)


func test_a_lamp_fixture_without_its_patch_is_lit_from_its_halo() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    # elektryczne/opr_sgp340: the halo alone, at the fixture's own origin; its patch is a model of
    # its own
    _instance = _register_model("models/test/halo_lamp_fixture")
    MaszynaE3DRenderingServer.instance_set_lights_modes(_instance, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])

    var statistics: Dictionary = await _await_lights()
    assert_eq(statistics["spot"], 1, "the fixture shines down from its halo")
    assert_eq(statistics["lit"], 1)


func test_a_shelter_lights_the_patch_it_draws_from_one_area_light() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    # otoczenie/obiekty_stacyjne/wiata1: its lamps 3.5 m up, the patch they light drawn on the
    # ground in the halo's material
    _instance = _register_model("models/test/halo_lamp_shelter")
    MaszynaE3DRenderingServer.instance_set_lights_modes(_instance, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])

    var statistics: Dictionary = await _await_lights()
    assert_eq(statistics["area"], 1, "the patch is lit by one area light")
    assert_eq(statistics["spot"] + statistics["omni"], 0, "and taken for no lamp head")
    assert_eq(statistics["lit"], 1)


func test_economy_mode_lights_the_fixtures_of_one_pole_once() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    ProjectSettings.set_setting("maszyna/scenery/lights/mode", ECONOMY)
    var pole: Array[RID] = _register_pole()

    var statistics: Dictionary = await _await_lights()
    assert_eq(statistics["spot"] + statistics["omni"], 1, "two fixtures on a pole are one light")
    _free_all(pole)


func test_high_quality_lights_every_fixture_of_a_pole() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    ProjectSettings.set_setting("maszyna/scenery/lights/mode", HIGH_QUALITY)
    var pole: Array[RID] = _register_pole()

    await _await_lights()
    await wait_seconds(0.5)
    var statistics: Dictionary = MaszynaE3DRenderingServer.light_get_statistics()
    assert_eq(statistics["spot"] + statistics["omni"], 2, "one light a fixture")
    _free_all(pole)


func test_a_model_with_a_light_and_no_halo_gets_no_real_light() -> void:
    MaszynaE3DRenderingServer.environment_set_light_level(NIGHT_LIGHT_LEVEL)
    # a house with lit windows under light_on00
    _instance = _register_model("models/test/halo_lamp_none")
    MaszynaE3DRenderingServer.instance_set_lights_modes(_instance, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])

    await wait_seconds(1.0)
    var statistics: Dictionary = MaszynaE3DRenderingServer.light_get_statistics()
    assert_eq(statistics["spot"] + statistics["omni"], 0, "only its lit submodels")


## A light signal lights what stands right in front of its lamps, not a hard disc on the tracks
## nor the ladder behind its head: its lamps are wide, weak spots forward from their lenses, not
## the cones they declare
func test_a_light_signals_lamps_are_wide_weak_spots_not_their_cones() -> void:
    var aspects: Dictionary = {"ms1": PackedFloat32Array([1.0, 0.0])}
    _instance = _register_signal(MaszynaSignalHeadKindFactory.create_kind(aspects))

    var statistics: Dictionary = await _await_lights()
    assert_gt(statistics["spot"], 0, "its lamps are spot lights")
    assert_eq(statistics["omni"], 0, "and none lights the head's back")
    assert_almost_eq(float(ProjectSettings.get_setting("maszyna/scenery/lights/signal_energy")),
            SIGNAL_LIGHT_ENERGY, EPSILON, "a quarter of a lamp's")
    assert_almost_eq(float(ProjectSettings.get_setting("maszyna/scenery/lights/signal_range")),
            SIGNAL_LIGHT_RANGE, EPSILON)
    assert_almost_eq(float(ProjectSettings.get_setting("maszyna/scenery/lights/signal_cone")),
            SIGNAL_LIGHT_CONE, EPSILON, "nothing behind the lens")


## Every lit model of a scenery draws a signal head, a street lamp too: one no `lights` event is
## aimed at has the generic kind and keeps the cones it declares
func test_a_lit_model_of_the_generic_kind_keeps_its_cones() -> void:
    _instance = _register_signal(MaszynaSceneryProvider.GENERIC_SIGNAL_HEAD_KIND)

    var statistics: Dictionary = await _await_lights()
    assert_gt(statistics["spot"], 0, "its declared cones stay spot lights")
    assert_eq(statistics["omni"], 0)


func _register_lamp(light_angle: float = 40.0, arms: int = 1) -> RID:
    return _register_model("models/test/test_lamp_%d_%d" % [int(light_angle), arms])


## Two lamp fixtures on one pole, as Bałtyk places elektryczne/opr_sgp340: 9.35 m up, 0.93 m apart
func _register_pole() -> Array[RID]:
    var pole: Array[RID] = []
    for side: float in [-0.465, 0.465]:
        var fixture: RID = MaszynaE3DRenderingServer.instance_register(
            "models/test/halo_lamp_fixture", [], Transform3D(Basis(), Vector3(0.0, 9.35, side)), 0.0, 100.0,
            _camera.get_world_3d().scenario,
        )
        MaszynaE3DRenderingServer.instance_set_lights_modes(fixture, [float(MaszynaE3DRenderingServer.LIGHT_MODE_DARK)])
        pole.append(fixture)
    return pole


## The dwarf, drawing a signal head of [param kind] as the scenery's lit models do
## (SceneryServer.build_signal_head())
func _register_signal(kind: SignalHeadKind) -> RID:
    var instance: RID = _register_model(SIGNAL_MODEL)
    var signal_head: RID = SignallingServer.signal_head_create()
    MaszynaE3DRenderingServer.instance_attach_signal_head(instance, signal_head)
    SignallingServer.signal_head_set_kind(signal_head, kind)
    return instance


func _free_all(registered: Array[RID]) -> void:
    for instance: RID in registered:
        MaszynaE3DRenderingServer.instance_free(instance)


func _register_model(model_filename: String) -> RID:
    return MaszynaE3DRenderingServer.instance_register(
        model_filename, [], Transform3D(), 0.0, 100.0, _camera.get_world_3d().scenario,
    )


## Waits for the streaming server to build the registered placement's lights: the test's instance's, as
## ModelRenderingServer lists them
func _await_listed_lights() -> Array[Dictionary]:
    var waited: float = 0.0
    while waited < STREAM_TIMEOUT and not _listed_lights():
        await wait_seconds(0.1)
        waited += 0.1
    return _listed_lights()


## The lights of the test's instance, as ModelRenderingServer lists them
func _listed_lights() -> Array[Dictionary]:
    var listed: Array[Dictionary] = []
    for light: Dictionary in ModelRenderingServer.light_get_list():
        if light["instance"] == _instance:
            listed.append(light)
    return listed


## Waits for the streaming server to build the registered placement
func _await_lights() -> Dictionary:
    var waited: float = 0.0
    while waited < STREAM_TIMEOUT:
        var statistics: Dictionary = MaszynaE3DRenderingServer.light_get_statistics()
        if statistics["total"] > 0:
            return statistics
        await wait_seconds(0.1)
        waited += 0.1
    return MaszynaE3DRenderingServer.light_get_statistics()


## Stands in for MaszynaE3DModelManager: a lamp with one light_on00 holding a FREE_SPOTLIGHT, or
## one without (_load_halo_lamp()); the signal is the fixture's own
func _load_model(data_path: String, model_filename: String) -> MaszynaE3DModel:
    if data_path.path_join(model_filename) == SIGNAL_MODEL:
        return MaszynaE3DModelManager.load_model(data_path, model_filename)
    if model_filename.get_file().begins_with("halo_lamp_"):
        return _load_halo_lamp(model_filename.get_file().trim_prefix("halo_lamp_"))
    var angle: float = float(model_filename.get_slice("_", 2))
    var arms: int = int(model_filename.get_slice("_", 3))
    var model: MaszynaE3DModel = MaszynaE3DModel.new()
    var light_on: MaszynaE3DSubModel = MaszynaE3DSubModel.new()
    light_on.resource_name = "light_on00"
    light_on.submodel_type = MaszynaE3DSubModel.SUBMODEL_TRANSFORM
    var arm_submodels: Array[MaszynaE3DSubModel] = []
    for i in range(maxi(arms, 1)):
        var spotlight: MaszynaE3DSubModel = MaszynaE3DSubModel.new()
        spotlight.resource_name = "fspot%02d" % i
        spotlight.submodel_type = MaszynaE3DSubModel.SUBMODEL_FREE_SPOTLIGHT
        spotlight.light_angle = angle
        spotlight.light_range = 40.0
        spotlight.transform = Transform3D(Basis(), Vector3(float(i) - 2.0, 8.0, 0.0))
        arm_submodels.append(spotlight)
    light_on.submodels = arm_submodels
    model.submodels = [light_on]
    var definition: MaszynaE3DModelLightDefinition = MaszynaE3DModelLightDefinition.new()
    definition.on_submodel_path = NodePath("light_on00")
    model.register_light("00", definition)
    return model


## A light_on00 with no FREE_SPOTLIGHT: with `kind` "patch" the halo of a head 7 m up and the lit
## patch on the ground, "fixture" the halo alone at the model's origin, "none" a lit window,
## "shelter" a shelter's lamps over the patch it draws in the halo's material
func _load_halo_lamp(kind: String) -> MaszynaE3DModel:
    var model: MaszynaE3DModel = MaszynaE3DModel.new()
    var light_on: MaszynaE3DSubModel = MaszynaE3DSubModel.new()
    light_on.resource_name = "light_on00"
    light_on.submodel_type = MaszynaE3DSubModel.SUBMODEL_TRANSFORM
    var lit: Array[MaszynaE3DSubModel] = []
    var halo: MaszynaE3DSubModel = MaszynaE3DSubModel.new()
    halo.resource_name = "plane02"
    halo.submodel_type = MaszynaE3DSubModel.SUBMODEL_GL_TRIANGLES
    halo.material_name = "elektryczne/poswiata" if not kind == "none" else "okno_on"
    halo.transform = Transform3D(Basis(), Vector3(0.0, 7.0 if kind == "patch" else 0.0, 0.0))
    lit.append(halo)
    if kind == "shelter":
        # the lamps are light_on00's own geometry, the patch its one child
        var drawn_patch: BoxMesh = BoxMesh.new()
        drawn_patch.size = Vector3(7.6, 0.01, 26.5)
        halo.mesh = drawn_patch
        halo.transform = Transform3D(Basis(), Vector3(0.0, 0.12, 0.0))
        var tubes: BoxMesh = BoxMesh.new()
        tubes.size = Vector3(5.2, 3.47, 20.2)
        light_on.mesh = tubes
        light_on.material_name = "otoczenie/obiekty_stacyjne/wiata"
    if kind == "patch":
        var patch: MaszynaE3DSubModel = MaszynaE3DSubModel.new()
        patch.resource_name = "plane01"
        patch.submodel_type = MaszynaE3DSubModel.SUBMODEL_GL_TRIANGLES
        patch.material_name = "elektryczne/light1"
        var quad: BoxMesh = BoxMesh.new()
        quad.size = Vector3(15.0, 0.01, 9.0)
        patch.mesh = quad
        lit.append(patch)
    light_on.submodels = lit
    model.submodels = [light_on]
    var definition: MaszynaE3DModelLightDefinition = MaszynaE3DModelLightDefinition.new()
    definition.on_submodel_path = NodePath("light_on00")
    model.register_light("00", definition)
    return model
