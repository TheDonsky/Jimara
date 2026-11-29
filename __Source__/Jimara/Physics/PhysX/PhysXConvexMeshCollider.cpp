#include "PhysXConvexMeshCollider.h"
#include "../../Math/Helpers.h"
#include "../../Core/Collections/ObjectCache.h"

namespace Jimara {
	namespace Physics {
		namespace PhysX {
			Reference<PhysXConvexMeshCollider> PhysXConvexMeshCollider::Create(
				PhysXBody* body, const ConvexMeshShape& geometry, PhysicsMaterial* material, PhysicsCollider::EventListener* listener, bool active) {

				PhysXInstance* instance = dynamic_cast<PhysXInstance*>(body->Scene()->APIInstance());

				if (geometry.mesh == nullptr) {
					instance->Log()->Error("PhysXMeshCollider::Create - Mesh can not be nullptr!");
					return nullptr;
				}

				Reference<PhysXMaterial> apiMaterial = dynamic_cast<PhysXMaterial*>(material);
				if (apiMaterial == nullptr) apiMaterial = PhysXMaterial::Default(instance);
				if (apiMaterial == nullptr) {
					instance->Log()->Fatal("PhysXMeshCollider::Create - Failed to resolve the material!");
					return nullptr;
				}

				// To make sure we don't have accidental fuck ups...
				TriMesh::Reader reader(geometry.mesh->Mesh());

				Reference<const PhysXConvexCollisionMesh> mesh = geometry.mesh;
				if (mesh == nullptr) {
					instance->Log()->Error("PhysXMeshCollider::Create - Failed get physics convex mesh!");
					return nullptr;
				}

				PhysXReference<physx::PxConvexMesh> physXMesh = mesh->PhysXMesh();
				if (physXMesh == nullptr) {
					instance->Log()->Fatal("PhysXMeshCollider::Create - Failed get physX convex mesh!");
					return nullptr;
				}

				physx::PxShape* shape = (*instance)->createShape(physx::PxConvexMeshGeometry(physXMesh, physx::PxMeshScale(Translate(geometry.scale))), *(*apiMaterial), true);
				if (shape == nullptr) {
					instance->Log()->Error("PhysXMeshCollider::Create - Failed to create shape!");
					return nullptr;
				}
				Reference<PhysXConvexMeshCollider> collider = new PhysXConvexMeshCollider(body, shape, apiMaterial, listener, active, mesh, geometry, physXMesh);
				collider->ReleaseRef();
				return collider;
			}

			void PhysXConvexMeshCollider::Update(const ConvexMeshShape& newShape) {
				if (newShape.mesh == nullptr) {
					Body()->Scene()->APIInstance()->Log()->Error("PhysXMeshCollider::Update - Mesh can not be nullptr!");
					return;
				}
				std::unique_lock<std::mutex> lock(m_lock);
				TriMesh::Reader reader(newShape.mesh->Mesh());

				if (m_shapeObject != newShape.mesh) {
					Reference<const PhysXConvexCollisionMesh> mesh = newShape.mesh;
					if (mesh == nullptr) {
						Body()->Scene()->APIInstance()->Log()->Fatal("PhysXMeshCollider::Update - Failed get physics mesh!");
						return;
					}

					PhysXReference<physx::PxConvexMesh> physXMesh = mesh->PhysXMesh();
					if (physXMesh == nullptr) {
						Body()->Scene()->APIInstance()->Log()->Fatal("PhysXMeshCollider::Update - Failed get physX convex mesh!");
						return;
					}

					SetShapeObject(mesh);

					m_convexMesh = physXMesh;
				}
				else if (m_scale == newShape.scale) return;
				m_scale = newShape.scale;
				PhysXScene::WriteLock sceneLock(Body()->Scene());
				Shape()->setGeometry(physx::PxConvexMeshGeometry(m_convexMesh, physx::PxMeshScale(Translate(m_scale))));
			}

			PhysXConvexMeshCollider::PhysXConvexMeshCollider(
				PhysXBody* body, physx::PxShape* shape, PhysXMaterial* material, PhysicsCollider::EventListener* listener, bool active,
				const PhysXConvexCollisionMesh* shapeObject, const ConvexMeshShape& mesh, physx::PxConvexMesh* physMesh)
				: PhysicsCollider(listener), PhysXCollider(body, shape, listener, active), SingleMaterialPhysXCollider(body, shape, material, listener, active)
				, m_convexMesh(physMesh), m_scale(mesh.scale) {
				SetShapeObject(shapeObject);
			}

			PhysXConvexMeshCollider::~PhysXConvexMeshCollider() {
				std::unique_lock<std::mutex> lock(m_lock);
				SetShapeObject(nullptr);
			}

			void PhysXConvexMeshCollider::SetShapeObject(const PhysXConvexCollisionMesh* shapeObject) {
				if (m_shapeObject == shapeObject) return;
				Callback onDirty(&PhysXConvexMeshCollider::ShapeDirty, this);
				if (m_shapeObject != nullptr) m_shapeObject->OnDirty() -= onDirty;
				m_shapeObject = shapeObject;
				if (m_shapeObject != nullptr) m_shapeObject->OnDirty() += onDirty;
			}

			void PhysXConvexMeshCollider::ShapeDirty(const PhysXConvexCollisionMesh* shapeObject) {
				std::unique_lock<std::mutex> lock(m_lock);
				PhysXReference<physx::PxConvexMesh> physXMesh = shapeObject->PhysXMesh();
				if (physXMesh == nullptr) {
					Body()->Scene()->APIInstance()->Log()->Fatal("PhysXMeshCollider::ShapeDirty - Failed get physX mesh!");
					return;
				}
				m_convexMesh = physXMesh;
				PhysXScene::WriteLock sceneLock(Body()->Scene());
				Shape()->setGeometry(physx::PxConvexMeshGeometry(m_convexMesh, physx::PxMeshScale(Translate(m_scale))));
			}
		}
	}
}
