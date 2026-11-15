extends MaszynaGutTest

## MaszynaVehicleCatalogProvider: the vehicles of MaSzyna's index for the catalogue, of the launcher's
## category their category code says (a carriage by its series letter), named in its languages, a
## livery for each skin, a type of vehicle for each model and texture group with a vehicle in each of
## its skins, the launcher's search; and the MaSzyna data of a vehicle derived from the catalogue's
## name and livery, and the formations its index groups its skin lines in

const GAME_DIR:String = "res://tests/fixtures/vehicles_bank"
## Vehicles of a unit, its skin lines grouped by "^N" lines
const FORMATIONS_GAME_DIR:String = "res://tests/fixtures/vehicles_formations"

var _previous_game_dir:String = ""


func before_each() -> void:
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(GAME_DIR)


func after_each() -> void:
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


## The index's vehicles of [param category], by name
func _names(category:String) -> Array[String]:
    var names:Array[String] = []
    for info:VehicleInfo in VehicleCatalogServer.vehicle_list():
        if info.vehicle_provider == MaszynaVehicleData.VEHICLE_PROVIDER and info.category == category:
            names.append(info.vehicle)
    return names


func test_the_index_vehicles_are_listed_of_their_category_under_their_name() -> void:
    assert_eq(_names("electric_locos"),
            ["dynamic/pkp/e186_v1/f140ms", "dynamic/pkp/e186_v1/p160dc"] as Array[String])
    # the wagon's code "A" is a carriage of no series letter the catalogue knows
    assert_eq(_names("carriages"), ["dynamic/test/wagon_v1/wagon"] as Array[String])


func test_a_category_is_named_in_the_launchers_languages() -> void:
    var locale:String = TranslationServer.get_locale()
    var p160dc:VehicleInfo = VehicleCatalogServer.vehicle_list().filter(
            func(info:VehicleInfo) -> bool: return info.vehicle.ends_with("p160dc"))[0]

    TranslationServer.set_locale("pl")
    assert_eq(p160dc.category_name(), "Lokomotywy elektryczne")
    TranslationServer.set_locale("en")
    assert_eq(p160dc.category_name(), "Electric locos")
    TranslationServer.set_locale(locale)


func test_a_livery_for_each_skin_of_the_index() -> void:
    var p160dc:VehicleInfo = VehicleCatalogServer.vehicle_list().filter(
            func(info:VehicleInfo) -> bool: return info.vehicle.ends_with("p160dc"))[0]
    var names:Array[String] = []
    for livery:VehicleLivery in VehicleCatalogServer.livery_list(p160dc):
        names.append(livery.name)

    assert_eq(names, ["146_226-6", "480_002-9"] as Array[String])


func test_a_carriage_is_of_the_category_of_its_series_letter() -> void:
    var carriage:MaszynaVehiclesBank.Vehicle = MaszynaVehiclesBank.Vehicle.new("/dynamic/test", "wagon")
    var kinds:Dictionary[String, String] = {
        "B": "passenger_cars",
        "*": "passenger_cars",
        "E": "freight_cars",
        "Z": "freight_cars",
        "X": "special_cars",
        "A": "carriages",
    }
    for code:String in kinds:
        carriage.category_code = code
        carriage.category = MaszynaVehiclesBank.category_of(code)
        assert_eq(MaszynaVehicleCatalogProvider.category_of(carriage), kinds[code], code)


func test_the_maszyna_data_of_a_vehicle_is_its_name_and_livery() -> void:
    var vehicle:MaszynaVehicleData = MaszynaVehicleData.new()
    vehicle.file_name = "p160dc"
    vehicle.data_path = "/dynamic/pkp/e186_v1"
    vehicle.skin = "480_002-9"

    assert_eq(vehicle.vehicle_provider, MaszynaVehicleData.VEHICLE_PROVIDER)
    assert_eq(vehicle.vehicle, "dynamic/pkp/e186_v1/p160dc")
    assert_eq(vehicle.data_path, "dynamic/pkp/e186_v1")
    assert_eq(vehicle.livery, "480_002-9")


## The index's types of vehicle of [param category] as "<model> <groups>: <vehicle names>"
func _classes(category:String) -> Array[String]:
    var classes:Array[String] = []
    for vehicle_class:VehicleClass in VehicleCatalogServer.class_list():
        if not vehicle_class.vehicle_provider == MaszynaVehicleData.VEHICLE_PROVIDER \
                or not vehicle_class.category == category:
            continue
        var names:PackedStringArray = []
        for vehicle:VehicleData in vehicle_class.vehicles:
            names.append(vehicle.name)
        classes.append("%s %s: %s" % [
                vehicle_class.manufacturer_designation, ",".join(vehicle_class.designations), ",".join(names)])
    return classes


func test_a_type_for_each_model_and_texture_group_named_as_its_first_line_writes_them() -> void:
    # p160dc's first line writes it "P160DC", its second "p160dc"; a skin of a description is named
    # after it
    assert_eq(_classes("electric_locos"), [
            "f140ms E186: E186_240",
            "f140ms E186B: Siemens ą",
            "P160DC E186: 146-226,480_002-9",
    ] as Array[String])


func test_a_types_vehicle_is_maszynas_vehicle_in_its_skin() -> void:
    var p160dc:VehicleClass = VehicleCatalogServer.class_list().filter(
            func(vehicle_class:VehicleClass) -> bool: return vehicle_class.manufacturer_designation == "P160DC")[0]
    var vehicle:MaszynaVehicleData = p160dc.vehicles[1] as MaszynaVehicleData

    assert_not_null(vehicle)
    assert_eq([vehicle.data_path, vehicle.file_name, vehicle.skin], ["dynamic/pkp/e186_v1", "p160dc", "480_002-9"])


func test_the_search_is_the_launchers_on_the_vehicles_skins() -> void:
    var vehicles:Array[VehicleData] = []
    for vehicle_class:VehicleClass in VehicleCatalogServer.class_list():
        if vehicle_class.category == "electric_locos":
            vehicles.append_array(vehicle_class.vehicles)
    var unlisted:MaszynaVehicleData = MaszynaVehicleData.new()
    unlisted.vehicle = "dynamic/pkp/e186_v1/p160dc"
    unlisted.skin = "no_such_skin"
    vehicles.append(unlisted)
    var skins:Callable = func(found:Array[VehicleData]) -> Array[String]:
        var names:Array[String] = []
        for vehicle:VehicleData in found:
            names.append(vehicle.livery)
        return names

    assert_eq(skins.call(VehicleCatalogServer.vehicle_search(vehicles, "")),
            ["E186_240", "E186_241", "146_226-6", "480_002-9"] as Array[String], "none of a skin not listed")
    assert_eq(skins.call(VehicleCatalogServer.vehicle_search(vehicles, ">2010")), ["E186_241"] as Array[String])
    assert_eq(skins.call(VehicleCatalogServer.vehicle_search(vehicles, "146 |db |rail_polska")),
            ["146_226-6"] as Array[String])


## The vehicle of the provider's index whose name ends with [param file_name]
func _vehicle(file_name:String) -> VehicleInfo:
    return VehicleCatalogServer.vehicle_list().filter(
            func(info:VehicleInfo) -> bool: return info.vehicle.ends_with(file_name))[0]


func test_a_livery_has_the_title_description_and_authors_its_index_gives() -> void:
    var livery:VehicleLivery = VehicleCatalogServer.livery_list(_vehicle("f140ms"))[1]

    assert_eq(livery.name, "E186_241")
    assert_eq(livery.title, "Siemens ą")
    assert_eq(livery.description, "E186-241, Łódź, 03.04.2015, Rail_Polska")
    assert_eq(livery.authors, PackedStringArray(["Jan_K", "Ola"]))


func test_a_livery_described_in_part_has_what_its_index_gives() -> void:
    var livery:VehicleLivery = VehicleCatalogServer.livery_list(_vehicle("p160dc"))[0]

    assert_eq(livery.title, "146-226")
    assert_eq(livery.description, "DB, ?")


func test_a_vehicles_formations_are_its_index_groups_in_their_skins() -> void:
    MaszynaGameDirectory.save_game_dir(FORMATIONS_GAME_DIR)
    var ra:VehicleInfo = _vehicle("/ra")

    var formations:Array[VehicleFormation] = VehicleCatalogServer.formation_list(ra)

    assert_eq(formations.size(), 2)
    var cars:Array[String] = []
    for data:VehicleData in formations[1].vehicles:
        cars.append("%s:%s" % [data.vehicle, data.livery])
    assert_eq(cars, [
            "dynamic/test/unit_v1/ra:blue_ra",
            "dynamic/test/unit_v1/s_blue:blue_s",
            "dynamic/test/unit_v1/rb:blue_rb"] as Array[String])


func test_a_vehicle_of_no_formation_lists_none() -> void:
    var p160dc:VehicleInfo = _vehicle("p160dc")

    assert_eq(VehicleCatalogServer.formation_list(p160dc).size(), 0)
