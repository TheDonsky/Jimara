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

			float maxTorque = 0.0f;

			float dampingRate = 0.25f;

			float maxBreakForce = 0.0f;

			float maxSteeringAngle = 0.0f;

			inline bool operator==(const WheelSettings& other)const;
			inline bool operator!=(const WheelSettings& other)const { return !((*this) == other); }
		};


		class JIMARA_API PhysicsWheelCollider : public virtual SingleMaterialCollider {
		public:
			/// <summary> Settings, applied to the wheel </summary>
			virtual WheelSettings Settings()const = 0;

			virtual void Configure(const WheelSettings& shape) = 0;

			/// <summary> Current suspended wheel-disk pose, in wheel-space (relative to pose) </summary>
			virtual Matrix4 DiskPose()const = 0;
		};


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
