extends MaszynaGutTest

## Where the game reads a vehicle's texture and material of (MaszynaMaterialManager.texture_file_find(),
## MaszynaMaterialParser.material_file_find()): of the vehicle's own folder, else of the shared
## textures/ - a tool tells the vehicle's own files from the game's shared ones by it (#460)

const GAME_DIR:String = "res://tests/fixtures/data_files"
const MODEL_PATH:String = "dynamic/test_vehicle"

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
