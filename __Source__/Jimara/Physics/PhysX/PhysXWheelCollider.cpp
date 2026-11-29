#include "PhysXWheelCollider.h"
#include "../../Core/Collections/ObjectSet.h"
#include "../../Data/Geometry/MeshGenerator.h"
#include "PhysXConvexCollisionMesh.h"


namespace Jimara {
	namespace Physics {
		namespace PhysX {
			struct PhysXWheelCollider::Helpers {
#pragma region Vehicle API Instance
				// Underlying PhysX foundation is a singleton anyway, so we do not cache by PhysXInstance here, 
				// we just need to make sure if at least one VehicleContext exists, we have the API initialized. 
				static std::unique_lock<std::recursive_mutex> APIInitLock() {
					static std::recursive_mutex lock;
					return std::unique_lock<std::recursive_mutex>(lock);
				}
				static std::atomic_size_t& APIInstanceCounter() {
					static std::atomic_size_t value = 0u;
					return value;
				}
				inline static bool AddVehicleAPIReference(physx::PxPhysics* physics) {
					auto lock = APIInitLock();
					if (APIInstanceCounter() <= 0u) {
						if (!physx::PxInitVehicleSDK(*physics))
							return false;
						physx::PxVehicleSetBasisVectors(Translate(Math::Up()), Translate(Math::Forward()));
						physx::PxVehicleSetUpdateMode(physx::PxVehicleUpdateMode::eVELOCITY_CHANGE);
					}
					APIInstanceCounter()++;
					return true;
				}
				inline static void RemoveVehicleAPIReference() {
					auto lock = APIInitLock();
					assert(APIInstanceCounter() > 0u);
					APIInstanceCounter()--;
					if (APIInstanceCounter() <= 0u)
						physx::PxCloseVehicleSDK();
				}
#pragma endregion





#pragma region Vehicle Context
				struct VehicleContext : public virtual ObjectCache<Reference<PhysXInstance>>::StoredObject {
					const Reference<PhysXConvexCollisionMesh> shape;

					inline VehicleContext(PhysXConvexCollisionMesh* collisionShape)
						: shape(collisionShape) {
						assert(collisionShape != nullptr);
					}
					inline virtual ~VehicleContext() {
						RemoveVehicleAPIReference();
					}

					inline static Reference<VehicleContext> Get(PhysXInstance* instance) {
						assert(instance != nullptr);
						struct Cache : public virtual ObjectCache<Reference<PhysXInstance>> {
							inline Reference<VehicleContext> GetOrCreate(PhysXInstance* physx) {
								auto lock = APIInitLock();
								return GetCachedOrCreate(physx, [&]() -> Reference<VehicleContext> {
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

									if (!AddVehicleAPIReference(physx->operator physx::PxPhysics * ()))
										return fail("Failed to make sure VehicleAPI is initialized! [File: ", __FILE__, "; Line: ", __LINE__, "]");

									return Object::Instantiate<VehicleContext>(shape);
									});
							}
						};
						static Cache cache;
						return cache.GetOrCreate(instance);
					}
				};
#pragma endregion





				struct Data : public virtual Object {
					WheelShape shape = {};
					WheelSuspension suspension = {};
					WheelLimits limits = {};
				};

				struct Car : public virtual ObjectCache<Reference<PhysXDynamicBody>>::StoredObject {
					std::mutex lock;
					ObjectSet<Data> wheels;
					Reference<VehicleContext> vehicleContext = {};

					inline virtual ~Car() {
						// __TODO__: Cleanup any resources if need be.
						vehicleContext = nullptr;
					}
				};

				struct CarCache : public virtual ObjectCache<Reference<PhysXDynamicBody>> {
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
							car->vehicleContext = VehicleContext::Get(dynamic_cast<PhysXInstance*>(body->Scene()->APIInstance()));
							if (car->vehicleContext == nullptr)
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



			PhysXWheelCollider::PhysXWheelCollider(
				EventListener* listener,
				Object* car, Object* data,
				physx::PxShape* shape, PhysXMaterial* material,
				bool active)
				: PhysicsCollider(listener)
				, PhysXCollider(
					dynamic_cast<Helpers::Car*>(car)->ObjectCacheKey(),
					shape,
					listener, 
					active)
				, SingleMaterialPhysXCollider(
					dynamic_cast<Helpers::Car*>(car)->ObjectCacheKey(),
					shape,
					material,
					listener,
					active)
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

				// Material:
				Reference<PhysXMaterial> apiMaterial = dynamic_cast<PhysXMaterial*>(material);
				if (apiMaterial == nullptr) apiMaterial = PhysXMaterial::Default(dynamic_cast<PhysXInstance*>(body->Scene()->APIInstance()));
				if (apiMaterial == nullptr)
					return fail("Failed to resolve the material! [File: ", __FILE__, "; Line: ", __LINE__, "]");

				
				// __TODO__: Manage car resources..

				
				// Collision shape:
				physx::PxShape* collisionShape = (*dynamic_cast<PhysXInstance*>(body->Scene()->APIInstance()))->createShape(
					physx::PxConvexMeshGeometry(car->vehicleContext->shape->PhysXMesh(), physx::PxMeshScale(Translate(Vector3(1.0f, 1.0f, 1.0f)))),
					*(*apiMaterial), true);
				if (collisionShape == nullptr)
					return fail("Failed to collision shape for the wheel! [File: ", __FILE__, "; Line: ", __LINE__, "]");

				// Create the wheel:
				const Reference<PhysXWheelCollider> collider = new PhysXWheelCollider(listener, car, data, collisionShape, apiMaterial, enabled);
				assert(collider != nullptr);
				collider->ReleaseRef();
				return collider;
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
				// __TODO__: Implement this crap! (This is probably fine)
				return SingleMaterialPhysXCollider::Active();
			}

			void PhysXWheelCollider::SetActive(bool active) {
				// __TODO__: Implement this crap! (We need to add and remove the wheel from the car representation, when this happens...)
				SingleMaterialPhysXCollider::SetActive(active);
			}

			Matrix4 PhysXWheelCollider::GetLocalPose()const {
				// __TODO__: Implement this crap! (Suspension will move the pose, but we should ignore that...)
				return SingleMaterialPhysXCollider::GetLocalPose();
			}

			void PhysXWheelCollider::SetLocalPose(const Matrix4& transform) {
				// __TODO__: Implement this crap! (Suspension will move the pose, but we should ignore that...)
				SingleMaterialPhysXCollider::SetLocalPose(transform);
			}
		}
	}
}
