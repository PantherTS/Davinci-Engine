#include "core/Framework.h"
#include "core/Timer.h"
#include "graphics/Graphic.h"
#include "scene/Actor.h"
#include "scene/Scene.h"
#include "scripting/LUAModule.h"
#include "serialization/TXMLWrapper.h"
#include "serialization/XMLFileNode.h"
#include "tinyxml2.h"
#include "ui/UIControl.h"
#include <algorithm>
#include <cctype>
#include <stdexcept>

using namespace DavinciEngine;

namespace
{
	std::string ResolveSceneScriptPath(const std::string& scriptPath)
	{
		if (scriptPath.empty()) return "";
		Framework* fw = Framework::GetInstance();
		std::string direct = fw->ResolveContentPath(scriptPath);
		if (Verify_Exists(direct.c_str(), false)) return direct;
		return fw->ResolveContentPath("scripts/" + scriptPath);
	}

	bool EndsWithCaseInsensitive(const std::string& str, const std::string& suffix)
	{
		if (str.size() < suffix.size()) return false;
		return std::equal(suffix.rbegin(), suffix.rend(), str.rbegin(),
			[](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); });
	}
}

Scene* Scene::m_pScene = nullptr;
std::map<std::string, Object*> Scene::SceneObjects;
std::multimap<int, Object*> Scene::LayeredSceneObjects;
std::map<std::string, Object*> Scene::toAdd;
std::map<std::string, Object*> Scene::toRemove;
std::map<std::string, std::list<Object*>> Scene::tagMap;
std::list<OrthographicCamera*> Scene::cameras;

Scene::Scene() : m_pWindow(Window::GetInstance()), m_pGUI(GUI::GetInstance()), m_bIsVisible(true)
{
	OrthographicCamera* camera = new OrthographicCamera(static_cast<float>(m_pWindow->GetWidth()), static_cast<float>(m_pWindow->GetHeight()));
	camera->position = glm::vec2(0.0f, 0.0f);
	AddCamera(camera);
}

Scene::~Scene()
{
	UnloadSceneScript();
	SceneObjects.clear();
	DestroyAllCameras();
}

Scene* Scene::GetInstance() {
	if (!m_pScene) {
		m_pScene = new Scene();
	}
	return m_pScene;
}

void Scene::Destroy() {
	if (m_pScene) {
		m_pScene->UnloadSceneScript();
		m_pScene->ClearScene();
		m_pScene->ResolveObjectChanges();
		delete m_pScene;
		m_pScene = nullptr;
	}
}

void Scene::UnloadSceneScript()
{
	if (m_bSceneScriptLoaded)
	{
		LUAModule::GetInstance()->CallHook(m_sceneScriptEnv, "onExit");
		m_bSceneScriptLoaded = false;
	}
	m_sceneScriptEnv = sol::environment();
}

bool Scene::LoadSceneScript(const std::string& scriptPath)
{
	if (scriptPath.empty())
	{
		return false;
	}

	std::string resolved = ResolveSceneScriptPath(scriptPath);
	m_sSceneScriptPath = scriptPath;
	m_bSceneScriptLoaded = LUAModule::GetInstance()->ExecuteInEnvironment(resolved, m_sceneScriptEnv);
	if (m_bSceneScriptLoaded)
	{
		LUAModule::GetInstance()->CallHook(m_sceneScriptEnv, "onEnter");
	}
	return m_bSceneScriptLoaded;
}

void Scene::QueueSceneLoad(const std::string& sceneNameOrPath)
{
	if (m_bIsUpdating)
	{
		m_sPendingSceneLoad = sceneNameOrPath;
	}
	else
	{
		LoadScene(sceneNameOrPath);
	}
}

bool Scene::LoadScene(const std::string& sceneNameOrPath)
{
	if (sceneNameOrPath.empty())
	{
		Error("LoadScene called with empty scene name/path.");
		return false;
	}

	Framework* fw = Framework::GetInstance();

	// Pure Lua scene script
	if (EndsWithCaseInsensitive(sceneNameOrPath, ".lua"))
	{
		UnloadSceneScript();
		ClearScene();
		ResolveObjectChanges();
		m_sSceneName = sceneNameOrPath;
		return LoadSceneScript(sceneNameOrPath);
	}

	// Declarative Scene XML
	std::string xmlPath;
	if (EndsWithCaseInsensitive(sceneNameOrPath, ".xml"))
	{
		xmlPath = fw->ResolveContentPath(sceneNameOrPath);
	}
	else
	{
		xmlPath = fw->ResolveContentPath("assets/scenes/" + sceneNameOrPath + ".xml");
	}

	return LoadSceneXML(xmlPath);
}

bool Scene::LoadSceneXML(const std::string& resolvedXmlPath)
{
	if (!Verify_Exists(resolvedXmlPath.c_str(), false))
	{
		Error("Scene XML not found: %s", resolvedXmlPath.c_str());
		return false;
	}

	TXMLWrapper xmlObj(resolvedXmlPath);
	if (!xmlObj.m_bIsOpen || !xmlObj.GetRoot())
	{
		Error("Failed to parse Scene XML: %s", resolvedXmlPath.c_str());
		return false;
	}

	tinyxml2::XMLElement* root = xmlObj.GetRoot()->ToElement();
	if (!root)
	{
		return false;
	}

	UnloadSceneScript();
	ClearScene();
	ResolveObjectChanges();

	XMLFileNode rootNode(root);
	m_sSceneName = "";
	m_sSceneScriptPath = "";
	rootNode.Read("name", m_sSceneName);
	rootNode.Read("script", m_sSceneScriptPath);

	// Optional <Camera x="" y="" rotation="" scaleX="" scaleY=""/>
	tinyxml2::XMLElement* xmlCamera = root->FirstChildElement("Camera");
	if (xmlCamera)
	{
		OrthographicCamera* cam = GetCamera(0);
		if (cam)
		{
			XMLFileNode camNode(xmlCamera);
			float x = cam->position.x;
			float y = cam->position.y;
			float rot = cam->rotation;
			float sx = cam->scale.x;
			float sy = cam->scale.y;
			camNode.Read("x", x);
			camNode.Read("y", y);
			camNode.Read("rotation", rot);
			camNode.Read("scaleX", sx);
			camNode.Read("scaleY", sy);
			cam->position = glm::vec2(x, y);
			cam->rotation = rot;
			cam->scale = glm::vec2(sx, sy);
		}
	}

	// Process GUI elements
	tinyxml2::XMLElement* xmlGUI = root->FirstChildElement("GUI");
	if (xmlGUI)
	{
		GUI::GetInstance()->Load(xmlGUI);
	}

	// <Actors>
	tinyxml2::XMLElement* xmlActors = root->FirstChildElement("Actors");
	if (xmlActors)
	{
		for (tinyxml2::XMLElement* el = xmlActors->FirstChildElement("Actor"); el != nullptr; el = el->NextSiblingElement("Actor"))
		{
			XMLFileNode node(el);
			std::string type;
			std::string name;
			float x = 0.0f;
			float y = 0.0f;
			node.Read("type", type);
			node.Read("name", name);
			node.Read("x", x);
			node.Read("y", y);

			Actor* actor = Actor::SpawnActor(type.c_str(), x, y, name.empty() ? nullptr : name.c_str());
			if (!actor)
			{
				continue;
			}

			float rotation = actor->rotation;
			float scaleX = actor->scale.x;
			float scaleY = actor->scale.y;
			int layer = actor->GetLayer();
			float depth = actor->GetDepth();
			bool visible = actor->IsVisible();
			float followX = actor->GetFollowCamera().x;
			float followY = actor->GetFollowCamera().y;
			std::string scriptPath;
			std::string shaderVert;
			std::string shaderFrag;
			std::string blendName;
			std::string facing;
			std::string anim;
			float speed = actor->GetSpeed();

			node.Read("rotation", rotation);
			node.Read("scaleX", scaleX);
			node.Read("scaleY", scaleY);
			node.Read("layer", layer);
			node.Read("depth", depth);
			node.Read("visible", visible);
			node.Read("followCameraX", followX);
			node.Read("followCameraY", followY);
			node.Read("script", scriptPath);
			node.Read("shaderVert", shaderVert);
			node.Read("shaderFrag", shaderFrag);
			node.Read("blend", blendName);
			node.Read("facing", facing);
			node.Read("animation", anim);
			node.Read("speed", speed);

			actor->rotation = rotation;
			actor->scale = glm::vec2(scaleX, scaleY);
			actor->SetLayer(layer);
			actor->SetDepth(depth);
			actor->SetVisible(visible);
			actor->SetFollowCamera(glm::vec2(followX, followY));
			actor->SetSpeed(speed);

			if (el->Attribute("defaultInput"))
			{
				bool defaultInput = actor->GetUseDefaultInput();
				node.Read("defaultInput", defaultInput);
				actor->SetUseDefaultInput(defaultInput);
			}
			if (el->Attribute("defaultAI"))
			{
				bool defaultAI = actor->GetUseDefaultAI();
				node.Read("defaultAI", defaultAI);
				actor->SetUseDefaultAI(defaultAI);
			}

			if (!shaderVert.empty() && !shaderFrag.empty())
			{
				actor->SetShader(shaderVert, shaderFrag);
			}
			if (!blendName.empty())
			{
				actor->SetBlendModeByName(blendName);
			}
			if (!facing.empty())
			{
				actor->SetFacing(facing);
			}
			if (!anim.empty())
			{
				actor->PlayAnimation(anim);
			}
			if (!scriptPath.empty())
			{
				actor->SetScript(scriptPath);
			}
		}
	}

	// Flush newly spawned actors so scene script's onEnter() can immediately find & configure them
	ResolveObjectChanges();

	if (!m_sSceneScriptPath.empty())
	{
		LoadSceneScript(m_sSceneScriptPath);
	}

	Log("Scene loaded successfully: %s", resolvedXmlPath.c_str());
	return true;
}

bool Scene::SaveSceneXML(const std::string& scenePath)
{
	if (scenePath.empty())
	{
		return false;
	}

	std::string resolved = Framework::GetInstance()->ResolveContentPath(scenePath);
	tinyxml2::XMLDocument doc;
	doc.InsertEndChild(doc.NewDeclaration("xml version=\"1.0\" encoding=\"UTF-8\""));

	tinyxml2::XMLElement* root = doc.NewElement("Scene");
	root->SetAttribute("name", m_sSceneName.c_str());
	if (!m_sSceneScriptPath.empty())
	{
		root->SetAttribute("script", m_sSceneScriptPath.c_str());
	}
	doc.InsertEndChild(root);

	if (OrthographicCamera* cam = GetCamera(0))
	{
		tinyxml2::XMLElement* xmlCam = doc.NewElement("Camera");
		xmlCam->SetAttribute("x", cam->position.x);
		xmlCam->SetAttribute("y", cam->position.y);
		xmlCam->SetAttribute("rotation", cam->rotation);
		xmlCam->SetAttribute("scaleX", cam->scale.x);
		xmlCam->SetAttribute("scaleY", cam->scale.y);
		root->InsertEndChild(xmlCam);
	}

	tinyxml2::XMLElement* xmlActors = doc.NewElement("Actors");
	for (const auto& [name, obj] : SceneObjects)
	{
		Actor* actor = dynamic_cast<Actor*>(obj);
		if (!actor) continue;

		tinyxml2::XMLElement* el = doc.NewElement("Actor");
		el->SetAttribute("type", actor->GetType().c_str());
		el->SetAttribute("name", actor->GetName().c_str());
		el->SetAttribute("x", actor->position.x);
		el->SetAttribute("y", actor->position.y);
		if (actor->rotation != 0.0f) el->SetAttribute("rotation", actor->rotation);
		if (actor->scale.x != 1.0f) el->SetAttribute("scaleX", actor->scale.x);
		if (actor->scale.y != 1.0f) el->SetAttribute("scaleY", actor->scale.y);
		if (actor->GetLayer() != 0) el->SetAttribute("layer", actor->GetLayer());
		if (actor->GetDepth() != 0.0f) el->SetAttribute("depth", actor->GetDepth());
		if (!actor->IsVisible()) el->SetAttribute("visible", false);
		if (!actor->GetScriptPath().empty()) el->SetAttribute("script", actor->GetScriptPath().c_str());
		if (!actor->GetShaderVert().empty() && !actor->GetShaderFrag().empty())
		{
			el->SetAttribute("shaderVert", actor->GetShaderVert().c_str());
			el->SetAttribute("shaderFrag", actor->GetShaderFrag().c_str());
		}
		if (actor->GetBlendModeName() != "alpha")
		{
			el->SetAttribute("blend", actor->GetBlendModeName().c_str());
		}
		xmlActors->InsertEndChild(el);
	}
	root->InsertEndChild(xmlActors);

	tinyxml2::XMLError err = doc.SaveFile(resolved.c_str());
	if (err != tinyxml2::XML_SUCCESS)
	{
		Error("Failed to save Scene XML to %s (%s)", resolved.c_str(), doc.ErrorStr());
		return false;
	}

	Log("Scene saved successfully: %s", resolved.c_str());
	return true;
}

void Scene::Add(Object* object)
{
	if (!object)
	{
		return;
	}

	if (object->m_pScene != nullptr)
	{
		Error("Trying to add Object '%s' to a Scene, but the Object is already in a Scene!", object->GetName().c_str());
		return;
	}

	const std::string desiredName = object->GetName();
	if (desiredName.empty())
	{
		object->m_sObjectName = MakeUniqueName("Object");
		Warning("Added Object had an empty name; assigned '%s'.", object->m_sObjectName.c_str());
	}
	else if (IsNameInUse(desiredName))
	{
		object->m_sObjectName = MakeUniqueName(desiredName);
		Warning("Duplicate Object name '%s' detected! Renamed to '%s' to keep scene object names unique.",
			desiredName.c_str(), object->m_sObjectName.c_str());
	}

	toAdd.insert(std::pair<std::string, Object*>(object->GetName(), object));
}

void Scene::Remove(Object* object)
{
	if (object)
	{
		if (object->m_pScene == nullptr)
		{
			Error("Trying to remove an Object from the Scene, but the Object is not in the Scene!");
		}
		else
		{
			toRemove.insert(std::pair<std::string, Object*>(object->GetName(), object));
			UpdateLayerList(object, true);
		}
	}
}

void Scene::SetObjectLayer(Object* object, int newLayer)
{
	if (!object || object->m_iLayer == newLayer)
	{
		return;
	}
	UpdateLayerList(object, true);
	object->m_iLayer = newLayer;
	UpdateLayerList(object, false);
}

void Scene::UpdateLayerList(Object* object, bool remove)
{
	if (!object)
	{
		return;
	}

	if (!remove) {
		LayeredSceneObjects.insert(std::pair<int, Object*>(object->m_iLayer, object));
	}
	else {
		// Erase all entries matching this object pointer even if its m_iLayer drifted
		for (auto it = LayeredSceneObjects.begin(); it != LayeredSceneObjects.end(); )
		{
			if (it->second == object)
			{
				it = LayeredSceneObjects.erase(it);
			}
			else
			{
				++it;
			}
		}
	}
}

Object* Scene::Duplicate(const std::string& objectType) {
	std::regex oType(objectType, std::regex_constants::icase);

	for (auto i = toAdd.begin(); i != toAdd.end(); ++i) {
		if (std::regex_match(i->second->GetType().begin(), i->second->GetType().end(), oType)) {
			return i->second;
		}
	}
	for (auto i = SceneObjects.begin(); i != SceneObjects.end(); ++i) {
		if (std::regex_match(i->second->GetType().begin(), i->second->GetType().end(), oType)) {
			return i->second;
		}
	}
	return nullptr;
}

void Scene::Update() {
	m_bIsUpdating = true;

	if (!Timer::GetInstance()->IsPaused())
	{
		if (m_bSceneScriptLoaded)
		{
			const float dt = static_cast<float>(Timer::GetInstance()->GetDeltaTime());
			LUAModule::GetInstance()->CallHook(m_sceneScriptEnv, "onUpdate", dt);
		}

		for (auto i = SceneObjects.begin(); i != SceneObjects.end(); ++i)
		{
			if (i->second->IsEnabled())
			{
				i->second->Update();
			}
		}
	}

	ResolveObjectChanges();
	m_bIsUpdating = false;

	if (!m_sPendingSceneLoad.empty())
	{
		std::string nextScene = m_sPendingSceneLoad;
		m_sPendingSceneLoad.clear();
		LoadScene(nextScene);
	}

	m_pGUI->Update();
}

void Scene::Render()
{
	if (!m_bIsVisible || !m_pWindow) return;

	glm::mat4 projection = glm::ortho(0.0f, static_cast<float>(m_pWindow->GetWidth()), static_cast<float>(m_pWindow->GetHeight()), 0.0f, -1.0f, 1.0f);

	for (auto* camera : cameras) {
		glm::mat4 vp = camera->GetViewProjection();
		for (auto const& [layer, object] : LayeredSceneObjects) {
			object->Render(vp);
		}
	}

	m_pGUI->Render();
}

void Scene::ClearScene() {
	for (auto i = SceneObjects.begin(); i != SceneObjects.end(); ++i)
		Remove(i->second);
	for (auto it = toAdd.begin(); it != toAdd.end(); ++it)
	{
		delete it->second;
	}
	toAdd.clear();

	m_pGUI->Clear();
}

void Scene::ResolveObjectChanges() {
	// Resolve removes
	auto i = toRemove.begin();
	while (i != toRemove.end())
	{
		Object* obj = i->second;
		for (int j = 0; j < obj->GetNumberOfTags(); ++j)
			ObjectRemoveTag(obj, obj->GetTag(j));

		UpdateLayerList(obj, true);
		obj->OnRemove();
		obj->m_pScene = nullptr;
		SceneObjects.erase(i->first);
		delete obj;

		toRemove.erase(i++);
	}
	toRemove.clear();

	// Resolve additions
	std::vector<Object*> newlyAdded;
	newlyAdded.reserve(toAdd.size());
	for (auto it = toAdd.begin(); it != toAdd.end(); ++it)
	{
		auto [insertedIt, inserted] = SceneObjects.insert(std::pair<std::string, Object*>(it->first, it->second));
		if (!inserted)
		{
			Error("Object name collision while finalizing '%s' in SceneObjects; destroying duplicate to avoid leak.", it->first.c_str());
			delete it->second;
			continue;
		}

		for (int j = 0; j < it->second->GetNumberOfTags(); ++j)
			ObjectAddTag(it->second, it->second->GetTag(j));

		it->second->m_pScene = this;
		UpdateLayerList(it->second, false);
		newlyAdded.push_back(it->second);
	}
	toAdd.clear();

	for (Object* obj : newlyAdded)
	{
		obj->OnAdd();
	}
}

void Scene::GetNearbyObjectTypes(std::list<Object*>& objects, Object* otherObject, float range)
{
	for (auto i = SceneObjects.begin(); i != SceneObjects.end(); ++i)
	{
		if (i->second != otherObject && i->second->objectType == otherObject->objectType) {
			if (glm::distance(i->second->position, otherObject->position) < range)
			{
				objects.push_back(i->second);
			}
		}
	}
}

bool Scene::IsNameInUse(const std::string& name) const
{
	if (toAdd.find(name) != toAdd.end())
	{
		return true;
	}
	auto it = SceneObjects.find(name);
	if (it != SceneObjects.end() && toRemove.find(name) == toRemove.end())
	{
		return true;
	}
	return false;
}

std::string Scene::MakeUniqueName(const std::string& baseName) const
{
	const std::string prefix = baseName.empty() ? "Object" : baseName;
	if (!IsNameInUse(prefix))
	{
		return prefix;
	}

	int suffix = 1;
	std::string candidate;
	do
	{
		candidate = prefix + "_" + std::to_string(suffix++);
	} while (IsNameInUse(candidate));

	return candidate;
}

bool Scene::VerifyExists(const std::string& objectName) {
	return FindObject(objectName) != nullptr;
}

Object* Scene::FindObject(const std::string& objectName)
{
	auto it = SceneObjects.find(objectName);
	if (it != SceneObjects.end())
	{
		return it->second;
	}
	auto itAdd = toAdd.find(objectName);
	if (itAdd != toAdd.end())
	{
		return itAdd->second;
	}
	return nullptr;
}

Object& Scene::GetPlayer() {
	Object* player = GetPlayerPtr();
	if (!player) throw std::invalid_argument("entry not found");
	return *player;
}

Object* Scene::GetPlayerPtr()
{
	return GetFirstTag("PLAYER");
}

std::vector<Object*> Scene::GetObjectsByTag(const std::string& tag)
{
	std::vector<Object*> out;
	auto it = tagMap.find(tag);
	if (it != tagMap.end())
	{
		out.assign(it->second.begin(), it->second.end());
	}
	return out;
}

std::vector<Object*> Scene::GetAllObjects()
{
	std::vector<Object*> out;
	out.reserve(SceneObjects.size() + toAdd.size());
	for (const auto& [name, obj] : SceneObjects)
	{
		out.push_back(obj);
	}
	for (const auto& [name, obj] : toAdd)
	{
		out.push_back(obj);
	}
	return out;
}

void Scene::ObjectAddTag(Object* object, const std::string& tag)
{
	tagMap[tag].push_back(object);
}

void Scene::ObjectRemoveTag(Object* object, const std::string& tag)
{
	tagMap[tag].remove(object);
}

Object* Scene::GetFirstTag(const std::string& tag)
{
	if (tagMap.count(tag) == 0 || tagMap[tag].empty())
		return nullptr;

	return tagMap[tag].front();
}

std::list<Object*>* Scene::GetAllTags(const std::string& tag)
{
	if (tagMap.count(tag) == 0)
		return nullptr;
	else
		return &tagMap[tag];
}

const int Scene::GetTagCount(const std::string& tag)
{
	if (tagMap.count(tag) == 0)
		return 0;

	return static_cast<int>(tagMap[tag].size());
}

void Scene::AddCamera(OrthographicCamera* camera)
{
	cameras.push_back(camera);
}

OrthographicCamera* Scene::GetCamera(int cameraIndex)
{
	int c = 0;
	for (auto i = cameras.begin(); i != cameras.end(); ++i, ++c)
	{
		if (c == cameraIndex)
			return *i;
	}
	return nullptr;
}

void Scene::DestroyAllCameras()
{
	for (auto i = cameras.begin(); i != cameras.end(); ++i)
	{
		delete* i;
	}
	cameras.clear();
}