#pragma once
#include "PhysXDynamicBody.h"
#include "PhysXCollider.h"


namespace Jimara {
	namespace Physics {
		namespace PhysX {
#pragma warning(disable: 4250)
			class PhysXWheelCollider : public virtual PhysicsWheelCollider, SingleMaterialPhysXCollider {
			public:
				static Reference<PhysXWheelCollider> Create(
					PhysXDynamicBody* body,
					const WheelSettings& settings, PhysicsMaterial* material,
					PhysicsCollider::EventListener* listener, bool enabled);

				virtual ~PhysXWheelCollider();

				virtual WheelSettings Settings()const override;

				virtual void Configure(const WheelSettings& settings) override;

				/// <summary> Current suspended wheel-disk pose, in wheel-space (relative to pose) </summary>
				virtual Matrix4 DiskPose()const override;

				/// <summary>
				/// Enables or disables the collider
				/// </summary>
				/// <param name="active"> If true, the collider will get enabled </param>
				virtual void SetActive(bool active) override;

				/// <summary> Local pose of the collider within the body </summary
				virtual Matrix4 GetLocalPose()const override;

				/// <summary>
				/// Sets local pose of the collider within the body
				/// </summary>
				/// <param name="transform"> Pose matrix (only rotation and translation are allowed; scale is not supported and will result in failures) </param>
				virtual void SetLocalPose(const Matrix4& transform) override;


			private:
				PhysXWheelCollider(
					EventListener* listener, 
					Object* car, Object* data, 
					PhysXMaterial* material,
					bool active);

				struct Helpers;
				const Reference<Object> m_car;
				const Reference<Object> m_data;
			};
#pragma warning(default: 4250)
		}
	}
}
