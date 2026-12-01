#include "WheelColliderGizmo.h"
#include <Jimara/Components/Physics/WheelCollider.h>
#include <Jimara/Data/Geometry/MeshConstants.h>
#include <Jimara/Data/Materials/SampleDiffuse/SampleDiffuseShader.h>


namespace Jimara {
	namespace Editor {
		WheelColliderGizmo::WheelColliderGizmo(Scene::LogicContext* context)
			: Component(context, "WheelColliderGizmo")
			, m_renderer(Object::Instantiate<MeshRenderer>(
				Object::Instantiate<Transform>(this, "WheelColliderGizmo_Pose"), "WheelColliderGizmo_ShapeRenderer")) {
			const Reference<const Material::Instance> material = SampleDiffuseShader::MaterialInstance(Context(), Vector3(0.0f, 1.0f, 0.0f));
			m_renderer->SetMaterialInstance(material);
			m_renderer->SetMesh(MeshConstants::Tri::Cylinder());
			m_renderer->SetLayer(static_cast<Layer>(GizmoLayers::WORLD_SPACE));
			m_renderer->SetGeometryType(Graphics::GraphicsPipeline::IndexType::EDGE);
		}

		WheelColliderGizmo::~WheelColliderGizmo() {}

		void WheelColliderGizmo::Update() {
			Reference<WheelCollider> collider = Target<WheelCollider>();
			Reference<Transform> colliderTransform = (collider == nullptr ? nullptr : collider->GetTransform());
			if (colliderTransform == nullptr || (!collider->ActiveInHierarchy()))
				m_renderer->SetEnabled(false);
			else {
				m_renderer->SetEnabled(true);
				Transform* poseTransform = m_renderer->GetTransform();
				poseTransform->SetWorldPosition(colliderTransform->WorldPosition());
				static const Matrix4 flip = Math::MatrixFromEulerAngles(Vector3(0.0f, 0.0f, 90.0f));
				poseTransform->SetWorldEulerAngles(Math::EulerAnglesFromMatrix(colliderTransform->WorldRotationMatrix() * flip));
				const Vector3 scale = colliderTransform->LossyScale();
				const float radius = collider->Radius() * Math::Max(scale.y, scale.z);
				poseTransform->SetLocalScale(Vector3(radius, collider->Width() * scale.x, radius));
			}
		}
	}


	template<> void TypeIdDetails::GetTypeAttributesOf<Editor::WheelColliderGizmo>(const Callback<const Object*>& report) {
		static const Reference<const Editor::Gizmo::ComponentConnection> connection =
			Editor::Gizmo::ComponentConnection::Make<Editor::WheelColliderGizmo, WheelCollider>();
		report(connection);
	}
}
