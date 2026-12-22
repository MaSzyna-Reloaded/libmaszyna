#pragma once
#include "MaszynaE3DLightFactory.hpp"
#include "MaszynaE3DMaterialResolver.hpp"
#include "MaszynaE3DModel.hpp"
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/core/object_id.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/hash_set.hpp>
#include <godot_cpp/templates/local_vector.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/rid.hpp>

namespace godot {
    /// State of a single MaszynaE3DRenderingServer instance. Settings are written by the server,
    /// the rest belongs to the backend that built the instance.
    struct MaszynaE3DInstanceData {
            /// The layers of a node's default (VisualInstance3D.layers): the owner says nothing of them
            static constexpr uint32_t DEFAULT_LAYER_MASK = 1;

            struct LightSubmodels {
                    MaszynaE3DSubModel *on = nullptr;
                    MaszynaE3DSubModel *off = nullptr;
                    MaszynaE3DSubModel *xon = nullptr;
            };

            /// A scenery node's `lights`/`lightcolors` entry for one light
            /// (TAnimModel::Load(), AnimModel.cpp:335-361)
            struct LightDeclaration {
                    int mode = 0;          // MaszynaE3DRenderingServer::LightMode
                    float threshold = 0.0; // LIGHT_MODE_DARK/HOME: light level it comes on at, 0 - default
                    float on_time = 0.0;   // LIGHT_MODE_BLINK: seconds on, seconds off, shift of the cycle
                    float off_time = 0.0;
                    float phase = 0.0;
                    bool blink_on = false; // LIGHT_MODE_BLINK: what the last resolve decided
                    Color color;
                    bool has_color = false;
            };

            /// A scenery `animation` event's motion of one submodel, towards its target at a speed
            /// in degrees or metres per second (TAnimContainer, AnimModel.cpp:51-188)
            struct SubmodelAnimation {
                    Vector3 angles; // degrees about the submodel's own x, y, z (TSubModel::SetRotateXYZ)
                    Vector3 target_angles;
                    double rotate_speed = 0.0;
                    Vector3 offset; // metres (TSubModel::SetTranslate)
                    Vector3 target_offset;
                    double translate_speed = 0.0;
                    /// The animated submodel of the built model, found once per build
                    MaszynaE3DSubModel *submodel = nullptr;
            };

            /// A submodel the time turns (TSubModel::RaAnimation(), Model3d.cpp:1153-1211): a hand
            /// of a clock, or a drum of a digital one - a child of its at_DigiClk submodel, whose name
            /// is its `digit` (0-5)
            struct ClockSubmodel {
                    MaszynaE3DSubModel *submodel = nullptr;
                    MaszynaE3DSubModel::AnimationType animation = MaszynaE3DSubModel::ANIMATION_NONE;
                    int digit = 0;
            };

            /// What a client set on one named submodel (instance_set_submodel_*()) - a vehicle's
            /// running gear posed, a coupler hidden, a head display drawn with its own material
            struct SubmodelSettings {
                    /// No threshold of the client's: the submodel's own (NEVER_LIT is -1)
                    static constexpr float NO_THRESHOLD = -2.0F;
                    Transform3D pose; // on top of the submodel's own transform, like an animation's
                    bool posed = false;
                    bool visibility_set = false;
                    bool hidden = false;
                    Ref<Material> material_override;
                    /// The self-illumination energy of the submodel and everything under it, below 0
                    /// for the instance's own (instance_set_part_emission_energy())
                    float emission_energy = -1.0;
                    /// The light level below which the submodel and everything under it self-illuminate,
                    /// NO_THRESHOLD for their own (instance_set_part_lights_on_threshold())
                    float lights_on_threshold = NO_THRESHOLD;
                    /// The named submodel of the built model, found once per build
                    MaszynaE3DSubModel *submodel = nullptr;
            };

            struct LightNodes {
                    ObjectID on;
                    ObjectID off;
                    ObjectID xon;
                    ObjectID spotlight;
                    float spotlight_energy = 0.0;           // undimmed, as _configure_spotlight() set it
                    MaszynaE3DSubModel *submodel = nullptr; // first matched on/off submodel, configures the spotlight
            };

            Ref<MaszynaE3DModel> model; // keeps submodels and meshes alive
            /// The model's lights, found by MaszynaE3DLightFactory before the backend builds
            MaszynaE3DModelLights model_lights;
            int instancer = 0;
            bool built = false;
            RID stream_rid; // valid when registered with SceneryStreamingServer
            /// The SignallingServer signal head whose lights this instance draws
            /// (instance_attach_signal_head()), freed with it
            RID signal_head;
            String model_filename; // set by instance_register(), loaded when it comes in range

            String data_path;
            PackedStringArray skins;
            Array exclude_node_names;
            bool force_alpha = false;
            TypedArray<NodePath> force_alpha_submodel_paths;
            int max_texture_size = 0; // 0 - the project's DDS size limit, see MaszynaMaterialManager
            /// A vehicle's low-poly interior: its materials are drawn behind the body where they meet
            /// (MaszynaMaterialManager.MaterialOptions.low_poly_interior)
            bool low_poly_interior = false;
            ObjectID node_id;
            /// Where the model sits in the attached node, for the node tree built under it
            /// (instance_set_node_transform()); `transform` is the model's own, in the world
            Transform3D node_transform;
            RID scenario;
            Transform3D transform;
            bool visible = true;
            /// The layers the instance is drawn on; a model that owns a light is put on its own layer
            /// unless its owner set others (layer_mask_set)
            uint32_t layer_mask = DEFAULT_LAYER_MASK;
            /// Whether the owner of the instance set layers other than the default
            /// (instance_set_layer_mask()): they are the owner's say, so the light owner's layer never
            /// replaces them
            bool layer_mask_set = false;
            float visibility_range_begin = 0.0;
            float visibility_range_end = 0.0;
            /// Light name -> enabled, resolved by MaszynaE3DRenderingServer out of light_declarations,
            /// lights_override and the time of day; this is what the backends read
            Dictionary lights_state;
            /// What the scenery node declared, kept across a stream clear/build cycle
            HashMap<String, LightDeclaration> light_declarations;
            /// Set through instance_set_lights_state(); wins over the declared mode
            Dictionary lights_override;
            /// Light name -> dimmed (instance_set_lights_dimmed()): its "_xon" submodel is shown instead
            /// of "_on" if it has one, and its real light shines at lights_dimmed_multiplier
            Dictionary lights_dimmed;
            float lights_dimmed_multiplier = 1.0;
            /// Real lights owned by this instance (MaszynaE3DRenderingServer light RIDs)
            Vector<RID> light_objects;
            /// By lower-case submodel name, kept across a stream clear/build cycle
            HashMap<String, SubmodelAnimation> submodel_animations;
            /// The ScenarioEventServer event a submodel's finished animation queues - the scenery's
            /// `<model>.<submodel>:done`, by the submodel's name in lower case
            HashMap<String, RID> submodel_done_events;
            /// The pass of MaszynaE3DRenderingServer::_process_animations() and the simulated time its
            /// animations were last advanced at. One advanced in the previous pass is advanced by
            /// the slice, exactly; one the budget left out catches up by the time it waited.
            uint64_t animation_pass = 0;
            double animation_time = 0.0;
            /// By lower-case submodel name, kept across a rebuild (instance_set_submodel_*())
            HashMap<String, SubmodelSettings> submodel_settings;
            /// The submodels of the built model the time turns, found once per build
            LocalVector<ClockSubmodel> clock_submodels;
            /// What the animations and the client's poses make of their submodels, on top of the
            /// submodel's own transform; what the backends read
            HashMap<MaszynaE3DSubModel *, Transform3D> submodel_poses;
            /// The submodels a client explicitly showed or hid, and those it gave a material of its
            /// own, resolved out of submodel_settings; what the backends read
            HashSet<const MaszynaE3DSubModel *> shown_submodels;
            HashSet<const MaszynaE3DSubModel *> hidden_submodels;
            HashMap<MaszynaE3DSubModel *, Ref<Material>> submodel_materials;
            /// The self-illumination energy a client set on a submodel, given to it and to every
            /// submodel under it, resolved out of submodel_settings; what the backends read
            HashMap<const MaszynaE3DSubModel *, float> submodel_emission_energies;
            HashMap<const MaszynaE3DSubModel *, float> submodel_light_thresholds;
            /// instance_set_emission_energy(): the self-illumination energy of every emissive
            /// material of the instance, or below 0 to leave the materials' own
            float emission_energy = -1.0;
            /// instance_set_part_emission_energy() was called: the instance drives the
            /// self-illumination of its submodels, so it draws with its own emissive materials
            bool submodel_emission = false;
            /// Particle emitters owned by this instance (SmokeServer RIDs), each where its
            /// submodel is relative to the model root
            struct SmokeEmitter {
                    RID rid;
                    Vector3 offset;
            };
            Vector<SmokeEmitter> smoke_emitters;
            /// Spawn rate multiplier of those emitters (instance_set_smoke_intensity()), kept here so
            /// a rebuild gives the new emitters the rate the client last set
            float smoke_intensity = 1.0;
            /// Drawn over every submodel (instance_set_material_overlay()), kept across a stream
            /// clear/build cycle
            Ref<Material> material_overlay;
            /// Per-instance uniforms of its shaders (instance_set_shader_parameter()), kept across a
            /// stream clear/build cycle
            Dictionary shader_parameters;
            /// ModelRenderingServer::InstanceKind - scenery unless the client says otherwise,
            /// which is what a placement registered for streaming always is
            int instance_kind = 0;

            // OPTIMIZED backend
            HashMap<String, LightSubmodels> light_submodels;
            Vector<RID> rids;
            Vector<Transform3D> local_transforms;
            Vector<Vector<MaszynaE3DSubModel *>> chains; // submodel with all its ancestors
            /// What each RID was last shown as: a light switching sets only the ones that change
            Vector<bool> rid_visible;
            Vector<Ref<Material>> materials;

            /// An emissive material the instance drew its submodel with, a copy of its own
            struct EmissiveMaterial {
                    Ref<ShaderMaterial> material;
                    const MaszynaE3DSubModel *submodel = nullptr;
                    /// Its own self-illumination threshold, given back once none is set on it
                    float own_threshold = 0.0;
            };
            /// The instance's own copies of its emissive materials, while it drives their energy
            /// (emission_energy or submodel_emission) - both backends draw with them
            Vector<EmissiveMaterial> emissive_materials;
            /// A submodel drawn in a replaceable skin, as built: what draws it - a RenderingServer
            /// instance or a node - and its translucency, for the skins swapped in place
            /// (MaszynaE3DInstanceBackend::skins_apply())
            struct SkinPart {
                    RID rid;
                    ObjectID node;
                    MaszynaE3DSubModel *submodel = nullptr;
                    int translucency = 0;
            };
            Vector<SkinPart> skin_parts;
            // NODES backend
            Vector<ObjectID> root_nodes;
            HashMap<String, LightNodes> light_nodes;
            HashMap<MaszynaE3DSubModel *, ObjectID> submodel_nodes;
    };

    class MaszynaE3DSubModelMesh;

    /// Builds and updates the content of MaszynaE3DRenderingServer instances.
    class MaszynaE3DInstanceBackend {
            // centres its box again as _visibility_aabb() does, when a cab's control turns it
            friend class MaszynaE3DSubModelMesh;

        public:
            /// What a light shows: its "_on", its "_xon" while dimmed (the "_on" when it has none -
            /// TButton::TurnxOnWithOnAsFallback(), DynObj.cpp:1218), its "_off" while out
            enum LightPart { LIGHT_PART_ON, LIGHT_PART_OFF, LIGHT_PART_XON };

            MaszynaE3DInstanceBackend();
            virtual ~MaszynaE3DInstanceBackend() = default;

            virtual void build(MaszynaE3DInstanceData &p_instance, MaszynaE3DMaterialResolver &p_material_resolver) = 0;
            virtual void clear(MaszynaE3DInstanceData &p_instance) = 0;
            /// Applies transform, visibility, layers and lights state
            virtual void update(MaszynaE3DInstanceData &p_instance) = 0;
            /// The parts drawn in a replaceable skin take the instance's skins as they are now: each
            /// one's material resolved again and drawn by what draws it, nothing built again; a part
            /// drawn with a material of its own (instance_set_part_material_override()) keeps it
            void skins_apply(MaszynaE3DInstanceData &p_instance, MaszynaE3DMaterialResolver &p_material_resolver);
            /// Applies what is shown, after the lights state, a submodel's or the instance's own
            /// visibility changed - a blinking lamp touches nothing else
            virtual void update_visibility(MaszynaE3DInstanceData &p_instance) {
                update(p_instance);
            }
            /* Moves what was built, and nothing else. A moving instance is the per-frame path, so
             * it must not re-apply the lights state: the submodels a light switches are shown and
             * hidden by whoever owns that light, and re-applying them on every move overwrites
             * that owner once per frame (see `FINDINGS.md`, 2026-09-23). */
            virtual void apply_transform(const MaszynaE3DInstanceData &p_instance) = 0;
            /// Places the submodels as submodel_poses says; called when an animation moved them
            virtual void apply_poses(MaszynaE3DInstanceData &p_instance) = 0;
            /// The nearest hit of the segment (world space) on the built meshes nearer than
            /// `r_distance`: updates `r_distance` and `r_point` and returns true
            virtual bool intersect_segment(
                    const MaszynaE3DInstanceData &p_instance, const Vector3 &p_from, const Vector3 &p_to,
                    double &p_r_distance, Vector3 &p_r_point) const = 0;

        protected:
            /// intersect_segment() of one mesh placed by `p_transform`
            static bool _intersect_mesh(
                    const Ref<Mesh> &p_mesh, const Transform3D &p_transform, const Vector3 &p_from, const Vector3 &p_to,
                    double &p_r_distance, Vector3 &p_r_point);
            /// Whether a light's part is shown under its state and dimming
            static bool _light_part_visible(
                    const MaszynaE3DInstanceData &p_instance, const String &p_light_name, LightPart p_part,
                    bool p_has_xon);
            /// The unit quad a free spotlight's point and glare are drawn with - the material's shaders
            /// place it on the screen (types/free_spotlight.gdshader)
            Ref<ArrayMesh> point_mesh;

            /// The instance shader parameters of a free spotlight's point, by name
            static Dictionary _free_spotlight_parameters(
                    const MaszynaE3DInstanceData &p_instance, const MaszynaE3DSubModel *p_submodel,
                    const String &p_light_name);
            static bool _is_submodel_valid(const MaszynaE3DSubModel *p_submodel, const Array &p_exclude_node_names);
            /// The submodel's own visibility in this instance: a "_on" control is hidden by default
            /// only in a dynamic (vehicle) model (Model3d.cpp:275, 2221)
            static bool
            _is_submodel_shown(const MaszynaE3DInstanceData &p_instance, const MaszynaE3DSubModel *p_submodel);
            static Vector<MaszynaE3DSubModel *> _get_force_alpha_submodels(const MaszynaE3DInstanceData &p_instance);
            /* How the submodel is drawn (MaszynaE3DInstanceTypes::Translucency): p_forced for a forced
             * one - its parent is, it is one of p_force_alpha_submodels, or the instance forces
             * its translucent submodels (flag 0x20, or a translucent replaceable skin) - else
             * the cutout */
            static int _submodel_translucency(
                    const MaszynaE3DInstanceData &p_instance, MaszynaE3DSubModel *p_submodel,
                    const Vector<MaszynaE3DSubModel *> &p_force_alpha_submodels, int p_parent_translucency,
                    int p_forced);
            static bool _requires_alpha_depth_prepass_sorting(const Ref<Material> &p_material);
            /* The material the submodel is drawn with: while the instance drives its
             * self-illumination (instance_set_emission_energy(), instance_set_part_emission_energy(),
             * MaszynaE3DRenderingServer::instance_set_part_lights_on_threshold()) a copy of its own
             * of an emissive one, rather than the one every instance shares */
            static Ref<Material> _own_emissive_material(
                    MaszynaE3DInstanceData &p_instance, const MaszynaE3DSubModel *p_submodel,
                    const Ref<Material> &p_material);
            /* What the instance sets on its self-illumination onto its own emissive materials */
            static void _apply_emission(const MaszynaE3DInstanceData &p_instance);
            /* The box a submodel is drawn with, in its own space: the mesh's, widened to be centred
             * on the model's origin. Godot measures a visibility range to the centre of the box
             * (renderer_scene_cull.cpp:1471), the original from the model's origin, one distance
             * for every submodel (opengl33renderer.cpp:3388, 3654) - with the mesh's own centre
             * two LODs of one part leave a gap, or overlap, around their common bound.
             * p_model_transform: the submodel in the model, as built (an animation moves it on) */
            static AABB _visibility_aabb(const AABB &p_mesh_aabb, const Transform3D &p_model_transform);
    };
} // namespace godot
