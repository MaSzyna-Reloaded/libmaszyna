extends MaszynaGutTest

## The scenario clock a scenery starts at: its "time" section, else the original's 10:30
## (scenario_time(), simulationtime.h:21) - and as the scenery list describes it before a load
## (MaszynaSceneryInfo.read()), with the date its "config movelight" moves it to

const FIXTURES_GAME_DIR:String = "res://tests/fixtures"
const SCENERY_WITH_TIME:String = "evening_time.scn"
const SCENERY_WITHOUT_TIME:String = "no_time.scn"
## evening_time.scn: time 18:45
const EVENING_START_TIME:float = 18.75
## start_date.scn: time 05:20, config movelight 32 over three lines - the 1st of February
const SCENERY_WITH_DATE:String = "start_date.scn"
const DATE_START_TIME:float = 5.0 + 20.0 / Units.MINUTES_PER_HOUR
const DATE_MONTH:int = 2
const DATE_DAY:int = 1
## How far off a described clock may be [h]
const TOLERANCE:float = 0.0001

var _previous_game_dir:String = ""
var _scenery:MaszynaSceneryNode


func before_each() -> void:
    _previous_game_dir = MaszynaGameDirectory.get_game_dir()
    MaszynaGameDirectory.save_game_dir(FIXTURES_GAME_DIR)


func after_each() -> void:
    # the tests of the list load no scenery
    if _scenery:
        _scenery.free()
        _scenery = null
    MaszynaGameDirectory.save_game_dir(_previous_game_dir)


func test_a_scenery_without_a_time_section_starts_at_half_past_ten() -> void:
    await _load(SCENERY_WITHOUT_TIME)

    assert_eq(_scenery.start_time, MaszynaSceneryNode.START_TIME_DEFAULT)


func test_a_scenery_starts_at_its_time_section() -> void:
    await _load(SCENERY_WITH_TIME)

    assert_eq(_scenery.start_time, EVENING_START_TIME)


func test_the_list_describes_the_time_section() -> void:
    assert_eq(MaszynaSceneryInfo.read(SCENERY_WITH_TIME).start_time, EVENING_START_TIME)
    assert_eq(MaszynaSceneryInfo.read(SCENERY_WITHOUT_TIME).start_time, SceneryContentNode.START_TIME_DEFAULT)


func test_the_list_describes_the_date_of_the_config_section() -> void:
    var info:MaszynaSceneryInfo = MaszynaSceneryInfo.read(SCENERY_WITH_DATE)

    assert_almost_eq(info.start_time, DATE_START_TIME, TOLERANCE)
    assert_eq(info.start_date["month"], DATE_MONTH)
    assert_eq(info.start_date["day"], DATE_DAY)
    assert_eq(MaszynaSceneryInfo.read(SCENERY_WITH_TIME).start_date, {}, "no date declared, none described")


func _load(scenery_file:String) -> void:
    _scenery = MaszynaSceneryNode.new()
    _scenery.filename = scenery_file
    add_child(_scenery)
    if not await wait_loaded(_scenery.scenery_loaded, _scenery.filename):
        return
