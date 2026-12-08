#pragma once
#include "Collider.h"
#include "../../Data/Geometry/MeshBoundingBox.h"


namespace Jimara {
	/// <summary> This will make sure, Component is registered with BuiltInTypeRegistrator </summary>
	JIMARA_REGISTER_TYPE(Jimara::WheelCollider);

	/// <summary>
	/// Wheel collider component
	/// </summary>
	class JIMARA_API WheelCollider : public SingleMaterialCollider, public virtual BoundedObject {
	public:
		/// <summary>
		/// Constructor
		/// </summary>
		/// <param name="parent"> Parent component </param>
		/// <param name="name"> Component name </param>
		/// <param name="material"> Physics material to use </param>
		WheelCollider(Component* parent, const std::string_view& name = "WheelCollider", Physics::PhysicsMaterial* material = nullptr);

		/// <summary> Wheel radius </summary>
		float Radius()const;

		/// <summary>
		/// Sets the wheel radius
		/// </summary>
		/// <param name="value"> Radius to use </param>
		void SetRadius(float value);

		/// <summary> Wheel width </summary>
		float Width()const;

		/// <summary>
		/// Sets wheel width
		/// </summary>
		/// <param name="value"> Width of the wheel </param>
		void SetWidth(float value);

		/// <summary> Wheel mass </summary>
		float Mass()const;

		/// <summary>
		/// Sets wheel mass
		/// </summary>
		/// <param name="value"> Mass of the wheel </param>
		void SetMass(float value);

		/// <summary> Wheel suspension delta (local direction times amount) </summary>
		const Vector3& SuspensionDelta()const;

		/// <summary>
		/// Sets wheel suspension delta.
		/// </summary>
		/// <param name="delta"> Local direction times amount </param>
		void SetSuspensionDelta(const Vector3& delta);

		/// <summary> Spring strength </summary>
		float SuspensionStrength()const;

		/// <summary>
		/// Sets spring strength
		/// </summary>
		/// <param name="strength"> Spring strength </param>
		void SetSuspensionStrength(float strength);

		/// <summary> Maximal droop percentile for the suspension (ei max offset will be (1 + droop) * suspensionDelta) </summary>
		float MaxSuspensionDroop()const;

		/// <summary>
		/// Sets suspension droop limit
		/// </summary>
		/// <param name="droop"> Maximal droop percentile for the suspension (ei max offset will be (1 + droop) * suspensionDelta)</param>
		void SetMaxSuspensionDroop(float droop);

		/// <summary> Max wheel torque </summary>
		float MaxTorque()const;

		/// <summary>
		/// Sets maximal wheel torque
		/// </summary>
		/// <param name="torque"> Max wheel torque </param>
		void SetMaxTorque(float torque);

		/// <summary> Damping rate, applied to the wheel </summary>
		float DampingRate()const;

		/// <summary>
		/// Sets wheel damping rate
		/// </summary>
		/// <param name="rate"> Damping rate, applied to the wheel </param>
		void SetDampingRate(float rate);

		/// <summary> Maximal breaking force that can be applied to the wheel </summary>
		float MaxBreakForce()const;

		/// <summary>
		/// Sets maximal breaking force
		/// </summary>
		/// <param name="force"> Maximal breaking force that can be applied to the wheel </param>
		void SetMaxBreakForce(float force);

		/// <summary> Upper limit on the steering angle </summary>
		float MaxSteeringAngle()const;

		/// <summary>
		/// Sets maximal steering angle
		/// </summary>
		/// <param name="angle"> Upper limit on the steering angle </param>
		void SetMaxSteeringAngle(float angle);

		/// <summary> Current amount of suspension drop. </summary>
		float SuspensionDrop()const;

		/// <summary> Current suspended wheel-disk pose, in wheel-space (relative to pose) </summary>
		Matrix4 DiskPose()const;

		/// <summary> Physics material, used by the collider (nullptr means the default material) </summary>
		virtual Physics::PhysicsMaterial* Material()const override;

		/// <summary>
		/// Updates physics material used by the collider (nullptr will result in some default material)
		/// </summary>
		/// <param name="material"> Material to use </param>
		virtual void SetMaterial(Physics::PhysicsMaterial* material)override;

		/// <summary>
		/// Exposes fields to serialization utilities
		/// </summary>
		/// <param name="recordElement"> Reports elements with this </param>
		virtual void GetFields(Callback<Serialization::SerializedObject> recordElement)override;

		/// <summary>
		/// Reports actions associated with the component.
		/// </summary>
		/// <param name="report"> Actions will be reported through this callback </param>
		virtual void GetSerializedActions(Callback<Serialization::SerializedCallback> report)override;

		/// <summary> Retrieves MeshRenderer boundaries in world-space </summary>
		virtual AABB GetBoundaries()const override;

	protected:
		/// <summary>
		/// Creates and maintains Physics::PhysicsWheelCollider
		/// </summary>
		/// <param name="old"> The last collider, created by this callback </param>
		/// <param name="body"> Body to attach the collider to </param>
		/// <param name="scale"> Collider scale </param>
		/// <param name="listener"> Listener to use with this collider (always the same, so no need to check for the one tied to 'old') </param>
		/// <returns> Physics::PhysicsCollider to be used by the collider </returns>
		virtual Reference<Physics::PhysicsCollider> GetPhysicsCollider(Physics::PhysicsCollider* old, Physics::PhysicsBody* body, Vector3 scale, Physics::PhysicsCollider::EventListener* listener) override;

	private:
		// Used material
		Reference<Physics::PhysicsMaterial> m_material;

		// Wheel Settings
		Physics::WheelSettings m_wheelSettings = {};
	};

	// Type detail callbacks
	template<> inline void TypeIdDetails::GetParentTypesOf<WheelCollider>(const Callback<TypeId>& report) {
		report(TypeId::Of<SingleMaterialCollider>());
		report(TypeId::Of<BoundedObject>());
	}
	template<> JIMARA_API void TypeIdDetails::GetTypeAttributesOf<WheelCollider>(const Callback<const Object*>& report);
}
