#pragma once
#include "PhysicsCollider.h"


namespace Jimara {
	namespace Physics {
		struct JIMARA_API WheelSettings {
			/// <summary> Wheel radius </summary>
			float radius = 0.25f;

			/// <summary> Wheel width </summary>
			float width = 0.25f;

			/// <summary> Wheel mass </summary>
			float mass = 1.0f;

			/// <summary> Direction, multiplied by distance (in wheel-space) </summary>
			Vector3 suspensionDelta = Math::Down() * 0.5f;

			/// <summary> Spring strength (in newton/meters) </summary>
			float suspensionStrength = 1.0f;

			/// <summary> Maximal droop percentile for the suspension (ei max offset will be (1 + droop) * suspensionDelta) </summary>
			float maxSuspensionDroop = 0.1f;

			/// <summary> Damping rate, applied to the wheel </summary>
			float dampingRate = 0.25f;

			/// <summary> Scales up contact material's friction by this amount </summary>
			float frictionMultiplier = 1.0f;

			/// <summary> 
			/// Normalized lateral stiffness of the tire 
			/// <para/> Controls side grip. Interpretation is allowed to differ per Physics backend.
			/// </summary>
			float lateralStiffness = 1.0f;

			/// <summary>
			/// Lateral stiffness will build-up, as the load on tire increases.
			/// This value represents proportion of load/resLoad, when the stiffness reaches it's maximum (2 being default).
			/// </summary>
			float lateralStiffnessSaturationLoad = 2.0f;

			/// <summary> 
			/// Normalized longitudinal stiffness of the tire 
			/// <para/> Controls grip in front direction. Interpretation is allowed to differ per Physics backend.
			/// </summary>
			float longitudinalStiffness = 1.0f;

			/// <summary>
			/// Compares wheel properties
			/// </summary>
			/// <param name="other"> Other configuration </param>
			/// <returns> True, if the configurations are the same </returns>
			inline bool operator==(const WheelSettings& other)const;

			/// <summary>
			/// Compares wheel properties
			/// </summary>
			/// <param name="other"> Other configuration </param>
			/// <returns> True, if the configurations are not the same </returns>
			inline bool operator!=(const WheelSettings& other)const { return !((*this) == other); }
		};


		/// <summary>
		/// A collider, representing a driveable wheel with suspension
		/// </summary>
		class JIMARA_API PhysicsWheelCollider : public virtual SingleMaterialCollider {
		public:
			/// <summary> Settings, applied to the wheel </summary>
			virtual WheelSettings Settings()const = 0;

			/// <summary>
			/// Sets wheel settings 
			/// </summary>
			/// <param name="shape"> WheelSettings </param>
			virtual void Configure(const WheelSettings& shape) = 0;

			/// <summary> Brake torque, applied to the wheel </summary>
			virtual float BrakeTorque()const = 0;

			/// <summary>
			/// Sets brake torque
			/// </summary>
			/// <param name="torque"> Brake torque, applied to the wheel </param>
			virtual void SetBrakeTorque(float torque) = 0;

			/// <summary> Drive torque, applied to the wheel (negative values attempt to move the wheel backwards) </summary>
			virtual float DriveTorque()const = 0;

			/// <summary>
			/// Sets drive torque
			/// </summary>
			/// <param name="torque"> Drive torque, applied to the wheel (negative values attempt to move the wheel backwards) </param>
			virtual void SetDriveTorque(float torque) = 0;

			/// <summary> Steering angle of the wheel </summary>
			virtual float SteeringAngle()const = 0;

			/// <summary>
			/// Sets wheel steering angle
			/// </summary>
			/// <param name="angle"> Steering angle of the wheel </param>
			virtual void SetSteeringAngle(float angle) = 0;

			/// <summary> Current suspended wheel-disk pose, in wheel-space (relative to pose) </summary>
			virtual Matrix4 DiskPose()const = 0;
		};


		/// <summary>
		/// Compares wheel properties
		/// </summary>
		/// <param name="other"> Other configuration </param>
		/// <returns> True, if the configurations are the same </returns>
		inline bool WheelSettings::operator==(const WheelSettings& other)const {
			return
				radius == other.radius &&
				width == other.width &&
				mass == other.mass &&
				suspensionDelta == other.suspensionDelta &&
				suspensionStrength == other.suspensionStrength &&
				maxSuspensionDroop == other.maxSuspensionDroop &&
				dampingRate == other.dampingRate &&
				frictionMultiplier == other.frictionMultiplier &&
				lateralStiffness == other.lateralStiffness &&
				lateralStiffnessSaturationLoad == other.lateralStiffnessSaturationLoad &&
				longitudinalStiffness == other.longitudinalStiffness;
		}
	}
}
