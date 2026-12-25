#include "core/FileNode.h"
#include "graphics/Graphic.h"
#include "physics/Collision.h"
#include "scene/Object.h"
#include "scene/Scene.h"
#include "serialization/XMLFileNode.h"

namespace DavinciEngine {

	//////////////////////////////////////////////////////////////////////////
	// CONSTRUCTORS
	//////////////////////////////////////////////////////////////////////////

	Object::Object() : Transform(), m_pInput(nullptr), m_pGraphic(nullptr), m_pCollider(nullptr),
		m_pCollision(Collision::GetInstance()), m_bIsEnabled(true), m_pScene(nullptr), m_fDepth(0.0f),
		m_bIsVisible(true), m_vec2FollowCamera(glm::vec2(0.0f)), objectType(UNDEFINED), m_sObjectName("")
	{}

	Object::~Object()
	{
		if (m_pCollider)
		{
			m_pCollision->RemoveCollider(m_pCollider);
			delete m_pCollider;
			m_pCollider = nullptr;
			m_pCollision->Destroy();
			m_pCollision = nullptr;
		}
		if (m_pGraphic)
		{
			m_pGraphic = nullptr;
		}
		this->Destroy();
	}

	void Object::Destroy()
	{
		if (m_pScene) {
			m_pScene->Remove(this);
			m_pScene = nullptr;
		}
	}

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	/************************************************************
	* void Object::MouseEvent(float mX, float mY, float relX,	*
	*	float relY, bool Left,bool Right,bool Middle)			*
	*		Processes a mouse event made on the object and calls*
	*	the corresponding virtual/non-virtual method to finish	*
	*	processing the event.									*
	************************************************************/
	//void Object::MouseEvent(float mX, float mY, float relX, float relY, bool Left,bool Right,bool Middle){
	//	if( this->active == true && this->visible == true){
	//		if( ( mX > this->pos.x ) && ( mX < this->pos.x + this->width ) &&
	//			( mY > this->pos.y ) && ( mY < this->pos.y + this->height ) ){
	//				this->mouseOver = true;
	//				this->MouseOver(true);
	//				if( Left == true){
	//					this->leftMouseClicked = true;
	//				}
	//				else if( Right == true){
	//					this->rightMouseClicked = true;
	//				}
	//				else if( Middle == true){
	//
	//				}
	//		}
	//		else{
	//			this->mouseOver = false;
	//			this->MouseOver(false);
	//		}
	//	}
	//	else{
	//		this->mouseOver = false;
	//	}
	//}

	/************************************************************
	* void Object::Deactivate()								*
	*		Iterates through the GameObject map containing		*
	*	all loaded objects and sets the active boolean of		*
	*	all or ones matching objectName to false.				*
	************************************************************/
	void Object::Disable()
	{
		this->m_bIsEnabled = false;
	}

	void Object::OnAdd()
	{

	}

	void Object::OnRemove()
	{

	}

	void Object::Enable()
	{
		this->m_bIsEnabled = true;
	}

	void Object::Render(const glm::mat4& vp)
	{
		if (!m_bIsVisible)
			return;
		if (m_pGraphic)
			m_pGraphic->Render(vp, GetModelMatrix());
	}

	void Object::SetLayer(int layer)
	{
		if (m_iLayer == layer)
			return;
		if (m_pScene != nullptr)
		{
			m_pScene->SetObjectLayer(this, layer);
		}
		else
		{
			m_iLayer = layer;
		}
	}

	glm::mat4 Object::GetModelMatrix() const
	{
		// 1. Parallax / Camera Follow
		glm::vec2 finalPos = position;
		if (m_vec2FollowCamera != glm::vec2(0.0f))
		{
			glm::vec2 camPos = m_pScene->GetCamera()->position;
			finalPos = (camPos * m_vec2FollowCamera) + (position * (1.0f - m_vec2FollowCamera));
		}

		// 2. Calculate actual pixel size
		glm::vec2 baseSize = m_pGraphic ? m_pGraphic->GetSize() : glm::vec2(1.0f);
		glm::vec2 finalScale = baseSize * scale;

		// 3. Construct Matrix
		glm::mat4 model = glm::mat4(1.0f);

		// Translation:
		glm::vec3 translation = glm::vec3(finalPos, m_fDepth);
		model = glm::translate(model, translation);

		// Rotation: Since our Quad is -0.5 to 0.5, this rotates around the sprite center.
		if (rotation != 0.0f)
		{
			model = glm::rotate(model, glm::radians(rotation), glm::vec3(0, 0, 1));
		}

		// Scale: Apply the pixel dimensions.
		model = glm::scale(model, glm::vec3(finalScale, 1.0f));

		return model;
	}

	/************************************************************
	* void Object::Update()								*
	*		Virtual method used by derived classes to perform	*
	*	all requested tasks. This method is called once per		*
	*	frame for each object loaded in the GameObjects map.	*
	************************************************************/
	void Object::Update()
	{
		// Virtual function
	}

	const bool Object::IsEnabled() const
	{
		return m_bIsEnabled;
	}

	void Object::SetGraphic(Graphic* graphic)
	{
		if (graphic == nullptr && this->m_pGraphic != nullptr)
		{
			//this->m_pGraphic->entity = NULL;
		}

		if (this->m_pGraphic != nullptr)
		{
			Error("Object %s has already been assigned a graphic.", m_sObjectName.c_str());
		}
		else
		{
			Log("Object %s has been assigned a graphic.", m_sObjectName.c_str());
			this->m_pGraphic = graphic;
		}
	}

	void Object::SetCollider(Collider* collider)
	{
		if (collider == nullptr && m_pCollider != nullptr)
		{
			Collision::GetInstance()->RemoveCollider(collider);
			collider = nullptr;
		}
		else if (m_pCollider != nullptr)
		{
			Error("Object %s already has a collider.", m_sObjectName.c_str());
		}
		else
		{
			m_pCollider = collider;
			Collision::GetInstance()->RegisterColliderWithObject(collider, this);
		}
	}

	Collider* Object::GetCollider() const
	{
		return m_pCollider;
	}

	Collider* Object::Collide(const std::string& tag, CollisionData* collisionData)
	{
		return Collision::GetInstance()->Collide(this, tag, collisionData);
	}

	const std::string& Object::GetTag(int index)
	{
		return tags[index];
	}

	void Object::AddTag(const std::string& tag)
	{
		if (!HasTag(tag))
		{
			tags.push_back(tag);
			if (m_pScene != nullptr)
				m_pScene->ObjectAddTag(this, tag);
		}
	}

	void Object::RemoveTag(const std::string& tag)
	{
		for (std::vector<std::string>::iterator i = tags.begin(); i != tags.end(); ++i)
		{
			if ((*i).compare(tag) == 0)
			{
				tags.erase(i);
				break;
			}
		}
		if (m_pScene != nullptr)
			m_pScene->ObjectRemoveTag(this, tag);
	}

	const bool Object::HasTag(const std::string& tag)
	{
		for (std::vector<std::string>::iterator i = tags.begin(); i != tags.end(); ++i)
		{
			if ((*i).compare(tag) == 0)
				return true;
		}

		return false;
	}

	const int Object::GetNumberOfTags()
	{
		return static_cast<int>(tags.size());
	}

	void Object::SaveTags(tinyxml2::XMLDocument* document)
	{
		if (document)
		{
			tinyxml2::XMLElement* xmlTags = document->NewElement("Tags");
			if (xmlTags) {
				for (std::vector<std::string>::iterator i = tags.begin(); i != tags.end(); ++i)
				{
					tinyxml2::XMLElement* xmlTagEntry = document->NewElement("TagEntry");
					XMLFileNode xmlFileNode(xmlTagEntry);
					xmlFileNode.Write("name", (*i));
					xmlTags->InsertEndChild(xmlTagEntry);
				}
				document->InsertEndChild(xmlTags);
			}
		}
		else { FatalError("Object:SaveTags() - XMLDocument cannot be written to."); }
	}

	void Object::LoadTags(tinyxml2::XMLElement* element)
	{
		if (element)
		{
			tinyxml2::XMLElement* xmlTagEntry = element->FirstChildElement("TagEntry");
			while (xmlTagEntry)
			{
				std::string name = "";
				XMLFileNode xmlFileNode(xmlTagEntry);
				xmlFileNode.Read("name", name);
				AddTag(name);
				xmlTagEntry = xmlTagEntry->NextSiblingElement("TagEntry");
			}
		}
		else { FatalError("Object:LoadTags() - XMLElement cannot be loaded from."); }
	}

	void Object::CopyTags(const Object& other)
	{
		for (int i = 0; i < static_cast<int>(other.tags.size()); i++)
		{
			this->tags.push_back(other.tags[i]);
		}
	}

	void Object::InputChecks()
	{
		// Virtual Function
	}

	void Object::LoadInputs(tinyxml2::XMLElement* element)
	{
		if (element)
		{
			tinyxml2::XMLElement* xmlInputEntry = element->FirstChildElement("InputEntry");
			while (xmlInputEntry)
			{
				std::string name = "";
				std::string action = "";
				XMLFileNode XMLFileNode(xmlInputEntry);
				XMLFileNode.Read("name", name);
				XMLFileNode.Read("action", action);
				inputs.insert(std::pair<std::string, std::string>(name, action));
				xmlInputEntry = xmlInputEntry->NextSiblingElement("InputEntry");
			}
		}
		else { FatalError("Object:LoadTags() - XMLElement cannot be loaded from."); }
	}
}