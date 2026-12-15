#pragma once
#include "../../Gizmo.h"
#include <Jimara/Components/GraphicsObjects/MeshRenderer.h>


namespace Jimara {
	namespace Editor {
		/// <summary> Let the system know about our class </summary>
		JIMARA_REGISTER_TYPE(Jimara::Editor::WheelColliderGizmo);

		/// <summary>
		/// Gizmo for Wheel colliders
		/// </summary>
		class WheelColliderGizmo : public virtual Gizmo, public virtual Scene::LogicContext::UpdatingComponent {
		public:
			/// <summary>
			/// Constructor
			/// </summary>
			/// <param name="context"> Gizmo scene context </param>
			WheelColliderGizmo(Scene::LogicContext* context);

			/// <summary> Virtual destructor </summary>
			virtual ~WheelColliderGizmo();

		protected:
			/// <summary> Updates gizmo </summary>
			virtual void Update()override;

		protected:
			// Underlying renderers
			const Reference<MeshRenderer> m_wheelCircleRenderer;
			const Reference<MeshRenderer> m_wheelSuspensionLineRenderer;

			// Some private stuff
			struct Helpers;
		};
	}

	// Registration callbacks
	template<> void TypeIdDetails::GetTypeAttributesOf<Editor::WheelColliderGizmo>(const Callback<const Object*>& report);
}
