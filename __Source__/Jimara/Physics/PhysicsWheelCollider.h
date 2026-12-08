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

			/// <summary> Spring strength </summary>
			float suspensionStrength = 1.0f;

			/// <summary> Maximal droop percentile for the suspension (ei max offset will be (1 + droop) * suspensionDelta) </summary>
			float maxSuspensionDroop = 0.1f;

			/// <summary> Max wheel torque </summary>
			float maxTorque = 0.0f;

			/// <summary> Damping rate, applied to the wheel </summary>
			float dampingRate = 0.25f;

			/// <summary> Maximal breaking force that can be applied to the wheel </summary>
			float maxBreakForce = 0.0f;

			/// <summary> Upper limit on the steering angle </summary>
			float maxSteeringAngle = 0.0f;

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
				maxTorque == other.maxTorque &&
				dampingRate == other.dampingRate &&
				maxBreakForce == other.maxBreakForce &&
				maxSteeringAngle == other.maxSteeringAngle;
		}
	}
}
