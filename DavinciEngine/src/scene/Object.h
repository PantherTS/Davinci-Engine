#ifndef OBJECT_H
#define OBJECT_H

#include "graphics/Transform.h"
#include "platform/LowLevelSystem.h"
#include "scene/Camera.h"
#include "tinyxml2.h"
#include <map>
#include <string>
#include <vector>

class tinyxml2::XMLDocument;
class tinyxml2::XMLElement;

namespace DavinciEngine{

	class Collision;
	class Collider;
	class CollisionData;
	class Graphic;
	class Input;
	class Scene;

	enum ObjectType{
		UNDEFINED = 0,
		ACTOR
	};

	////////////////////////////////////////////////////////////////////////////////////////////////////
	/// <summary> Objects are everything that can be loaded into a Scene. </summary>
	////////////////////////////////////////////////////////////////////////////////////////////////////
	class Object : public Transform
	{
		friend class Scene;
		friend class Collision;

	public:
		virtual ~Object();

		const bool HasTag(const std::string& tag);

		void Destroy();
		virtual void Enable();
		virtual void Disable();
		const bool IsEnabled() const;

		const std::string& GetName() const { return m_sObjectName; }
		virtual const std::string &GetType() = 0;

		void SetLayer(int layer);
		int GetLayer() const { return m_iLayer; }

		void SetVisible(bool visible) { m_bIsVisible = visible; }
		bool IsVisible() const { return m_bIsVisible; }

		void SetDepth(float depth) { m_fDepth = depth; }
		float GetDepth() const { return m_fDepth; }

		void SetFollowCamera(const glm::vec2& follow) { m_vec2FollowCamera = follow; }
		const glm::vec2& GetFollowCamera() const { return m_vec2FollowCamera; }

		void AddTag(const std::string& tag);
		void RemoveTag(const std::string& tag);
		const std::string& GetTag(int index);
		const int GetNumberOfTags();

		void SetGraphic(Graphic *graphic);
		Graphic* GetGraphic() const { return m_pGraphic; }

		void SetCollider(Collider *collider);
		Collider* GetCollider() const;
		Collider* Collide( const std::string &tag, CollisionData *collisionData=nullptr );

		const std::string& GetScriptPath() const { return m_sScriptPath; }

		glm::mat4 GetModelMatrix() const;

		/// <summary> Depth of the Object in the Scene </summary>
		float m_fDepth;

		/// <summary> true if Object is visible in a Scene </summary>
		bool m_bIsVisible;

		/// <summary> The coordinates of the Camera on the Object </summary>
		glm::vec2 m_vec2FollowCamera;

	protected:
		Object();

		virtual void OnAdd();
		virtual void OnRemove();
		void Render(const glm::mat4& vp);
		virtual void Update() = 0;
		virtual void InputChecks();

		void LoadTags(tinyxml2::XMLElement *element);
		void SaveTags(tinyxml2::XMLDocument *document);
		void CopyTags(const Object &other);
		void LoadInputs( tinyxml2::XMLElement *element );

		Scene *m_pScene;
		Collision *m_pCollision;
		Input *m_pInput;
		std::string m_sObjectName;
		std::string m_sScriptPath;
		ObjectType objectType;
		std::map<std::string,std::string> inputs;

	private:
		Collider* m_pCollider;
		Graphic* m_pGraphic;
		bool m_bIsEnabled;
		std::vector<std::string> tags;
	};
};
#endif
