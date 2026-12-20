#include "MaszynaE3DInstanceBackend.hpp"
#include "MaszynaE3DSubModelMesh.hpp"
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/core/object.hpp>

namespace godot {
    void MaszynaE3DSubModelMesh::_bind_methods() {}

    void MaszynaE3DSubModelMesh::follow_model(const ObjectID &p_model_node, const Transform3D &p_node_transform) {
        model_node = p_model_node;
        model_from_node = p_node_transform.affine_inverse();
        set_notify_local_transform(true);
    }

    void MaszynaE3DSubModelMesh::_notification(const int p_what) {
        if (p_what != NOTIFICATION_LOCAL_TRANSFORM_CHANGED) {
            return;
        }
        const Node *root = Object::cast_to<Node>(ObjectDB::get_instance(model_node));
        Transform3D node_transform;
        for (const Node3D *ancestor = this; ancestor != nullptr && ancestor != root;
             ancestor = Object::cast_to<Node3D>(ancestor->get_parent())) {
            node_transform = ancestor->get_transform() * node_transform;
        }
        _center_boxes(this, model_from_node * node_transform);
    }

    void MaszynaE3DSubModelMesh::_center_boxes(Node3D *p_node, const Transform3D &p_model_transform) {
        if (auto *mesh = Object::cast_to<MaszynaE3DSubModelMesh>(p_node);
            mesh != nullptr && mesh->get_mesh().is_valid()) {
            const AABB box =
                    MaszynaE3DInstanceBackend::_visibility_aabb(mesh->get_mesh()->get_aabb(), p_model_transform);
            // a control sets its transform every frame, moved or not
            if (!box.is_equal_approx(mesh->get_custom_aabb())) {
                mesh->set_custom_aabb(box);
            }
        }
        for (int i = 0; i < p_node->get_child_count(true); i++) {
            if (auto *child = Object::cast_to<Node3D>(p_node->get_child(i, true)); child != nullptr) {
                _center_boxes(child, p_model_transform * child->get_transform());
            }
        }
    }
} // namespace godot
