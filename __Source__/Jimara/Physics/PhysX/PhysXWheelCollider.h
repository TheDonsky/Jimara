#pragma once
#include "PhysXDynamicBody.h"
#include "PhysXCollider.h"


namespace Jimara {
	namespace Physics {
		namespace PhysX {
#pragma warning(disable: 4250)
			/// <summary>
			/// Wheel collider for PhysX backend.
			/// </summary>
			class PhysXWheelCollider : public virtual PhysicsWheelCollider, SingleMaterialPhysXCollider {
			public:
				/// <summary>
				/// Creates a new Wheel Collider.
				/// </summary>
				/// <param name="body"> Dynamic body, the collider will attach to </param>
				/// <param name="settings"> Wheel properties </param>
				/// <param name="material"> Physics material </param>
				/// <param name="listener"> Event listener </param>
				/// <param name="enabled"> True, if the collider has to start-off active </param>
				/// <returns> New instance of the wheel collider if successful, nullptr otherwise. </returns>
				static Reference<PhysXWheelCollider> Create(
					PhysXDynamicBody* body,
					const WheelSettings& settings, PhysicsMaterial* material,
					PhysicsCollider::EventListener* listener, bool enabled);

				/// <summary> Virtual destructor </summary>
				virtual ~PhysXWheelCollider();

				/// <summary> Settings, applied to the wheel </summary>
				virtual WheelSettings Settings()const override;

				/// <summary>
				/// Sets wheel settings 
				/// </summary>
				/// <param name="shape"> WheelSettings </param>
				virtual void Configure(const WheelSettings& settings) override;

				/// <summary> Brake torque, applied to the wheel </summary>
				virtual float BrakeTorque()const override;

				/// <summary>
				/// Sets brake torque
				/// </summary>
				/// <param name="torque"> Brake torque, applied to the wheel </param>
				virtual void SetBrakeTorque(float torque) override;

				/// <summary> Drive torque, applied to the wheel (negative values attempt to move the wheel backwards) </summary>
				virtual float DriveTorque()const override;

				/// <summary>
				/// Sets drive torque
				/// </summary>
				/// <param name="torque"> Drive torque, applied to the wheel (negative values attempt to move the wheel backwards) </param>
				virtual void SetDriveTorque(float torque) override;

				/// <summary> Steering angle of the wheel </summary>
				virtual float SteeringAngle()const override;

				/// <summary>
				/// Sets wheel steering angle
				/// </summary>
				/// <param name="angle"> Steering angle of the wheel </param>
				virtual void SetSteeringAngle(float angle) override;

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
