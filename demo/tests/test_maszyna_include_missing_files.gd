extends MaszynaGutTest

## A scenery tells the files its load gave up on (MaszynaIncludeNode.get_missing_files()), but not
## the ones the data names that are no file (MaszynaIncludeNode.MISSING_FILE_FALSE_POSITIVES)

const FIXTURES_GAME_DIR:String = "res://tests/fixtures"
## include none ... end, and include brak.inc ... end
const SCENERY_FILE:String = "missing_includes.scn"
const MISSING_INCLUDE:String = "scenery/brak.inc"
const NONE_INCLUDE:String = "scenery/none"

var _previous_game_dir:String = ""


func before_each() -> void:
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(ProjectSettings.globalize_path(FIXTURES_GAME_DIR))


func after_each() -> void:
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


func test_an_include_of_none_is_no_missing_file() -> void:
    var scenery:MaszynaSceneryNode = MaszynaSceneryNode.new()
    scenery.autoload = false
    scenery.use_cache = false
    scenery.filename = SCENERY_FILE
    add_child_autofree(scenery)

    await scenery.load()

    var missing:Dictionary[String, SceneryContentNode.MissingFileEffect] = scenery.get_missing_files()
    assert_true(missing.has(MISSING_INCLUDE), "a missing include was not told")
    assert_false(missing.has(NONE_INCLUDE), "an include of none was told as a missing file")
    assert_true(scenery.get_missing_files_by_type().has(NONE_INCLUDE), "the reader did not give up on none")
    # the reader still logs both, as the original does
    var game_dir:String = MaszynaGameDirectory.get_game_dir()
    assert_push_error("Cannot load include file: " + game_dir.path_join(NONE_INCLUDE))
    assert_push_error("Cannot load include file: " + game_dir.path_join(MISSING_INCLUDE))
