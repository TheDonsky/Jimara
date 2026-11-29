#pragma once
#pragma once
#include "PhysXCollider.h"
#include "PhysXConvexCollisionMesh.h"


namespace Jimara {
	namespace Physics {
		namespace PhysX {
			/// <summary>
			/// Convex Mesh collider shape descriptor
			/// </summary>
			struct JIMARA_API ConvexMeshShape {
				/// <summary> Mesh, used by the collider </summary>
				Reference<const CollisionMesh> mesh; // __TODO__: Replace with convex mesh, once we have finilized the API.

				/// <summary> Mesh scale </summary>
				Vector3 scale;

				/// <summary>
				/// Constructor
				/// </summary>
				/// <param name="m"> Mesh </param>
				/// <param name="s"> Collider scale </param>
				inline ConvexMeshShape(const CollisionMesh* m = nullptr, const Vector3& s = Vector3(1.0f)) : mesh(m), scale(s) {}
			};

			/// <summary>
			/// Convex Mesh collider/trigger
			/// </summary>
			class JIMARA_API PhysicsConvexMeshCollider : public virtual SingleMaterialCollider {
			public:
				/// <summary>
				/// Alters collider shape
				/// </summary>
				/// <param name="newShape"> Updated shape </param>
				virtual void Update(const ConvexMeshShape& newShape) = 0;
			};



#pragma warning(disable: 4250)
			/// <summary>
			/// PhysX-backed convex mesh collider
			/// </summary>
			class PhysXConvexMeshCollider : public virtual SingleMaterialPhysXCollider, public virtual PhysicsConvexMeshCollider {
			public:
				/// <summary> Virtual destructor </summary>
				virtual ~PhysXConvexMeshCollider();

				/// <summary>
				/// Creates a collider
				/// </summary>
				/// <param name="body"> Body to attach shape to </param>
				/// <param name="geometry"> Geometry descriptor </param>
				/// <param name="material"> Material to use </param>
				/// <param name="listener"> Event listener </param>
				/// <param name="active"> If true, the collider will start off enabled </param>
				/// <returns> New instance of a collider </returns>
				static Reference<PhysXConvexMeshCollider> Create(
					PhysXBody* body, 
					const ConvexMeshShape& geometry, PhysicsMaterial* material, 
					PhysicsCollider::EventListener* listener, bool active);

				/// <summary>
				/// Alters collider shape
				/// </summary>
				/// <param name="newShape"> Updated shape </param>
				virtual void Update(const ConvexMeshShape& newShape) override;

			private:
				// Lock for internal state protection
				std::mutex m_lock;

				// Dynamic geometry handler, associated with the currently set mesh
				Reference<const PhysXConvexCollisionMesh> m_shapeObject;

				// Underlying physX mesh
				PhysXReference<physx::PxConvexMesh> m_convexMesh;

				// Current scale
				Vector3 m_scale;

				// Constructor
				PhysXConvexMeshCollider(
					PhysXBody* body, physx::PxShape* shape, PhysXMaterial* material, PhysicsCollider::EventListener* listener, bool active,
					const PhysXConvexCollisionMesh* shapeObject, const ConvexMeshShape& mesh, physx::PxConvexMesh* physMesh);

				// Changes m_shapeObject
				void SetShapeObject(const PhysXConvexCollisionMesh* shapeObject);

				// Whenever m_shapeObject 'understands' that m_triangleMesh is dirty, it sends this notification
				void ShapeDirty(const PhysXConvexCollisionMesh* shapeObject);
			};
#pragma warning(default: 4250)
		}
	}
}
