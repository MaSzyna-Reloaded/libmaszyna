@tool
extends VehicleCatalogProvider
class_name MaszynaVehicleCatalogProvider

## MaSzyna's rolling stock for the catalogue (VehicleCatalogServer), registered by libmaszyna's
## runtime plugin (libmaszyna_runtime.gd) as
## MaszynaVehicleData.VEHICLE_PROVIDER: the vehicles of the game's dynamic/ as the launcher of the
## original gathers them (MaszynaVehiclesBank), a livery for each of a vehicle's skins, its side view
## (MaszynaVehicleProfileManager), and a vehicle built by MaszynaVehicleSystem. A vehicle is named by
## its data path and file name (VehicleData.vehicle, "dynamic/pkp/4e_v1/4e-0001").
##
## A type of vehicle (VehicleClass) is what a skin line says of its skin: the model it is of, as the
## vehicle's first line writes it (the manufacturer's designation, "6D"), and the line's texture group
## (the carriers' designation, "SM42"; none for a line of no group). The skins of one model and one
## group, of whatever directory, are of one type; the player's search is the launcher's
## (MaszynaVehiclesBank.parse_search()).
##
## A vehicle's category is the launcher's, by its index's category code (MaszynaVehiclesBank), named
## in the languages of the original's own (CATEGORY_NAMES) - a carriage, which the launcher does not
## tell apart, by its series letter (operator, 2026-10-19), and one of no known letter is a carriage.

## The catalogue's category of each of the index's (VehicleInfo.category)
const CATEGORIES:Dictionary[MaszynaVehiclesBank.Category, String] = {
    MaszynaVehiclesBank.Category.ELECTRIC_LOCOS: "electric_locos",
    MaszynaVehiclesBank.Category.DIESEL_LOCOS: "diesel_locos",
    MaszynaVehiclesBank.Category.STEAM_LOCOS: "steam_locos",
    MaszynaVehiclesBank.Category.RAILCARS: "railcars",
    MaszynaVehiclesBank.Category.EMU: "emu",
    MaszynaVehiclesBank.Category.UTILITY: "utility",
    MaszynaVehiclesBank.Category.DRAISINES: "draisines",
    MaszynaVehiclesBank.Category.TRAMS: "trams",
    MaszynaVehiclesBank.Category.CARRIAGES: "carriages",
    MaszynaVehiclesBank.Category.TRUCKS: "trucks",
    MaszynaVehiclesBank.Category.BUSES: "buses",
    MaszynaVehiclesBank.Category.CARS: "cars",
    MaszynaVehiclesBank.Category.PEOPLE: "people",
    MaszynaVehiclesBank.Category.ANIMALS: "animals",
    MaszynaVehiclesBank.Category.UNKNOWN: "unknown",
}
## The carriages' categories by series letter, and "*" the index gives carriages of mixed classes
const CARRIAGE_CATEGORIES:Dictionary[String, String] = {
    "B": "passenger_cars",
    "W": "passenger_cars",
    "*": "passenger_cars",
    "E": "freight_cars",
    "Z": "freight_cars",
    "S": "freight_cars",
    "F": "freight_cars",
    "U": "freight_cars",
    "R": "freight_cars",
    "G": "freight_cars",
    "T": "freight_cars",
    "L": "freight_cars",
    "I": "freight_cars",
    "H": "freight_cars",
    "X": "special_cars",
}
## The categories of vehicles that run on roads
const ROAD_CATEGORIES:PackedStringArray = ["trucks", "buses", "cars"]
## The names of the categories by language code, in the order the launcher lists them - the
## carriages split where it lists them
const CATEGORY_NAMES:Dictionary[String, Dictionary] = {
    "electric_locos": {
        "en": "Electric locos", "pl": "Lokomotywy elektryczne", "cz": "Elektrické lokomotivy",
        "hu": "Villamosmozdonyok", "zh": "电力机车",
    },
    "diesel_locos": {
        "en": "Diesel locos", "pl": "Lokomotywy spalinowe", "cz": "Motorové lokomotivy",
        "hu": "Dízelmozdonyok", "zh": "内燃机车",
    },
    "steam_locos": {
        "en": "Steam locos", "pl": "Parowozy", "cz": "Parní lokomotivy", "hu": "Gőzmozdonyok",
        "zh": "蒸汽机车",
    },
    "railcars": {
        "en": "Railcars", "pl": "Wagony silnikowe", "cz": "Motorové vozy", "hu": "Motorkocsik",
        "zh": "轨道车",
    },
    "emu": {
        "en": "EMU", "pl": "Elektryczne zespoły trakcyjne", "cz": "Elektrické jednotky",
        "hu": "Villamos motorvonatok", "zh": "电动车组",
    },
    "utility": {
        "en": "Utility", "pl": "Pojazdy specjalne", "cz": "Speciální vozidla",
        "hu": "Különleges járművek", "zh": "工程车辆",
    },
    "draisines": {
        "en": "Draisines", "pl": "Drezyny", "cz": "Drezíny", "hu": "Hajtányok", "zh": "轨道巡检车",
    },
    "trams": {
        "en": "Trams", "pl": "Tramwaje", "cz": "Tramvaje", "hu": "Villamosok", "zh": "有轨电车",
    },
    "passenger_cars": {
        "en": "Passenger cars", "pl": "Wagony osobowe", "cz": "Osobní vozy", "hu": "Személykocsik",
        "zh": "客车",
    },
    "freight_cars": {
        "en": "Freight cars", "pl": "Wagony towarowe", "cz": "Nákladní vozy", "hu": "Teherkocsik",
        "zh": "货车",
    },
    "special_cars": {
        "en": "Special cars", "pl": "Wagony specjalne", "cz": "Speciální vozy",
        "hu": "Különleges kocsik", "zh": "特种车厢",
    },
    "carriages": {
        "en": "Carriages", "pl": "Wagony", "cz": "Vozy", "hu": "Kocsik", "zh": "车厢",
    },
    "trucks": {
        "en": "Trucks", "pl": "Ciężarówki", "cz": "Nákladní auta", "hu": "Teherautók", "zh": "卡车",
    },
    "buses": {
        "en": "Buses", "pl": "Autobusy", "cz": "Autobusy", "hu": "Buszok", "zh": "公共汽车",
    },
    "cars": {
        "en": "Cars", "pl": "Samochody", "cz": "Automobily", "hu": "Személyautók", "zh": "汽车",
    },
    "people": {
        "en": "People", "pl": "Ludzie", "cz": "Lidé", "hu": "Emberek", "zh": "行人",
    },
    "animals": {
        "en": "Animals", "pl": "Zwierzęta", "cz": "Zvířata", "hu": "Állatok", "zh": "动物",
    },
    "unknown": {
        "en": "Unknown", "pl": "Nieznane", "cz": "Neznámé", "hu": "Ismeretlen", "zh": "未知",
    },
}


## The index's vehicles by name (VehicleInfo.vehicle), read as the provider starts and as the game's
## data is read again - one read takes a tenth of a second of a game directory's 1375 vehicles
var _vehicles:Dictionary[String, MaszynaVehiclesBank.Vehicle] = {}


## The index is read as the provider enters the tree, before its runtime plugin registers it
func _enter_tree() -> void:
    read_vehicles()
    GameDataServer.data_reload_requested.connect(read_vehicles)


func _exit_tree() -> void:
    GameDataServer.data_reload_requested.disconnect(read_vehicles)


## The index read from the game directory again
func read_vehicles() -> void:
    _vehicles.clear()
    for vehicle:MaszynaVehiclesBank.Vehicle in MaszynaVehiclesBank.scan(MaszynaGameDirectory.get_game_dir()):
        _vehicles[vehicle.data_path.trim_prefix("/").path_join(vehicle.file_name)] = vehicle


func vehicle_list() -> Array[VehicleInfo]:
    var vehicles:Array[VehicleInfo] = []
    for vehicle_name:String in _vehicles:
        var vehicle:MaszynaVehiclesBank.Vehicle = _vehicles[vehicle_name]
        var info:VehicleInfo = VehicleInfo.new()
        info.vehicle_provider = MaszynaVehicleData.VEHICLE_PROVIDER
        info.vehicle = vehicle_name
        info.title = vehicle.file_name
        info.category = category_of(vehicle)
        info.category_lang.assign(CATEGORY_NAMES[info.category])
        vehicles.append(info)
    return vehicles


## A type for each model and texture group of the index's skin lines, by category in the launcher's
## order (CATEGORY_NAMES), then in the order of the vehicles and their skins, with a vehicle in each
## of its skins, named after the skin's description - or the skin, without one
func class_list() -> Array[VehicleClass]:
    var classes:Dictionary[String, VehicleClass] = {}
    for vehicle_name:String in _vehicles:
        var indexed:MaszynaVehiclesBank.Vehicle = _vehicles[vehicle_name]
        var category:String = category_of(indexed)
        for skin:MaszynaVehiclesBank.SkinSet in indexed.skins:
            # a skin line's separator, which neither the model nor the group holds; a model of
            # several categories is a type of each
            var key:String = ",".join([category, indexed.model_name, skin.group])
            if not classes.has(key):
                var vehicle_class:VehicleClass = VehicleClass.new()
                vehicle_class.vehicle_provider = MaszynaVehicleData.VEHICLE_PROVIDER
                vehicle_class.manufacturer_designation = indexed.model_name
                if skin.group:
                    vehicle_class.designations = [skin.group]
                vehicle_class.category = category
                vehicle_class.category_lang.assign(CATEGORY_NAMES[category])
                classes[key] = vehicle_class
            var vehicle:MaszynaVehicleData = MaszynaVehicleData.new()
            vehicle.vehicle = vehicle_name
            vehicle.skin = skin.name
            vehicle.name = skin.title if skin.title else skin.name
            classes[key].vehicles.append(vehicle)
    var listed:Array[VehicleClass] = []
    for category:String in CATEGORY_NAMES:
        listed.append_array(classes.values().filter(
                func(vehicle_class:VehicleClass) -> bool: return vehicle_class.category == category))
    return listed


## The vehicles whose skin the launcher's search keeps (MaszynaVehiclesBank.parse_search(),
## skin_matches()); none of a vehicle or a skin the index does not list
func vehicle_search(vehicles:Array[VehicleData], query:String) -> Array[VehicleData]:
    var terms:Array[MaszynaVehiclesBank.SearchTerm] = MaszynaVehiclesBank.parse_search(query)
    return vehicles.filter(func(vehicle:VehicleData) -> bool:
        var indexed:MaszynaVehiclesBank.Vehicle = _vehicles.get(vehicle.vehicle)
        if not indexed:
            return false
        for skin:MaszynaVehiclesBank.SkinSet in indexed.skins:
            if skin.name == vehicle.livery:
                return MaszynaVehiclesBank.skin_matches(skin, terms)
        return false)


## A livery for each skin of the vehicle's index, named after the skin; its title, description and
## authors those its index describes it by, as the original launcher shows them
## (vehicle_picker.cpp:151-168): its name but "?", its operator, place and revision, the authors of
## its texture and photos
func livery_list(vehicle:VehicleInfo) -> Array[VehicleLivery]:
    var liveries:Array[VehicleLivery] = []
    var indexed:MaszynaVehiclesBank.Vehicle = _vehicles.get(vehicle.vehicle)
    if not indexed:
        return liveries
    for skin:MaszynaVehiclesBank.SkinSet in indexed.skins:
        var livery:VehicleLivery = VehicleLivery.new()
        livery.name = skin.name
        livery.title = skin.title
        var fields:PackedStringArray = skin.description
        fields.resize(MaszynaVehiclesBank.SkinDescription.size())
        livery.description = ", ".join(PackedStringArray([
                fields[MaszynaVehiclesBank.SkinDescription.OPERATOR],
                fields[MaszynaVehiclesBank.SkinDescription.LOCATION],
                fields[MaszynaVehiclesBank.SkinDescription.REVISION_DATE],
                fields[MaszynaVehiclesBank.SkinDescription.REVISION_COMPANY],
        ].filter(func(field:String) -> bool: return not field == "")))
        for author:String in [fields[MaszynaVehiclesBank.SkinDescription.TEXTURE_AUTHOR],
                fields[MaszynaVehiclesBank.SkinDescription.PHOTO_AUTHOR]]:
            if author and not author in livery.authors:
                livery.authors.append(author)
        liveries.append(livery)
    return liveries


## The formations the vehicle runs in, as its index groups its skin lines (MaszynaVehiclesBank.
## FORMATION_PREFIX)
func formation_list(vehicle:VehicleInfo) -> Array[VehicleFormation]:
    var indexed:MaszynaVehiclesBank.Vehicle = _vehicles.get(vehicle.vehicle)
    if not indexed:
        var none:Array[VehicleFormation] = []
        return none
    return formations_of(indexed)


## The side view of the vehicle's model in its skin (VehicleData.livery)
func vehicle_get_side_view(vehicle:VehicleData) -> Texture2D:
    return await MaszynaVehicleProfileManager.get_profile(
            vehicle.vehicle.get_base_dir(), vehicle.vehicle.get_file(), vehicle.livery, vehicle.vehicle_id)


## The vehicle's length over the buffers on its side view
func vehicle_get_side_view_coupling_width(vehicle:VehicleData) -> float:
    return MaszynaVehicleProfileManager.get_profile_coupling_width(
            vehicle.vehicle.get_base_dir(), vehicle.vehicle.get_file())


## The vehicle's .fiz built into the core's controller (MaszynaFizManager.load_description()); null
## for a vehicle of no .fiz - an index may list one (dynamic/road/jelcz's "315", its .fiz is 315dumb),
## which the original cannot drive either
func vehicle_get_description(vehicle:VehicleData) -> VehicleController:
    return MaszynaFizManager.load_description(vehicle.vehicle.get_base_dir(), vehicle.vehicle.get_file())


## The vehicle's .mmd read in its skin (VehicleData.livery): its appearance
## (MaszynaVehicleMmdManager.load_mmd_data())
func vehicle_get_appearance(vehicle:VehicleData) -> VehicleAppearance:
    var mmd_data:MaszynaVehicleMmdData = MaszynaVehicleMmdManager.load_mmd_data(
            vehicle.vehicle.get_base_dir(), vehicle.vehicle.get_file(), vehicle.livery, vehicle.vehicle_id
    ) as MaszynaVehicleMmdData
    return mmd_data.appearance if mmd_data else null


func vehicle_create(vehicle:VehicleData, scene_node_id:int) -> RID:
    return MaszynaVehicleSystem.vehicle_create(vehicle, scene_node_id)


func vehicle_free(vehicle:RID) -> void:
    MaszynaVehicleSystem.vehicle_free(vehicle)


func vehicle_sounds_rebuild(vehicle:RID) -> void:
    MaszynaVehicleSystem.vehicle_sounds_rebuild(vehicle)


func vehicle_get_data(vehicle:RID) -> VehicleData:
    return MaszynaVehicleSystem.vehicle_get_dynamic(vehicle)


## The formations a vehicle of an index runs in: each vehicle of one, front to rear, in the skin of
## its line
static func formations_of(vehicle:MaszynaVehiclesBank.Vehicle) -> Array[VehicleFormation]:
    var formations:Array[VehicleFormation] = []
    for formation:MaszynaVehiclesBank.Formation in vehicle.formations:
        var listed:VehicleFormation = VehicleFormation.new()
        for index:int in formation.vehicles.size():
            var data:MaszynaVehicleData = MaszynaVehicleData.new()
            data.data_path = formation.vehicles[index].data_path
            data.file_name = formation.vehicles[index].file_name
            data.skin = formation.skins[index]
            listed.vehicles.append(data)
        formations.append(listed)
    return formations


## The catalogue's category of a vehicle of the index: a carriage's by its series letter or "*"
## (CARRIAGE_CATEGORIES) - the launcher's "*" is no carriage - else the index's (CATEGORIES)
static func category_of(vehicle:MaszynaVehiclesBank.Vehicle) -> String:
    return CARRIAGE_CATEGORIES.get(vehicle.category_code, CATEGORIES[vehicle.category])
