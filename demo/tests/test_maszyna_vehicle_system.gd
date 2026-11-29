extends MaszynaGutTest

## MaszynaVehicleSystem: a MaSzyna vehicle built through the servers from what a `dynamic`
## says, held by its handle alone - no node of its own.

const TEST_GAME_DIR:String = "user://gut/vehicle_template"
const DATA_PATH:String = "fixtures"
const FILE_NAME:String = "test_vehicle"
## test_vehicle with a one-position master controller - a wagon (FizTrainCntrlParser)
const WAGON_FILE_NAME:String = "test_wagon"
const PLAYER_SCENE:PackedScene = preload("res://addons/libreloaded/player/player.tscn")
## Long enough for MaszynaVehicleSoundServer's sweep to find the vehicle within earshot and build its sound
const SOUND_TIMEOUT:float = 5.0
## Exterior, cabin and running - the fixture has no running sounds of its own, but a train always has
## the default flat spot sound (DynObj.cpp:7200-7202)
const PLAYERS_PER_VEHICLE:int = 3

var _previous_game_dir:String
var _vehicles:Array[RID] = []


func before_each() -> void:
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    var fixture_dir:String = TEST_GAME_DIR.path_join(DATA_PATH)
    DirAccess.make_dir_recursive_absolute(fixture_dir)
    var mmd:FileAccess = FileAccess.open(fixture_dir.path_join(FILE_NAME + ".mmd"), FileAccess.WRITE)
    mmd.store_string("models: test_vehicle.t3d\n")
    mmd.close()
    var fiz:FileAccess = FileAccess.open(fixture_dir.path_join(FILE_NAME + ".fiz"), FileAccess.WRITE)
    fiz.store_string(FileAccess.get_file_as_string("res://tests/fixtures/test_vehicle.fiz"))
    fiz.close()
    var wagon_mmd:FileAccess = FileAccess.open(fixture_dir.path_join(WAGON_FILE_NAME + ".mmd"), FileAccess.WRITE)
    wagon_mmd.store_string("models: test_vehicle.t3d\n")
    wagon_mmd.close()
    var wagon_fiz:FileAccess = FileAccess.open(fixture_dir.path_join(WAGON_FILE_NAME + ".fiz"), FileAccess.WRITE)
    wagon_fiz.store_string(FileAccess.get_file_as_string("res://tests/fixtures/test_vehicle.fiz").replace("MCPN=11", "MCPN=1"))
    wagon_fiz.close()
    MaszynaGameDirectory.save_game_dir(TEST_GAME_DIR)


func after_each() -> void:
    for vehicle:RID in _vehicles:
        MaszynaVehicleSystem.vehicle_free(vehicle)
    _vehicles.clear()
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)
    await wait_idle_frames(2)


func _create(vehicle_name:String, file_name:String = FILE_NAME,
        driver:MaszynaVehicleData.DriverType = MaszynaVehicleData.DriverType.DRIVER_NOBODY) -> RID:
    var dynamic:MaszynaVehicleData = MaszynaVehicleData.new()
    dynamic.vehicle_id = vehicle_name
    dynamic.data_path = DATA_PATH
    dynamic.file_name = file_name
    dynamic.driver_type = driver
    var vehicle:RID = MaszynaVehicleSystem.vehicle_create(dynamic, get_instance_id())
    _vehicles.append(vehicle)
    if not await wait_until(VehicleServer.vehicle_is_built.bind(vehicle), BUILD_TIMEOUT):
        fail_test("the vehicle was not built within %.0f s" % BUILD_TIMEOUT)
    return vehicle


func test_a_vehicle_is_built_by_its_handle_without_a_node() -> void:
    var vehicle:RID = await _create("system_test")

    assert_true(VehicleServer.vehicle_is_simulation_ready(vehicle), "it has its simulation")
    assert_eq(VehicleServer.vehicle_get_rid_by_id("system_test"), vehicle, "found by the scenery's name of it")
    assert_true(RailVehicleServer.vehicle_is_attached(vehicle), "it is a rail vehicle")
    assert_true(RailVehicleRenderingServer.vehicle_is_attached(vehicle), "it is drawn")
    assert_eq(find_children("", "RailVehicle3D", true, false).size(), 0, "no node stands for it")
    assert_eq(MaszynaVehicleSystem.vehicle_get_dynamic(vehicle).vehicle_id, "system_test")


## A vehicle with no exterior built - beyond the draw distance, here with no camera at all - is
## passed over when the real mirrors are switched: it gets them once its exterior is built
func test_switching_the_real_mirrors_passes_over_a_vehicle_without_its_exterior() -> void:
    var vehicle:RID = await _create("system_test_no_exterior")
    assert_false(RailVehicleRenderingServer.vehicle_get_model(vehicle).is_valid(), "no exterior is built")
    var real_mirrors:bool = ProjectSettings.get_setting(MaszynaVehicleSystem.REAL_MIRRORS_SETTING)

    ProjectSettings.set_setting(MaszynaVehicleSystem.REAL_MIRRORS_SETTING, not real_mirrors)
    await wait_idle_frames(2)
    ProjectSettings.set_setting(MaszynaVehicleSystem.REAL_MIRRORS_SETTING, real_mirrors)
    await wait_idle_frames(2)

    assert_engine_error_count(0, "no exterior asked of a vehicle that has none")


## A `dynamic` that names no file has nothing to be built from
func test_a_vehicle_without_a_file_is_built_without_a_simulation() -> void:
    var vehicle:RID = await _create("system_test_missing", "")

    assert_true(VehicleServer.vehicle_is_built(vehicle), "its turn came")
    assert_false(VehicleServer.vehicle_is_simulation_ready(vehicle))


## The fixture's MMD defines no cab: a locomotive's scenery driver gets the cabin of its end all
## the same (MASZYNA_ORIGINAL_QUIRKS.md, "Every vehicle has three cab positions")
func test_a_driver_of_an_end_without_a_cab_definition_is_seated_in_a_locomotive() -> void:
    var vehicle:RID = await _create("system_test_rear_driver", FILE_NAME, MaszynaVehicleData.DriverType.DRIVER_REAR)

    var cabin:RID = RailVehicleServer.vehicle_get_driver_cabin(vehicle)
    assert_true(cabin.is_valid(), "the driver sits in a cabin")
    assert_eq(RailVehicleServer.cabin_get_kind(cabin), RailVehicleCabinKind.RAIL_VEHICLE_CABIN_REAR, "of the rear end")
    assert_false(RailVehicleServer.vehicle_get_cabin(vehicle, RailVehicleCabinKind.RAIL_VEHICLE_CABIN_FRONT).is_valid(), "no other cabin is made up")
    assert_not_null(CabinSystem.vehicle_get_cab_logic(vehicle), "and drives through the cab logic")


func test_a_wagon_given_a_driver_has_no_cabin_for_it() -> void:
    var vehicle:RID = await _create("system_test_wagon_driver", WAGON_FILE_NAME, MaszynaVehicleData.DriverType.DRIVER_HEAD)

    assert_false(RailVehicleServer.vehicle_get_driver_cabin(vehicle).is_valid())
    assert_null(CabinSystem.vehicle_get_cab_logic(vehicle))


func test_a_freed_vehicle_is_gone_from_the_servers() -> void:
    var vehicle:RID = await _create("system_test_freed")
    _vehicles.erase(vehicle)

    MaszynaVehicleSystem.vehicle_free(vehicle)

    assert_false(MaszynaVehicleSystem.vehicle_exists(vehicle))
    assert_false(VehicleServer.vehicle_get_rid_by_id("system_test_freed").is_valid())
    assert_false(RailVehicleRenderingServer.vehicle_is_attached(vehicle), "drawn no more")


## Two vehicles of one type share what their MMD says, and still sound each on its own: a sound
## bank of its own, built once the listener is within earshot, gone with the vehicle
func test_vehicles_of_one_type_have_their_own_sound_built_within_earshot() -> void:
    var first:RID = await _create("system_test_0")
    var second:RID = await _create("system_test_1")
    assert_eq(_sound_players().size(), 0, "no sound is built before a listener is near")

    var player:Player = PLAYER_SCENE.instantiate()
    add_child_autoqfree(player)
    await wait_until(
            func() -> bool: return _sound_players().size() == 2 * PLAYERS_PER_VEHICLE, SOUND_TIMEOUT)

    var players:Array[Node] = _sound_players()
    assert_eq(players.size(), 2 * PLAYERS_PER_VEHICLE, "each vehicle has its exterior, its cabin and its running player")
    var banks:Array[SfxBank] = []
    for sound_player:Node in players:
        var bank:SfxBank = (sound_player as SfxPlayer3D).bank
        assert_false(banks.has(bank), "a bank shared by two players")
        banks.append(bank)

    _vehicles.erase(first)
    _vehicles.erase(second)
    MaszynaVehicleSystem.vehicle_free(first)
    MaszynaVehicleSystem.vehicle_free(second)
    await wait_idle_frames(2)
    assert_eq(_sound_players().size(), 0, "the sound goes with its vehicle")


## A vehicle's sound built anew of its MMD (vehicle_sounds_rebuild()): its players of before gone, as
## many built again, the vehicle left as it is; one of no sound built yet not built ahead of its turn
func test_a_vehicles_sound_is_built_anew_of_its_mmd() -> void:
    var vehicle:RID = await _create("system_test_0")
    MaszynaVehicleSystem.vehicle_sounds_rebuild(vehicle)
    assert_eq(_sound_players().size(), 0, "not built ahead of the listener coming near")
    var player:Player = PLAYER_SCENE.instantiate()
    add_child_autoqfree(player)
    await wait_until(func() -> bool: return _sound_players().size() == PLAYERS_PER_VEHICLE, SOUND_TIMEOUT)
    var before:Array[Node] = _sound_players()

    MaszynaVehicleSystem.vehicle_sounds_rebuild(vehicle)
    await wait_idle_frames(2)

    var after:Array[Node] = _sound_players()
    assert_eq(after.size(), PLAYERS_PER_VEHICLE, "as many players built again")
    for sound_player:Node in after:
        assert_false(sound_player in before, "a player of its own anew")
    assert_true(VehicleServer.vehicle_exists(vehicle), "the vehicle left as it is")


## The sound players the system has built, for whatever vehicles
func _sound_players() -> Array[Node]:
    return MaszynaVehicleSystem.find_children("", "SfxPlayer3D", true, false)


## reports#82: the RZD 12-119 (LoadAccepted=coal,ruda1,ruda2,drzewo) given `logs` by the scenery is
## left empty, as the original assigns no load it does not accept (AssignLoad()) - its model is
## drawn only for an accepted one
func test_a_load_the_vehicle_does_not_accept_has_no_model() -> void:
    var mmd_data:MaszynaVehicleMmdData = MaszynaVehicleMmdData.new()
    mmd_data.load_models = {"logs": "loads/logs", "coal": "loads/coal"} as Dictionary[String, String]
    var accepted:Array[String] = ["coal", "ruda1", "ruda2", "drzewo"]

    assert_eq(MaszynaRailVehicle3DInstancer.load_model_filename(mmd_data, "logs", accepted), "",
            "logs are no load of its")
    assert_eq(MaszynaRailVehicle3DInstancer.load_model_filename(mmd_data, "coal", accepted), "loads/coal",
            "coal is, drawn as its MMD names it")
