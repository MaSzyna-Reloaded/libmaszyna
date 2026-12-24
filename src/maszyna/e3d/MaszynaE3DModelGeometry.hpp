#pragma once
#include "macros.hpp"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {
    /* The geometry of a model file (.e3d or .t3d) - what of it goes to the GPU - apart from its
     * description (MaszynaE3DModel): the arrays of every submodel of triangles, by its
     * MaszynaE3DSubModel::geometry_index. It is data only, in memory while a model is read and its
     * cache written or read (MaszynaE3DModelManager), and let go once the model's meshes are made of
     * it (MaszynaE3DModel::apply_geometry()): an ArrayMesh keeps nothing of it but in the GPU. Written
     * from the parse's arrays, so writing it reads nothing back from the GPU.
     *
     * Floats, not vectors: the project is built in double precision, which would double every vertex. */
    class MaszynaE3DModelGeometry : public Resource {
            GDCLASS(MaszynaE3DModelGeometry, Resource)

        public:
            /* Must be raised when what the parsers put into the geometry changes: it invalidates the cache */
            static constexpr int FORMAT_VERSION = 20261224;
            /* Keys of a surface Dictionary */
            static constexpr const char *SURFACE_VERTICES = "vertices";
            static constexpr const char *SURFACE_NORMALS = "normals";
            static constexpr const char *SURFACE_TANGENTS = "tangents";
            static constexpr const char *SURFACE_UVS = "uvs";
            static constexpr const char *SURFACE_INDICES = "indices";
            /* Godot's levels of detail of the surface: the index array of each, by the size of its
             * error (ArrayMesh.add_surface_from_arrays()'s lods) - none for a surface too small */
            static constexpr const char *SURFACE_LODS = "lods";
            /* A surface of fewer triangles than this is drawn as it is at every distance */
            static constexpr int LOD_MIN_TRIANGLES = 100;
            /* The angle [degrees] within which the simplification merges the vertices' normals - the
             * importer's default (ImporterMesh.generate_lods()) */
            static constexpr double LOD_NORMAL_MERGE_ANGLE = 60.0;
            /* Floats per vertex in vertices and normals, and in uvs */
            static constexpr int VECTOR3_FLOATS = 3;
            static constexpr int VECTOR2_FLOATS = 2;

        protected:
            static void _bind_methods();

        private:
            /* One surface a submodel, by its geometry index; empty for one without triangles. Keys:
             * vertices, normals, tangents (optional), uvs (PackedFloat32Array), indices
             * (PackedInt32Array, the triangles clockwise), lods (optional, Dictionary) */
            TypedArray<Dictionary> surfaces;

        public:
            MAKE_GS_NR(TypedArray<Dictionary>, surfaces);
            /* The surface's levels of detail made (SURFACE_LODS) where it has enough triangles, by
             * Godot's simplification (ImporterMesh.generate_lods()), its arrays taken back as the
             * simplification left them - while the geometry is built, on the thread that reads the
             * model, so that a mesh made of it on the main thread only hands them over */
            static void make_lods(Dictionary &p_r_surface);

            /* The mesh of the surface p_index, made in the RenderingServer - the GPU; null for none */
            Ref<ArrayMesh> mesh_create(int p_index) const;
    };
} // namespace godot
