#include "WheelCollider.h"
#include "../../Data/Serialization/Helpers/SerializerMacros.h"
#include "../../Data/Serialization/Attributes/EnumAttribute.h"


namespace Jimara {
	WheelCollider::WheelCollider(Component* parent, const std::string_view& name, Physics::PhysicsMaterial* material)
		: Component(parent, name), m_material(material) {}

	template<> void TypeIdDetails::GetTypeAttributesOf<WheelCollider>(const Callback<const Object*>& report) {
		static const Reference<ComponentFactory> factory = ComponentFactory::Create<WheelCollider>(
			"Wheel Collider", "Jimara/Physics/WheelCollider", "Wheel collider");
		report(factory);
	}

#define JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(getter, setter, name, type) \
	type WheelCollider:: getter ()const { \
		return m_wheelSettings. name; \
	} \
	void WheelCollider:: setter (type value) { \
		if (m_wheelSettings. name == value) \
			return; \
		m_wheelSettings. name = value; \
		ColliderDirty(); \
	}
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(Radius, SetRadius, radius, float);
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(Width, SetWidth, width, float);
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(Mass, SetMass, mass, float);
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(SuspensionDelta, SetSuspensionDelta, suspensionDelta, const Vector3&);
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(SuspensionStrength, SetSuspensionStrength, suspensionStrength, float);
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(MaxSuspensionDroop, SetMaxSuspensionDroop, maxSuspensionDroop, float);
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(DampingRate, SetDampingRate, dampingRate, float);
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(FrictionScale, SetFrictionScale, frictionMultiplier, float);
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(LateralStiffness, SetLateralStiffness, lateralStiffness, float);
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(LateralStiffnessSaturationLoad, SetLateralStiffnessSaturationLoad, lateralStiffnessSaturationLoad, float);
	JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY(LongitudinalStiffness, SetLongitudinalStiffness, longitudinalStiffness, float);
#undef JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY

	float WheelCollider::BrakeTorque()const {
		return m_brakeTorque;
	}

	void WheelCollider::SetBrakeTorque(float torque) {
		m_brakeTorque = torque;
		Physics::PhysicsWheelCollider* collider = dynamic_cast<Physics::PhysicsWheelCollider*>(GetUnderlyingCollider());
		if (collider != nullptr)
			collider->SetBrakeTorque(m_brakeTorque);
	}

	float WheelCollider::DriveTorque()const {
		return m_driveTorque;
	}

	void WheelCollider::SetDriveTorque(float torque) {
		m_driveTorque = torque;
		Physics::PhysicsWheelCollider* collider = dynamic_cast<Physics::PhysicsWheelCollider*>(GetUnderlyingCollider());
		if (collider != nullptr)
			collider->SetDriveTorque(m_driveTorque);
	}

	float WheelCollider::SteeringAngle()const {
		return m_steerAngle;
	}

	void WheelCollider::SetSteeringAngle(float angle) {
		m_steerAngle = angle;
		Physics::PhysicsWheelCollider* collider = dynamic_cast<Physics::PhysicsWheelCollider*>(GetUnderlyingCollider());
		if (collider != nullptr)
			collider->SetSteeringAngle(m_steerAngle);
	}

	float WheelCollider::SuspensionDrop()const {
		const Physics::PhysicsWheelCollider* collider = dynamic_cast<const Physics::PhysicsWheelCollider*>(GetUnderlyingCollider());
		if (collider == nullptr)
			return 0.0f;
		else return Math::Dot(Vector3(collider->DiskPose()[3u]), SuspensionDelta()) / Math::SqrMagnitude(SuspensionDelta());
	}

	Matrix4 WheelCollider::DiskPose()const {
		const Physics::PhysicsWheelCollider* collider = dynamic_cast<const Physics::PhysicsWheelCollider*>(GetUnderlyingCollider());
		if (collider == nullptr)
			return Math::Identity();
		else return collider->DiskPose();
	}

	Physics::PhysicsMaterial* WheelCollider::Material()const { return m_material; }

	void WheelCollider::SetMaterial(Physics::PhysicsMaterial* material) {
		if (m_material == material) return;
		m_material = material;
		ColliderDirty();
	}

	void WheelCollider::GetFields(Callback<Serialization::SerializedObject> recordElement) {
		Collider::GetFields(recordElement);
		JIMARA_SERIALIZE_FIELDS(this, recordElement) {
			JIMARA_SERIALIZE_FIELD_GET_SET(Radius, SetRadius, "Radius", "Wheel radius");
			JIMARA_SERIALIZE_FIELD_GET_SET(Width, SetWidth, "Width", "Wheel width");
			
			JIMARA_SERIALIZE_FIELD_GET_SET(Mass, SetMass, "Mass", "Wheel mass");
			
			JIMARA_SERIALIZE_FIELD_GET_SET(SuspensionDelta, SetSuspensionDelta,
				"Suspension Delta", "Suspension direction, multiplied by distance (in wheel-space)");
			JIMARA_SERIALIZE_FIELD_GET_SET(SuspensionStrength, SetSuspensionStrength, "Suspension Strength", "Spring Strength");
			JIMARA_SERIALIZE_FIELD_GET_SET(MaxSuspensionDroop, SetMaxSuspensionDroop,
				"Max Suspension Droop", "Maximal droop percentile for the suspension (ei max offset will be (1 + droop) * suspensionDelta)");
			JIMARA_SERIALIZE_FIELD_GET_SET(DampingRate, SetDampingRate, "Damping Rate", "Damping rate, applied to the wheel");

			JIMARA_SERIALIZE_FIELD_GET_SET(FrictionScale, SetFrictionScale, "Friction Scale", "Scales up contact material's friction by this amount");
			JIMARA_SERIALIZE_FIELD_GET_SET(LateralStiffness, SetLateralStiffness, "Lateral Stiffness", 
				"Normalized lateral stiffness of the tire (Controls side grip)");
			JIMARA_SERIALIZE_FIELD_GET_SET(LateralStiffnessSaturationLoad, SetLateralStiffnessSaturationLoad, "Lateral Stiffness Saturation Load",
				"Lateral stiffness will build - up, as the load on tire increases.\n"
				"This value represents proportion of load / resLoad, when the stiffness reaches it's maximum (2 being default)");
			JIMARA_SERIALIZE_FIELD_GET_SET(LongitudinalStiffness, SetLongitudinalStiffness, "LongitudinalStiffness",
				"Normalized longitudinal stiffness of the tire (Controls grip in front direction) ");

			JIMARA_SERIALIZE_FIELD_GET_SET(BrakeTorque, SetBrakeTorque, "Brake Torque", "Brake torque, applied to the wheel");
			JIMARA_SERIALIZE_FIELD_GET_SET(DriveTorque, SetDriveTorque, "Drive Torque", 
				"Drive torque, applied to the wheel (negative values attempt to move the wheel backwards)");
			JIMARA_SERIALIZE_FIELD_GET_SET(SteeringAngle, SetSteeringAngle, "Steering Angle", "Steering angle of the wheel");
			
			JIMARA_SERIALIZE_FIELD_GET_SET(Material, SetMaterial, "Material", "Physics material");
		};
	}

	void WheelCollider::GetSerializedActions(Callback<Serialization::SerializedCallback> report) {
		SingleMaterialCollider::GetSerializedActions(report);
		
#define JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(setter, name, valName, hint, type) { \
		static const auto serializer = Serialization::DefaultSerializer<std::remove_const_t<std::remove_reference_t<type>>>::Create(valName, hint); \
		report(Serialization::SerializedCallback::Create<type>::From(name, Callback<type>(&WheelCollider::setter, this), serializer)); \
	}
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetRadius, "SetRadius", "Radius", "Wheel Radius", float);
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetWidth, "SetWidth", "Width", "Wheel width", float);
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetMass, "SetMass", "Mass", "Wheel mass", float);
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetSuspensionDelta, "SetSuspensionDelta", 
			"Value", " Wheel suspension delta (local direction times amount)", const Vector3&);
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetSuspensionStrength, "SetSuspensionStrength", "Strength", "Spring strength", float);
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetMaxSuspensionDroop, "SetMaxSuspensionDroop", 
			"Droop", "Maximal droop percentile for the suspension (ei max offset will be (1 + droop) * suspensionDelta)", float);
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetDampingRate, "SetDampingRate", "Rate", "Damping rate, applied to the wheel", float);
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetFrictionScale, "SetFrictionScale", 
			"Scale", "Scales up contact material's friction by this amount", float);
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetLateralStiffness, "SetLateralStiffness", 
			"Stiffness", "Normalized lateral stiffness of the tire", float);
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetLateralStiffnessSaturationLoad, "SetLateralStiffnessSaturationLoad", 
			"Threshold", "Proportion of load/resLoad, when the stiffness reaches it's maximum (2 being default)", float);
		JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION(SetLongitudinalStiffness, "SetLongitudinalStiffness",
			"Stiffness", "Normalized longitudinal stiffness of the tire", float);
#undef JIMARA_WHEEL_COLLIDER_EXPOSE_PROPERTY_ACTION
	}

	AABB WheelCollider::GetBoundaries()const {
		const Transform* transform = GetTransform();
		if (transform == nullptr)
			return AABB(
				Vector3(std::numeric_limits<float>::quiet_NaN()),
				Vector3(std::numeric_limits<float>::quiet_NaN()));
		const Vector3 halfSize(-Width() * 0.5f, Radius(), Radius());
		return transform->WorldMatrix() * AABB(-halfSize, halfSize);
	}

	Reference<Physics::PhysicsCollider> WheelCollider::GetPhysicsCollider(
		Physics::PhysicsCollider* old, Physics::PhysicsBody* body, Vector3 scale, Physics::PhysicsCollider::EventListener* listener) {
		
		Physics::WheelSettings settings = m_wheelSettings;
		{
			settings.radius = Radius() * Math::Max(std::abs(scale.y), std::abs(scale.z));
			settings.width = Width() * std::abs(scale.x);
		}

		Reference<Physics::PhysicsWheelCollider> wheel = dynamic_cast<Physics::PhysicsWheelCollider*>(old);
		if (wheel != nullptr) {
			wheel->Configure(settings);
			wheel->SetMaterial(m_material);
		}
		else {
			Physics::DynamicBody* dynamicBody = dynamic_cast<Physics::DynamicBody*>(body);
			if (dynamicBody == nullptr) {
				Context()->Log()->Warning("MeshCollider::GetPhysicsCollider - Wheel colliders can only be attached to dynamic bodies!");
				return nullptr;
			}
			wheel = dynamicBody->AddWheelCollider(settings, m_material, listener, true);
			if (wheel == nullptr) {
				Context()->Log()->Error("MeshCollider::GetPhysicsCollider - Wheel Collider could not be created! [File: ", __FILE__, "; Line: ", __LINE__, "]");
				return nullptr;
			}
		}

		wheel->SetBrakeTorque(m_brakeTorque);
		wheel->SetDriveTorque(m_driveTorque);
		wheel->SetSteeringAngle(m_steerAngle);
		return wheel;
	}





	template<> void TypeIdDetails::GetTypeAttributesOf<WheelColliderDisk>(const Callback<const Object*>& report) {
		static const Reference<ComponentFactory> factory = ComponentFactory::Create<WheelColliderDisk>(
			"Wheel Collider Disk", "Jimara/Physics/WheelColliderDisk", "Wheel collider disk");
		report(factory);
	}

	WheelColliderDisk::WheelColliderDisk(Component* parent, const std::string_view& name)
		: Component(parent, name), Transform(parent, name) {}

	WheelColliderDisk::~WheelColliderDisk() {}

	const Object* WheelColliderDisk::PoseFlagsEnumAttribute() {
		static const Reference<const Object> attribute =
			Object::Instantiate<Serialization::EnumAttribute<std::underlying_type_t<Flags>>>(
				true,
				"MATCH_LONGITUDINAL_ROTATION", Flags::MATCH_LONGITUDINAL_ROTATION,
				"MATCH_STEER_ANGLE", Flags::MATCH_STEER_ANGLE,
				"MATCH_POSITION_X", Flags::MATCH_POSITION_X,
				"MATCH_POSITION_Y", Flags::MATCH_POSITION_Y,
				"MATCH_POSITION_Z", Flags::MATCH_POSITION_Z);
		return attribute;
	}

	WheelColliderDisk::Flags WheelColliderDisk::PoseFlags()const {
		return m_flags;
	}

	void WheelColliderDisk::SetPoseFlags(Flags flags) {
		m_flags = flags;
	}

	void WheelColliderDisk::GetFields(Callback<Serialization::SerializedObject> recordElement) {
		Component::GetFields(recordElement);
		JIMARA_SERIALIZE_FIELDS(this, recordElement) {
			JIMARA_SERIALIZE_FIELD_GET_SET(PoseFlags, SetPoseFlags, "Flags", "Pose Flags", PoseFlagsEnumAttribute());
		};
	}

	void WheelColliderDisk::PostPhysicsSynch() {
		const WheelCollider* wheel = GetComponentInParents<WheelCollider>(false);
		if (wheel == nullptr)
			return;

		auto hasFlags = [&](Flags flags) {
			return (m_flags & flags) == flags;
		};

		const Matrix4 targetPose = wheel->DiskPose();
		SetLocalPosition(Vector3(
			hasFlags(Flags::MATCH_POSITION_X) ? targetPose[3u].x : 0.0f,
			hasFlags(Flags::MATCH_POSITION_Y) ? targetPose[3u].y : 0.0f,
			hasFlags(Flags::MATCH_POSITION_Z) ? targetPose[3u].z : 0.0f));
		
		auto calculateLongitudinalRotation = [&]() {
			// Projected 'local up' direction on a 'YZ' plane.
			// upDir.x and upDir.y will be cos(angle) and sin(angle), respectively.
			const Vector2 upDir = Math::Normalize(Vector2(targetPose[1u].y, targetPose[1u].z));
			const float acos = Math::Degrees(std::acos(upDir.x));
			const float angle = ((upDir.y >= 0.0f) ? acos : (360.0f - acos));
			return angle;
		};
		SetLocalEulerAngles(
			hasFlags(Flags::MATCH_LONGITUDINAL_ROTATION | Flags::MATCH_STEER_ANGLE) ? Math::EulerAnglesFromMatrix(targetPose) :
			hasFlags(Flags::MATCH_LONGITUDINAL_ROTATION) ? Vector3(calculateLongitudinalRotation(), 0.0f, 0.0f) :
			hasFlags(Flags::MATCH_STEER_ANGLE) ? Vector3(0.0f, wheel->SteeringAngle(), 0.0f) :
			Vector3(0.0f));
	}
}
