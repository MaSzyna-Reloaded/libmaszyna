extends MaszynaGutTest

## Where the game reads a vehicle's texture and material of (MaszynaMaterialManager.texture_file_find(),
## MaszynaMaterialParser.material_file_find()): of the vehicle's own folder, else of the shared
## textures/ - a tool tells the vehicle's own files from the game's shared ones by it (#460); a
## scenery model's of textures/ and its path under models/ (#472)

const GAME_DIR:String = "res://tests/fixtures/data_files"
const MODEL_PATH:String = "dynamic/test_vehicle"
## A scenery model's data path, and its directory of textures/: its path under models/
const SCENERY_MODEL_PATH:String = "models/stacje"

var _previous_game_dir:String = ""


func before_each() -> void:
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(GAME_DIR)


func after_each() -> void:
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


func test_a_texture_of_the_vehicles_folder_is_found_there() -> void:
    assert_string_ends_with(MaszynaMaterialManager.texture_file_find(MODEL_PATH, "own"),
            "dynamic/test_vehicle/own.png")


func test_a_texture_the_vehicle_has_not_is_found_in_the_shared_textures() -> void:
    assert_string_ends_with(MaszynaMaterialManager.texture_file_find(MODEL_PATH, "shared"), "textures/shared.png")


func test_a_texture_found_nowhere_is_none() -> void:
    assert_eq(MaszynaMaterialManager.texture_file_find(MODEL_PATH, "missing"), "")


func test_a_material_is_found_in_the_vehicles_folder_else_in_the_shared_textures() -> void:
    assert_string_ends_with(MaszynaMaterialParser.material_file_find(MODEL_PATH, "own_material"),
            "dynamic/test_vehicle/own_material.mat")
    assert_string_ends_with(MaszynaMaterialParser.material_file_find(MODEL_PATH, "shared_material.mat"),
            "textures/shared_material.mat")
    assert_eq(MaszynaMaterialParser.material_file_find(MODEL_PATH, "missing"), "")


func test_a_scenery_model_s_texture_and_material_are_found_in_textures_of_its_path_under_models() -> void:
    assert_eq(MaszynaMaterialManager.texture_directory_of(SCENERY_MODEL_PATH), "textures/stacje")
    assert_eq(MaszynaMaterialManager.texture_directory_of(MODEL_PATH), "textures/dynamic/test_vehicle",
            "a vehicle's path as it is")
    assert_string_ends_with(MaszynaMaterialManager.texture_file_find(SCENERY_MODEL_PATH, "station"),
            "textures/stacje/station.png")
    assert_string_ends_with(MaszynaMaterialParser.material_file_find(SCENERY_MODEL_PATH, "station_material"),
            "textures/stacje/station_material.mat")


func test_a_scenery_model_s_skin_set_is_found_in_textures_of_its_path_under_models() -> void:
    assert_eq(MaszynaMaterialManager.skins_resolve(SCENERY_MODEL_PATH, "house"),
            PackedStringArray(["house,1", "house,2"]), "each slot of the set, of textures/stacje")
    assert_eq(MaszynaMaterialManager.skins_resolve(SCENERY_MODEL_PATH, "station"),
            PackedStringArray(["station"]), "a skin of no set itself")


## The skins of a model as its slots (MaszynaMaterialManager.skins_resolve()), of the materials' fixtures
func test_skins_resolve_maps_numbered_materials_directly_to_dynamic_slots():
    var previous_game_dir:String = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir("res://tests/materials")
    var numbered_skins:PackedStringArray = MaszynaMaterialManager.skins_resolve("", "multi_skin")
    var single_skin:PackedStringArray = MaszynaMaterialManager.skins_resolve("", "nontransparent_manager")
    MaszynaGameDirectory.save_game_dir(previous_game_dir)

    assert_eq(numbered_skins, PackedStringArray(["multi_skin,1", "multi_skin,2"]))
    assert_eq(single_skin, PackedStringArray(["nontransparent_manager"]))


## dynamic/pkp/e186_v2: "<skin>,1.dds" and "<skin>,2.dds" with no .mat, next to a 1x1 "<skin>.dds"
func test_skins_resolve_maps_numbered_textures_without_materials():
    var previous_game_dir:String = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir("res://tests/fixtures/skins_textures")
    var numbered_skins:PackedStringArray = MaszynaMaterialManager.skins_resolve("", "PLAIN")
    MaszynaGameDirectory.save_game_dir(previous_game_dir)

    assert_eq(numbered_skins, PackedStringArray(["PLAIN,1", "PLAIN,2"]))


## dynamic/pkp/st44_v2/m62-1292,1.mat: comments only, the skin's own .mat takes the first slot
func test_skins_resolve_replaces_first_slot_without_material_with_skin():
    var previous_game_dir:String = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir("res://tests/fixtures/skins_empty_slot")
    var numbered_skins:PackedStringArray = MaszynaMaterialManager.skins_resolve("", "commented")
    MaszynaGameDirectory.save_game_dir(previous_game_dir)

    assert_eq(numbered_skins, PackedStringArray(["commented", "commented,2"]))


func test_skins_resolve_preserves_explicit_slot_list():
    assert_eq(
            MaszynaMaterialManager.skins_resolve("", "skin-a,1|skin-b,2|skin-c,3|skin-d,4"),
            PackedStringArray(["skin-a,1", "skin-b,2", "skin-c,3", "skin-d,4"]))


## A set is looked for once (MaszynaMaterialManager.skins_resolve()): a scenery places a skin tens of
## thousands of times. One added to the data is found once the caches are cleared, the data is read
## again or a data path is mounted
func test_skins_resolve_looks_for_a_set_again_only_when_the_data_may_have_changed() -> void:
    var game_dir:String = ProjectSettings.globalize_path("user://test_skins_resolve")
    var textures_dir:String = game_dir.path_join("textures")
    for directory:String in ["scenery", "dynamic", "textures"]:
        DirAccess.make_dir_recursive_absolute(game_dir.path_join(directory))
    MaszynaGameDirectory.save_game_dir(game_dir)
    var alone:PackedStringArray = PackedStringArray(["tree"])
    var kept:PackedStringArray = MaszynaMaterialManager.skins_resolve("models", "tree")
    assert_eq(kept, alone, "a skin of no set")
    kept[0] = "changed by the caller"

    _write_texture(textures_dir.path_join("tree,1.png"))
    assert_eq(MaszynaMaterialManager.skins_resolve("models", "tree"), alone, "not looked for again")
    GameDataServer.cache_clear()
    assert_eq(MaszynaMaterialManager.skins_resolve("models", "tree"), PackedStringArray(["tree,1"]),
            "the caches cleared")

    _write_texture(textures_dir.path_join("tree,2.png"))
    GameDataServer.data_reload()
    assert_eq(MaszynaMaterialManager.skins_resolve("models", "tree"), PackedStringArray(["tree,1", "tree,2"]),
            "the data read again")

    _write_texture(textures_dir.path_join("tree,3.png"))
    MaszynaGameDirectory.data_path_mount("models/mounted", textures_dir)
    MaszynaGameDirectory.data_path_unmount("models/mounted")
    assert_eq(MaszynaMaterialManager.skins_resolve("models", "tree"),
            PackedStringArray(["tree,1", "tree,2", "tree,3"]), "a data path mounted")

    for file:String in DirAccess.get_files_at(textures_dir):
        DirAccess.remove_absolute(textures_dir.path_join(file))
    for directory:String in ["scenery", "dynamic", "textures", ""]:
        DirAccess.remove_absolute(game_dir.path_join(directory).trim_suffix("/"))


func _write_texture(path:String) -> void:
    Image.create_empty(1, 1, false, Image.FORMAT_RGB8).save_png(path)
