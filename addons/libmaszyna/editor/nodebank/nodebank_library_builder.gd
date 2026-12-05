@tool
extends Node

## The bank given when there is none to read, loaded when it is given
const EMPTY_NODEBANK_PATH: String = "res://addons/libmaszyna/editor/nodebank/empty_nodebank.tscn"
## The scenery editor's bank of objects, under the game directory
const NODEBANK_FILE: String = "nodebank.txt"
const CACHE_FILE: String = "nodebank.tscn"
const CACHE_VERSION: String = "7"
const STOP_TOKENS: Array = [" ", ";", char(9), char(10), char(13)]

var _cache: ResourceCache = ResourceCache.create("nodebank")


func load_library(force_rebuild: bool = false) -> PackedScene:
    var nodebank_path:String = MaszynaGameDirectory.data_path_resolve(NODEBANK_FILE)
    if not FileAccess.file_exists(nodebank_path):
        push_warning("Nodebank file does not exist: %s" % nodebank_path)
        return load(EMPTY_NODEBANK_PATH)

    var cache_hash: String = _make_cache_hash(nodebank_path)
    if not force_rebuild:
        var cached_scene: PackedScene = _cache.cache_get(CACHE_FILE, cache_hash) as PackedScene
        if cached_scene:
            return cached_scene

    var file: FileAccess = FileAccess.open(nodebank_path, FileAccess.READ)
    if not file:
        push_warning("Could not open nodebank file: %s" % nodebank_path)
        return load(EMPTY_NODEBANK_PATH)

    var scene: PackedScene = _parse_nodebank_txt(file)
    _cache.cache_set(CACHE_FILE, scene, cache_hash)

    var reloaded_scene: PackedScene = _cache.cache_get(CACHE_FILE, cache_hash) as PackedScene
    return reloaded_scene if reloaded_scene else scene


func _parse_nodebank_txt(file:FileAccess) -> PackedScene:
    var root: Node = Node.new()

    root.name = "Nodebank"
    file.seek(0)
    var buffer = file.get_buffer(file.get_length())

    var parser: MaszynaParser = MaszynaParser.new()
    parser.initialize(buffer)

    var pending_label := []
    var current_group: Node = null

    while not parser.eof_reached():
        var token = parser.next_token(STOP_TOKENS).to_lower()

        match token:
            "[":
                if not pending_label:
                    current_group = _get_or_create_group(root, "Ungrouped")
                else:
                    pending_label[0] = pending_label[0].capitalize()
                    current_group = _get_or_create_group(root, " ".join(pending_label))
                    pending_label = []
            "]":
                current_group = null
            "node":
                var item:MaszynaE3DModelInstance = _parse_nodebank_node(parser)
                if item:
                    current_group.add_child(item)
                    item.owner = root
            _:
                token = token.strip_edges()
                if not token in ["/", "?"]:
                    pending_label.append(token)

    var scene: PackedScene = ResourceCache.scene_pack(root)
    root.free()
    if not scene:
        push_error("Could not pack nodebank scene.")
        return load(EMPTY_NODEBANK_PATH)

    return scene


func _get_or_create_group(root: Node, group_name: String) -> Node:
    var existing_group: Node = root.get_node_or_null(NodePath(group_name))
    if existing_group:
        return existing_group

    var group: Node = Node.new()
    group.name = group_name
    root.add_child(group)
    group.owner = root
    return group


## A node of the bank: its header as the original reads it (range_max, range_min, name, type -
## simulationstateserializer.cpp:514-519), its place, its model and its skin; null of a node of
## another type than a model's - one the original's editor skips too
## (nodebank_previews_standalone.cpp:218) - its tokens read up to its end
func _parse_nodebank_node(parser: MaszynaParser) -> MaszynaE3DModelInstance:
    var header: PackedStringArray = parser.get_tokens(4, STOP_TOKENS)
    if header.size() < 4 or not header[3].to_lower() == "model":
        push_warning("[Nodebank] Not a model's node: node " + " ".join(header))
        parser.get_tokens_until("endmodel", STOP_TOKENS)
        return null
    # its place and turn, of no use to the bank
    parser.get_tokens(4, STOP_TOKENS)
    var tokens: PackedStringArray = parser.get_tokens(2, STOP_TOKENS)
    var model_path:String = tokens[0].replace("\\\\", "/").get_basename()
    var data_path = model_path.get_base_dir()
    model_path = model_path.get_file()
    # a node of no skin ends where its skin would be (endmodel), as three of the game's data do
    var skin = null if tokens[1] in ["none", "endmodel"] else tokens[1]
    var skin_name = tokens[1].get_file()

    var item: MaszynaE3DModelInstance = MaszynaE3DModelInstance.new()
    item.name = "%s %s" % [model_path.capitalize(), skin_name.capitalize()] if skin else model_path.capitalize()
    item.data_path = "models".path_join(data_path)  # nodebank.txt does not include models dir
    item.model_filename = model_path
    item.skins = [skin] if skin else []

    if tokens[1] == "endmodel":
        return item

    match parser.next_token(STOP_TOKENS).to_lower():
        "endmode":
            # workaround for broken nodebank.txt: assume endmodel
            pass
        "endmodel":
            # end of model definition
            pass
        "lights":
            # lights section
            # TODO: add support for light section (lights are currently unsupported in E3D)
            parser.get_tokens_until("endmodel", STOP_TOKENS)
        _:
            push_warning("[Nodebank] Malformed node definition: "+" ".join(tokens))
            parser.get_tokens_until("endmodel", STOP_TOKENS)

    return item


func _make_cache_hash(nodebank_path: String) -> String:
    return "%s:%s:%s" % [
        CACHE_VERSION,
        nodebank_path,
        FileAccess.get_modified_time(nodebank_path),
    ]
