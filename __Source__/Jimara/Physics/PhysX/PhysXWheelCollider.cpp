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
					const Reference<PhysXMaterial> defaultMaterial;
					physx::PxVehicleDrivableSurfaceToTireFrictionPairs* const  frictionPairs = nullptr;

					inline VehicleContext(
						PhysXConvexCollisionMesh* collisionShape, 
						PhysXMaterial* defaultMat,
						physx::PxVehicleDrivableSurfaceToTireFrictionPairs* pairs)
						: shape(collisionShape)
						, defaultMaterial(defaultMat)
						, frictionPairs(pairs) {
						assert(shape != nullptr);
						assert(defaultMaterial != nullptr);
						assert(frictionPairs != nullptr);
					}
					inline virtual ~VehicleContext() {
						if (frictionPairs != nullptr)
							frictionPairs->release();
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

									const Reference<PhysXMaterial> defaultMaterial = PhysXMaterial::Default(physx);
									if (defaultMaterial == nullptr)
										return fail("Could not get the default material! [File: ", __FILE__, "; Line: ", __LINE__, "]");

									if (!AddVehicleAPIReference(physx->operator ::physx::PxPhysics * ()))
										return fail("Failed to make sure VehicleAPI is initialized! [File: ", __FILE__, "; Line: ", __LINE__, "]");

									::physx::PxVehicleDrivableSurfaceToTireFrictionPairs* pairs = ::physx::PxVehicleDrivableSurfaceToTireFrictionPairs::allocate(1u, 1u);
									if (pairs == nullptr) {
										RemoveVehicleAPIReference();
										return fail("Failed to allocate PxVehicleDrivableSurfaceToTireFrictionPairs! [File: ", __FILE__, "; Line: ", __LINE__, "]");
									}
									{
										const physx::PxMaterial* material = *defaultMaterial;
										physx::PxVehicleDrivableSurfaceType driveableSurface;
										driveableSurface.mType = 0u;
										pairs->setup(1u, 1u, &material, &driveableSurface);
									}

									return Object::Instantiate<VehicleContext>(shape, defaultMaterial, pairs);
									});
							}
						};
						static Cache cache;
						return cache.GetOrCreate(instance);
					}
				};
#pragma endregion





				inline static const constexpr uint32_t FLAG_DIRTY = 1 << 0u;

				struct Data : public virtual Object {
					WheelSettings settings = {};
					PhysXReference<physx::PxShape> collisionShape = {};
					Matrix4 pose = Math::Identity();
				};

				struct Car;

				struct SymData : public virtual Object {
					// Sweeps:
					std::vector<physx::PxSweepQueryResult> sweepResults;
					std::vector<physx::PxSweepHit> sweepHits;
					physx::PxBatchQuery* sweepQuery = nullptr;
					
					// Collision:
					std::vector<int> collisionShapeIndices = {};

					// Wheels and drive:
					uint32_t wheelLimit = {};
					physx::PxVehicleWheelsSimData* wheelSymData = nullptr;
					physx::PxVehicleNoDrive* vehDrive = nullptr;

					// Wheel query results:
					std::vector<physx::PxWheelQueryResult> wheelQueryResults;

					inline virtual ~SymData() {
						if (vehDrive != nullptr)
							vehDrive->free();
						if (wheelSymData != nullptr)
							wheelSymData->free();
						if (sweepQuery != nullptr)
							sweepQuery->release();
					}
				};

				struct Car : public virtual ObjectCache<Reference<PhysXDynamicBody>>::StoredObject {
					ObjectSet<Data> wheels;
					Reference<VehicleContext> vehicleContext = {};
					Reference<SymData> symData = {};
					uint32_t flags = FLAG_DIRTY;

					inline PhysXDynamicBody* Body()const { return ObjectCacheKey(); }

					inline virtual ~Car() {
						assert(wheels.Size() <= 0u);
						symData = nullptr;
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

				
				inline static Reference<SymData> AllocateSymData(uint32_t wheelLimit, PhysXScene* scene) {
					Reference<SymData> data = Object::Instantiate<SymData>();
					assert(data != nullptr);

					auto fail = [&](const auto&... message) {
						scene->APIInstance()->Log()->Error("PhysXWheelCollider::Helpers::SymData4W::Allocate - ", message...);
						return nullptr;
					};

					// Sweeps:
					{
						data->sweepResults.resize(wheelLimit);
						data->sweepHits.resize(wheelLimit);
						physx::PxBatchQueryDesc desc(0u, wheelLimit, 0u);
						desc.queryMemory.userSweepResultBuffer = data->sweepResults.data();
						desc.queryMemory.userSweepTouchBuffer = data->sweepHits.data();
						desc.queryMemory.sweepTouchBufferSize = wheelLimit;
						data->sweepQuery = (*scene)->createBatchQuery(desc);
						if (data->sweepQuery == nullptr)
							return fail("Failed to allocate batch query! [File: ", __FILE__, "; Line: ", __LINE__, "]");
					}

					// Sym data:
					{
						data->wheelSymData = physx::PxVehicleWheelsSimData::allocate(wheelLimit);
						if (data->wheelSymData == nullptr)
							return fail("Failed to allocate wheel sym data! [File: ", __FILE__, "; Line: ", __LINE__, "]");
						data->wheelLimit = wheelLimit;
					}

					// Wheel query results:
					{
						data->wheelQueryResults.resize(wheelLimit);
					}

					return data;
				}

				static bool RefreshSymData(Car* car) {
					assert(car != nullptr);
					assert(car->Body() != nullptr);
					
					// No wheels, no sym:
					if (car->wheels.Size() <= 0u) {
						car->symData = nullptr;
						car->flags |= FLAG_DIRTY;
						return false;
					}

					// For the sake of simplicity, we will always recreate sym data if wheel count changes:
					uint32_t wheelLimit = (uint32_t)car->wheels.Size();
					wheelLimit = Math::Min(wheelLimit, uint32_t(PX_MAX_NB_WHEELS));
					if (car->symData != nullptr && car->symData->wheelLimit == wheelLimit) {
						return true;
					}

					// Warn if not all wheels can be accomodated:
					if (wheelLimit < car->wheels.Size())
						car->Body()->Scene()->APIInstance()->Log()->
						Warning("PhysXWheelCollider::Helpers::UpdateSymData - ",
							"Body has more wheels attached than PhysX allows (", PX_MAX_NB_WHEELS, ")! ",
							"Only a subset of the wheels will be active. [File: ", __FILE__, "; Line: ", __LINE__, "]");
					
					// Create sym-data:
					car->symData = AllocateSymData(wheelLimit, car->Body()->Scene());
					car->flags |= FLAG_DIRTY;
					return car->symData != nullptr;
				}

				static void UpdateCollisionShapeIndices(Car* car) {
					assert(car != nullptr);
					if (car->symData == nullptr)
						return;

					// Reset if collisionShapeIndices does not have an entry for each wheel:
					const size_t activeWheelCount = Math::Min(car->wheels.Size(), size_t(car->symData->wheelLimit));
					if (car->symData->collisionShapeIndices.size() != (activeWheelCount * 2u)) {
						car->symData->collisionShapeIndices.resize(activeWheelCount * 2u);
						for (size_t i = 0u; i < activeWheelCount; i++)
							car->symData->collisionShapeIndices[i] = -1;
						car->flags |= FLAG_DIRTY;

						car->Body()->Scene()->APIInstance()->Log()
							->Debug("PhysXWheelCollider::Helpers::UpdateCollisionShapeIndices - Collision Shape count dirty!");
					}

					// Save old indices and mark new ones as 'not found':
					for (size_t i = 0u; i < activeWheelCount; i++) {
						car->symData->collisionShapeIndices[i + activeWheelCount] = car->symData->collisionShapeIndices[i];
						car->symData->collisionShapeIndices[i] = -1;
					}

					// Iterate over shapes and find new indices:
					const uint32_t shapeCount = (*car->Body())->getNbShapes();
					for (uint32_t shapeId = 0u; shapeId < shapeCount; shapeId++) {
						physx::PxShape* shape = nullptr;
						(*car->Body())->getShapes(&shape, 1u, shapeId);

						// This cycle is like max 20 iterations, for maximum allowed wheel count; lookup table would have been worse:
						for (size_t i = 0u; i < activeWheelCount; i++) {
							if (shape != car->wheels[i]->collisionShape)
								continue;
							car->symData->collisionShapeIndices[i] = shapeId;
							break;
						}
					}
					
					// If we have a shape mismatch between old and new, we mark the state dirty:
					for (size_t i = 0u; i < activeWheelCount; i++)
						if (car->symData->collisionShapeIndices[i + activeWheelCount] != car->symData->collisionShapeIndices[i]) {
							car->flags |= FLAG_DIRTY;

							car->Body()->Scene()->APIInstance()->Log()
								->Debug("PhysXWheelCollider::Helpers::UpdateCollisionShapeIndices - Collision Shape indices dirty!");

							break;
						}
				}

				static void SetupCar(Car* car) {
					assert(car != nullptr);
					if (car->symData == nullptr)
						return;
					assert(car->wheels.Size() > 0u);
					assert(car->symData->wheelLimit <= car->wheels.Size());
					const physx::PxU32 wheelCount = static_cast<uint32_t>(car->symData->wheelLimit);
					
					// Wheels and tires:
					physx::PxVehicleWheelData pxWheels[PX_MAX_NB_WHEELS];
					physx::PxVehicleTireData pxTires[PX_MAX_NB_WHEELS];
					physx::PxVec3 pxWheelCenterOfMassOffsets[PX_MAX_NB_WHEELS];
					for (physx::PxU32 i = 0; i < wheelCount; i++)
					{
						Data* const wheelData = car->wheels[i].operator->();
						const WheelSettings& settings = wheelData->settings;

						// Wheel:
						{
							physx::PxVehicleWheelData& wheel = pxWheels[i];
							wheel.mMass = settings.mass;
							wheel.mMOI = 0.5f * settings.mass * settings.radius * settings.radius; // ??;
							wheel.mRadius = settings.radius;
							wheel.mWidth = settings.width;
							wheel.mDampingRate = settings.dampingRate;
							wheel.mMaxBrakeTorque = settings.maxBreakForce;
							wheel.mMaxHandBrakeTorque = settings.maxBreakForce; // __TODO__??;
							wheel.mMaxSteer = Math::Radians(settings.maxSteeringAngle);
							wheel.mToeAngle = 0.0f; // __TODO__???
						}

						// Tire:
						{
							physx::PxVehicleTireData& tire = pxTires[i];
							tire.mType = 0u; // ??;
						}

						// Offset
						{
							pxWheelCenterOfMassOffsets[i] = Translate(Vector3(wheelData->pose[3u]));
						}
					}


					// Compute the mass supported by each suspension spring:
					physx::PxF32 suspSprungMasses[PX_MAX_NB_WHEELS];
					const physx::PxVec3 chassisCMOffset = physx::PxVec3(0.0f, 0.0f, 0.0f);
					const float carMass = car->Body()->Mass();
					physx::PxVehicleComputeSprungMasses(
						wheelCount, pxWheelCenterOfMassOffsets, // Wheels
						chassisCMOffset, carMass, // Chasis
						1, // Gravity is Y by default. But not sure if this is the right value here.. 
						suspSprungMasses);


					// Suspensions and wheel geometry:
					physx::PxVehicleSuspensionData pxSuspensions[PX_MAX_NB_WHEELS];
					physx::PxVec3 suspTravelDirections[PX_MAX_NB_WHEELS];
					physx::PxVec3 wheelCentreCMOffsets[PX_MAX_NB_WHEELS];
					physx::PxVec3 suspForceAppCMOffsets[PX_MAX_NB_WHEELS];
					physx::PxVec3 tireForceAppCMOffsets[PX_MAX_NB_WHEELS];
					for (physx::PxU32 i = 0; i < wheelCount; i++)
					{
						Data* const wheelData = car->wheels[i];
						const WheelSettings& settings = wheelData->settings;
						const Vector3 suspensionDelta = Vector3(wheelData->pose * Vector4(settings.suspensionDelta, 0.0f));
						const float suspensionAmount = Math::Magnitude(suspensionDelta);
						const Vector3 suspensionDirection =
							(suspensionAmount < std::numeric_limits<float>::epsilon()) ? Math::Down() : (suspensionDelta / suspensionAmount);

						// Suspensions:
						{
							physx::PxVehicleSuspensionData& suspension = pxSuspensions[i];
							suspension.mMaxCompression = suspensionAmount; // ??
							suspension.mMaxDroop = suspensionAmount * settings.maxSuspensionDroop;
							suspension.mSpringStrength = settings.suspensionStrength;
							suspension.mSpringDamperRate = 2.0f * 0.4f * std::sqrt(suspension.mSpringStrength * suspension.mSprungMass); // ?? Don't fully get this one, but fine.
							suspension.mSprungMass = suspSprungMasses[i];

							suspension.mCamberAtRest = 0.0f;           // __TODO__??;
							suspension.mCamberAtMaxDroop = 0.0f;       // __TODO__??;
							suspension.mCamberAtMaxCompression = 0.0f; // __TODO__??;
						}

						// Geometry:
						{
							physx::PxVec3& suspensionDir = suspTravelDirections[i];
							suspensionDir = Translate(suspensionDirection);

							physx::PxVec3& wheelOffset = wheelCentreCMOffsets[i];
							wheelOffset = pxWheelCenterOfMassOffsets[i] - chassisCMOffset;
							
							suspForceAppCMOffsets[i] = wheelOffset + suspensionDir * suspensionAmount;
							tireForceAppCMOffsets[i] = suspForceAppCMOffsets[i]; // ??
						}
					}

					//Set up the filter data of the raycast that will be issued by each suspension.
					physx::PxFilterData qryFilterData;
					// setupNonDrivableSurface(qryFilterData); // __TODO__?..

					// Apply to wheel data:
					physx::PxVehicleWheelsSimData* const wheelsSimData = car->symData->wheelSymData;
					assert(wheelsSimData != nullptr);
					for (physx::PxU32 i = 0; i < wheelCount; i++)
					{
						wheelsSimData->setWheelData(i, pxWheels[i]);
						wheelsSimData->setTireData(i, pxTires[i]);
						wheelsSimData->setSuspensionData(i, pxSuspensions[i]);
						wheelsSimData->setSuspTravelDirection(i, suspTravelDirections[i]);
						wheelsSimData->setWheelCentreOffset(i, wheelCentreCMOffsets[i]);
						wheelsSimData->setSuspForceAppPointOffset(i, suspForceAppCMOffsets[i]);
						wheelsSimData->setTireForceAppPointOffset(i, tireForceAppCMOffsets[i]);
						wheelsSimData->setSceneQueryFilterData(i, qryFilterData);
						wheelsSimData->setWheelShapeMapping(i, car->symData->collisionShapeIndices[i]);
						wheelsSimData->enableWheel(i); // Just in case..
					}

					// Refresh drive:
					{
						if (car->symData->vehDrive != nullptr) {
							car->symData->vehDrive->free();
							car->symData->vehDrive = nullptr;
						}
						car->symData->vehDrive = physx::PxVehicleNoDrive::create(
							dynamic_cast<PhysXInstance*>(car->Body()->Scene()->APIInstance())->operator->(),
							car->Body()->operator->(),
							*wheelsSimData);
						if (car->symData->vehDrive == nullptr)
							car->Body()->Scene()->APIInstance()->Log()->Error("PhysXWheelCollider::Helpers::SetupCar - ",
								"Failed to create PxVehicleNoDrive! [File: ", __FILE__, "; Line: ", __LINE__, "]");
					}
				}


				static void UpdateCar(Car* car, float deltaTime) {
					assert(car != nullptr);
					auto carLock = PhysXScene::WriteLock(car->Body()->Scene());
					
					if (!RefreshSymData(car))
						return;

					UpdateCollisionShapeIndices(car);

					if ((car->flags & FLAG_DIRTY) != 0) {

						// Log car settings:
						{
							std::stringstream stream;
							stream << "Setting up car:" << std::endl << std::endl;
							for (size_t i = 0u; i < car->wheels.Size(); i++) {
								const Data* wheel = car->wheels[i];
								stream <<
									" Wheel " << i << ":" << std::endl <<
									"   Shape: R=" << wheel->settings.radius << "; W=" << wheel->settings.width << "." << std::endl <<
									"   Suspension: Delta=" << wheel->settings.suspensionDelta << "; Str=" << wheel->settings.suspensionStrength << "." << std::endl <<
									"   Limits: MaxTorque=" << wheel->settings.maxTorque << "." << std::endl << std::endl;
							}
							car->Body()->Scene()->APIInstance()->Log()->Info(stream.str());
						}

						SetupCar(car);

						assert(car->symData != nullptr);
						if (car->symData->vehDrive == nullptr)
							return;
						car->symData->vehDrive->setToRestState();
						
						// __TODO__: Reset car, probably..
						car->flags &= ~FLAG_DIRTY;
					}


					assert(car->symData != nullptr);
					assert(car->symData->vehDrive != nullptr);
					

					// Sweeps and updates:
					physx::PxVehicleWheels* wheels = car->symData->vehDrive;
					physx::PxVehicleSuspensionSweeps(car->symData->sweepQuery, 1u, &wheels,
						static_cast<uint32_t>(car->symData->sweepResults.size()), car->symData->sweepResults.data(), static_cast<physx::PxU16>(1u));
					physx::PxVehicleWheelQueryResult wheelQueryResult;
					{
						wheelQueryResult.wheelQueryResults = car->symData->wheelQueryResults.data();
						wheelQueryResult.nbWheelQueryResults = static_cast<uint32_t>(car->symData->wheelQueryResults.size());
					}
					physx::PxVehicleUpdates(deltaTime,
						Translate(car->Body()->Scene()->Gravity()),
						*car->vehicleContext->frictionPairs,
						1u, &wheels,
						&wheelQueryResult);


					// __TODO__: Pose wheels?
				}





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
					return PhysXScene::WriteLock(GetCar(self)->Body()->Scene());
				}

				inline static bool ActivateWheel(const PhysXWheelCollider* self) {
					Car* const car = GetCar(self);
					assert(car != nullptr);
					Data* const wheel = GetData(self);
					assert(wheel != nullptr);
					auto carLock = CarLock(self);

					const bool added = car->wheels.Add(wheel);
					if (added)
						car->flags |= FLAG_DIRTY;
					if (added && car->wheels.Size() == 1u) {
						// Subscribe to pre-update of the scene:
						car->symData = nullptr;
						car->Body()->Scene()->OnPreSimulate() += Callback(&Helpers::UpdateCar, car);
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
					if (removed)
						car->flags |= FLAG_DIRTY;
					if (removed && car->wheels.Size() <= 0u) {
						// Unsubscribe from pre-update of the scene:
						car->Body()->Scene()->OnPreSimulate() -= Callback(&Helpers::UpdateCar, car);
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
				assert(Helpers::GetData(this)->pose == Math::Identity());
				SingleMaterialPhysXCollider::SetLocalPose(Helpers::GetData(this)->pose);
			}

			PhysXWheelCollider::~PhysXWheelCollider() {
				Helpers::DeactivateWheel(this);
			}

			Reference<PhysXWheelCollider> PhysXWheelCollider::Create(
				PhysXDynamicBody* body,
				const WheelSettings& settings, PhysicsMaterial* material,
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
				data->settings = settings;
				assert(data != nullptr);

				// Material:
				Reference<PhysXMaterial> apiMaterial = dynamic_cast<PhysXMaterial*>(material);
				if (apiMaterial == nullptr)
					apiMaterial = car->vehicleContext->defaultMaterial;
				if (apiMaterial == nullptr)
					return fail("Failed to resolve the material! [File: ", __FILE__, "; Line: ", __LINE__, "]");

				// Collision shape:
				physx::PxShape* collisionShape = (*dynamic_cast<PhysXInstance*>(body->Scene()->APIInstance()))->createShape(
					physx::PxConvexMeshGeometry(
						car->vehicleContext->shape->PhysXMesh(), 
						physx::PxMeshScale(Translate(Vector3(settings.width, settings.radius, settings.radius)))),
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

			WheelSettings PhysXWheelCollider::Settings()const {
				auto lock = Helpers::CarLock(this);
				return Helpers::GetData(this)->settings;
			}

			void PhysXWheelCollider::Configure(const WheelSettings& settings) {
				auto lock = Helpers::CarLock(this);
				WheelSettings& curSettings = Helpers::GetData(this)->settings;

				// Exit if settings are intact:
				if (settings == curSettings)
					return;
				
				// Update shape:
				{
					PhysXScene::WriteLock sceneLock(Body()->Scene());
					PhysXCollider::Shape()->setGeometry(physx::PxConvexMeshGeometry(
						Helpers::GetCar(this)->vehicleContext->shape->PhysXMesh(),
						physx::PxMeshScale(Translate(Vector3(settings.width, settings.radius, settings.radius)))));
				}
				curSettings = settings;

				// Mark dirty:
				Helpers::GetCar(this)->flags |= Helpers::FLAG_DIRTY;


				Helpers::GetCar(this)->Body()->Scene()->APIInstance()->Log()
					->Debug("PhysXWheelCollider::Configure - Settings dirty!");
			}

			Matrix4 PhysXWheelCollider::DiskPose()const {
				// __TODO__: Implement this crap!
				return Math::Identity();
			}

			void PhysXWheelCollider::SetActive(bool active) {
				auto lock = Helpers::CarLock(this);
				if (Active() == active)
					return;
				if (active)
					Helpers::ActivateWheel(this);
				else Helpers::DeactivateWheel(this);
				SingleMaterialPhysXCollider::SetActive(active);

				Helpers::GetCar(this)->Body()->Scene()->APIInstance()->Log()
					->Debug("PhysXWheelCollider::SetActive - Active state dirty!");
			}

			Matrix4 PhysXWheelCollider::GetLocalPose()const {
				// Suspension will move the pose, but we should ignore that...
				return Helpers::GetData(this)->pose;
			}

			void PhysXWheelCollider::SetLocalPose(const Matrix4& transform) {
				Matrix4& pose = Helpers::GetData(this)->pose;
				if (transform == pose)
					return;

				// Update and mark dirty:
				pose = transform;
				SingleMaterialPhysXCollider::SetLocalPose(pose);
				Helpers::GetCar(this)->flags |= Helpers::FLAG_DIRTY;
				Helpers::GetCar(this)->Body()->Scene()->APIInstance()->Log()
					->Debug("PhysXWheelCollider::SetLocalPose - Position dirty!");
			}
		}
	}
}
