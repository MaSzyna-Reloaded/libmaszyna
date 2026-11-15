@tool
extends RefCounted
class_name MaszynaVehiclesBank

## Every vehicle of the game's dynamic/ directory with its skins, as the launcher of the original
## gathers them: from the textures.txt of each vehicle directory (vehicles_bank::scan_textures(),
## launcher/textures_scanner.cpp:5). A vehicle is a directory and the name of its .fiz/.mmd, both
## lower case as the launcher keeps them (get_vehicle(), :247); a directory without a textures.txt
## has no vehicles here, as it has none in the launcher.

const DYNAMIC_DIR: String = "dynamic"
const INDEX_FILE: String = "textures.txt"
## A line of the index that sets the category of the vehicles listed after it: "!=e,E186" - the
## letter after it is the category's code (CATEGORY_CODES), the rest is no matter here
const CATEGORY_PREFIX: String = "!="
## What starts a skin line's description: "//<version>,<name>,<id>,<place>,<revision date>,
## <revision company>,<texture author>,<photo author>" (vehicles_bank::parse_meta())
const DESCRIPTION_PREFIX: String = "//"
## A field of a description its author did not know - a name or a revision date
const UNKNOWN_FIELD: String = "?"
## The labels of the description's fields in a skin's search text, from the name on
const DESCRIPTION_LABELS: PackedStringArray = ["n:", ":i:", ":d:", ":r:", ":c:", ":t:", ":p:"]
## The date's part of the revision date ("dd.mm.yyyy") that holds the year
const DATE_YEAR_PART: int = 2
## A skin without a revision year
const NO_YEAR: int = -1
## The prefixes of a search term, each taken off in this order
const ALTERNATIVE_PREFIX: String = "|"
const NEGATION_PREFIX: String = "!"
const YEAR_MAX_PREFIX: String = "<"
const YEAR_MIN_PREFIX: String = ">"
## A line of the index that says the skin lines after it, up to the next such line, go in groups of
## its number, each the vehicles of one formation front to rear, each in its skin: "^3" before an
## EN57's RA, S and RB. The starter's convention: the launcher of the original skips the line
## (launcher/textures_scanner.cpp:18)
const FORMATION_PREFIX: String = "^"

## What kind of vehicle it is, as the original's launcher sorts them - by the index's category
## lines alone, never by the .fiz, the engine or the name
enum Category {
    ELECTRIC_LOCOS,
    DIESEL_LOCOS,
    STEAM_LOCOS,
    RAILCARS,
    EMU,
    UTILITY,
    DRAISINES,
    TRAMS,
    TRUCKS,
    BUSES,
    CARS,
    PEOPLE,
    ANIMALS,
    ## any upper case letter
    CARRIAGES,
    ## any other code, and a vehicle listed before a category line
    UNKNOWN,
}
## The lower case codes; an upper case letter is a carriage
const CATEGORY_CODES: Dictionary[String, Category] = {
    "e": Category.ELECTRIC_LOCOS,
    "s": Category.DIESEL_LOCOS,
    "p": Category.STEAM_LOCOS,
    "a": Category.RAILCARS,
    "z": Category.EMU,
    "r": Category.UTILITY,
    "d": Category.DRAISINES,
    "t": Category.TRAMS,
    "c": Category.TRUCKS,
    "b": Category.BUSES,
    "o": Category.CARS,
    "h": Category.PEOPLE,
    "f": Category.ANIMALS,
}


## The places of a skin's description (vehicles_bank::parse_meta(), launcher/textures_scanner.cpp:
## 146-160): the format's version, the vehicle's name, its operator, where it is kept, the date of
## its revision, who revised it, who made the texture and who took its photos
enum SkinDescription {
    VERSION,
    NAME,
    OPERATOR,
    LOCATION,
    REVISION_DATE,
    REVISION_COMPANY,
    TEXTURE_AUTHOR,
    PHOTO_AUTHOR,
}


## Vehicles that run together, coupled for good, each in its skin, front to rear
class Formation:
    var vehicles: Array[Vehicle] = []
    ## The skin of each of the vehicles
    var skins: Array[String] = []


class Vehicle:
    ## The vehicle's directory as a `dynamic` names it ("/dynamic/pkp/en57_v1")
    var data_path: String
    var file_name: String
    ## Its name as the first skin line of the index writes it ("P160DC"), its case kept - the model
    ## the manufacturer designates it as
    var model_name: String = ""
    ## In the order of the index
    var skins: Array[SkinSet] = []
    var category: Category = Category.UNKNOWN
    ## The code of its category line as the index writes it ("e", "E", "*"); empty before any
    var category_code: String = ""
    ## The formations it runs in, in the order of the index (FORMATION_PREFIX)
    var formations: Array[Formation] = []

    func _init(p_data_path: String, p_file_name: String) -> void:
        data_path = p_data_path
        file_name = p_file_name


## One skin line of the index: "<texture>=<vehicle>,<group>,<miniature>//<description>"
## (vehicles_bank::parse_texture_info(), launcher/textures_scanner.cpp)
class SkinSet:
    ## The texture or material file without its extension, as the index writes it
    var name: String
    ## What the launcher groups the skins by, whatever vehicle they are of ("EN57"); empty for none
    var group: String = ""
    ## The description's name of the skin; empty when it has none or "?"
    var title: String = ""
    ## The year of the description's revision date ("dd.mm.yyyy"); NO_YEAR without one
    var revision_year: int = NO_YEAR
    ## The description's fields as written (SkinDescription), each without the spaces round it;
    ## empty without a description
    var description: PackedStringArray = []
    ## Every field of the description, lower case and labelled, for the search to look in
    ## (ui::skin_meta::search_lowered); empty without a description
    var search_text: String = ""

    func _init(p_name: String) -> void:
        name = p_name


## What a term of a search compares a skin by (parse_search_query(), launcher/vehicle_picker.cpp)
enum SearchTermKind {
    ## the texture's name or the description holds the text
    TEXT,
    ## the description's revision is of this year or later (">1990")
    YEAR_MIN,
    ## the description's revision is of this year or earlier ("<1990")
    YEAR_MAX,
}


## One word of a search
class SearchTerm:
    var kind: SearchTermKind = SearchTermKind.TEXT
    var text: String = ""
    var year: int = 0
    ## "!": a skin matching the term is left out
    var negated: bool = false
    ## "|": a skin is kept when any of these terms matches it
    var alternative: bool = false


## The vehicles under game_dir (an absolute path), by directory and then by name; none without a
## dynamic/ directory
static func scan(game_dir: String) -> Array[Vehicle]:
    var by_path: Dictionary[String, Vehicle] = {}
    var dynamic_dir: String = MaszynaDataPath.resolve(game_dir, DYNAMIC_DIR)
    var directories: Array[String] = [dynamic_dir]
    if not DirAccess.dir_exists_absolute(game_dir.path_join(dynamic_dir)):
        directories.clear()
    while directories:
        var directory: String = directories.pop_back()
        var absolute_dir: String = game_dir.path_join(directory)
        for subdirectory: String in DirAccess.get_directories_at(absolute_dir):
            directories.append(directory.path_join(subdirectory))
        for file: String in DirAccess.get_files_at(absolute_dir):
            if not file.to_lower() == INDEX_FILE:
                continue
            var data_path: String = "/" + DYNAMIC_DIR.path_join(directory.trim_prefix(dynamic_dir).trim_prefix("/"))
            for vehicle: Vehicle in read_index(absolute_dir.path_join(file), data_path):
                by_path[data_path.path_join(vehicle.file_name)] = vehicle
    var keys: Array[String] = []
    keys.assign(by_path.keys())
    keys.sort()
    var vehicles: Array[Vehicle] = []
    for key: String in keys:
        vehicles.append(by_path[key])
    return vehicles


## The vehicles of one index (an absolute path) of the directory a `dynamic` names data_path
## ("/dynamic/pkp/en57_v1"), in the order of the index: each with its skins, its category and the
## formations its skin lines are grouped in
static func read_index(index_path: String, data_path: String) -> Array[Vehicle]:
    var by_name: Dictionary[String, Vehicle] = {}
    # the descriptions are cp1250, read apart (parse_skin()); file and vehicle names are ASCII
    var lines: PackedStringArray = FileAccess.get_file_as_bytes(index_path).get_string_from_ascii().split("\n")
    var category_code: String = ""
    var formation_size: int = 0
    var formation: Formation = Formation.new()
    for line: String in lines:
        var rule: String = line.strip_edges()
        if rule.begins_with(CATEGORY_PREFIX):
            category_code = rule.substr(CATEGORY_PREFIX.length(), 1)
            continue
        if rule.begins_with(FORMATION_PREFIX):
            formation_size = rule.substr(FORMATION_PREFIX.length()).to_int()
            formation = Formation.new()
            continue
        var entry: PackedStringArray = MaszynaVehicleSkins.parse_skin_line(line)
        if not entry:
            continue
        var file_name: String = entry[0].to_lower()
        if not by_name.has(file_name):
            by_name[file_name] = Vehicle.new(data_path, file_name)
            by_name[file_name].model_name = entry[0]
            by_name[file_name].category = category_of(category_code)
            by_name[file_name].category_code = category_code
        var vehicle: Vehicle = by_name[file_name]
        if not vehicle.skins.any(func(skin: SkinSet) -> bool: return skin.name == entry[1]):
            vehicle.skins.append(parse_skin(line, entry[1]))
        # a group of one is a vehicle running alone
        if formation_size < 2:
            continue
        formation.vehicles.append(vehicle)
        formation.skins.append(entry[1])
        if formation.vehicles.size() == formation_size:
            for member: Vehicle in formation.vehicles:
                if not formation in member.formations:
                    member.formations.append(formation)
            formation = Formation.new()
    var vehicles: Array[Vehicle] = []
    vehicles.assign(by_name.values())
    return vehicles


## The category of a category line's code: a lower case letter of CATEGORY_CODES, any upper case
## letter a carriage, anything else unknown
static func category_of(code: String) -> Category:
    if CATEGORY_CODES.has(code):
        return CATEGORY_CODES[code]
    if code.length() == 1 and code >= "A" and code <= "Z":
        return Category.CARRIAGES
    return Category.UNKNOWN


## The skin of a skin line of the index whose texture is `skin_name`: its group and its description
static func parse_skin(line: String, skin_name: String) -> SkinSet:
    var skin: SkinSet = SkinSet.new(skin_name)
    skin.group = line.get_slice(DESCRIPTION_PREFIX, 0).get_slice("=", 1).get_slice(",", 1).strip_edges()
    if not line.contains(DESCRIPTION_PREFIX):
        return skin
    # the index is read as ASCII, a character per byte with the byte's code - the description's
    # bytes back, as cp1250
    var raw: String = line.substr(line.find(DESCRIPTION_PREFIX)).strip_edges()
    var bytes: PackedByteArray = []
    for index: int in raw.length():
        bytes.append(raw.unicode_at(index))
    var fields: PackedStringArray = Windows1250.decode(bytes).split(",")
    var labelled: String = ""
    for field: int in DESCRIPTION_LABELS.size():
        labelled += DESCRIPTION_LABELS[field] + (fields[field + 1] if field + 1 < fields.size() else "")
    skin.search_text = labelled.to_lower()
    var title: String = fields[1] if fields.size() > 1 else ""
    skin.title = "" if title == UNKNOWN_FIELD else title
    for field: String in fields:
        skin.description.append(field.strip_edges())
    var date: String = fields[SkinDescription.REVISION_DATE] if fields.size() > SkinDescription.REVISION_DATE else ""
    var year: String = date.get_slice(".", DATE_YEAR_PART)
    if not date == UNKNOWN_FIELD and year.is_valid_int():
        skin.revision_year = year.to_int()
    return skin


## The terms of a search, split on spaces, any case: "|" makes a term one of the alternatives, "!"
## leaves out what it matches, ">1990" and "<1990" compare the revision year, any other word is
## text (parse_search_query(), launcher/vehicle_picker.cpp)
static func parse_search(query: String) -> Array[SearchTerm]:
    var terms: Array[SearchTerm] = []
    for word: String in query.to_lower().split(" ", false):
        var term: SearchTerm = SearchTerm.new()
        if word.begins_with(ALTERNATIVE_PREFIX):
            term.alternative = true
            word = word.substr(ALTERNATIVE_PREFIX.length())
        if word.begins_with(NEGATION_PREFIX):
            term.negated = true
            word = word.substr(NEGATION_PREFIX.length())
        if word.begins_with(YEAR_MAX_PREFIX):
            term.kind = SearchTermKind.YEAR_MAX
            term.year = word.substr(YEAR_MAX_PREFIX.length()).to_int()
        elif word.begins_with(YEAR_MIN_PREFIX):
            term.kind = SearchTermKind.YEAR_MIN
            term.year = word.substr(YEAR_MIN_PREFIX.length()).to_int()
        else:
            term.text = word
        terms.append(term)
    return terms


## Whether the skin is kept by the search: every plain term matches it, and one of the alternatives
## if there are any; every skin for no terms (skin_filter(), launcher/vehicle_picker.cpp)
static func skin_matches(skin: SkinSet, terms: Array[SearchTerm]) -> bool:
    var alternatives: bool = false
    var any_alternative: bool = false
    for term: SearchTerm in terms:
        var found: bool = false
        match term.kind:
            SearchTermKind.TEXT:
                found = skin.name.to_lower().contains(term.text) or skin.search_text.contains(term.text)
            SearchTermKind.YEAR_MIN:
                found = not skin.revision_year == NO_YEAR and skin.revision_year >= term.year
            SearchTermKind.YEAR_MAX:
                found = not skin.revision_year == NO_YEAR and skin.revision_year <= term.year
        if term.negated:
            found = not found
        if term.alternative:
            alternatives = true
            any_alternative = any_alternative or found
        elif not found:
            return false
    return any_alternative or not alternatives
