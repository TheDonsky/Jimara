#include "WheelColliderGizmo.h"
#include <Jimara/Components/Physics/WheelCollider.h>
#include <Jimara/Data/Geometry/MeshConstants.h>
#include <Jimara/Data/Geometry/MeshFromSpline.h>
#include <Jimara/Data/Materials/SampleDiffuse/SampleDiffuseShader.h>


namespace Jimara {
	namespace Editor {
		struct WheelColliderGizmo::Helpers {
			static TriMesh* WheelShape() {
				static const constexpr uint32_t circleSegments = 32u;
				static const Reference<TriMesh> shape = MeshFromSpline::Tri(
					MeshFromSpline::SplineCurve([](uint32_t segment) {
						MeshFromSpline::SplineVertex vert = {};
						const float angleRad = Math::Radians((static_cast<float>(segment) / static_cast<float>(circleSegments)) * 360.0f);
						vert.position = Vector3(0.0f, std::sin(angleRad), std::cos(angleRad));
						vert.right = Vector3(1.0f, 0.0f, 0.0f);
						vert.up = vert.position;
						return vert;
						}),
					circleSegments,
					MeshFromSpline::RingCurve([](uint32_t i) {
						return
							(i == 0u) ? Vector2(-0.5f, -0.25f) :
							(i == 1u) ? Vector2(-0.5f, 0.0f) :
							(i == 2u) ? Vector2(0.5f, 0.0f) :
							(i == 3u) ? Vector2(0.5f, -0.25f) :
							Vector2();
						}),
					4u,
					MeshFromSpline::Flags::CLOSE_SPLINE, "Wheel");
				return shape;
			}
		};

		WheelColliderGizmo::WheelColliderGizmo(Scene::LogicContext* context)
			: Component(context, "WheelColliderGizmo")
			, m_wheelCircleRenderer(Object::Instantiate<MeshRenderer>(
				Object::Instantiate<Transform>(this, "WheelColliderGizmo_WheelPose"), "WheelColliderGizmo_WheelShapeRenderer"))
			, m_wheelSuspensionLineRenderer(Object::Instantiate<MeshRenderer>(
				Object::Instantiate<Transform>(this, "WheelColliderGizmo_WheelSuspensionLine"), "WheelColliderGizmo_WheelSuspensionLineRenderer")) {
			const Reference<const Material::Instance> material = SampleDiffuseShader::MaterialInstance(Context(), Vector3(0.0f, 1.0f, 0.0f));
			
			m_wheelCircleRenderer->SetMaterialInstance(material);
			m_wheelCircleRenderer->SetMesh(Helpers::WheelShape());
			m_wheelCircleRenderer->SetLayer(static_cast<Layer>(GizmoLayers::WORLD_SPACE));
			m_wheelCircleRenderer->SetGeometryType(Graphics::GraphicsPipeline::IndexType::EDGE);
			
			m_wheelSuspensionLineRenderer->SetMaterialInstance(material);
			m_wheelSuspensionLineRenderer->SetMesh(MeshConstants::Tri::WireCube());
			m_wheelSuspensionLineRenderer->SetLayer(static_cast<Layer>(GizmoLayers::WORLD_SPACE));
			m_wheelSuspensionLineRenderer->SetGeometryType(Graphics::GraphicsPipeline::IndexType::EDGE);
		}

		WheelColliderGizmo::~WheelColliderGizmo() {}

		void WheelColliderGizmo::Update() {
			Reference<WheelCollider> collider = Target<WheelCollider>();
			Reference<Transform> colliderTransform = (collider == nullptr ? nullptr : collider->GetTransform());
			if (colliderTransform == nullptr || (!collider->ActiveInHierarchy())) {
				m_wheelCircleRenderer->SetEnabled(false);
				m_wheelSuspensionLineRenderer->SetEnabled(false);
			}
			else {
				// Properties and directions:
				const Matrix4 worldMatrix = colliderTransform->FrameCachedWorldMatrix();
				const Vector3 worldPosition = worldMatrix[3u];
				const Matrix4 worldRotationMatrix = colliderTransform->WorldRotationMatrix();
				const Vector3 scale = Math::LossyScale(worldMatrix, worldRotationMatrix);
				
				const float radius = collider->Radius() * Math::Max(scale.y, scale.z);
				const float width = collider->Width() * scale.x;

				const Vector3 suspensionDelta = worldMatrix * Vector4(collider->SuspensionDelta(), 0.0f);
				const float suspensionSize = Math::Magnitude(suspensionDelta);
				const Vector3 suspensionDirection = (suspensionSize < std::numeric_limits<float>::epsilon())
					? Vector3(0.0f) : (suspensionDelta / suspensionSize);

				// Wheel circle:
				{
					m_wheelCircleRenderer->SetEnabled(true);
					Transform* poseTransform = m_wheelCircleRenderer->GetTransform();
					const Matrix4 diskPose = collider->DiskPose();
					poseTransform->SetWorldPosition((worldMatrix * diskPose)[3u]);
					poseTransform->SetWorldEulerAngles(Math::EulerAnglesFromMatrix(worldRotationMatrix * diskPose));
					poseTransform->SetLocalScale(Vector3(radius, width, radius));
				}

				// Suspension display:
				if (suspensionSize < std::numeric_limits<float>::epsilon())
					m_wheelSuspensionLineRenderer->SetEnabled(false);
				else {
					// 'Up' is suspension direction.
					Vector3 right = worldMatrix[0u];
					Vector3 forward = Math::Normalize(Math::Cross(right, suspensionDirection));
					if (Math::Magnitude(forward) < 0.5f) {
						// World-right is aligned with suspension..
						right = worldMatrix[2u]; // Pick Z.
						forward = Math::Normalize(Math::Cross(right, suspensionDirection));
					}
					right = Math::Normalize(Math::Cross(suspensionDirection, forward));
					const bool axisWellFormed = (Math::Magnitude(right) * Math::Magnitude(forward)) > 0.5f;

					m_wheelSuspensionLineRenderer->SetEnabled(axisWellFormed);

					Transform* poseTransform = m_wheelSuspensionLineRenderer->GetTransform();
					poseTransform->SetWorldPosition(worldPosition + suspensionDelta * 0.5f);

					const Vector3 euler = axisWellFormed
						? Math::EulerAnglesFromMatrix(Matrix4(
							Vector4(right, 0.0f),
							Vector4(suspensionDirection, 0.0f),
							Vector4(forward, 0.0f),
							Vector4(0.0f, 0.0f, 0.0f, 1.0f)))
						: Vector3(0.0f);
					poseTransform->SetWorldEulerAngles(euler);

					const float thickness = Math::Min(width, radius) * 0.25f;
					poseTransform->SetLocalScale(Vector3(thickness, suspensionSize, thickness));
				}
			}
		}
	}


	template<> void TypeIdDetails::GetTypeAttributesOf<Editor::WheelColliderGizmo>(const Callback<const Object*>& report) {
		static const Reference<const Editor::Gizmo::ComponentConnection> connection =
			Editor::Gizmo::ComponentConnection::Make<Editor::WheelColliderGizmo, WheelCollider>();
		report(connection);
	}
}
