#pragma once
#include "Collider.h"
#include "../../Data/Geometry/MeshBoundingBox.h"


namespace Jimara {
	/// <summary> This will make sure, Component is registered with BuiltInTypeRegistrator </summary>
	JIMARA_REGISTER_TYPE(Jimara::WheelCollider);
	JIMARA_REGISTER_TYPE(Jimara::WheelColliderDisk);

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
		/// <param name="droop"> Maximal droop percentile for the suspension (ei max offset will be (1 + droop) * suspensionDelta) </param>
		void SetMaxSuspensionDroop(float droop);

		/// <summary> Damping rate, applied to the wheel </summary>
		float DampingRate()const;

		/// <summary>
		/// Sets wheel damping rate
		/// </summary>
		/// <param name="rate"> Damping rate, applied to the wheel </param>
		void SetDampingRate(float rate);

		/// <summary> Scales up contact material's friction by this amount </summary>
		float FrictionScale()const;

		/// <summary>
		/// Sets wheel's friction scale
		/// </summary>
		/// <param name="scale"> Scales up contact material's friction by this amount </param>
		void SetFrictionScale(float scale);

		/// <summary> Normalized lateral stiffness of the tire (Controls side grip)  </summary>
		float LateralStiffness()const;

		/// <summary>
		/// Sets lateral stiffness
		/// </summary>
		/// <param name="stiffness"> Normalized lateral stiffness of the tire </param>
		void SetLateralStiffness(float stiffness);

		/// <summary>
		/// Lateral stiffness will build-up, as the load on tire increases.
		/// This value represents proportion of load/resLoad, when the stiffness reaches it's maximum (2 being default).
		/// </summary>
		float LateralStiffnessSaturationLoad()const;

		/// <summary>
		/// Sets lateral stiffness saturation load
		/// </summary>
		/// <param name="threshold"> Proportion of load/resLoad, when the stiffness reaches it's maximum (2 being default) </param>
		void SetLateralStiffnessSaturationLoad(float threshold);

		/// <summary> Normalized longitudinal stiffness of the tire (Controls grip in front direction)  </summary>
		float LongitudinalStiffness()const;

		/// <summary>
		/// Sets longitudinal stiffness
		/// </summary>
		/// <param name="stiffness"> Normalized longitudinal stiffness of the tire </param>
		void SetLongitudinalStiffness(float stiffness);



		/// <summary> Brake torque, applied to the wheel </summary>
		float BrakeTorque()const;

		/// <summary>
		/// Sets brake torque
		/// </summary>
		/// <param name="torque"> Brakek torque, applied to the wheel </param>
		void SetBrakeTorque(float torque);

		/// <summary> Drive torque, applied to the wheel (negative values attempt to move the wheel backwards) </summary>
		float DriveTorque()const;

		/// <summary>
		/// Sets drive torque
		/// </summary>
		/// <param name="torque"> Drive torque, applied to the wheel (negative values attempt to move the wheel backwards) </param>
		void SetDriveTorque(float torque);

		/// <summary> Steering angle of the wheel </summary>
		float SteeringAngle()const;

		/// <summary>
		/// Sets wheel steering angle
		/// </summary>
		/// <param name="angle"> Steering angle of the wheel </param>
		void SetSteeringAngle(float angle);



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

		// Drive controls:
		float m_brakeTorque = 0.0f;
		float m_driveTorque = 0.0f;
		float m_steerAngle = 0.0f;
	};



#pragma warning(disable: 4250)
	/// <summary>
	/// A transform, that tries to find wheel collider in parent chain and synch up with it's DiskPose.
	/// <para/> Visuals can be tweaked by introducing an intermediate transformation, because this component will apply DiskPose directly as it's transformation.
	/// </summary>
	class JIMARA_API WheelColliderDisk : public virtual Transform, public virtual Scene::PhysicsContext::PostPhysicsSynchUpdatingComponent {
	public:
		/// <summary>
		/// Constructor
		/// </summary>
		/// <param name="parent"> Parent component </param>
		/// <param name="name"> Component Name </param>
		WheelColliderDisk(Component* parent, const std::string_view& name = "WheelColliderDisk");

		/// <summary> Virtual destructor </summary>
		virtual ~WheelColliderDisk();
		
		/// <summary>
		/// Disk flags
		/// </summary>
		enum class Flags : uint8_t {
			/// <summary> Emptry bitmask </summary>
			NONE = 0,

			/// <summary> Collider disk will spin according to DiskPose </summary>
			MATCH_LONGITUDINAL_ROTATION = (1 << 0),

			/// <summary> 
			/// Wheel Disk will rotate alongside steering angle specified
			/// <para/> If used in conjunction with MATCH_LONGITUDINAL_ROTATION, rotation angle will simply be derived from DiskPose.
			/// </summary>
			MATCH_STEER_ANGLE = (1 << 1),

			/// <summary> DiskPose x totation will be applied to the wheel collider disk </summary>
			MATCH_POSITION_X = (1 << 2),

			/// <summary> DiskPose y totation will be applied to the wheel collider disk </summary>
			MATCH_POSITION_Y = (1 << 3),

			/// <summary> DiskPose z totation will be applied to the wheel collider disk </summary>
			MATCH_POSITION_Z = (1 << 4),


			/// <summary> All flags </summary>
			ALL = (
				MATCH_LONGITUDINAL_ROTATION |
				MATCH_STEER_ANGLE |
				MATCH_POSITION_X |
				MATCH_POSITION_Y |
				MATCH_POSITION_Z)
		};

		/// <summary> Enumeration bitmask attribute for WheelColliderDisk::Flags </summary>
		static const Object* PoseFlagsEnumAttribute();

		/// <summary> Disk flags </summary>
		Flags PoseFlags()const;

		/// <summary>
		/// Sets disk pose flags
		/// </summary>
		/// <param name="flags"> Disk flags </param>
		void SetPoseFlags(Flags flags);

		/// <summary>
		/// Exposes fields to serialization utilities
		/// </summary>
		/// <param name="recordElement"> Reports elements with this </param>
		virtual void GetFields(Callback<Serialization::SerializedObject> recordElement)override;

		/// <summary> Invoked by the environment right after each physics synch point </summary>
		virtual void PostPhysicsSynch() override;

	private:
		Flags m_flags = Flags::ALL;
	};
#pragma warning(default: 4250)

	// Boolean operands for the WheelColliderDisk::Flags
	JIMARA_DEFINE_ENUMERATION_BOOLEAN_OPERATIONS(WheelColliderDisk::Flags);


	// Type detail callbacks
	template<> inline void TypeIdDetails::GetParentTypesOf<WheelCollider>(const Callback<TypeId>& report) {
		report(TypeId::Of<SingleMaterialCollider>());
		report(TypeId::Of<BoundedObject>());
	}
	template<> JIMARA_API void TypeIdDetails::GetTypeAttributesOf<WheelCollider>(const Callback<const Object*>& report);

	template<> inline void TypeIdDetails::GetParentTypesOf<WheelColliderDisk>(const Callback<TypeId>& report) {
		report(TypeId::Of<Transform>());
		report(TypeId::Of<Scene::PhysicsContext::PostPhysicsSynchUpdatingComponent>());
	}
	template<> JIMARA_API void TypeIdDetails::GetTypeAttributesOf<WheelColliderDisk>(const Callback<const Object*>& report);
}
