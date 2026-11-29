#include "PhysXConvexCollisionMesh.h"


namespace Jimara {
	namespace Physics {
		namespace PhysX {
			PhysXConvexCollisionMesh::PhysXConvexCollisionMesh(PhysXInstance* apiInstance, TriMesh* mesh)
				: CollisionMesh(mesh), m_apiInstance(apiInstance) {
				Mesh()->OnDirty() += Callback(&PhysXConvexCollisionMesh::RecreatePhysXMesh, this);
				RecreatePhysXMesh(nullptr);
			}

			PhysXConvexCollisionMesh::~PhysXConvexCollisionMesh() {
				Mesh()->OnDirty() -= Callback(&PhysXConvexCollisionMesh::RecreatePhysXMesh, this);
			}

			Event<const PhysXConvexCollisionMesh*>& PhysXConvexCollisionMesh::OnDirty()const { return m_onDirty; }

			PhysXReference<physx::PxConvexMesh> PhysXConvexCollisionMesh::PhysXMesh()const {
				std::unique_lock<SpinLock> lock(m_pxMeshLock);
				PhysXReference<physx::PxConvexMesh> rv = m_pxMesh;
				return rv;
			}

			struct PhysXConvexCollisionMesh::Helpers {
				inline static PhysXReference<physx::PxConvexMesh> CreatePhysXMesh(PhysXInstance* instance, const TriMesh* mesh) {
					TriMesh::Reader reader(mesh);

					physx::PxConvexMeshDesc meshDesc = {};
					
					// Filter:
					std::vector<bool> vertUsed;
					{
						vertUsed.resize(reader.VertCount());
						for (uint32_t i = 0; i < reader.VertCount(); i++)
							vertUsed[i] = false;
						for (uint32_t i = 0u; i < reader.FaceCount(); i++) {
							const TriangleFace& face = reader.Face(i);
							vertUsed[face.a] = true;
							vertUsed[face.b] = true;
							vertUsed[face.c] = true;
						}
					}

					// Points:
					std::vector<physx::PxVec3> points;
					{
						points.clear();
						for (uint32_t i = 0; i < reader.VertCount(); i++) {
							if (vertUsed[i])
								points.push_back(Translate(reader.Vert(i).position));
						}

						meshDesc.points.count = static_cast<physx::PxU32>(points.size());
						meshDesc.points.stride = sizeof(physx::PxVec3);
						meshDesc.points.data = points.data();
					}

					// Flags:
					meshDesc.flags = physx::PxConvexFlag::eCOMPUTE_CONVEX;

					// Cook:
					PhysXReference<physx::PxConvexMesh> physXMesh = instance->Cooking()->createConvexMesh(meshDesc, (*instance)->getPhysicsInsertionCallback());
					if (physXMesh == nullptr) instance->Log()->Error("PhysXCollisionMesh::CreatePhysXMesh - Failed to create physx::PxConvexMesh!");
					else physXMesh->release();
					return physXMesh;
				}
			};

			void PhysXConvexCollisionMesh::RecreatePhysXMesh(const TriMesh*) {
				const PhysXReference<physx::PxConvexMesh> physXMesh = Helpers::CreatePhysXMesh(m_apiInstance, Mesh());
				{
					std::unique_lock<SpinLock> lock(m_pxMeshLock);
					m_pxMesh = physXMesh;
				}
				m_onDirty(this);
			}
		}
	}
}
