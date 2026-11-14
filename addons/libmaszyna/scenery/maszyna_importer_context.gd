extends RefCounted
class_name MaszynaImporterContext

## An include submitted to [member queue]: its task and where its result belongs in this file
class PendingInclude:
    var task_id:int = -1
    ## Sizes of the result lists when the include was reached
    var sizes:Dictionary[String, int] = {}
    ## The changes of join_duplicated_events made in the file before the include
    var join_changes_size:int = 0

## A `config joinduplicatedevents` of the file: the events of the file it stood before, and its value
class JoinChange:
    var events_size:int = 0
    var joined:bool = false

const RESULT_LISTS:Array[String] = [
    "tracks", "traction", "power_sources", "models", "events", "memcells", "launchers", "sounds", "isolated_sections", "terrains",
    "scripts", "region_files", "terrain_binary_files", "heightmap_terrains", "trainsets", "lines"
]

## The region file's extension (EU07_FILEEXTENSION_REGION, scene.cpp:27)
const REGION_EXTENSION:String = ".sbt"
## What a region file named by `terrain` is made of: the scenery file of its name beside it
## (l107/l107_teren.sbt of l107/l107_teren.scm)
const REGION_SOURCE_EXTENSION:String = ".scm"
## What an include of terrain is named with (parser.cpp:330)
const TERRAIN_INCLUDE:String = "_ter.scm"
## What Rainsted prefixes a scenario it modified with, and the base scenario it writes
const RAINSTED_PREFIX:String = "$"
const RAINSTED_SCENARIO:String = "$.scn"
## Global.iHiddenEvents when no `config` sets it (Globals.h:120)
const DEFAULT_HIDDEN_EVENTS:int = 1

var _states: Array[Dictionary] = []
var include_depth: int = 0
## Number of cached subscenes (MaszynaSceneryProvider.parse_subscene_task()) enclosing the parsed file
var subscene_depth:int = 0
var rotate := Vector3.ZERO
var origin := Vector3.ZERO
var tracks:Array[TrackData] = []
var traction:Array[TractionData] = []
var power_sources:Array[PowerSourceData] = []
var models:Array[ModelData] = []
var events:Array[MaszynaEventData] = []
var memcells:Array[MaszynaMemcellData] = []
var launchers:Array[MaszynaEventLauncherData] = []
var sounds:Array[SoundData] = []
var isolated_sections:Array[MaszynaIsolatedData] = []
## The "lines", "line_strip" and "line_loop" nodes, in the order of the file
var lines:Array[LinesData] = []
## The trainsets, each `dynamic` outside one a trainset of its own, in the order of the file
var trainsets:Array[TrainsetData] = []
## The `lua` scripts, relative to the scenery directory
var scripts:Array[String] = []
## The region files (.sbt) whose terrain the scenery is drawn with (MaszynaSBTTerrainProvider)
var region_files:Array[String] = []
## The binary terrain files (.btf) whose terrain the scenery is drawn with
## (MaszynaBTFTerrainProvider, maszyna_terrain_importer.gd)
var terrain_binary_files:Array[String] = []
## The folders of the heightmap terrains `heightmap_terrain` named, in their order: the last is the
## scenery's (maszyna_heightmap_terrain_importer.gd)
var heightmap_terrains:Array[String] = []
var terrains: Array = []
## Where the "triangles" nodes go as they are parsed - shared by the includes of one scenery, a
## subscene's own (MaszynaSceneryProvider.parse_subscene_task())
var triangles_sink:MaszynaTrianglesSink = MaszynaTrianglesSink.create("", MaszynaMaterialManager.is_material_translucent)
## The original's Scratchpad.binary.terrain: the scenery's shapes come from a region file (.sbt),
## so its "triangles" nodes and terrain models are left out (simulationstateserializer.cpp:503-600).
## Like the original's, it holds for the rest of the load from where it is set: push_state() and
## pop_state() leave it, an include inherits it (load_binary_terrain())
var binary_terrain:bool = false
## The original's Global.file_binary_terrain_state: includes of "_ter.scm" files are left out
## (parser.cpp:330)
var binary_terrain_state:bool = false
## The original's Global.bJoinEvents, a scenery's `config joinduplicatedevents` (Globals.cpp:668-672,
## off by default): whether a duplicate of an event name is joined to the first definition
## (MaszynaEventData.joined). Like the original's, it holds for the rest of the load from where it
## is set: an include inherits it, and what follows the include gets the value the include left
## (merge_pending_includes())
var join_duplicated_events:bool = false
## The original's Global.iHiddenEvents, a scenery's `config hiddenevents` (Globals.cpp:674-677, 1 by
## default, Globals.h:120): with its bit 1 a named track takes the events named `<track>:event0` ...
## `<track>:eventall2` too (TTrack::AssignEvents(), Track.cpp:968-980). The tracks take them after
## the whole load (Track.cpp:3404), so the value is the last one read - an include's own leaves its
## value for what follows it (merge_pending_includes())
var hidden_events:int = DEFAULT_HIDDEN_EVENTS
var dependencies:Dictionary = {}
var cacheable:bool = true
## Objects parsed from the file (set by MaszynaSceneryProvider.parse_file_task())
var objects:Array = []
## When set, "include" is parsed as a task of this queue instead of in place
## (see submit_include()/merge_pending_includes())
var queue:WorkerTaskQueue = null

## The trainset "trainset:" opened and "endtrainset:" has not closed yet - the `dynamic`s read
## meanwhile are its vehicles (scene::scratch_data::trainset_data, simulationstateserializer.h).
## An include reached meanwhile is parsed in place (maszyna_include_importer.gd), so its vehicles
## join the trainset where the include stands.
var trainset:TrainsetData = null

var _rotates = []
var _origins = []
var _active_files:Dictionary = {}
## The files being parsed in this context, the innermost last (begin_file(), end_file())
var _files:Array[String] = []
## join_duplicated_events where this file begins, and what the file's `config` changes it to
var _joined_at_start:bool = false
var _join_changes:Array[JoinChange] = []
## hidden_events where this file begins, and what the file's `config` changes it to: x the number of
## includes submitted before the change, y the value
var _hidden_at_start:int = DEFAULT_HIDDEN_EVENTS
var _hidden_changes:Array[Vector2i] = []
var _includes_submitted:int = 0


## A file the parse read, or looked for: one that is not there is skipped, as the original skips a
## missing include, and the cache depends on it staying away (SceneryInstancer._is_cache_valid())
func register_dependency(path:String, size:int = -1) -> void:
    var normalized_path:String = path.simplify_path()
    if not FileAccess.file_exists(normalized_path):
        dependencies[normalized_path] = {"missing": true}
        return
    var dependency_size:int = size
    if dependency_size < 0:
        var file:FileAccess = FileAccess.open(normalized_path, FileAccess.READ)
        if not file:
            cacheable = false
            return
        dependency_size = file.get_length()
    dependencies[normalized_path] = {
        "modified_time": FileAccess.get_modified_time(normalized_path),
        "size": dependency_size,
    }


func begin_file(path:String) -> bool:
    if _active_files.has(path):
        cacheable = false
        return false
    _active_files[path] = true
    _files.append(path)
    return true


func end_file(path:String) -> void:
    _active_files.erase(path)
    _files.erase(path)


## The file being parsed now - what a warning about its content names; empty outside a parse
func get_current_file() -> String:
    return _files.back() if _files else ""

## The scenery's terrain from here on is the region file's: `terrain <file>.sbt` in the scenery
## (state_serializer::deserialize_terrain(), simulationstateserializer.cpp:786), or the scenario's
## own <scenario>.sbt from the start (:51-66) - each only where what it was made of is missing
## (maszyna_terrain_importer.gd, MaszynaSceneryProvider.compile()). Its shapes are not read here:
## the scenery supplies them as the camera comes near (MaszynaSBTTerrainProvider)
func load_binary_terrain(path:String) -> void:
    binary_terrain = MaszynaSBTTerrainProvider.is_region(path)
    binary_terrain_state = true
    if binary_terrain:
        register_dependency(path)
        region_files.append(path)


## The scenario's own region file, <scenario>.sbt beside it (simulationstateserializer.cpp:51-66),
## empty when there is none. basic_region::is_scene() trims Rainsted's leading "$", and the "$.scn"
## Rainsted writes has none (scene.cpp:1113)
static func get_scenario_region_file(scenario:String) -> String:
    if scenario == RAINSTED_SCENARIO:
        return ""
    var scenery_dir:String = MaszynaGameDirectory.data_path_resolve(MaszynaSceneryProvider.SCENERY_DIRECTORY)
    var region_file:String = scenario.lstrip(RAINSTED_PREFIX).get_basename() + REGION_EXTENSION
    var path:String = scenery_dir.path_join(MaszynaDataPath.resolve(scenery_dir, region_file))
    return path if MaszynaSBTTerrainProvider.is_region(path) else ""


## Whether an include of terrain (TERRAIN_INCLUDE) the parse looked for is not there - what the
## scenario's region file stands in for (MaszynaSceneryProvider.compile())
func misses_terrain_include() -> bool:
    for path:String in dependencies:
        if path.to_lower().contains(TERRAIN_INCLUDE) and dependencies[path].get("missing", false):
            return true
    return false


## `config joinduplicatedevents <yes|no>`: the events defined from here on (join_duplicated_events)
func set_join_duplicated_events(joined:bool) -> void:
    join_duplicated_events = joined
    var change := JoinChange.new()
    change.events_size = events.size()
    change.joined = joined
    _join_changes.append(change)


## `config hiddenevents <value>`: the last one read holds for the whole scenery (hidden_events)
func set_hidden_events(value:int) -> void:
    hidden_events = value
    _hidden_changes.append(Vector2i(_includes_submitted, value))


func push_rotate(new_rotate: Vector3):
    _rotates.push_front(rotate)
    rotate = new_rotate

func pop_rotate():
    rotate = _rotates.pop_front()

## An origin inside an origin adds to it (simulationstateserializer.cpp:651)
func push_origin(offset: Vector3):
    _origins.push_front(origin)
    origin += offset
    
func pop_origin():
    if _origins.size() > 0:
        origin = _origins.pop_front()


## State inherited by an included file (see from_state())
func get_state() -> Dictionary:
    return {
        "include_depth": include_depth,
        "subscene_depth": subscene_depth,
        "rotate": rotate,
        "origin": origin,
        "triangles_sink": triangles_sink,
        "binary_terrain": binary_terrain,
        "binary_terrain_state": binary_terrain_state,
        "join_duplicated_events": join_duplicated_events,
        "hidden_events": hidden_events,
        "active_files": _active_files.duplicate(),
    }


static func from_state(state:Dictionary) -> MaszynaImporterContext:
    var context := MaszynaImporterContext.new()
    context.include_depth = state["include_depth"]
    context.subscene_depth = state["subscene_depth"]
    context.rotate = state["rotate"]
    context.origin = state["origin"]
    context.triangles_sink = state["triangles_sink"]
    context.binary_terrain = state["binary_terrain"]
    context.binary_terrain_state = state["binary_terrain_state"]
    context.join_duplicated_events = state["join_duplicated_events"]
    context._joined_at_start = state["join_duplicated_events"]
    context.hidden_events = state["hidden_events"]
    context._hidden_at_start = state["hidden_events"]
    context._active_files = state["active_files"]
    return context


## Submits task(filename, parameters, state, queue) -> MaszynaImporterContext parsing an included
## file; returns the placeholder that stands in the parsed objects until merge_pending_includes()
func submit_include(task:Callable, filename:String, parameters:Dictionary) -> PendingInclude:
    var pending := PendingInclude.new()
    for list_name:String in RESULT_LISTS:
        pending.sizes[list_name] = (get(list_name) as Array).size()
    pending.join_changes_size = _join_changes.size()
    var state:Dictionary = get_state()
    state["include_depth"] = include_depth + 1
    # one bind() - chained binds prepend the later arguments
    pending.task_id = queue.submit(task.bind(filename, parameters, state, queue))
    _includes_submitted += 1
    return pending


## Waits for the submitted includes and puts their results where the includes were in the file
func merge_pending_includes() -> void:
    var pendings:Array[PendingInclude] = []
    var children:Array[MaszynaImporterContext] = []
    var own_objects:Array = []
    var object_sizes:Array[int] = []
    for object:Variant in objects:
        if object is PendingInclude:
            pendings.append(object)
            object_sizes.append(own_objects.size())
        else:
            own_objects.append(object)
    if not pendings:
        return

    for pending:PendingInclude in pendings:
        var child:MaszynaImporterContext = queue.wait(pending.task_id) as MaszynaImporterContext
        children.append(child)
        if not child:
            cacheable = false
            continue
        dependencies.merge(child.dependencies)
        cacheable = cacheable and child.cacheable

    # the file's own events take join_duplicated_events where they stand, now that the includes
    # (parsed beside the file) tell what they left it at; the file leaves its parent the last one
    var joined:bool = _joined_at_start
    var event_index:int = 0
    var change_index:int = 0
    for index:int in pendings.size() + 1:
        var last:bool = index == pendings.size()
        var events_end:int = events.size() if last else pendings[index].sizes["events"]
        var changes_end:int = _join_changes.size() if last else pendings[index].join_changes_size
        while event_index < events_end or change_index < changes_end:
            if change_index < changes_end and _join_changes[change_index].events_size <= event_index:
                joined = _join_changes[change_index].joined
                change_index += 1
                continue
            events[event_index].joined = joined
            event_index += 1
        if not last and children[index]:
            joined = children[index].join_duplicated_events
    join_duplicated_events = joined

    # the last hiddenevents read: the file's own changes and its includes' in the order they stand
    var hidden:int = _hidden_at_start
    var hidden_index:int = 0
    for index:int in pendings.size() + 1:
        while hidden_index < _hidden_changes.size() and _hidden_changes[hidden_index].x <= index:
            hidden = _hidden_changes[hidden_index].y
            hidden_index += 1
        if index < pendings.size() and children[index]:
            hidden = children[index].hidden_events
    hidden_events = hidden

    objects = _merge_list(own_objects, object_sizes, children, "objects")
    for list_name:String in RESULT_LISTS:
        var sizes:Array[int] = []
        for pending:PendingInclude in pendings:
            sizes.append(pending.sizes[list_name])
        (get(list_name) as Array).assign(_merge_list(get(list_name), sizes, children, list_name))


## own split at sizes, with the children's list_name inserted in between
static func _merge_list(
    own:Array, sizes:Array[int], children:Array[MaszynaImporterContext], list_name:String
) -> Array:
    var merged:Array = []
    var start:int = 0
    for i:int in sizes.size():
        merged.append_array(own.slice(start, sizes[i]))
        if children[i]:
            merged.append_array(children[i].get(list_name))
        start = sizes[i]
    merged.append_array(own.slice(start))
    return merged


func push_state() -> void:
    _states.push_front({
        "include_depth": include_depth,
        "rotate": rotate,
        "origin": origin,
        "rotates_size": _rotates.size(),
        "origins_size": _origins.size(),
        "trainset": trainset,
    })


func pop_state() -> void:
    if not _states:
        return

    var state: Dictionary = _states.pop_front()
    include_depth = state["include_depth"]
    rotate = state["rotate"]
    origin = state["origin"]
    trainset = state["trainset"]

    while _rotates.size() > state["rotates_size"]:
        _rotates.pop_front()

    while _origins.size() > state["origins_size"]:
        _origins.pop_front()
