extends MaszynaGutTest

## MaszynaVehicleCatalogProvider: the vehicles of MaSzyna's index for the catalogue, of the kind
## their category code says (a carriage by its series letter), a livery for each skin, a type of
## vehicle for each model and texture group with a vehicle in each of its skins, the launcher's
## search; and the MaSzyna data of a vehicle derived from the catalogue's name and livery

const GAME_DIR:String = "res://tests/fixtures/vehicles_bank"

var _previous_game_dir:String = ""


func before_each() -> void:
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(GAME_DIR)


func after_each() -> void:
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


func _names(vehicles:Array[VehicleInfo]) -> Array[String]:
    var names:Array[String] = []
    for info:VehicleInfo in vehicles:
        if info.vehicle_provider == MaszynaVehicleData.VEHICLE_PROVIDER:
            names.append(info.vehicle)
    return names


func test_the_index_vehicles_are_listed_by_their_kind_under_their_name() -> void:
    assert_eq(_names(VehicleCatalogServer.vehicle_list(VehicleInfo.VehicleCategory.ELECTRIC_LOCOMOTIVE)),
            ["dynamic/pkp/e186_v1/f140ms", "dynamic/pkp/e186_v1/p160dc"] as Array[String])
    # the wagon's code "A" is none of the ones the catalogue maps
    assert_eq(_names(VehicleCatalogServer.vehicle_list(VehicleInfo.VehicleCategory.OTHER)),
            ["dynamic/test/wagon_v1/wagon"] as Array[String])


func test_a_livery_for_each_skin_of_the_index() -> void:
    var p160dc:VehicleInfo = VehicleCatalogServer.vehicle_list(VehicleInfo.VehicleCategory.ELECTRIC_LOCOMOTIVE).filter(
            func(info:VehicleInfo) -> bool: return info.vehicle.ends_with("p160dc"))[0]
    var names:Array[String] = []
    for livery:VehicleLivery in VehicleCatalogServer.livery_list(p160dc):
        names.append(livery.name)

    assert_eq(names, ["146_226-6", "480_002-9"] as Array[String])


func test_a_carriage_is_of_the_kind_of_its_series_letter() -> void:
    var carriage:MaszynaVehiclesBank.Vehicle = MaszynaVehiclesBank.Vehicle.new("/dynamic/test", "wagon")
    var kinds:Dictionary[String, VehicleInfo.VehicleCategory] = {
        "B": VehicleInfo.VehicleCategory.PASSENGER_CAR,
        "*": VehicleInfo.VehicleCategory.PASSENGER_CAR,
        "E": VehicleInfo.VehicleCategory.FREIGHT_CAR,
        "Z": VehicleInfo.VehicleCategory.FREIGHT_CAR,
        "X": VehicleInfo.VehicleCategory.SPECIAL,
        "A": VehicleInfo.VehicleCategory.OTHER,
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
func _classes(category:VehicleInfo.VehicleCategory) -> Array[String]:
    var classes:Array[String] = []
    for vehicle_class:VehicleClass in VehicleCatalogServer.class_list(category):
        if not vehicle_class.vehicle_provider == MaszynaVehicleData.VEHICLE_PROVIDER:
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
    assert_eq(_classes(VehicleInfo.VehicleCategory.ELECTRIC_LOCOMOTIVE), [
            "f140ms E186: E186_240",
            "f140ms E186B: Siemens ą",
            "P160DC E186: 146-226,480_002-9",
    ] as Array[String])


func test_a_types_vehicle_is_maszynas_vehicle_in_its_skin() -> void:
    var p160dc:VehicleClass = VehicleCatalogServer.class_list(VehicleInfo.VehicleCategory.ELECTRIC_LOCOMOTIVE).filter(
            func(vehicle_class:VehicleClass) -> bool: return vehicle_class.manufacturer_designation == "P160DC")[0]
    var vehicle:MaszynaVehicleData = p160dc.vehicles[1] as MaszynaVehicleData

    assert_not_null(vehicle)
    assert_eq([vehicle.data_path, vehicle.file_name, vehicle.skin], ["dynamic/pkp/e186_v1", "p160dc", "480_002-9"])


func test_the_search_is_the_launchers_on_the_vehicles_skins() -> void:
    var vehicles:Array[VehicleData] = []
    for vehicle_class:VehicleClass in VehicleCatalogServer.class_list(VehicleInfo.VehicleCategory.ELECTRIC_LOCOMOTIVE):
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
