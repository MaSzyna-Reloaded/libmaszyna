#pragma once
#include "MaszynaE3DModelGeometry.hpp"
#include "MaszynaE3DModelLightDefinition.hpp"
#include "MaszynaE3DModelSmokeSourceDefinition.hpp"
#include "MaszynaE3DSubModel.hpp"
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/classes/semaphore.hpp>
#include <godot_cpp/templates/mutex.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/typed_dictionary.hpp>

namespace godot {
    class MaszynaE3DModel : public Resource {
            GDCLASS(MaszynaE3DModel, Resource)
        private:
            TypedDictionary<String, MaszynaE3DModelLightDefinition> lights;
            /// An array, not a dictionary: a model may carry several emitters of one template
            TypedArray<MaszynaE3DModelSmokeSourceDefinition> smoke_sources;
            TypedArray<MaszynaE3DSubModel> submodels;
            /* The meshes are made of the geometry once (apply_geometry()); a model is shared by
             * everyone who loads its file, on any thread */
            mutable Mutex geometry_mutex;
            bool geometry_applied = false;

        public:
            static constexpr int FORMAT_VERSION = 20261115; // must be incremented when public API of MaszynaE3DModel or
                                                            // MaszynaE3DSubModel is changing

            TypedDictionary<String, MaszynaE3DModelLightDefinition> get_lights() const;
            void set_lights(const TypedDictionary<String, MaszynaE3DModelLightDefinition> &p_lights);

            TypedArray<MaszynaE3DModelSmokeSourceDefinition> get_smoke_sources() const;
            void set_smoke_sources(const TypedArray<MaszynaE3DModelSmokeSourceDefinition> &p_smoke_sources);

            TypedArray<MaszynaE3DSubModel> get_submodels() const;
            void set_submodels(const TypedArray<MaszynaE3DSubModel> &p_submodels);

            void add_child(const Ref<MaszynaE3DSubModel> &p_sub_model);
            void register_light(const String &p_name, const Ref<MaszynaE3DModelLightDefinition> &p_entry);
            void register_smoke_source(const Ref<MaszynaE3DModelSmokeSourceDefinition> &p_entry);
            Ref<MaszynaE3DSubModel> get_node(const NodePath &p_path) const;
            Ref<MaszynaE3DSubModel> get_node_or_null(const NodePath &p_path) const;
            /* The model's description becomes a model to draw: every submodel of triangles gets its
             * mesh, made of p_geometry in the GPU, once; the geometry is not kept */
            void apply_geometry(const Ref<MaszynaE3DModelGeometry> &p_geometry);
            /* Whether its meshes were made (apply_geometry()) - a description alone has none */
            bool has_geometry() const;
            /// The first submodel of the name, in any case, anywhere in the model
            /// (TModel3d::GetFromName()); null for none
            Ref<MaszynaE3DSubModel> find_submodel(const String &p_name) const;

        protected:
            static void _bind_methods();

        private:
            /* The submodel at p_segments from p_segment_index on, under the submodels of p_level */
            static Ref<MaszynaE3DSubModel> _get_node_or_null(
                    const TypedArray<MaszynaE3DSubModel> &p_level, const PackedStringArray &p_segments,
                    int p_segment_index);
            static void _apply_geometry(
                    const TypedArray<MaszynaE3DSubModel> &p_submodels, const Ref<MaszynaE3DModelGeometry> &p_geometry);
            /* The RenderingServer call off apply_geometry()'s worker thread, run on the main thread
             * by call_deferred() - apply_geometry() blocks on p_done until it has run */
            void _apply_geometry_on_main_thread(
                    const Ref<MaszynaE3DModelGeometry> &p_geometry, const Ref<Semaphore> &p_done);
            PackedStringArray _split_path(const NodePath &p_path) const;
    };
} // namespace godot
