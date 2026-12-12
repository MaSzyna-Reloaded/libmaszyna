#pragma once
#include "MaszynaE3DModel.hpp"
#include "MaszynaE3DSubModel.hpp"
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace godot {
    /// What a light lights
    enum MaszynaE3DLightRole {
        /// The world, with the scenery's light settings
        LIGHT_ROLE_SCENERY,
        /// Only a passenger interior and its passengers (MaszynaE3DRenderingServer::VEHICLE_INTERIOR_LAYER)
        LIGHT_ROLE_INTERIOR,
        /// The faint glow of a lit passenger interior on what is around the car, everything but the interior
        LIGHT_ROLE_INTERIOR_GLOW,
        /// The weak glow in front of a light signal's lamp, with settings of its own (SIGNAL_LIGHT_ENERGY_SETTING)
        LIGHT_ROLE_SIGNAL,
    };

    /// What a real light shines from
    enum MaszynaE3DLightShape {
        /// A point, in a cone (SpotLight3D)
        LIGHT_SHAPE_SPOT,
        /// A point, every way (OmniLight3D): Godot's spot cone is capped below 90 degrees, so a wider
        /// one is this
        LIGHT_SHAPE_OMNI,
        /// A rectangle, along its -Z (AreaLight3D): the lamps of a shelter over the patch they light
        LIGHT_SHAPE_AREA,
    };

    /// Light parameters derived from a model, shared by every backend that turns an E3D light into
    /// a real one (a SpotLight3D node or a RenderingServer light RID).
    struct MaszynaE3DLightParams {
            MaszynaE3DLightShape shape = LIGHT_SHAPE_SPOT;
            /// Width and height of a LIGHT_SHAPE_AREA [m]
            Vector2 area_size;
            Transform3D transform; // relative to the model root
            Color color = Color(1.0, 1.0, 1.0);
            float energy = 0.0;
            float range = 0.0;
            float spot_angle = 0.0;
            float spot_attenuation = 1.0;
            float attenuation = 1.0;
            /// Radius of the source (Light3D.light_size). A lamp head is not a point: giving it a
            /// size softens the apex of the shaft in the fog and gives its shadows a penumbra that
            /// grows with distance. In economy mode it is the radius of the ring of heads the one
            /// light replaces, so the source is as wide as the arms it stands in for.
            float size = 0.0;
            /// A passenger interior's lights (make_interior_lights()) have settings of their own
            MaszynaE3DLightRole role = LIGHT_ROLE_SCENERY;
    };

    /// One of the model's lights: the submodel pair it shows and hides
    struct MaszynaE3DModelLight {
            String name;
            MaszynaE3DSubModel *on = nullptr;
            MaszynaE3DSubModel *off = nullptr;
            MaszynaE3DSubModel *xon = nullptr; // shown instead of "on" while the light is dimmed
    };

    /// A real light the model carries, already placed relative to the model root
    struct MaszynaE3DModelLightPlacement {
            String light_name; // the MaszynaE3DModelLight it is switched with
            MaszynaE3DLightParams params;
            bool synthesized = false; // added by the street lamp or interior quirk, not declared by the model
    };

    /// Everything about a model's lights, found once and consumed by the backends and by
    /// MaszynaE3DRenderingServer. Identifying lights is not an instancer's job - both instancers only
    /// render what is listed here.
    struct MaszynaE3DModelLights {
            Vector<MaszynaE3DModelLight> lights;
            Vector<MaszynaE3DModelLightPlacement> placements;

            const MaszynaE3DModelLight *find(const String &p_name) const;
    };

    /// Builds MaszynaE3DLightParams out of the data an E3D model carries.
    class MaszynaE3DLightFactory {
        public:
            /// The original renders shadow maps with front faces culled (opengl33renderer.cpp:1634)
            static constexpr const char *LIGHTS_SHADOW_REVERSE_CULL_FACE_SETTING = "reloaded/lights/reverse_cull_face";
            static constexpr const char *VEHICLE_LIGHT_VOLUMETRIC_FOG_ENERGY_SETTING =
                    "maszyna/vehicles/lights/volumetric_fog_energy";
            static constexpr float DEFAULT_VEHICLE_LIGHT_VOLUMETRIC_FOG_ENERGY = 4.0;
            /// A vehicle spotlight fades out between these distances, its shadow sooner - the
            /// wrapper's own; reloaded/vehicles/detail_distance is set to where the fade ends
            static constexpr float VEHICLE_LIGHT_FADE_BEGIN = 150.0;
            static constexpr float VEHICLE_LIGHT_FADE_SHADOW = 100.0;
            static constexpr float VEHICLE_LIGHT_FADE_LENGTH = 200.0;

            /// Walks the model once: pairs every light_onNN with its light_offNN, collects the
            /// SUBMODEL_FREE_SPOTLIGHTs with the light of their nearest "on" ancestor and their
            /// transform relative to the model root, and adds the street lamp quirk for models
            /// that light the scene without declaring a spotlight at all.
            static MaszynaE3DModelLights discover(const Ref<MaszynaE3DModel> &p_model);

            /// How much a scenery model's real lights are worth: OFF renders only the model's own
            /// lit submodels, ECONOMY collapses the lights of one MaszynaE3DModelLight into a single one
            /// between them (a five-armed lamp is otherwise five lights with five shadow maps),
            /// HIGH_QUALITY keeps every one the model declares.
            enum SceneryLightMode {
                SCENERY_LIGHTS_OFF = 0,
                SCENERY_LIGHTS_ECONOMY = 1,
                SCENERY_LIGHTS_HIGH_QUALITY = 2,
            };
            static constexpr const char *LIGHT_MODE_SETTING = "maszyna/scenery/lights/mode";
            static constexpr int DEFAULT_LIGHT_MODE = SCENERY_LIGHTS_ECONOMY;
            static constexpr const char *ECONOMY_HEIGHT_OFFSET_SETTING = "maszyna/scenery/lights/economy_height_offset";
            static constexpr float DEFAULT_ECONOMY_HEIGHT_OFFSET = 1.0;
            static constexpr const char *ECONOMY_CONE_SCALE_SETTING = "maszyna/scenery/lights/economy_cone_scale";
            static constexpr float DEFAULT_ECONOMY_CONE_SCALE = 1.2;
            /// Source radius of a light the model declares on its own, which carries no size
            static constexpr const char *LIGHT_SIZE_SETTING = "maszyna/scenery/lights/size";
            static constexpr float DEFAULT_LIGHT_SIZE = 0.25;


            /// Godot rejects a spot cone of 90 degrees or more (Light3D::PARAM_SPOT_ANGLE).
            /// Of the 871 FREE_SPOTLIGHT submodels in the data set 6 are wider, among them
            /// elektryczne/lampa_parkowa01 at 117 degrees - those become omni lights.
            static constexpr float MAX_SPOT_ANGLE = 89.9;

            /// A lamp's real light is not reflected: at the source size lights have (LIGHT_SIZE_SETTING)
            /// its specular on the ground's film of water (roughness 0.02) stays pure white down to
            /// a hundredth of it. The lens's reflection in the water is the screen's (SSR).
            static constexpr float LIGHT_SPECULAR = 0.0;

            static constexpr float DEFAULT_LIGHT_ENERGY = 0.8;
            static constexpr float DEFAULT_HIGHBEAM_LIGHT_ENERGY = 2.0;
            static constexpr float DEFAULT_HEAD_LIGHT_ENERGY = 1.0;
            static constexpr float DEFAULT_END_LIGHT_ENERGY = 1.0;
            static constexpr float DEFAULT_LIGHT_SPOT_RANGE = 40.0;
            /// The synthesized street lamp light sits this far above the halo billboard that marks
            /// the lamp head. Nothing in the data asks for it - it is a plain tuning offset.
            static constexpr const char *LAMP_LIGHT_HEIGHT_OFFSET_SETTING = "maszyna/scenery/lights/lamp_height_offset";
            static constexpr float DEFAULT_LAMP_LIGHT_HEIGHT_OFFSET = 0.5;
            /// Widens the cone past the patch the model draws. 1.0 covers exactly the patch (#454), and
            /// with the pool fading towards the edge of its cone (lamp_angle_attenuation) the light
            /// then ends before the patch does: 1.5 carries it on past the patch, onto the pavement
            /// and the road's edge the model's patch does not reach
            static constexpr const char *LAMP_LIGHT_CONE_SCALE_SETTING = "maszyna/scenery/lights/lamp_cone_scale";
            static constexpr float DEFAULT_LAMP_LIGHT_CONE_SCALE = 1.5;
            /// Falloff exponent of a synthesized lamp light; below 1.0 keeps the pool bright out to
            /// its edge instead of fading through most of it. Lights the model declares keep the
            /// falloff their own iFarAttenDecay asks for.
            static constexpr const char *LAMP_LIGHT_ATTENUATION_SETTING = "maszyna/scenery/lights/lamp_attenuation";
            static constexpr float DEFAULT_LAMP_LIGHT_ATTENUATION = 0.5;
            /// Falloff of a synthesized lamp light from its axis to the edge of its cone
            /// (Light3D.spot_angle_attenuation). Godot dims a point of the cone by 1 - rim^(1 / value),
            /// rim going from 0 on the axis to 1 at the edge: a higher value softens. Under a head 6 m
            /// up over a patch 7.5 m out, at Godot's 1.0 the ground keeps 81% of the pool's middle 2 m
            /// out and 15% at 6 m, then nothing - a theatre spotlight. 3.0, in the cone 1.5 times the
            /// patch (lamp_cone_scale), fades the pool past the patch with no rim: with the falloff
            /// over distance and the ground's angle to the light, 52% at 2 m, 25% at 4 m, 11% at 6 m,
            /// 4% at 8 m, 1% at 10.3 m
            static constexpr const char *LAMP_LIGHT_ANGLE_ATTENUATION_SETTING =
                    "maszyna/scenery/lights/lamp_angle_attenuation";
            static constexpr float DEFAULT_LAMP_LIGHT_ANGLE_ATTENUATION = 3.0;
            /// A lamp fixture's lit patch is a model of its own placed beside it (elektryczne/
            /// opr_sgp340 and smuga1hps/smuga2hps), so its cone is the one of the street lamps that
            /// carry their patch: about as wide across (7.50 m) as their heads are high above the
            /// ground with the light's offset (7.6-9.4 m) - before the cone scale
            static constexpr float LAMP_FIXTURE_PATCH_PER_HEIGHT = 1.0;
            /// A halo wider than this [m] is a lit patch on the ground: the halos are 1.0 m at most,
            /// the three patches 7.6 m and more
            static constexpr float LIT_PATCH_MIN_WIDTH = 3.0;
            /// A shelter's area light: its energy per square metre of its surface, half of what
            /// lights the middle of wiata1's patch as bright as the ground under a street lamp
            /// fixture (opr_sgp340 at 9.35 m: 0.70 against 0.76 at 0.05, measured in one shot) -
            /// at that the platforms looked far too bright in the game - and its reach [m]: the
            /// ground 3.5-5.4 m below and a few metres past the patch, not a lamp's 40 m
            static constexpr float AREA_LIGHT_ENERGY = 0.025;
            static constexpr float AREA_LIGHT_RANGE = 8.0;
            static constexpr float FORCED_END_LIGHT_SPOT_RANGE = 3.0;
            /// The hardest edge a declared light's cone gets (Light3D.spot_angle_attenuation), for a
            /// hotspot as wide as the falloff cone - the original's step from full light to none.
            /// Godot takes the inverse of the value (light_storage.cpp:1078), so 0 is no exponent at
            /// all; at 0.05 the light keeps 88% at 90% of the cone's rim and 64% at 95%, then ends
            static constexpr float MIN_DECLARED_SPOT_ANGLE_ATTENUATION = 0.05;

            /// Parameters of a SUBMODEL_FREE_SPOTLIGHT, as the model declares them. The light name
            /// selects the vehicle energy/range overrides (headlamp, highbeam, end signal).
            static MaszynaE3DLightParams from_submodel(MaszynaE3DSubModel *p_submodel, const String &p_light_name);

            /// The light a passenger interior is lit by, switched as the model's lights are (lights_state)
            static constexpr const char *INTERIOR_LIGHT_NAME = "interior";
            static constexpr const char *INTERIOR_LIGHT_ENERGY_SETTING = "maszyna/vehicles/interior_lights/energy";
            static constexpr float DEFAULT_INTERIOR_LIGHT_ENERGY = 0.5;
            static constexpr const char *INTERIOR_LIGHT_SHADOWS_SETTING = "maszyna/vehicles/interior_lights/shadows";
            static constexpr bool DEFAULT_INTERIOR_LIGHT_SHADOWS = false;
            /// The glow a lit interior throws around the car through its windows: its own energy,
            /// how far it reaches [m] and how fast it fades (Light3D.omni_attenuation), as the
            /// interior's light alone never leaves the interior
            static constexpr const char *INTERIOR_GLOW_ENERGY_SETTING = "maszyna/vehicles/interior_lights/glow_energy";
            static constexpr float DEFAULT_INTERIOR_GLOW_ENERGY = 0.1;
            static constexpr const char *INTERIOR_GLOW_RANGE_SETTING = "maszyna/vehicles/interior_lights/glow_range";
            static constexpr float DEFAULT_INTERIOR_GLOW_RANGE = 20.0;
            static constexpr const char *INTERIOR_GLOW_ATTENUATION_SETTING =
                    "maszyna/vehicles/interior_lights/glow_attenuation";
            static constexpr float DEFAULT_INTERIOR_GLOW_ATTENUATION = 2.4;
            /// A light signal's lamp lights what stands right in front of it, never the track ahead
            /// nor the ladder and cage behind its head: a wide, weak spot along the axis of the spot
            /// it declares, forward from the lens, not that spot's cone (25-40 m long on the sem/
            /// models, a hard disc of full light on the tracks) - an omni with no shadow lit the
            /// head's back. Its energy is a quarter of a lamp's (DEFAULT_LIGHT_ENERGY); 3 m of reach
            /// light the ground in front of a dwarf signal's lamps (sem/karzelki/ktmnb, standing on
            /// it) and leave it dark under a mast's head; a cone of 80 degrees off the axis lights
            /// nearly all in front of the lens and nothing behind it
            static constexpr const char *SIGNAL_LIGHT_ENERGY_SETTING = "maszyna/scenery/lights/signal_energy";
            static constexpr float DEFAULT_SIGNAL_LIGHT_ENERGY = 0.2;
            static constexpr const char *SIGNAL_LIGHT_RANGE_SETTING = "maszyna/scenery/lights/signal_range";
            static constexpr float DEFAULT_SIGNAL_LIGHT_RANGE = 3.0;
            static constexpr const char *SIGNAL_LIGHT_CONE_SETTING = "maszyna/scenery/lights/signal_cone";
            static constexpr float DEFAULT_SIGNAL_LIGHT_CONE = 80.0;
            /// Falloff of a light signal's lamp from its axis to the edge of its cone
            /// (Light3D.spot_angle_attenuation; Godot dims by 1 - rim^(1 / value): a higher value
            /// softens). At 3.0 in the cone of 80 degrees it keeps 74% at 10 degrees off the axis,
            /// 29% at 45, 4% at 75 and fades to nothing at the edge, with no rim
            static constexpr float SIGNAL_LIGHT_ANGLE_ATTENUATION = 3.0;

            /// Registers its project settings with their defaults and hints as the library starts
            /// (MaszynaPlugin::register_classes(), ReloadedProjectSetting)
            static void project_settings_register();

            /// Street lamps that declare no spotlight submodel - 331 of the data set's models with a
            /// light, among them the 305 of elektryczne/latarnie_cnodax - do not light the scene in
            /// the original either (TP_FREESPOTLIGHT only draws a glare billboard,
            /// opengl33renderer.cpp:4646). The lamp head is still modelled, as halo billboards under
            /// light_onNN, and most of them model the lit patch on the ground there as well: the
            /// halo carries the head's place, the patch quad spans the area the lamp is meant to
            /// light. Both are found by their material, not by name - latarnial_str calls its halos
            /// pos11/pos22/pos33 while the rest call them plane02/plane04/plane06. A lamp fixture
            /// (15 models) has the halo alone, its patch being a model of its own, and gets the cone
            /// of LAMP_FIXTURE_PATCH_PER_HEIGHT.
            /// One light per lamp head: the "latarniay_*" models are two-armed and carry a halo at
            /// each end (z of -0.76 and +0.76 on latarniay_str). Appends nothing without a halo,
            /// rather than inventing a light.
            /// A shelter (otoczenie/obiekty_stacyjne/wiata1, peronowe/wiata_l276, bud/poroninstacja)
            /// draws its lit patch on the ground in the halo's material, wider than any halo
            /// (LIT_PATCH_MIN_WIDTH): one area light the size of the patch over it, at the top of the
            /// lit geometry - its lamps (#455).
            static void make_street_lamps(
                    MaszynaE3DSubModel *p_on_submodel, const Transform3D &p_on_transform,
                    Vector<MaszynaE3DLightParams> &p_lamps);

            /* A low-poly interior with a passenger section (TDynamicObject::init_sections(), DynObj.cpp:2448-2453,
             * 2560-2595) has no light of its own - the original lights its walls and passengers by their
             * self-illumination. It gets two lights under its top at a quarter and three quarters of its
             * length (operator, 2026-10-26: two a car at most), each lighting half of it, in tungsten light
             * (TDynamicObject::InteriorLight, DynObj.h:257). They light the interior alone; beside each
             * one a glow at the interior's mid height, the windows', lights faintly what is around the car. */
            static void make_interior_lights(
                    const Ref<MaszynaE3DModel> &p_model, Vector<MaszynaE3DModelLightPlacement> &p_placements);
    };
} // namespace godot
