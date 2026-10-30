extends MaszynaGutTest

## The keys of the ED/EP brake blending read as LoadFIZ_Blending (Mover.cpp:11740-11752) and
## LoadFIZ_Cntrl (SBD, Mover.cpp:11620) read them, with the defaults the blending
## (MaszynaTrainsetBrakeBlending) works with when they are absent. The blending itself is driven
## by the braking tests: an induction motor's local brake (MaszynaBrakingTest, Brake.LOCAL).

## The Vmax of the vehicle a Blending: line is read for [km/h]
const VEHICLE_MAX_VELOCITY:float = 160.0


func _blending(line:String) -> MaszynaMoverRailVehicleElectroPneumaticDynamicBrake:
    var parser:MaszynaParser = MaszynaParser.new()
    parser.initialize(line.to_utf8_buffer())
    var context:FizImportContext = FizImportContext.new()
    var controller:MaszynaMoverRailVehicleController = MaszynaMoverRailVehicleController.new()
    controller.max_velocity = VEHICLE_MAX_VELOCITY
    context.controller = controller
    FizTrainElectroPneumaticDynamicBrakeParser.new().parse(parser, context, "Blending:")
    return context.get_part("RailVehicleElectroPneumaticDynamicBrake")


func _cntrl(line:String) -> MaszynaMoverRailVehicleBrake:
    var parser:MaszynaParser = MaszynaParser.new()
    parser.initialize(line.to_utf8_buffer())
    var brake:MaszynaMoverRailVehicleBrake = MaszynaMoverRailVehicleBrake.new()
    FizTrainBrakeParser.new().apply_cntrl(FizLineUtil.read_key_values(parser), brake, FizImportContext.new())
    return brake


# elf_v1/22we_p4-d.fiz - no MED_Vmax nor MED_Vref: the blending's velocities are the vehicle's Vmax,
# not 0, where the brake shoes' friction would be taken standing
func test_a_line_without_velocities_takes_the_vehicles_vmax() -> void:
    var blending:MaszynaMoverRailVehicleElectroPneumaticDynamicBrake = _blending(
            "MED_amax=1.04 MED_EPVC=No MED_Ncor=No MED_FirstDelayED=2 MED_ScndDelayED=1")
    assert_eq(blending.blending_max_velocity, VEHICLE_MAX_VELOCITY, "MED_Vmax defaults to Vmax")
    assert_eq(blending.blending_reference_velocity, VEHICLE_MAX_VELOCITY, "MED_Vref defaults to Vmax")
    assert_eq(blending.blending_min_velocity, 0.0, "MED_Vmin defaults to 0")
    assert_eq(blending.blending_max_deceleration, 1.04)


# the ED brake's delays and the share of the realised ED force the EP brake leaves out
# (impuls_v1/31we-d_pr.fiz)
func test_the_ed_brakes_delays_and_force_factor() -> void:
    var blending:MaszynaMoverRailVehicleElectroPneumaticDynamicBrake = _blending(
            "MED_amax=1.08 MED_EPVC=No MED_Ncor=No MED_FrEDFactor=0 MED_FirstDelayED=0.5 MED_ScndDelayED=0.25")
    assert_eq(blending.blending_ed_force_factor, 0.0)
    assert_eq(blending.blending_ed_first_delay, 0.5)
    assert_eq(blending.blending_ed_next_delay, 0.25)


func test_the_ed_brake_without_delays_takes_the_whole_ed_force_out() -> void:
    var blending:MaszynaMoverRailVehicleElectroPneumaticDynamicBrake = _blending("MED_amax=0.84")
    assert_eq(blending.blending_ed_force_factor, 1.0, "MED_FrED_factor (MOVER.h:1412)")
    assert_eq(blending.blending_ed_first_delay, 0.0)
    assert_eq(blending.blending_ed_next_delay, 0.0)


# the EP brake's fuse on from the start, as the original's Mover has it (EpFuse, MOVER.h:1646):
# 36WEa has no switch for it, and with it off its blending asked no ED braking
func test_the_ep_brakes_fuse_starts_on() -> void:
    var blending:MaszynaMoverRailVehicleElectroPneumaticDynamicBrake = _blending(
            "MED_amax=0.95 MED_EPVC=No MED_Ncor=No MED_FirstDelayED=0.5 MED_ScndDelayED=0.25")
    assert_true(blending.ep_brake_fuse)


# the velocities given are kept (EN57AL's line)
func test_given_velocities_are_kept() -> void:
    var blending:MaszynaMoverRailVehicleElectroPneumaticDynamicBrake = _blending(
            "MED_Vmax=120 MED_Vmin=120 MED_Vref=120 MED_amax=0.84 MED_EPVC=No MED_Ncor=No MED_MinBrakeReqED=0.15")
    assert_eq(blending.blending_max_velocity, 120.0)
    assert_eq(blending.blending_reference_velocity, 120.0)
    assert_eq(blending.blending_min_ed_brake_request, 0.15)


# SBD: the deceleration the holding brake keeps a standing induction motor trainset at
# (elf_v1/34we-a.fiz)
func test_the_holding_brakes_deceleration() -> void:
    assert_eq(_cntrl("BrakeSystem=ElectroPneumatic SBD=0.6").cntrl_stop_brake_deceleration, 0.6)
    assert_eq(_cntrl("BrakeSystem=ElectroPneumatic").cntrl_stop_brake_deceleration, 0.0,
            "StopBrakeDecc (MOVER.h:1236)")
