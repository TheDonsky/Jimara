#pragma once
#include "PhysXInstance.h"


namespace Jimara {
	namespace Physics {
		namespace PhysX {
			/// <summary>
			/// Convex Collision Mesh for PhysX backend
			/// </summary>
			class PhysXConvexCollisionMesh : public virtual CollisionMesh {
			public:
				/// <summary>
				/// Constructor
				/// </summary>
				/// <param name="apiInstance"> "Owner" PhysicsInstance </param>
				/// <param name="mesh"> Triangle mesh to base CollisionMesh on </param>
				PhysXConvexCollisionMesh(PhysXInstance* apiInstance, TriMesh* mesh);

				/// <summary> Virtual destructor </summary>
				virtual ~PhysXConvexCollisionMesh();

				/// <summary> Invoked each time underlying PhysXMesh is regenerated (passes self as an argument) </summary>
				Event<const PhysXConvexCollisionMesh*>& OnDirty()const;

				/// <summary> Underlying API mesh </summary>
				PhysXReference<physx::PxConvexMesh> PhysXMesh()const;

			private:
				// "Owner" PhysicsInstance
				const Reference<PhysXInstance> m_apiInstance;

				// Lock for m_pxMesh
				mutable SpinLock m_pxMeshLock;

				// "Underlying" API mesh
				PhysXReference<physx::PxConvexMesh> m_pxMesh;

				// Invoked each time underlying PhysXMesh is regenerated
				mutable EventInstance<const PhysXConvexCollisionMesh*> m_onDirty;

				// Invoked each time the original triangle mesh gets dirty
				void RecreatePhysXMesh(const TriMesh*);

				// Internals
				struct Helpers;
			};
		}
	}
}
