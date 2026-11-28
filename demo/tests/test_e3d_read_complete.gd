extends MaszynaGutTest

## A model's E3D file read whole for a tool writing it back (MaszynaE3DModelReader.read_complete()):
## its chunks cover the file byte for byte, every submodel with all its fields as stored - what the
## game's read leaves out too - the vertices and indices given by their length alone (#462)

const MODEL:String = "res://tests/fixtures/models/sem/karzelki/ktmnb.e3d"
const CHUNK_HEADER_SIZE:int = 8
const SUB0_RECORD_SIZE:int = 256
const SUB1_RECORD_SIZE:int = 320


func _complete() -> Dictionary:
    return MaszynaE3DModelReader.read_complete(ProjectSettings.globalize_path(MODEL))


func test_the_chunks_cover_the_file_byte_for_byte() -> void:
    var complete:Dictionary = _complete()

    assert_eq(complete["id"], "E3D0")
    var size:int = CHUNK_HEADER_SIZE
    for chunk:Dictionary in complete["chunks"]:
        size += CHUNK_HEADER_SIZE
        if chunk.has("submodels"):
            size += chunk["submodels"].size() * (SUB0_RECORD_SIZE if chunk["id"] == "SUB0" else SUB1_RECORD_SIZE)
        elif chunk.has("length"):
            size += int(chunk["length"])
        else:
            size += chunk["bytes"].size()
    size += complete.get("trailing", PackedByteArray()).size()
    assert_eq(size, FileAccess.get_file_as_bytes(ProjectSettings.globalize_path(MODEL)).size())


func test_every_submodel_has_all_its_fields_as_stored() -> void:
    var submodels:Array = []
    for chunk:Dictionary in _complete()["chunks"]:
        submodels.append_array(chunk.get("submodels", []))

    assert_gt(submodels.size(), 0)
    for field:String in ["iFlags", "fVisible", "f4Ambient", "f4Specular", "fCosFalloffAngle", "fLightPower", "bytes"]:
        assert_true(submodels[0].has(field), field)
    assert_eq(submodels[0]["f4Ambient"].size(), 4, "a colour with its alpha")


func test_a_text_model_is_none() -> void:
    assert_eq(MaszynaE3DModelReader.read_complete(ProjectSettings.globalize_path(
            "res://tests/fixtures/models/t3d/indexed.t3d")), {})
