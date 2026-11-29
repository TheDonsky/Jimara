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
					const WheelShape& shape, PhysicsMaterial* material,
					const WheelSuspension& suspension, const WheelLimits& limits,
					PhysicsCollider::EventListener* listener, bool enabled);

				virtual ~PhysXWheelCollider();

				virtual WheelShape Shape()const override;

				virtual void SetShape(const WheelShape& shape) override;

				virtual WheelSuspension Suspension()const override;

				virtual void SetSuspension(const WheelSuspension& suspension) override;

				virtual WheelLimits Limits()const override;

				virtual void SetLimits(const WheelLimits& limits) override;

				/// <summary> If true, the collider is currently active and attached to the corresponding body </summary>
				virtual bool Active()const override;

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
					physx::PxShape* shape, PhysXMaterial* material,
					bool active);

				struct Helpers;
				const Reference<Object> m_car;
				const Reference<Object> m_data;
			};
#pragma warning(default: 4250)
		}
	}
}
