#pragma once
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/core/object_id.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace godot {
    /* A mesh submodel of a model built as nodes (MaszynaE3DNodesBackend). Its box is centred on the
     * model's origin (MaszynaE3DInstanceBackend::_visibility_aabb()); a cab's control turns the node
     * itself (CabinGauge, CabinKnob, ...), which takes the box along - a turned needle was measured
     * and sorted metres away from its dial. Followed, it centres its box again, and those below it,
     * whenever its own transform changes. */
    class MaszynaE3DSubModelMesh : public MeshInstance3D {
            GDCLASS(MaszynaE3DSubModelMesh, MeshInstance3D)

        private:
            ObjectID model_node;         // the node the model is built under
            Transform3D model_from_node; // the model's space from that node's (the node transform inverted)

            static void _center_boxes(Node3D *p_node, const Transform3D &p_model_transform);

        protected:
            static void _bind_methods();
            // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): Godot's GDCLASS dispatches to this name
            void _notification(int p_what);

        public:
            /// Follows the submodel's moves from now on: p_model_node is the node the model is built
            /// under, p_node_transform where the model sits in it
            void follow_model(const ObjectID &p_model_node, const Transform3D &p_node_transform);
    };
} // namespace godot
