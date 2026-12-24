#include "MaszynaE3DModelGeometry.hpp"

#include <godot_cpp/classes/importer_mesh.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>

namespace godot {
    static PackedVector3Array to_vectors3(const PackedFloat32Array &p_floats) {
        PackedVector3Array vectors;
        vectors.resize(p_floats.size() / MaszynaE3DModelGeometry::VECTOR3_FLOATS);
        for (int64_t index = 0; index < vectors.size(); index++) {
            const int64_t first = index * MaszynaE3DModelGeometry::VECTOR3_FLOATS;
            vectors.set(index, Vector3(p_floats[first], p_floats[first + 1], p_floats[first + 2]));
        }
        return vectors;
    }

    static PackedVector2Array to_vectors2(const PackedFloat32Array &p_floats) {
        PackedVector2Array vectors;
        vectors.resize(p_floats.size() / MaszynaE3DModelGeometry::VECTOR2_FLOATS);
        for (int64_t index = 0; index < vectors.size(); index++) {
            const int64_t first = index * MaszynaE3DModelGeometry::VECTOR2_FLOATS;
            vectors.set(index, Vector2(p_floats[first], p_floats[first + 1]));
        }
        return vectors;
    }

    static PackedFloat32Array to_floats(const PackedVector3Array &p_vectors) {
        PackedFloat32Array floats;
        floats.resize(p_vectors.size() * MaszynaE3DModelGeometry::VECTOR3_FLOATS);
        for (int64_t index = 0; index < p_vectors.size(); index++) {
            const int64_t first = index * MaszynaE3DModelGeometry::VECTOR3_FLOATS;
            const Vector3 &vector = p_vectors[index];
            floats.set(first, static_cast<float>(vector.x));
            floats.set(first + 1, static_cast<float>(vector.y));
            floats.set(first + 2, static_cast<float>(vector.z));
        }
        return floats;
    }

    static PackedFloat32Array to_floats(const PackedVector2Array &p_vectors) {
        PackedFloat32Array floats;
        floats.resize(p_vectors.size() * MaszynaE3DModelGeometry::VECTOR2_FLOATS);
        for (int64_t index = 0; index < p_vectors.size(); index++) {
            const int64_t first = index * MaszynaE3DModelGeometry::VECTOR2_FLOATS;
            const Vector2 &vector = p_vectors[index];
            floats.set(first, static_cast<float>(vector.x));
            floats.set(first + 1, static_cast<float>(vector.y));
        }
        return floats;
    }

    /// The Mesh arrays of a surface Dictionary
    static Array surface_arrays(const Dictionary &p_surface) {
        Array arrays;
        arrays.resize(Mesh::ARRAY_MAX);
        arrays[Mesh::ARRAY_VERTEX] =
                to_vectors3(p_surface.get(MaszynaE3DModelGeometry::SURFACE_VERTICES, PackedFloat32Array()));
        if (const PackedFloat32Array normals =
                    p_surface.get(MaszynaE3DModelGeometry::SURFACE_NORMALS, PackedFloat32Array());
            !normals.is_empty()) {
            arrays[Mesh::ARRAY_NORMAL] = to_vectors3(normals);
        }
        if (const PackedFloat32Array tangents =
                    p_surface.get(MaszynaE3DModelGeometry::SURFACE_TANGENTS, PackedFloat32Array());
            !tangents.is_empty()) {
            arrays[Mesh::ARRAY_TANGENT] = tangents;
        }
        arrays[Mesh::ARRAY_TEX_UV] =
                to_vectors2(p_surface.get(MaszynaE3DModelGeometry::SURFACE_UVS, PackedFloat32Array()));
        if (const PackedInt32Array indices =
                    p_surface.get(MaszynaE3DModelGeometry::SURFACE_INDICES, PackedInt32Array());
            !indices.is_empty()) {
            arrays[Mesh::ARRAY_INDEX] = indices;
        }
        return arrays;
    }

    void MaszynaE3DModelGeometry::make_lods(Dictionary &p_r_surface) {
        const PackedInt32Array indices = p_r_surface.get(SURFACE_INDICES, PackedInt32Array());
        if (indices.size() < static_cast<int64_t>(LOD_MIN_TRIANGLES) * 3) {
            return;
        }
        Ref<ImporterMesh> importer;
        importer.instantiate();
        importer->add_surface(Mesh::PRIMITIVE_TRIANGLES, surface_arrays(p_r_surface));
        importer->generate_lods(LOD_NORMAL_MERGE_ANGLE, 0.0, Array());
        const int32_t lod_count = importer->get_surface_lod_count(0);
        if (lod_count == 0) {
            return;
        }
        // the simplification may weld or split vertices: the arrays its levels index are its own
        const Array arrays = importer->get_surface_arrays(0);
        p_r_surface[SURFACE_VERTICES] = to_floats(PackedVector3Array(arrays[Mesh::ARRAY_VERTEX]));
        if (arrays[Mesh::ARRAY_NORMAL].get_type() != Variant::NIL) {
            p_r_surface[SURFACE_NORMALS] = to_floats(PackedVector3Array(arrays[Mesh::ARRAY_NORMAL]));
        }
        if (arrays[Mesh::ARRAY_TANGENT].get_type() != Variant::NIL) {
            p_r_surface[SURFACE_TANGENTS] = PackedFloat32Array(arrays[Mesh::ARRAY_TANGENT]);
        }
        p_r_surface[SURFACE_UVS] = to_floats(PackedVector2Array(arrays[Mesh::ARRAY_TEX_UV]));
        p_r_surface[SURFACE_INDICES] = PackedInt32Array(arrays[Mesh::ARRAY_INDEX]);
        Dictionary lods;
        for (int32_t lod = 0; lod < lod_count; ++lod) {
            lods[importer->get_surface_lod_size(0, lod)] = importer->get_surface_lod_indices(0, lod);
        }
        p_r_surface[SURFACE_LODS] = lods;
    }

    void MaszynaE3DModelGeometry::_bind_methods() {
        BIND_PROPERTY_W_HINT(
                MaszynaE3DModelGeometry, Variant::ARRAY, surfaces, PROPERTY_HINT_ARRAY_TYPE,
                Variant::get_type_name(Variant::DICTIONARY));
        ClassDB::bind_method(D_METHOD("mesh_create", "index"), &MaszynaE3DModelGeometry::mesh_create);
        BIND_CONSTANT(FORMAT_VERSION);
    }

    Ref<ArrayMesh> MaszynaE3DModelGeometry::mesh_create(const int p_index) const {
        ERR_FAIL_INDEX_V(p_index, surfaces.size(), Ref<ArrayMesh>());
        const Dictionary surface = surfaces[p_index];
        if (PackedFloat32Array(surface.get(SURFACE_VERTICES, PackedFloat32Array())).is_empty()) {
            return {};
        }
        Ref<ArrayMesh> mesh;
        mesh.instantiate();
        mesh->add_surface_from_arrays(
                Mesh::PRIMITIVE_TRIANGLES, surface_arrays(surface), Array(), surface.get(SURFACE_LODS, Dictionary()));
        return mesh;
    }
} // namespace godot
