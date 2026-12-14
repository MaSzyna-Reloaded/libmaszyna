@tool
extends SceneryInfo
class_name MaszynaSceneryInfo

## Scenario description from the header comments of a .scn file (read by the original starter):
## its name (read_display_name(), from [code]//$l[/code], [code]//$n[/code] and the file name),
## [code]//$d[/code] description lines, [code]//$i[/code] image in
## scenery/images/, plus the trainsets of its [code]trainset[/code] blocks. Files are in cp1250.
##
## Read line by line: the tokens of a "trainset"/"node ... dynamic" are written on one line in
## every scenery, and the mission description of a trainset is in [code]//$o[/code] comments,
## which a tokenizer would drop.

## Only the beginning of a scenery is read - the header and the trainsets are there
const MAX_BYTES:int = 262144
## The title alone is in the first lines of the file
const MAX_HEADER_BYTES:int = 8192
## How a header writes the stations of a line ("//$n Macierzewo - Całkowo - Wili - Jarkawki")
const NAME_SEPARATOR:String = "-"
## Words of a header that name nothing ("//$n Sceneria Linia053_Wrzosy"), as _simplify() gives them
const NAME_FILLER_WORDS:PackedStringArray = ["sceneria"]
## A "//$n" this long is a description, not a name
const NAME_MAX_LENGTH:int = 60
## ...and so is one with any of these ("//$n Bieszczady topuwa, dużo izoluw przy torach wisi...")
const SENTENCE_MARKS:PackedStringArray = [",", "...", "!", "?"]
## A trainset whose mission description begins with this is an AI train or a decoration, which the
## original's Starter does not offer the player (a convention of the data, MASZYNA_ORIGINAL_QUIRKS.md)
const NOT_OFFERED_MARK:String = "-"
## The driver types a vehicle's `dynamic` names; any other is nobody
## The importer of a `dynamic`, whose reading of its couplingdata the list takes
const DynamicImporter = preload("res://addons/libmaszyna/scenery/maszyna_node_dynamic_importer.gd")
## The importer of a "time" section, whose reading of its clock the start time takes
const TimeImporter = preload("res://addons/libmaszyna/scenery/maszyna_time_importer.gd")
## The sections of the scenario's start (SceneryInfo.start_time, start_date) by the token ending
## them; a section may go on over several lines
const START_SECTION_ENDS:Dictionary[String, String] = {"time": "endtime", "config": "endconfig"}
## The tokens of a trainset's `dynamic` line: node <range_max> <range_min> <name> dynamic <datafolder>
## <skinfile> <mmdfile> <offset> <drivertype> <couplingdata> ... (simulationstateserializer.cpp:960-988)
const OFFSET_TOKEN:int = 8
const DRIVER_TOKEN:int = 9
const COUPLING_TOKEN:int = 10
const DRIVER_TYPES:Dictionary[String, VehicleData.DriverType] = {
    "headdriver": VehicleData.DriverType.DRIVER_HEAD,
    "reardriver": VehicleData.DriverType.DRIVER_REAR,
}


## Name of scenery/<filename> for a list of sceneries: its "//$l" line made readable (written as
## carelessly as "Całkowo_v2_towarowe"), its "//$n" line unless it is a sentence (the scenario's
## description written there instead of a name) and the file name made readable, each
## without the words an earlier one already has - the file name is what tells apart the scenarios
## of one scenery ("baltyk_skm1.scn" with "//$l Bałtyk" and "//$n Bałtyk" -> "Bałtyk · SKM1").
static func read_display_name(filename:String) -> String:
    var scenery_dir:String = MaszynaGameDirectory.get_game_dir().path_join(MaszynaSceneryProvider.SCENERY_DIRECTORY)
    var file:FileAccess = FileAccess.open(
        scenery_dir.path_join(MaszynaDataPath.resolve(scenery_dir, filename)), FileAccess.READ
    )
    var bytes:PackedByteArray = (
        file.get_buffer(mini(file.get_length(), MAX_HEADER_BYTES)) if file else PackedByteArray()
    )
    var scenery_name:String = ""
    var scenario_name:String = ""
    var start:int = 0
    while start < bytes.size():
        var end:int = bytes.find(10, start)  # "\n"
        if end < 0:
            end = bytes.size()
        var line:String = Windows1250.decode(bytes.slice(start, end)).strip_edges()
        start = end + 1
        if line.begins_with("//$l"):
            scenery_name = humanize_name(line.substr(4).strip_edges())
        elif line.begins_with("//$n"):
            # a description, so its words keep their case - only "Linia053_Wrzosy" is split
            scenario_name = line.substr(4).strip_edges().replace("_", " ")
        elif line and not line.begins_with("//"):
            break
    var known_words:PackedStringArray = NAME_FILLER_WORDS.duplicate()
    var parts:PackedStringArray = []
    if scenario_name.length() > NAME_MAX_LENGTH:
        scenario_name = ""
    for mark:String in SENTENCE_MARKS:
        if scenario_name.contains(mark):
            scenario_name = ""
    for part:String in [scenery_name, scenario_name, humanize_name(filename.get_basename())]:
        var part_words:PackedStringArray = part.split(" ", false)
        var words:PackedStringArray = []
        for word:String in part_words:
            # a separator ("Macierzewo - Całkowo - Wili") goes with the word dropped beside it
            if word == NAME_SEPARATOR:
                if words and not words[-1] == NAME_SEPARATOR:
                    words.append(word)
                continue
            if not known_words.has(_simplify(word)):
                words.append(word)
        if words and words[-1] == NAME_SEPARATOR:
            words.remove_at(words.size() - 1)
        if words:
            parts.append(" ".join(words))
        for word:String in part_words:
            known_words.append(_simplify(word))
    return TITLE_PART_SEPARATOR.join(parts)


## Lowercased and without the Polish letters, for comparing the words of the parts of a name
static func _simplify(word:String) -> String:
    var simplified:String = word.to_lower()
    for replacement:Array in [
        ["ą", "a"], ["ć", "c"], ["ę", "e"], ["ł", "l"], ["ń", "n"],
        ["ó", "o"], ["ś", "s"], ["ź", "z"], ["ż", "z"],
    ]:
        simplified = simplified.replace(replacement[0], replacement[1])
    return simplified


## "stary_jawor_noc" -> "Stary Jawor Noc", "calkowo_sm42_v2" -> "Calkowo SM42 V2" (a word with
## a digit in it is a vehicle or a version, those are written in capitals); a word already written
## with a capital ("SKM", "Całkowo") is kept as it is
static func humanize_name(text:String) -> String:
    var words:PackedStringArray = []
    for token:String in text.replace("_", " ").split(" ", false):
        # "-" standing alone separates names ("Macierzewo - Wili"), inside a word it is a space
        if token == NAME_SEPARATOR:
            words.append(token)
            continue
        for word:String in token.split("-", false):
            if _has_digit(word):
                words.append(word.to_upper())
            elif word == word.to_lower():
                words.append(word.capitalize())
            else:
                words.append(word)
    return " ".join(words)


static func _has_digit(word:String) -> bool:
    for character:String in word:
        if character.is_valid_int():
            return true
    return false


## Reads the header of scenery/<filename> and the trainsets declared in it
static func read(filename:String) -> MaszynaSceneryInfo:
    var info := MaszynaSceneryInfo.new()
    info.provider = MaszynaSceneryProvider.NAME
    info.id = filename
    var scenery_dir:String = MaszynaGameDirectory.get_game_dir().path_join(MaszynaSceneryProvider.SCENERY_DIRECTORY)
    var file:FileAccess = FileAccess.open(
        scenery_dir.path_join(MaszynaDataPath.resolve(scenery_dir, filename)), FileAccess.READ
    )
    if not file:
        return info
    # the name the scenario selector and the loading screen show it by
    info.title = read_display_name(filename)
    # raw bytes - FileAccess.get_line() decodes UTF-8 and would lose the cp1250 characters
    var bytes:PackedByteArray = file.get_buffer(mini(file.get_length(), MAX_BYTES))
    var description_lines:PackedStringArray = []
    var mission_lines:PackedStringArray = []
    var in_header:bool = true
    var trainset:TrainsetData = null
    # the end of the start's section the lines are in, empty outside one, and its tokens so far
    var section_end:String = ""
    var section_tokens:PackedStringArray = []
    var start:int = 0
    while start < bytes.size():
        var end:int = bytes.find(10, start)  # "\n"
        if end < 0:
            end = bytes.size()
        var line:String = Windows1250.decode(bytes.slice(start, end)).strip_edges()
        start = end + 1

        if line.begins_with("//$o"):
            mission_lines.append(line.substr(4).strip_edges())
            continue
        if in_header:
            if line and not line.begins_with("//"):
                in_header = false
            elif line.begins_with("//$d"):
                description_lines.append(line.substr(4).strip_edges())
                continue
            elif line.begins_with("//$i"):
                var images_dir:String = scenery_dir.path_join("images")
                var image_path:String = images_dir.path_join(
                    MaszynaDataPath.resolve(images_dir, line.substr(4).strip_edges())
                )
                if FileAccess.file_exists(image_path):
                    info.image_path = image_path
                continue
            else:
                continue

        var tokens:PackedStringArray = line.get_slice("//", 0).split(" ", false)
        if not tokens:
            continue
        if not section_end and START_SECTION_ENDS.has(tokens[0].to_lower()):
            section_end = START_SECTION_ENDS[tokens[0].to_lower()]
            section_tokens.clear()
            tokens.remove_at(0)
        if section_end:
            var end_at:int = Array(tokens).map(func(token:String) -> String: return token.to_lower()).find(section_end)
            section_tokens.append_array(tokens.slice(0, end_at) if end_at >= 0 else tokens)
            if end_at < 0:
                continue
            # as the scenery's importers read them (maszyna_time_importer.gd, maszyna_config_importer.gd)
            if section_end == START_SECTION_ENDS["time"] and section_tokens:
                var start_time:float = TimeImporter.new().parse_hhmm_to_float(section_tokens[0])
                if not is_nan(start_time):
                    info.start_time = start_time
            elif section_end == START_SECTION_ENDS["config"]:
                for index:int in range(section_tokens.size() - 1):
                    if section_tokens[index].to_lower() == MaszynaConfigNode.KEY_DAY_OF_YEAR:
                        info.start_date = SceneryContentNode.date_from_day_of_year(
                            section_tokens[index + 1].to_int(), Time.get_date_dict_from_system()["year"])
            section_end = ""
            continue
        match tokens[0].to_lower():
            "trainset":
                trainset = TrainsetData.new()
                # names in lower case, as the scenery's importer reads them - the arranged
                # trainset and the player's vehicle are found by them
                # (simulationstateserializer.cpp:425-430, 777-782)
                trainset.name = tokens[1].to_lower() if tokens.size() > 1 else ""
                trainset.track_name = tokens[2].to_lower() if tokens.size() > 2 else ""
                mission_lines.clear()
                info.trainsets.append(trainset)
            "endtrainset":
                if trainset:
                    trainset.description = "\n".join(mission_lines)
                    trainset.player_drivable = not trainset.description.begins_with(NOT_OFFERED_MARK)
                    mission_lines.clear()
                trainset = null
            "node":
                if trainset and tokens.size() > COUPLING_TOKEN and tokens[4].to_lower() == "dynamic":
                    var vehicle := MaszynaVehicleData.new()
                    vehicle.vehicle_id = tokens[3].to_lower()
                    vehicle.name = tokens[3]
                    vehicle.data_path = _resolve_data_path(tokens[5])
                    # spelled as the .scn spells them, like maszyna_node_dynamic_importer.gd - the
                    # files are found by MaszynaDataPath.resolve() whatever the letter case
                    vehicle.skin = tokens[6]
                    vehicle.file_name = tokens[7]
                    # DynObj.cpp:1812-1825, as maszyna_node_dynamic_importer.gd reads it
                    vehicle.driver_type = DRIVER_TYPES.get(
                            tokens[DRIVER_TOKEN].to_lower(), VehicleData.DriverType.DRIVER_NOBODY)
                    var member:TrainsetMemberData = TrainsetMemberData.new()
                    member.vehicle = vehicle
                    var offset:float = float(tokens[OFFSET_TOKEN])
                    var reversed:bool = is_equal_approx(offset, -1.0)
                    if reversed:
                        member.direction = TrackServer.DIRECTION_REVERSED
                    member.coupling_mode = DynamicImporter.coupling_mode_of(tokens[COUPLING_TOKEN], offset, reversed)
                    member.trainset_index = trainset.members.size()
                    trainset.members.append(member)
    info.description = "\n".join(description_lines)
    return info


## "PKP\\SU42_V1" -> "dynamic/pkp/su42_v1", same as maszyna_node_dynamic_importer.gd
static func _resolve_data_path(data_folder:String) -> String:
    var segments:PackedStringArray = data_folder.replace("\\", "/").split("/", false)
    if not segments or not segments[0].to_lower() == "dynamic":
        segments.insert(0, "dynamic")
    return MaszynaDataPath.resolve(MaszynaGameDirectory.get_game_dir(), "/".join(segments))
