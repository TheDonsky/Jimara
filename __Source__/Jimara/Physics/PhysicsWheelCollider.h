#pragma once
#include "PhysicsCollider.h"


namespace Jimara {
	namespace Physics {
		struct JIMARA_API WheelShape {
			float radius = 0.0f;
			float width = 0.0f;
		};

		struct JIMARA_API WheelSuspension {
			/// <summary> Direction, multiplied by distance </summary>
			Vector3 delta = {};

			/// <summary> Spring strength </summary>
			float strength = 1.0f;
		};

		struct JIMARA_API WheelLimits {
			float maxTorque = 0.0f;
		};

		class JIMARA_API PhysicsWheelCollider : public virtual SingleMaterialCollider {
		public:
			virtual WheelShape Shape()const = 0;

			virtual void SetShape(const WheelShape& shape) = 0;

			virtual WheelSuspension Suspension()const = 0;

			virtual void SetSuspension(const WheelSuspension& suspension) = 0;

			virtual WheelLimits Limits()const = 0;

			virtual void SetLimits(const WheelLimits& limits) = 0;

			virtual float SuspensionDrop()const = 0;
		};
	}
}
