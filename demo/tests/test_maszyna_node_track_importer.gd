extends MaszynaGutTest

## maszyna_node_track_importer.gd - the ".scn track node" reader.

const TrackImporter = preload("res://addons/libmaszyna/scenery/maszyna_node_track_importer.gd")

## A "normal" track whose trackbed slot holds the format's "no texture" sentinel, followed by a
## marker token so the parser position after the node can be checked.
const NONE_TRACKBED_SOURCE:String = """
normal 6.092 1.435 0.15 25 25 0 flat vis
rail_screw_used1 4.55 none 0.6 0.9 0.9
-15992.16 0.603 -2902.416 0
0 0 0
0 0 0
-15997.885 0.63 -2900.332 0
0
velocity 80
endtrack
MARKER
"""
## krzyzowa2's krzyzowa_tor8end: its exit signal and its W4 both on event2 - FINDINGS.md
## 2026-09-29, the second overwrote the first and the goods train left past a signal at stop
const TWO_EVENTS_SOURCE:String = """
normal 50.0 1.435 0.25 25.0 20 0 flat vis
rail_screw_used1 4 tpbps-new2 0.2 0.5 1.1
-3038.84 0.195275 -4651.62 0.0
0.0 0.0 0.0
0.0 0.0 0.0
-2988.86 0.195275 -4652.84 0.0
0
event2 krzyzowa_p2_sem_info
event2 Krzyzowa#p_stopinfo
endtrack
"""
## A track type the wrapper does not build yet.
const RIVER_SOURCE:String = """
river 10.0 8.0 0.15 25 25 0 flat vis
water 4.0 none 0.0 0.0 0.0
0 0 0 0
0 0 0
0 0 0
10 0 0 0
0
endtrack
MARKER
"""
## linia61/czestochowa.scm's CzO_obrotnica: a turntable, read as a rail track of its own type
const TURNTABLE_SOURCE:String = """
turn 0 1.435 0.15 25 20 0 flat vis
rail_screw_used1 4 none 0.2 0.5 1.3
-20514.665 248.351 7028.804 0
0 0 0
0 0 0
-20514.665 248.351 7012.804 0
0
endtrack
MARKER
"""
## td/drogi.scm's d1: a road with its surface and its shoulders
const ROAD_SOURCE:String = """
road 0 8 0.85 0 20 0 flat vis
asphalt1_solidwhite 8 asphaltdark1_side1 0.38 0.38 0.38
0 0 0 0
0 0 0
0 0 0
40 0 0 0
0
velocity 45
endtrack
MARKER
"""
## l204/tory/brn.scm's brn_d13, the road over the Braniewo level crossing: its first control point
## is 1.7 cm off a third of its chord, so the original takes it for a straight line (#450)
const NEARLY_STRAIGHT_ROAD_SOURCE:String = """
road -683 7 0.2 0 20 5 flat vis
road/asphaltdark1_solidwhite 6 road/asphaltdark1_side_solidwhite 1 0.8 1.625
-2572.0642 4.6606 6071.8289 0
-10.8369 0.0183 17.2191
10.8369 0.0406 -17.2191
-2604.575 4.6652 6123.4862 0
0
velocity 100
endtrack
"""
## zwierzyniec/psi_tory.scm's p5_a, a track of a file included under an origin, with a curve: its
## second control point is a vector from its end, not a place (reports#27)
const ORIGIN_CURVE_SOURCE:String = """
normal 100 1.435 0.15 25 20 0 flat vis
rail_screw_used1 4 tpd-oil1 0.2 0.5 1.3
2638.13 0.2 1310.67 0
10 0 5
-10 0 -5
2600.5309 0.2 1277.8034 0
0
endtrack
"""
## A switch's two curves, each its own
const ORIGIN_SWITCH_SOURCE:String = """
switch 100 1.435 0.15 25 20 0 flat vis
rail_screw_used1 4 tpd-oil1 0.2 0.5 1.3
0 0.2 0 0
0 0 0
0 0 0
50 0.2 0 0
0
0 0.2 0 0
0 0 0
0 0 0
50 0.2 4 0
0
endtrack
"""
## The same road with its first control point 5 cm off a third of its chord: a curve
const CURVED_ROAD_SOURCE:String = """
road -683 7 0.2 0 20 5 flat vis
road/asphaltdark1_solidwhite 6 road/asphaltdark1_side_solidwhite 1 0.8 1.625
-2572.0642 4.6606 6071.8289 0
-10.8369 0.0515 17.2191
10.8369 0.0406 -17.2191
-2604.575 4.6652 6123.4862 0
0
velocity 100
endtrack
"""
## A crossroad whose both roads' control points lie on a third of their chords
const STRAIGHT_CROSS_SOURCE:String = """
cross 0 8 0.85 0 20 0 flat vis
asphalt1_solidwhite 8 none 0.38 0.38 0.38
0 0 0 0
13.3333 0 0
-13.3333 0 0
40 0 0 0
0
20 0 -20 0
0 0 13.3333
0 0 -13.3333
20 0 20 0
0
endtrack
"""


func _import(source:String, context:MaszynaImporterContext = null) -> Array:
    var parser:MaszynaParser = MaszynaParser.new()
    parser.initialize(source.to_utf8_buffer())
    var importer := TrackImporter.new()
    importer.features = load(TrackImporter.FEATURES_PATH)
    var track:MaszynaTrackData = importer.import(parser, context if context else MaszynaImporterContext.new())
    return [track, parser]


func test_none_trackbed_is_not_a_material_name() -> void:
    var result:Array = _import(NONE_TRACKBED_SOURCE)
    var track:MaszynaTrackData = result[0]

    assert_not_null(track)
    assert_eq(track.material1, "rail_screw_used1")
    assert_eq(track.material2, "", "\"none\" is the format's sentinel, not a texture")


func test_unsupported_track_type_is_skipped_whole() -> void:
    var result:Array = _import(RIVER_SOURCE)
    var parser:MaszynaParser = result[1]

    assert_null(result[0])
    assert_eq(parser.next_token(), "MARKER", "the rejected node must be consumed up to endtrack")


func test_a_road_is_read_as_a_road_track() -> void:
    var result:Array = _import(ROAD_SOURCE)
    var track:MaszynaTrackData = result[0]
    var parser:MaszynaParser = result[1]

    assert_not_null(track)
    assert_eq(track.kind, TrackServer.TRACK_ROAD)
    assert_eq(track.width, 8.0)
    assert_eq(track.material1, "asphalt1_solidwhite")
    assert_eq(track.material2, "asphaltdark1_side1")
    assert_eq(track.tex_height, 0.38)
    assert_eq(track.curve.p2, Vector3(40, 0, 0))
    assert_eq(track.speed_limit, 45.0)
    assert_eq(track.surface, TrackData.SURFACE_ASPHALT, "an asphalt texture is an asphalt road")
    assert_true(track.centre_line, "a solid white line on the texture is a centre line")
    assert_true(track.shoulder, "a second texture is the road's shoulder")
    assert_eq(parser.next_token(), "MARKER", "the node is read up to endtrack")


func test_a_slot_keeps_every_event_the_track_names_for_it() -> void:
    var track:MaszynaTrackData = _import(TWO_EVENTS_SOURCE)[0]

    assert_eq(track.events.get("event2", PackedStringArray()),
            PackedStringArray(["krzyzowa_p2_sem_info", "Krzyzowa#p_stopinfo"]),
            "the signal and the W4 on one slot are both the track's")


## A track's keywords are read in lower case, as the original reads every token (Track.cpp:810-928):
## "Event2" is the event2 slot
func test_a_keyword_with_capitals_is_its_slot() -> void:
    var track:MaszynaTrackData = _import(TWO_EVENTS_SOURCE.replace("event2 krzyzowa_p2", "Event2 krzyzowa_p2"))[0]

    assert_eq(track.events.get("event2", PackedStringArray()).size(), 2, "both events in event2")


## The type in lower case, as the original reads it (Track.cpp:395-438): "Normal" is a normal track
func test_a_type_with_capitals_is_its_type() -> void:
    var track:MaszynaTrackData = _import(NONE_TRACKBED_SOURCE.replace("normal 6.092", "Normal 6.092"))[0]

    assert_not_null(track, "the track is kept")
    assert_eq(track.kind, TrackServer.TRACK_NORMAL)


## The closing word whatever its case, as the original reads it lower-cased
## (simulationstateserializer.cpp:1121-1129): "EndTrack" closes the node
func test_a_closing_word_with_capitals_closes_the_track() -> void:
    var skipped:Array = _import(RIVER_SOURCE.replace("endtrack", "EndTrack"))
    var kept:Array = _import(NONE_TRACKBED_SOURCE.replace("endtrack", "EndTrack"))

    assert_eq((skipped[1] as MaszynaParser).next_token(), "MARKER", "a skipped track ends at EndTrack")
    assert_eq((kept[0] as MaszynaTrackData).speed_limit, 80.0, "a kept track keeps its properties")
    assert_eq((kept[1] as MaszynaParser).next_token(), "MARKER", "a kept track ends at EndTrack")


func test_a_turntable_is_read_as_its_own_type() -> void:
    var result:Array = _import(TURNTABLE_SOURCE)
    var track:MaszynaTrackData = result[0]
    var parser:MaszynaParser = result[1]

    assert_not_null(track)
    assert_eq(track.kind, TrackServer.TRACK_TURN, "turn is tt_Table (Track.cpp:407-411)")
    assert_eq(parser.next_token(), "MARKER", "the node read to its end")
    var table:MaszynaTrackData = _import(TURNTABLE_SOURCE.replace("turn 0", "table 0"))[0]
    assert_eq(table.kind, TrackServer.TRACK_TABLE, "table is tt_Table too (Track.cpp:412-416)")


## Track.cpp:856, :908: a curve whose first control point lies within 2 cm of a third of its chord
## loses both control points (#450)
func test_a_nearly_straight_track_is_a_straight_line() -> void:
    var track:MaszynaTrackData = _import(NEARLY_STRAIGHT_ROAD_SOURCE)[0]

    assert_eq(track.curve.c1, Vector3.ZERO)
    assert_eq(track.curve.c2, Vector3.ZERO)


func test_a_curved_track_keeps_its_control_points() -> void:
    var track:MaszynaTrackData = _import(CURVED_ROAD_SOURCE)[0]

    assert_eq(track.curve.c1, Vector3(-10.8369, 0.0515, 17.2191))
    assert_eq(track.curve.c2, Vector3(10.8369, 0.0406, -17.2191))


## Track.cpp:1001: a crossroad is given its control points on purpose
func test_a_crossroad_keeps_its_control_points() -> void:
    var track:MaszynaTrackData = _import(STRAIGHT_CROSS_SOURCE)[0]

    assert_eq(track.curve.c1, Vector3(13.3333, 0.0, 0.0))
    assert_eq(track.diverging_curve.c2, Vector3(0.0, 0.0, -13.3333))


## Under `origin` every node of a file is moved by it, a track too: its end points, not its control
## vectors (reports#27, Psiary at `origin -9000 -12.2 8000` lay at the scenery's origin)
func test_a_track_under_an_origin_is_moved_by_it() -> void:
    var context := MaszynaImporterContext.new()
    context.push_origin(Vector3(-9000.0, -12.2, 8000.0))
    var track:MaszynaTrackData = _import(ORIGIN_CURVE_SOURCE, context)[0]

    assert_eq(track.curve.p1, Vector3(-6361.87, -12.0, 9310.67))
    assert_eq(track.curve.p2, Vector3(-6399.4691, -12.0, 9277.8034))
    assert_eq(track.curve.c1, Vector3(10.0, 0.0, 5.0), "a control vector is not moved")
    assert_eq(track.curve.c2, Vector3(-10.0, 0.0, -5.0))


## Under `rotate` a track is turned about the vertical axis, as a model is: its end points and its
## control vectors, which stay vectors
func test_a_track_under_a_rotation_is_turned_by_it() -> void:
    var context := MaszynaImporterContext.new()
    context.push_rotate(Vector3(0.0, deg_to_rad(90.0), 0.0))
    var track:MaszynaTrackData = _import(ORIGIN_CURVE_SOURCE, context)[0]
    var expected_p1:Vector3 = Vector3(2638.13, 0.2, 1310.67).rotated(Vector3.UP, deg_to_rad(90.0))

    assert_almost_eq(track.curve.p1, expected_p1, Vector3.ONE * 0.001)
    assert_almost_eq(track.curve.c1, Vector3(10.0, 0.0, 5.0).rotated(Vector3.UP, deg_to_rad(90.0)), Vector3.ONE * 0.001)


## The turn comes before the origin: a track at (50, 0) of a block turned a quarter and moved by
## (100, 0, 0) lies at (100, 0, -50), not at the turned (150, 0, 0)
func test_a_track_is_turned_before_it_is_moved() -> void:
    var context := MaszynaImporterContext.new()
    context.push_origin(Vector3(100.0, 0.0, 0.0))
    context.push_rotate(Vector3(0.0, deg_to_rad(90.0), 0.0))
    var track:MaszynaTrackData = _import(ORIGIN_SWITCH_SOURCE, context)[0]

    assert_almost_eq(track.curve.p2, Vector3(100.0, 0.2, -50.0), Vector3.ONE * 0.001)
    assert_almost_eq(track.diverging_curve.p2, Vector3(104.0, 0.2, -50.0), Vector3.ONE * 0.001)


func test_a_track_outside_an_origin_stays_where_it_is() -> void:
    var track:MaszynaTrackData = _import(ORIGIN_CURVE_SOURCE)[0]

    assert_eq(track.curve.p1, Vector3(2638.13, 0.2, 1310.67))
