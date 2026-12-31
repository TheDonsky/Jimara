#include "PhysXWheelCollider.h"
#include "../../Core/Collections/ObjectSet.h"
#include "../../Data/Geometry/MeshGenerator.h"
#include "../../Data/Geometry/MeshModifiers.h"
#include "PhysXConvexCollisionMesh.h"

// Just in case we want to see when the vehicle gets reinitialized, we can turn a bunch of debug logs on with this.
#define JIMARA_PHYSX_WHEEL_COLLIDER_LOG_DIRTY_STATE false

// For some reason, sweeps allow wheels to fall through when compressed, while raycasts are stable:
#define JIMARA_PHYSX_WHEEL_COLLIDER_USE_SWEEPS false 

// Per-vehicle friction pairs allows for frictionMultiplier to work as intended. 
// In case we have any issues down the line, here's a switch for a global one:
#define JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS false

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
#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
					physx::PxVehicleDrivableSurfaceToTireFrictionPairs* const  frictionPairs = nullptr;
#endif
					const Reference<PhysXMaterial> defaultMaterial;

					inline VehicleContext(
						PhysXConvexCollisionMesh* collisionShape,
#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
						physx::PxVehicleDrivableSurfaceToTireFrictionPairs* pairs,
#endif
						PhysXMaterial* defaultMat)
						: shape(collisionShape)
#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
						, frictionPairs(pairs)
#endif
						, defaultMaterial(defaultMat) {
						assert(shape != nullptr);
#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
						assert(frictionPairs != nullptr);
#endif
						assert(defaultMaterial != nullptr);
					}
					inline virtual ~VehicleContext() {
#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
						if (frictionPairs != nullptr)
							frictionPairs->release();
#endif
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

#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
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
										// Let us artificially increase the friction for now, to make slipping unlikely:
										pairs->setTypePairFriction(0u, 0u, 1.75f);
									}
#endif

									return Object::Instantiate<VehicleContext>(
										shape,
#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
										pairs, 
#endif
										defaultMaterial);
									});
							}
						};
						static Cache cache;
						return cache.GetOrCreate(instance);
					}
				};
#pragma endregion





				inline static const constexpr uint32_t FLAG_DIRTY = 1 << 0u;
				inline static const constexpr uint32_t FLAG_WAKE_UP_NEEDED = 1 << 1u;

				struct Data : public virtual Object {
					WheelSettings settings = {};
					PhysXReference<physx::PxShape> collisionShape = {};
					SpinLock poseLock;
					Matrix4 pose = Math::Identity();
					Matrix4 diskPose = Math::Identity();
					std::atomic<float> brakeTorque = 0.0f;
					std::atomic<float> driveTorque = 0.0f;
					std::atomic<float> steeringAngle = 0.0f;
				};

				struct Car;

				struct SymData : public virtual Object {
					// Sweeps:
#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_SWEEPS
					std::vector<physx::PxSweepQueryResult> queryResults;
					std::vector<physx::PxSweepHit> queryHits;
#else
					std::vector<physx::PxRaycastQueryResult> queryResults;
					std::vector<physx::PxRaycastHit> queryHits;
#endif
					physx::PxBatchQuery* suspensionQuery = nullptr;
					
					// Collision and mass:
					std::vector<int> collisionShapeIndices = {};
					float carMass = 1.0f;

					// Wheels and drive:
					uint32_t wheelLimit = {};
					physx::PxVehicleWheelsSimData* wheelSymData = nullptr;
					physx::PxVehicleNoDrive* vehDrive = nullptr;

					// Wheel query results:
					std::vector<physx::PxWheelQueryResult> wheelQueryResults;

#if !JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
					physx::PxVehicleDrivableSurfaceToTireFrictionPairs* frictionPairs = nullptr;
#endif

					inline virtual ~SymData() {
						if (vehDrive != nullptr)
							vehDrive->free();
						if (wheelSymData != nullptr)
							wheelSymData->free();
						if (suspensionQuery != nullptr)
							suspensionQuery->release();
#if !JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
						if (frictionPairs != nullptr)
							frictionPairs->release();
#endif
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

				
				inline static physx::PxQueryHitType::Enum PreFilterShader(
					physx::PxFilterData queryFilterData, physx::PxFilterData objectFilterData,
					const void* constantBlock, physx::PxU32 constantBlockSize,
					physx::PxHitFlags& hitFlags) {
					Unused(queryFilterData);
					Unused(hitFlags);

					PhysXCollider* collider = PhysXCollider::GetCollider(objectFilterData);
					if (collider == nullptr)
						return physx::PxQueryHitType::eNONE;

					const Car* car = reinterpret_cast<const Car*>(constantBlock);
					if (collider->Body() == car->Body())
						return physx::PxQueryHitType::eNONE;

					return physx::PxQueryHitType::eBLOCK;
				}

				inline static Reference<SymData> AllocateSymData(uint32_t wheelLimit, Car* car) {
					Reference<SymData> data = Object::Instantiate<SymData>();
					assert(data != nullptr);

					auto fail = [&](const auto&... message) {
						car->Body()->Scene()->APIInstance()->Log()->Error("PhysXWheelCollider::Helpers::SymData4W::Allocate - ", message...);
						return nullptr;
					};

					// Sweeps:
					{
						data->queryResults.resize(wheelLimit);
						data->queryHits.resize(wheelLimit);

#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_SWEEPS
						physx::PxBatchQueryDesc desc(0u, wheelLimit, 0u);
						desc.queryMemory.userSweepResultBuffer = data->queryResults.data();
						desc.queryMemory.userSweepTouchBuffer = data->queryHits.data();
						desc.queryMemory.sweepTouchBufferSize = wheelLimit;
#else
						physx::PxBatchQueryDesc desc(wheelLimit, 0u, 0u);
						desc.queryMemory.userRaycastResultBuffer = data->queryResults.data();
						desc.queryMemory.userRaycastTouchBuffer = data->queryHits.data();
						desc.queryMemory.raycastTouchBufferSize = wheelLimit;
#endif
						
						desc.filterShaderData = reinterpret_cast<void*>(car);
						desc.filterShaderDataSize = sizeof(Car);
						desc.preFilterShader = Helpers::PreFilterShader;
						
						data->suspensionQuery = (*car->Body()->Scene())->createBatchQuery(desc);
						if (data->suspensionQuery == nullptr)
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

#if !JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
					// Friction pairs:
					{
						data->frictionPairs = ::physx::PxVehicleDrivableSurfaceToTireFrictionPairs::allocate(wheelLimit, 1u);
						if (data->frictionPairs == nullptr)
							return fail("Failed to allocate PxVehicleDrivableSurfaceToTireFrictionPairs! [File: ", __FILE__, "; Line: ", __LINE__, "]");

						const physx::PxMaterial* material = car->vehicleContext->defaultMaterial->operator->();
						physx::PxVehicleDrivableSurfaceType driveableSurface;
						driveableSurface.mType = 0u;
						data->frictionPairs->setup(wheelLimit, 1u, &material, &driveableSurface);
					}
#endif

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
					car->symData = AllocateSymData(wheelLimit, car);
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

#if JIMARA_PHYSX_WHEEL_COLLIDER_LOG_DIRTY_STATE
						car->Body()->Scene()->APIInstance()->Log()
							->Debug("PhysXWheelCollider::Helpers::UpdateCollisionShapeIndices - Collision Shape count dirty!");
#endif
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

#if JIMARA_PHYSX_WHEEL_COLLIDER_LOG_DIRTY_STATE
							car->Body()->Scene()->APIInstance()->Log()
								->Debug("PhysXWheelCollider::Helpers::UpdateCollisionShapeIndices - Collision Shape indices dirty!");
#endif

							break;
						}
				}

				static void UpdateCarMass(Car* car) {
					assert(car != nullptr);
					if (car->symData == nullptr)
						return;
					assert(car->Body() != nullptr);
					const float curMass = car->Body()->Mass();
					if (car->symData->carMass == curMass)
						return;
					car->symData->carMass = curMass;
					car->flags |= FLAG_DIRTY;

#if JIMARA_PHYSX_WHEEL_COLLIDER_LOG_DIRTY_STATE
					car->Body()->Scene()->APIInstance()->Log()
						->Debug("PhysXWheelCollider::Helpers::UpdateCarMass - Car mass dirty!");
#endif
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
							wheel.mMass = std::abs(settings.mass);
							wheel.mMOI = std::abs(0.5f * settings.mass * settings.radius * settings.radius); // ??;
							wheel.mRadius = std::abs(settings.radius);
							wheel.mWidth = std::abs(settings.width);
							wheel.mDampingRate = std::abs(settings.dampingRate);
							wheel.mMaxBrakeTorque = 0.0f; // PxVehicleNoDrive does not need this.
							wheel.mMaxHandBrakeTorque = 0.0f; // PxVehicleNoDrive does not need this.
							wheel.mMaxSteer = 0.0f; // PxVehicleNoDrive does not need this.
							wheel.mToeAngle = 0.0f; // __TODO__???
						}

						// Tire:
						{
							physx::PxVehicleTireData& tire = pxTires[i];
							tire.mType =
#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
								0u;
#else
								i;
#endif
							tire.mLatStiffY = std::abs(settings.lateralStiffness) * 16.0f;
							tire.mLatStiffX = std::abs(settings.lateralStiffnessSaturationLoad);
							tire.mLongitudinalStiffnessPerUnitGravity = std::abs(car->symData->carMass * settings.longitudinalStiffness);
						}

						// Offset
						{
							const Vector3 suspensionDelta = Vector3(wheelData->pose * Vector4(settings.suspensionDelta, 0.0f));
							pxWheelCenterOfMassOffsets[i] = Translate(Vector3(wheelData->pose[3u]) + suspensionDelta);
						}
					}


					// Compute the mass supported by each suspension spring:
					physx::PxF32 suspSprungMasses[PX_MAX_NB_WHEELS];
					const physx::PxVec3 chassisCMOffset = physx::PxVec3(0.0f, 0.0f, 0.0f);
					physx::PxVehicleComputeSprungMasses(
						wheelCount, pxWheelCenterOfMassOffsets, // Wheels
						chassisCMOffset, car->symData->carMass, // Chasis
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
							suspension.mSprungMass = suspSprungMasses[i];
							suspension.mSpringDamperRate = 2.0f * 0.4f * std::sqrt(suspension.mSpringStrength * suspension.mSprungMass); // ?? Don't fully get this one, but fine.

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
							
							suspForceAppCMOffsets[i] = wheelOffset;// -(suspensionDir * suspensionAmount);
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
					UpdateCarMass(car);

					if ((car->flags & FLAG_DIRTY) != 0) {

#if JIMARA_PHYSX_WHEEL_COLLIDER_LOG_DIRTY_STATE
						// Log car settings:
						{
							std::stringstream stream;
							stream << "Setting up car:" << std::endl << std::endl;
							for (size_t i = 0u; i < car->wheels.Size(); i++) {
								const Data* wheel = car->wheels[i];
								stream <<
									" Wheel " << i << ":" << std::endl <<
									"   Disk: R=" << wheel->settings.radius << "; W=" << wheel->settings.width << "; M=" << wheel->settings.mass << "." << std::endl <<
									"   Suspension: " <<
										"Delta=" << wheel->settings.suspensionDelta << "; " <<
										"Str=" << wheel->settings.suspensionStrength << "; " <<
										"Droop=" << wheel->settings.maxSuspensionDroop << "; " <<
										"DampRate=" << wheel->settings.dampingRate << "." << std::endl << std::endl;
							}
							car->Body()->Scene()->APIInstance()->Log()->Debug(stream.str());
						}
#endif

						SetupCar(car);

						assert(car->symData != nullptr);
						if (car->symData->vehDrive == nullptr)
							return;
						car->symData->vehDrive->setToRestState();
						
						car->flags &= ~FLAG_DIRTY;
					}


					assert(car->symData != nullptr);
					assert(car->symData->vehDrive != nullptr);


					// Wake up if needed:
					if ((car->flags & FLAG_WAKE_UP_NEEDED) != 0u) {
						car->Body()->operator->()->wakeUp();
						car->flags &= ~FLAG_WAKE_UP_NEEDED;
					}

					
					// Update drive parameters:
					assert(car->symData->wheelLimit <= car->wheels.Size());
					for (uint32_t i = 0u; i < car->symData->wheelLimit; i++) {
						Data* data = car->wheels[i];
						car->symData->vehDrive->setBrakeTorque(i, data->brakeTorque);
						car->symData->vehDrive->setDriveTorque(i, data->driveTorque);
						car->symData->vehDrive->setSteerAngle(i, Math::Radians(data->steeringAngle));
					}

					// Query:
					physx::PxVehicleWheels* wheels = car->symData->vehDrive;
#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_SWEEPS
					physx::PxVehicleSuspensionSweeps(car->symData->suspensionQuery, 1u, &wheels,
						static_cast<uint32_t>(car->symData->queryResults.size()), car->symData->queryResults.data(), static_cast<physx::PxU16>(1u));
#else
					physx::PxVehicleSuspensionRaycasts(car->symData->suspensionQuery, 1u, &wheels,
						static_cast<uint32_t>(car->symData->queryResults.size()), car->symData->queryResults.data());
#endif
	

#if !JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
					// Update friction pairs based on what is touched:
					assert(car->symData->queryResults.size() >= car->symData->wheelLimit);
					assert(car->symData->frictionPairs != nullptr);
					for (uint32_t i = 0u; i < car->symData->wheelLimit; i++) {
						const auto& result = car->symData->queryResults[i];
						if (!result.hasBlock)
							continue;
						if (result.block.shape == nullptr)
							continue;
						const physx::PxMaterial* const material = result.block.shape->getMaterialFromInternalFaceIndex(result.block.faceIndex);
						if (material == nullptr)
							continue;
						const float staticFriction = material->getStaticFriction();
						const float dynamicFriction = material->getDynamicFriction();
						const float matFriction = Math::Max(staticFriction, dynamicFriction);
						const float frictionScale = car->wheels[i]->settings.frictionMultiplier;
						const float friction = matFriction * frictionScale;
						car->symData->frictionPairs->setTypePairFriction(0u, i, friction);
					}
#endif

					// __TODO__: Wake up the actor if query result changes while it's sleeping?


					// Update:
					physx::PxVehicleWheelQueryResult wheelQueryResult;
					{
						wheelQueryResult.wheelQueryResults = car->symData->wheelQueryResults.data();
						wheelQueryResult.nbWheelQueryResults = static_cast<uint32_t>(car->symData->wheelQueryResults.size());
					}
					physx::PxVehicleUpdates(deltaTime,
						Translate(car->Body()->Scene()->Gravity()),
#if JIMARA_PHYSX_WHEEL_COLLIDER_USE_GLOBAL_FRICTION_PAIRS
						*car->vehicleContext->frictionPairs,
#else
						*car->symData->frictionPairs,
#endif
						1u, &wheels,
						&wheelQueryResult);

					// Update disk poses:
					for (size_t i = 0u; i < car->wheels.Size(); i++) {
						Data* data = car->wheels[i];
						const Matrix4 pose = Translate(data->collisionShape->getLocalPose());
						// data->pose is always changed both under poseLock and carLock, so we do not need mutual exclusion either here or during vehicle setup.
						const Matrix4 localPose = Math::Inverse(data->pose) * pose;
						
						// We can only update suspended disk pose under a lock:
						std::unique_lock<decltype(data->poseLock)> poseLock(data->poseLock);
						data->diskPose = localPose;
					}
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

#if JIMARA_PHYSX_WHEEL_COLLIDER_LOG_DIRTY_STATE
				Helpers::GetCar(this)->Body()->Scene()->APIInstance()->Log()
					->Debug("PhysXWheelCollider::Configure - Settings dirty!");
#endif
			}

			float PhysXWheelCollider::BrakeTorque()const {
				return Helpers::GetData(this)->brakeTorque;
			}

			void PhysXWheelCollider::SetBrakeTorque(float torque) {
				if (Helpers::GetData(this)->brakeTorque.exchange(torque) != torque) {
					auto lock = Helpers::CarLock(this);
					Helpers::GetCar(this)->flags |= Helpers::FLAG_WAKE_UP_NEEDED;
				}
			}

			float PhysXWheelCollider::DriveTorque()const {
				return Helpers::GetData(this)->driveTorque;
			}

			void PhysXWheelCollider::SetDriveTorque(float torque) {
				if (Helpers::GetData(this)->driveTorque.exchange(torque) != torque) {
					auto lock = Helpers::CarLock(this);
					Helpers::GetCar(this)->flags |= Helpers::FLAG_WAKE_UP_NEEDED;
				}
			}

			float PhysXWheelCollider::SteeringAngle()const {
				return Helpers::GetData(this)->steeringAngle;
			}

			void PhysXWheelCollider::SetSteeringAngle(float angle) {
				if (Helpers::GetData(this)->steeringAngle.exchange(angle) != angle) {
					auto lock = Helpers::CarLock(this);
					Helpers::GetCar(this)->flags |= Helpers::FLAG_WAKE_UP_NEEDED;
				}
			}

			Matrix4 PhysXWheelCollider::DiskPose()const {
				auto* data = Helpers::GetData(this);
				Matrix4 res = {};
				{
					std::unique_lock<decltype(data->poseLock)> lock(data->poseLock);
					res = data->diskPose;
				}
				return res;
			}

			void PhysXWheelCollider::SetActive(bool active) {
				auto lock = Helpers::CarLock(this);
				if (Active() == active)
					return;
				if (active)
					Helpers::ActivateWheel(this);
				else Helpers::DeactivateWheel(this);
				SingleMaterialPhysXCollider::SetActive(active);

#if JIMARA_PHYSX_WHEEL_COLLIDER_LOG_DIRTY_STATE
				Helpers::GetCar(this)->Body()->Scene()->APIInstance()->Log()
					->Debug("PhysXWheelCollider::SetActive - Active state dirty!");
#endif
			}

			Matrix4 PhysXWheelCollider::GetLocalPose()const {
				auto* data = Helpers::GetData(this);
				Matrix4 res = {};
				{
					std::unique_lock<decltype(data->poseLock)> diskLock(data->poseLock);
					res = data->pose;
				}
				return res;
			}

			void PhysXWheelCollider::SetLocalPose(const Matrix4& transform) {
				auto* data = Helpers::GetData(this);
				auto lock = Helpers::CarLock(this);
				Matrix4& pose = data->pose;
				if (transform == pose)
					return;

				// Update and mark dirty:
				{
					std::unique_lock<decltype(data->poseLock)> diskLock(data->poseLock);
					pose = transform;
					data->diskPose = Math::Identity();
				}
				SingleMaterialPhysXCollider::SetLocalPose(pose);
				Helpers::GetCar(this)->flags |= Helpers::FLAG_DIRTY;

#if JIMARA_PHYSX_WHEEL_COLLIDER_LOG_DIRTY_STATE
				Helpers::GetCar(this)->Body()->Scene()->APIInstance()->Log()
					->Debug("PhysXWheelCollider::SetLocalPose - Position dirty!");
#endif
			}
		}
	}
}
