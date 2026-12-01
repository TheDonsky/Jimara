#include "PhysXWheelCollider.h"
#include "../../Core/Collections/ObjectSet.h"
#include "../../Data/Geometry/MeshGenerator.h"
#include "../../Data/Geometry/MeshModifiers.h"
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
									static const Reference<TriMesh> mesh = ModifyMesh::Transform(
										GenerateMesh::Tri::Cylinder(Vector3(0.0f, 0.0f, 0.0f), 1.0f, 1.0f, 24u, "Wheel"),
										Math::MatrixFromEulerAngles(Vector3(0.0f, 0.0f, 90.0f)));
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
					PhysXReference<physx::PxShape> collisionShape = {};
				};

				struct Car : public virtual ObjectCache<Reference<PhysXDynamicBody>>::StoredObject {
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

				inline static PhysXScene::WriteLock CarLock(const PhysXWheelCollider* self) {
					return PhysXScene::WriteLock(GetCar(self)->ObjectCacheKey()->Scene());
				}

				inline static bool ActivateWheel(const PhysXWheelCollider* self) {
					Car* const car = GetCar(self);
					assert(car != nullptr);
					Data* const wheel = GetData(self);
					assert(wheel != nullptr);
					auto carLock = CarLock(self);

					const bool added = car->wheels.Add(wheel);
					if (added && car->wheels.Size() == 1u) {
						// __TODO__: Subscribe to pre-update of the scene.
					}
					return added;
				}

				inline static bool DeactivateWheel(const PhysXWheelCollider* self) {
					Car* const car = GetCar(self);
					assert(car != nullptr);
					Data* const wheel = GetData(self);
					assert(wheel != nullptr);
					auto carLock = CarLock(self);

					const bool removed = car->wheels.Remove(wheel);
					if (removed && car->wheels.Size() <= 0u) {
						// __TODO__: Unsubscribe to pre-update of the scene.
					}
					return removed;
				}
			};



			PhysXWheelCollider::PhysXWheelCollider(
				EventListener* listener,
				Object* car, Object* data,
				PhysXMaterial* material,
				bool active)
				: PhysicsCollider(listener)
				, PhysXCollider(
					dynamic_cast<Helpers::Car*>(car)->ObjectCacheKey(),
					dynamic_cast<Helpers::Data*>(data)->collisionShape,
					listener, 
					active)
				, SingleMaterialPhysXCollider(
					dynamic_cast<Helpers::Car*>(car)->ObjectCacheKey(),
					dynamic_cast<Helpers::Data*>(data)->collisionShape,
					material,
					listener,
					active)
				, m_car(dynamic_cast<Helpers::Car*>(car))
				, m_data(dynamic_cast<Helpers::Data*>(data)) {

				assert(active == Active());
				if (active)
					Helpers::ActivateWheel(this);
			}

			PhysXWheelCollider::~PhysXWheelCollider() {
				Helpers::DeactivateWheel(this);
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

				// Warn about the implementation being incomplete..
				body->Scene()->APIInstance()->Log()->Warning("PhysXWheelCollider::Create - ",
					"Wheel colliders are not yet fully implemented and are not ready to be used in real projects just yet! ",
					"[File: ", __FILE__, "; Line: ", __LINE__, "]");

				// Create data:
				const Reference<Helpers::Data> data = Object::Instantiate<Helpers::Data>();
				assert(data != nullptr);

				// Material:
				Reference<PhysXMaterial> apiMaterial = dynamic_cast<PhysXMaterial*>(material);
				if (apiMaterial == nullptr) apiMaterial = PhysXMaterial::Default(dynamic_cast<PhysXInstance*>(body->Scene()->APIInstance()));
				if (apiMaterial == nullptr)
					return fail("Failed to resolve the material! [File: ", __FILE__, "; Line: ", __LINE__, "]");

				// Collision shape:
				physx::PxShape* collisionShape = (*dynamic_cast<PhysXInstance*>(body->Scene()->APIInstance()))->createShape(
					physx::PxConvexMeshGeometry(
						car->vehicleContext->shape->PhysXMesh(), 
						physx::PxMeshScale(Translate(Vector3(shape.width, shape.radius, shape.radius)))),
					*(*apiMaterial), true);
				if (collisionShape == nullptr)
					return fail("Failed to collision shape for the wheel! [File: ", __FILE__, "; Line: ", __LINE__, "]");
				data->collisionShape = collisionShape;

				// Create the wheel:
				const Reference<PhysXWheelCollider> collider = new PhysXWheelCollider(listener, car, data, apiMaterial, enabled);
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
				WheelShape& curShape = Helpers::GetData(this)->shape;
				if (curShape.radius != shape.radius || curShape.width != shape.width) {
					PhysXScene::WriteLock sceneLock(Body()->Scene());
					PhysXCollider::Shape()->setGeometry(physx::PxConvexMeshGeometry(
						Helpers::GetCar(this)->vehicleContext->shape->PhysXMesh(),
						physx::PxMeshScale(Translate(Vector3(shape.width, shape.radius, shape.radius)))));
				}
				curShape = shape;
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

			float PhysXWheelCollider::SuspensionDrop()const {
				// __TODO__: Implement this crap!
				return 0.0f;
			}

			void PhysXWheelCollider::SetActive(bool active) {
				auto lock = Helpers::CarLock(this);
				if (Active() == active)
					return;
				if (active)
					Helpers::ActivateWheel(this);
				else Helpers::DeactivateWheel(this);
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
