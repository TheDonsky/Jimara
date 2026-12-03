#include "WheelCollider.h"
#include "../../Data/Serialization/Helpers/SerializerMacros.h"


namespace Jimara {
	WheelCollider::WheelCollider(Component* parent, const std::string_view& name, Physics::PhysicsMaterial* material)
		: Component(parent, name), m_material(material) {}

	template<> void TypeIdDetails::GetTypeAttributesOf<WheelCollider>(const Callback<const Object*>& report) {
		static const Reference<ComponentFactory> factory = ComponentFactory::Create<WheelCollider>(
			"Wheel Collider", "Jimara/Physics/WheelCollider", "Wheel collider");
		report(factory);
	}

	float WheelCollider::Radius()const { 
		return m_wheelSettings.radius; 
	}

	void WheelCollider::SetRadius(float value) {
		if (m_wheelSettings.radius == value)
			return;
		m_wheelSettings.radius = value;
		ColliderDirty();
	}

	float WheelCollider::Width()const { 
		return m_wheelSettings.width;
	}

	void WheelCollider::SetWidth(float value) {
		if (m_wheelSettings.width == value)
			return;
		m_wheelSettings.width = value;
		ColliderDirty();
	}

	Vector3 WheelCollider::SuspensionDelta()const {
		return m_wheelSettings.suspensionDelta;
	}

	void WheelCollider::SetSuspensionDelta(const Vector3& delta) {
		if (m_wheelSettings.suspensionDelta == delta)
			return;
		m_wheelSettings.suspensionDelta = delta;
		ColliderDirty();
	}

	float WheelCollider::SuspensionDrop()const {
		const Physics::PhysicsWheelCollider* collider = dynamic_cast<const Physics::PhysicsWheelCollider*>(GetUnderlyingCollider());
		if (collider == nullptr)
			return 0.0f;
		else return Math::Dot(Vector3(collider->DiskPose()[3u]), SuspensionDelta()) / Math::SqrMagnitude(SuspensionDelta());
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
			JIMARA_SERIALIZE_FIELD_GET_SET(SuspensionDelta, SetSuspensionDelta, "Suspension", "Wheel suspension delta (local direction times amount)");
			JIMARA_SERIALIZE_FIELD_GET_SET(Material, SetMaterial, "Material", "Physics material");
		};
	}

	void WheelCollider::GetSerializedActions(Callback<Serialization::SerializedCallback> report) {
		SingleMaterialCollider::GetSerializedActions(report);

		// Radius:
		{
			static const auto serializer = Serialization::DefaultSerializer<float>::Create("Radius", "Wheel Radius");
			report(Serialization::SerializedCallback::Create<float>::From("SetRadius", Callback<float>(&WheelCollider::SetRadius, this), serializer));
		}

		// Width:
		{
			static const auto serializer = Serialization::DefaultSerializer<float>::Create("Width", "Wheel Width");
			report(Serialization::SerializedCallback::Create<float>::From("SetWidth", Callback<float>(&WheelCollider::SetWidth, this), serializer));
		}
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

		Physics::PhysicsWheelCollider* wheel = dynamic_cast<Physics::PhysicsWheelCollider*>(old);
		if (wheel != nullptr) {
			wheel->Configure(settings);
			wheel->SetMaterial(m_material);
			return wheel;
		}
		else {
			Physics::DynamicBody* dynamicBody = dynamic_cast<Physics::DynamicBody*>(body);
			if (dynamicBody == nullptr) {
				Context()->Log()->Warning("MeshCollider::GetPhysicsCollider - Wheel colliders can only be attached to dynamic bodies!");
				return nullptr;
			}
			else return dynamicBody->AddWheelCollider(settings, m_material, listener, true);
		}
	}
}
