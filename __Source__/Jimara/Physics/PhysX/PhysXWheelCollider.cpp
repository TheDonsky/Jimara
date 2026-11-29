#include "PhysXWheelCollider.h"
#include "../../Core/Collections/ObjectSet.h"
#include "../../Data/Geometry/MeshGenerator.h"
#include "PhysXConvexCollisionMesh.h"


namespace Jimara {
	namespace Physics {
		namespace PhysX {
			struct PhysXWheelCollider::Helpers {
				struct WheelCollisionShape : public virtual ObjectCache<Reference<PhysXInstance>>::StoredObject {
					const Reference<PhysXConvexCollisionMesh> shape;

					inline WheelCollisionShape(PhysXConvexCollisionMesh* collisionShape) : shape(collisionShape) {
						assert(collisionShape != nullptr);
					}
					inline virtual ~WheelCollisionShape() {}

					inline static Reference<WheelCollisionShape> Get(PhysXInstance* instance) {
						assert(instance != nullptr);
						struct Cache : public virtual ObjectCache<Reference<PhysXInstance>> {
							inline Reference<WheelCollisionShape> GetOrCreate(PhysXInstance* physx) {
								return GetCachedOrCreate(physx, [&]() -> Reference<WheelCollisionShape> {
									auto fail = [&](const auto... message) {
										physx->Log()->Error("PhysXWheelCollider::Helpers::WheelCollisionShape::Get - ", message...);
										return nullptr;
									};
									static const Reference<TriMesh> mesh = GenerateMesh::Tri::Cylinder(Vector3(0.0f, 0.0f, 0.0f), 1.0f, 1.0f, 24u, "Wheel");
									if (mesh == nullptr)
										return fail("Could not create cylinder mesh for the wheel shapes! [File: ", __FILE__, "; Line: ", __LINE__, "]");
									const Reference<PhysXConvexCollisionMesh> shape = Object::Instantiate<PhysXConvexCollisionMesh>(physx, mesh);
									if (shape == nullptr)
										return fail("Could not create PhysXConvexCollisionMesh for the wheel shapes! [File: ", __FILE__, "; Line: ", __LINE__, "]");
									if (shape == nullptr)
										return fail("Could not create a valid PhysXConvexCollisionMesh for the wheel shapes! [File: ", __FILE__, "; Line: ", __LINE__, "]");
									return Object::Instantiate<WheelCollisionShape>(shape);
									});
							}
						};
						static Cache cache;
						return cache.GetOrCreate(instance);
					}
				};

				struct Data : public virtual Object {
					WheelShape shape = {};
					Reference<PhysicsMaterial> material = {};
					WheelSuspension suspension = {};
					WheelLimits limits = {};
				};

				struct Car : public virtual ObjectCache<Reference<DynamicBody>>::StoredObject {
					std::mutex lock;
					ObjectSet<Data> wheels;
					Reference<WheelCollisionShape> collisionShape = {};
				};

				struct CarCache : public virtual ObjectCache<Reference<DynamicBody>> {
					static Reference<Car> GetCar(PhysXDynamicBody* body) {
						assert(body != nullptr);
						static CarCache cache;
						return cache.GetCachedOrCreate(body, [&]() -> Reference<Car> {
							auto fail = [&](const auto... message) {
								body->Scene()->APIInstance()->Log()->Error("PhysXWheelCollider::Helpers::CarCache::GetCar - ", message...);
								return nullptr;
							};
							Reference<Car> car = Object::Instantiate<Car>();
							if (car == nullptr)
								return fail("Could not allocate the car! [File: ", __FILE__, "; Line: ", __LINE__, "]");
							car->collisionShape = WheelCollisionShape::Get(dynamic_cast<PhysXInstance*>(body->Scene()->APIInstance()));
							if (car->collisionShape == nullptr)
								return fail("Could not obtain the collision shape for the wheels! [File: ", __FILE__, "; Line: ", __LINE__, "]");
							return car;
							});
					}
				};

				inline static Car* GetCar(const PhysXWheelCollider* self) {
					assert(self != nullptr);
					assert(self->m_car != nullptr);
					Car* const car = dynamic_cast<Car*>(self->m_car.operator->());
					assert(car != nullptr);
					return car;
				}

				inline static Data* GetData(const PhysXWheelCollider* self) {
					assert(self != nullptr);
					assert(self->m_data != nullptr);
					Data* const data = dynamic_cast<Data*>(self->m_data.operator->());
					assert(data != nullptr);
					return data;
				}

				inline static std::unique_lock<decltype(Car::lock)> CarLock(const PhysXWheelCollider* self) {
					Car* const car = GetCar(self);
					return std::unique_lock<decltype(Car::lock)>(car->lock);
				}
			};



			PhysXWheelCollider::PhysXWheelCollider(EventListener* listener, Object* car, Object* data)
				: PhysicsCollider(listener)
				, m_car(dynamic_cast<Helpers::Car*>(car))
				, m_data(dynamic_cast<Helpers::Data*>(data)) {
				// Essentially, this is Enable();
				
				Helpers::Car* const carInstance = Helpers::GetCar(this);
				Helpers::Data* const wheelData = Helpers::GetData(this);

				std::unique_lock<decltype(carInstance->lock)> carLock;
				const bool added = carInstance->wheels.Add(wheelData);
				assert(added);
				if (carInstance->wheels.Size() == 1u) {
					// __TODO__: Subscribe to pre-update of the scene.
				}
			}

			PhysXWheelCollider::~PhysXWheelCollider() {
				// Essentially, this is Disable();

				Helpers::Car* const carInstance = Helpers::GetCar(this);
				Helpers::Data* const wheelData = Helpers::GetData(this);

				std::unique_lock<decltype(carInstance->lock)> carLock;
				const bool removed = carInstance->wheels.Remove(wheelData);
				assert(removed);
				if (carInstance->wheels.Size() <= 0u) {
					// __TODO__: Unsubscribe to pre-update of the scene.
				}
			}

			Reference<PhysXWheelCollider> PhysXWheelCollider::Create(
				PhysXDynamicBody* body,
				const WheelShape& shape, PhysicsMaterial* material,
				const WheelSuspension& suspension, const WheelLimits& limits,
				PhysicsCollider::EventListener* listener, bool enabled) {
				
				auto fail = [&](const auto... message) {
					body->Scene()->APIInstance()->Log()->Error("PhysXWheelCollider::Create - ", message...);
					return nullptr;
				};

				// Obtain the car:
				if (body == nullptr)
					return nullptr;
				const Reference<Helpers::Car> car = Helpers::CarCache::GetCar(body);
				if (car == nullptr)
					return fail("Failed to obtain the car for given dynamic body! [File: ", __FILE__, "; Line: ", __LINE__, "]");
				assert(car->ObjectCacheKey() == body);

				// Create data:
				const Reference<Helpers::Data> data = Object::Instantiate<Helpers::Data>();
				assert(data != nullptr);

				// __TODO__: Create a wrapper event listener, that alters the notifications such that the wheel collider is reported, instead of the underlying one.

				// __TODO__: Create the underlying collider!

				// Not yet implemented..
				body->Scene()->APIInstance()->Log()->Error("PhysXWheelCollider::Create - Not yet implemented! [File: ", __FILE__, "; Line: ", __LINE__, "]");
				return nullptr;

				// Create the wheel:
				//const Reference<PhysXWheelCollider> collider = new PhysXWheelCollider(listener, car, data);
				//assert(collider != nullptr);
				//collider->ReleaseRef();
			}

			WheelShape PhysXWheelCollider::Shape()const {
				auto lock = Helpers::CarLock(this);
				return Helpers::GetData(this)->shape;
			}

			void PhysXWheelCollider::SetShape(const WheelShape& shape) {
				auto lock = Helpers::CarLock(this);
				Helpers::GetData(this)->shape = shape;
			}

			WheelSuspension PhysXWheelCollider::Suspension()const {
				auto lock = Helpers::CarLock(this);
				return Helpers::GetData(this)->suspension;
			}

			void PhysXWheelCollider::SetSuspension(const WheelSuspension& suspension) {
				auto lock = Helpers::CarLock(this);
				Helpers::GetData(this)->suspension = suspension;
			}

			WheelLimits PhysXWheelCollider::Limits()const {
				auto lock = Helpers::CarLock(this);
				return Helpers::GetData(this)->limits;
			}

			void PhysXWheelCollider::SetLimits(const WheelLimits& limits) {
				auto lock = Helpers::CarLock(this);
				Helpers::GetData(this)->limits = limits;
			}

			bool PhysXWheelCollider::Active()const {
				// __TODO__: Implement this crap!
				return {};
			}

			void PhysXWheelCollider::SetActive(bool active) {
				// __TODO__: Implement this crap!
			}

			Matrix4 PhysXWheelCollider::GetLocalPose()const {
				// __TODO__: Implement this crap!
				return {};
			}

			void PhysXWheelCollider::SetLocalPose(const Matrix4& transform) {
				// __TODO__: Implement this crap!
			}

			bool PhysXWheelCollider::IsTrigger()const {
				// __TODO__: Implement this crap!
				return {};
			}

			void PhysXWheelCollider::SetTrigger(bool trigger) {
				// __TODO__: Implement this crap!
			}

			PhysicsCollider::Layer PhysXWheelCollider::GetLayer()const {
				// __TODO__: Implement this crap!
				return {};
			}

			void PhysXWheelCollider::SetLayer(Layer layer) {
				// __TODO__: Implement this crap!
			}

			PhysicsMaterial* PhysXWheelCollider::Material()const {
				// __TODO__: Implement this crap!
				return {};
			}

			void PhysXWheelCollider::SetMaterial(PhysicsMaterial* material) {
				// __TODO__: Implement this crap!
			}
		}
	}
}
