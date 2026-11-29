#pragma once
#include "PhysXDynamicBody.h"


namespace Jimara {
	namespace Physics {
		namespace PhysX {
			class PhysXWheelCollider : public virtual PhysicsWheelCollider {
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

				/// <summary> True, if the collider is trigger </summary>
				virtual bool IsTrigger()const override;

				/// <summary>
				/// Sets trigger flag
				/// </summary>
				/// <param name="trigger"> If true, the collider will be made a trigger </param>
				virtual void SetTrigger(bool trigger) override;

				/// <summary> Layer for contact filtering </summary>
				virtual Layer GetLayer()const override;

				/// <summary>
				/// Sets layer for contact filtering
				/// </summary>
				/// <param name="layer"> Layer to set </param>
				virtual void SetLayer(Layer layer) override;

				/// <summary>
				/// Currently set material
				/// (nullptr is never returned; if material, set bu the user is nullptr, the system should pick the globally available default material)
				/// </summary>
				virtual PhysicsMaterial* Material()const override;

				/// <summary>
				/// Sets material
				/// </summary>
				/// <param name="material"> Material to set (nullptr means default material) </param>
				virtual void SetMaterial(PhysicsMaterial* material) override;


			private:
				PhysXWheelCollider(EventListener* listener, Object* car, Object* data);

				struct Helpers;
				const Reference<Object> m_car;
				const Reference<Object> m_data;
			};
		}
	}
}
