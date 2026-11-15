extends MaszynaGutTest

## MaszynaVehiclesBank: every vehicle of dynamic/ with its skins, from the textures.txt of each
## vehicle directory, as the launcher of the original gathers them (launcher/textures_scanner.cpp)

const GAME_DIR: String = "res://tests/fixtures/vehicles_bank"


func _scan() -> Array[MaszynaVehiclesBank.Vehicle]:
    return MaszynaVehiclesBank.scan(ProjectSettings.globalize_path(GAME_DIR))


func _skin_names(vehicle: MaszynaVehiclesBank.Vehicle) -> Array[String]:
    var names: Array[String] = []
    for skin: MaszynaVehiclesBank.SkinSet in vehicle.skins:
        names.append(skin.name)
    return names


func _search(query: String) -> Array[String]:
    var terms: Array[MaszynaVehiclesBank.SearchTerm] = MaszynaVehiclesBank.parse_search(query)
    var names: Array[String] = []
    for vehicle: MaszynaVehiclesBank.Vehicle in _scan():
        for skin: MaszynaVehiclesBank.SkinSet in vehicle.skins:
            if MaszynaVehiclesBank.skin_matches(skin, terms):
                names.append(skin.name)
    return names


func test_lists_vehicles_of_every_index_sorted_by_directory_and_name() -> void:
    var names: Array[String] = []
    for vehicle: MaszynaVehiclesBank.Vehicle in _scan():
        names.append(vehicle.data_path.path_join(vehicle.file_name))

    # a directory without a textures.txt has no vehicles, as in the launcher
    assert_eq(names, [
            "/dynamic/pkp/e186_v1/f140ms",
            "/dynamic/pkp/e186_v1/p160dc",
            "/dynamic/test/wagon_v1/wagon"] as Array[String])


func test_gathers_skins_of_a_vehicle_in_index_order_whatever_the_case_of_its_name() -> void:
    var wagon: MaszynaVehiclesBank.Vehicle = _scan()[2]

    assert_eq(_skin_names(wagon), ["red", "blue"] as Array[String])


func test_skins_match_the_skins_listed_for_the_vehicle() -> void:
    var p160dc: MaszynaVehiclesBank.Vehicle = _scan()[1]
    var vehicle_dir: String = ProjectSettings.globalize_path(GAME_DIR).path_join(p160dc.data_path)

    assert_eq(_skin_names(p160dc), MaszynaVehicleSkins.list_skins(vehicle_dir, p160dc.file_name))


func test_a_skin_line_gives_the_skin_its_group_and_its_description() -> void:
    var f140ms: MaszynaVehiclesBank.Vehicle = _scan()[0]
    var plain: MaszynaVehiclesBank.SkinSet = f140ms.skins[0]
    var described: MaszynaVehiclesBank.SkinSet = f140ms.skins[1]

    assert_eq([plain.group, plain.title, plain.revision_year], ["E186", "", MaszynaVehiclesBank.NO_YEAR],
            "a description of its version alone names nothing")
    assert_eq(described.group, "E186B", "the field after the vehicle")
    assert_eq(described.title, "Siemens ą", "the description is cp1250")
    assert_eq(described.revision_year, 2015, "the year of the revision date")
    assert_eq(_scan()[2].skins[1].title, "", "a name of \"?\" is none")


func test_search_finds_skins_by_texture_name_or_description_in_any_case() -> void:
    assert_eq(_search(" RED "), ["red"] as Array[String], "by the texture's name")
    assert_eq(_search("łódź"), ["E186_241"] as Array[String], "by a field of the description")
    assert_eq(_search("146 db"), ["146_226-6"] as Array[String], "every plain term matches")
    assert_eq(_search("").size(), 6, "every skin for no terms")


func test_search_compares_the_revision_year_and_takes_alternatives_and_negations() -> void:
    assert_eq(_search(">2000"), ["E186_241"] as Array[String], "a skin without a year matches no year")
    assert_eq(_search("<2014"), [] as Array[String])
    assert_eq(_search("|red |blue"), ["red", "blue"] as Array[String], "any of the alternatives")
    assert_eq(_search("!e186 !480 !146 !red"), ["blue"] as Array[String], "a negated term leaves out")


func test_a_category_line_sorts_the_vehicles_listed_after_it() -> void:
    var vehicles: Array[MaszynaVehiclesBank.Vehicle] = _scan()

    assert_eq(vehicles[0].category, MaszynaVehiclesBank.Category.ELECTRIC_LOCOS, "!=e is an electric loco")
    assert_eq(vehicles[2].category, MaszynaVehiclesBank.Category.CARRIAGES, "an upper case letter is a carriage")
    assert_eq(MaszynaVehiclesBank.category_of("?"), MaszynaVehiclesBank.Category.UNKNOWN)


func test_a_skin_keeps_what_its_index_line_describes_it_by() -> void:
    var f140ms: MaszynaVehiclesBank.Vehicle = _scan()[0]

    var described: PackedStringArray = f140ms.skins[1].description

    assert_eq(f140ms.skins[1].name, "E186_241")
    assert_eq(described[MaszynaVehiclesBank.SkinDescription.NAME], "Siemens ą")
    assert_eq(described[MaszynaVehiclesBank.SkinDescription.PHOTO_AUTHOR], "Ola")

