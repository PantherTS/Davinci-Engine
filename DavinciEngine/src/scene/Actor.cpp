#include "core/Framework.h"
#include "core/Timer.h"
#include "graphics/TextureAtlas.h"
#include "physics/Collision.h"
#include "scene/Actor.h"
#include "scene/AIType.h"
#include "scene/Scene.h"
#include "scripting/LUAModule.h"
#include "serialization/TXMLWrapper.h"
#include "serialization/XMLFileNode.h"

#include <algorithm>
#include <cctype>
#include <string>

using namespace DavinciEngine;

namespace
{
	std::string ResolveScriptPath(const std::string& scriptPath)
	{
		if (scriptPath.empty())
		{
			return "";
		}

		Framework* fw = Framework::GetInstance();
		std::string direct = fw->ResolveContentPath(scriptPath);
		if (Verify_Exists(direct.c_str(), false))
		{
			return direct;
		}

		return fw->ResolveContentPath("scripts/" + scriptPath);
	}
}

Actor::Actor()
	: m_pAIType(nullptr), m_pSprite(nullptr), m_pTextureAtlas(nullptr), m_pAttributes(nullptr)
{}

Actor::Actor(const Actor& other, const std::string& instanceName)
{
	Copy(*this, other, instanceName);
}

Actor::~Actor()
{
	if (m_pAttributes) {
		delete m_pAttributes;
		m_pAttributes = nullptr;
	}
	if (m_pAIType) {
		m_pAIType->Destroy();
		m_pAIType = nullptr;
	}
	if (m_pSprite)
	{
		delete m_pSprite;
		m_pSprite = nullptr;
	}
	if (m_pTextureAtlas) {
		// Deleted when SpriteAnimation object was deleted.
		m_pTextureAtlas = nullptr;
	}
}

void Actor::Copy(Actor& newActor, const Actor& other, const std::string& instanceName)
{
	newActor.m_sActorType = other.m_sActorType;
	newActor.m_sObjectName = instanceName.empty() ? other.m_sActorType : instanceName;
	newActor.m_pAttributes = other.m_pAttributes ? new Attributes(*other.m_pAttributes) : new Attributes();
	newActor.m_pAIType = other.m_pAIType ? AIType::AI_GetAIType(other.m_pAIType->m_sName) : nullptr;
	newActor.CopyTags(other);
	if (other.m_pSprite)
	{
		newActor.m_pSprite = new SpriteAnimation(*other.m_pSprite);
		newActor.m_pTextureAtlas = newActor.m_pSprite->m_pTextureAtlas;
		newActor.SetGraphic(newActor.m_pSprite);
	}
	if (other.GetCollider())
	{
		newActor.SetCollider(other.GetCollider()->Clone());
	}
	newActor.scale = other.scale;
	newActor.rotation = other.rotation;
	newActor.m_fDepth = other.m_fDepth;
	newActor.m_bIsVisible = other.m_bIsVisible;
	newActor.m_vec2FollowCamera = other.m_vec2FollowCamera;
	newActor.m_pInput = other.m_pInput;
	newActor.inputs = other.inputs;
	newActor.m_iLayer = other.m_iLayer;
	newActor.m_sScriptPath = other.m_sScriptPath;
	newActor.m_bUseDefaultInput = other.m_bUseDefaultInput;
	newActor.m_bUseDefaultAI = other.m_bUseDefaultAI;
	newActor.m_sShaderVert = other.m_sShaderVert;
	newActor.m_sShaderFrag = other.m_sShaderFrag;
	Log("Actor duplicated successfully for actor type [%s] as '%s'.", newActor.m_sActorType.c_str(), newActor.m_sObjectName.c_str());
}

bool Actor::LoadActor(const char* actorType, float xPos, float yPos)
{
	return SpawnActor(actorType, xPos, yPos) != nullptr;
}

Actor* Actor::SpawnActor(const char* actorType, float xPos, float yPos, const char* instanceName)
{
	if (!actorType || actorType[0] == '\0')
	{
		Error("SpawnActor called with empty actorType.");
		return nullptr;
	}

	Log("Loading new actor type [%s].", actorType);

	const bool hasInstanceName = (instanceName != nullptr && instanceName[0] != '\0');
	Actor* pExisting = dynamic_cast<Actor*>(Scene::Duplicate(actorType));
	Actor* pActor = nullptr;

	if (pExisting == nullptr) {
		pActor = new Actor();
		pActor->m_sObjectName = hasInstanceName ? instanceName : actorType;
		std::string file = actorType;
		std::transform(file.begin(), file.end(), file.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		std::string xmlPath = Framework::GetInstance()->ResolveContentPath("assets/actors/" + file + ".xml");
		if (!pActor->LoadXML(xmlPath)) {
			delete pActor;
			return nullptr;
		}
		if (!hasInstanceName && !pActor->m_sActorType.empty())
		{
			pActor->m_sObjectName = pActor->m_sActorType;
		}
		Log("XML file loaded successfully for actor type [%s] as '%s'.", pActor->m_sActorType.c_str(), pActor->m_sObjectName.c_str());
	}
	else {
		pActor = new Actor(*pExisting, hasInstanceName ? instanceName : pExisting->m_sActorType);
	}

	pActor->objectType = ACTOR;
	pActor->position.x = xPos;
	pActor->position.y = yPos;
	pActor->m_iLayer = 0;

	Scene::GetInstance()->Add(pActor);
	return pActor;
}

bool Actor::LoadXML(const std::string& xmlDocument)
{
	TXMLWrapper xmlObj(xmlDocument);
	if (!xmlObj.m_bIsOpen || !xmlObj.GetRoot())
	{
		return false;
	}

	xmlObj.GetObjectName(&m_sActorType);
	if (m_sObjectName.empty())
	{
		m_sObjectName = m_sActorType;
	}

	// Attributes (always allocate so Lua can attach custom attributes at runtime)
	m_pAttributes = new Attributes();
	tinyxml2::XMLElement* xmlAttributes = xmlObj.GetRoot()->FirstChildElement("Attributes");
	if (xmlAttributes)
	{
		m_pAttributes->Load(xmlAttributes);
	}

	// Tags
	tinyxml2::XMLElement* xmlTags = xmlObj.GetRoot()->FirstChildElement("Tags");
	if (xmlTags)
	{
		LoadTags(xmlTags);
		if (m_sActorType == "Player" && !HasTag("PLAYER")) {
			Error("PLAYER tag must be defined for Actor Type Player!");
			return false;
		}
		else if (!HasTag("ACTOR")) {
			Error("ACTOR tag must be defined for Actor Type %s!", m_sActorType.c_str());
			return false;
		}
	}

	// Optional AI type (non-Player actors only need it if "aitype" attribute is specified)
	if (m_sActorType != "Player" && m_pAttributes->HasAttribute("aitype"))
	{
		char* aiName = m_pAttributes->GetAttribute<char*>("aitype");
		if (aiName != nullptr && aiName[0] != '\0')
		{
			m_pAIType = AIType::AI_GetAIType(aiName);
			if (m_pAIType == nullptr) {
				Warning("AI information '%s' was not loaded for Actor Type %s!", aiName, m_sActorType.c_str());
			}
		}
	}

	// Texture atlas
	tinyxml2::XMLElement* xmlTextureAtlas = xmlObj.GetRoot()->FirstChildElement("TextureAtlas");
	if (xmlTextureAtlas)
	{
		m_pTextureAtlas = new TextureAtlas();
		m_pTextureAtlas->Load(xmlTextureAtlas);
	}
	else {
		Warning("TextureAtlas not loaded for Actor Type %s!", m_sActorType.c_str());
	}

	// Animations
	tinyxml2::XMLElement* xmlAnimations = xmlObj.GetRoot()->FirstChildElement("Animations");
	if (xmlAnimations && m_pTextureAtlas != nullptr)
	{
		m_pSprite = SpriteAnimation::Load(xmlAnimations, m_pTextureAtlas);
		float speed = m_pAttributes->GetAttribute<float>("speed");
		if (speed != 0) { m_pSprite->m_fSpeed = speed; }
		SetGraphic(m_pSprite);
	}
	else {
		Warning("Animations not loaded for Actor Type %s!", m_sActorType.c_str());
	}

	// Optional custom shader
	tinyxml2::XMLElement* xmlShader = xmlObj.GetRoot()->FirstChildElement("Shader");
	if (xmlShader && m_pSprite != nullptr)
	{
		std::string vertPath;
		std::string fragPath;
		XMLFileNode xmlShaderNode(xmlShader);
		xmlShaderNode.Read("vert", vertPath);
		xmlShaderNode.Read("frag", fragPath);
		if (!vertPath.empty() && !fragPath.empty())
		{
			SetShader(vertPath, fragPath);
		}
		else
		{
			Warning("Shader element for Actor Type %s is missing 'vert' or 'frag' attribute!", m_sActorType.c_str());
		}
	}

	// Optional blend mode on <Animations blend="alpha|additive|multiply|none"/>
	if (xmlAnimations && m_pSprite != nullptr)
	{
		std::string blendName;
		XMLFileNode animNode(xmlAnimations);
		animNode.Read("blend", blendName);
		if (!blendName.empty())
		{
			SetBlendModeByName(blendName);
		}
	}

	// Optional Lua script (<Script file="scripts/..." defaultInput="true|false" defaultAI="true|false"/>)
	tinyxml2::XMLElement* xmlScript = xmlObj.GetRoot()->FirstChildElement("Script");
	if (xmlScript)
	{
		XMLFileNode scriptNode(xmlScript);
		scriptNode.Read("file", m_sScriptPath);
		scriptNode.Read("defaultInput", m_bUseDefaultInput);
		scriptNode.Read("defaultAI", m_bUseDefaultAI);
	}

	// Collision
	tinyxml2::XMLElement* xmlCollision = xmlObj.GetRoot()->FirstChildElement("Collision");
	if (xmlCollision)
	{
		SetCollider(Collider::Load(xmlCollision));
	}
	else {
		Warning("Collisions not loaded for Actor Type %s!", m_sActorType.c_str());
	}

	// Inputs
	tinyxml2::XMLElement* xmlInputs = xmlObj.GetRoot()->FirstChildElement("Inputs");
	if (xmlInputs)
	{
		m_pInput = Input::GetInstance();
		LoadInputs(xmlInputs);
	}

	return true;
}

bool Actor::LoadScriptEnvironment()
{
	if (m_sScriptPath.empty())
	{
		return false;
	}

	std::string resolved = ResolveScriptPath(m_sScriptPath);
	m_bScriptLoaded = LUAModule::GetInstance()->ExecuteInEnvironment(resolved, m_scriptEnv);
	return m_bScriptLoaded;
}

void Actor::SetScript(const std::string& scriptPath)
{
	m_sScriptPath = scriptPath;
	m_bScriptLoaded = false;
	if (!m_sScriptPath.empty() && m_pScene != nullptr)
	{
		if (LoadScriptEnvironment())
		{
			LUAModule::GetInstance()->CallHook(m_scriptEnv, "onCreate", this);
		}
	}
}

void Actor::OnAdd()
{
	if (!m_sScriptPath.empty() && !m_bScriptLoaded)
	{
		LoadScriptEnvironment();
	}
	if (m_bScriptLoaded)
	{
		LUAModule::GetInstance()->CallHook(m_scriptEnv, "onCreate", this);
	}
	if (m_pSprite)
	{
		m_pSprite->UpdateFrame(0.0f);
	}
}

void Actor::OnRemove()
{
	if (m_bScriptLoaded)
	{
		LUAModule::GetInstance()->CallHook(m_scriptEnv, "onDestroy", this);
	}
}

void Actor::Update()
{
	if (m_pSprite && m_pSprite->m_bIsMoving) {
		glm::vec2 prePosition(position);
		m_pSprite->Move(position);
		CheckCollisions(prePosition);
	}

	DetectOthers();

	if (m_bUseDefaultInput)
	{
		InputChecks();
	}

	if (m_bScriptLoaded)
	{
		LUAModule::GetInstance()->CallHook(m_scriptEnv, "onInput", this);
	}

	if (m_bUseDefaultAI && !HasTag("PLAYER") && m_pAIType != nullptr)
	{
		AIRoutine();
	}

	const float dt = static_cast<float>(Timer::GetInstance()->GetDeltaTime());
	if (m_bScriptLoaded)
	{
		LUAModule::GetInstance()->CallHook(m_scriptEnv, "onUpdate", this, dt);
	}

	if (m_pSprite)
	{
		m_pSprite->Animate();
		m_pSprite->UpdateFrame(dt);
	}
}

void Actor::CheckCollisions(glm::vec2& prePosition)
{
	Collider* hit = Collide("ACTOR");
	if (hit != nullptr) {
		position = prePosition;
		if (m_pSprite)
		{
			m_pSprite->m_bIsMoving = false;
		}
		if (m_bScriptLoaded)
		{
			Actor* other = dynamic_cast<Actor*>(hit->GetObject());
			LUAModule::GetInstance()->CallHook(m_scriptEnv, "onCollide", this, other);
		}
	}
}

void Actor::AIRoutine()
{
	if (!nearbyPawns.empty() && m_pSprite) {
		for (auto i = nearbyPawns.begin(); i != nearbyPawns.end(); ++i) {
			if ((*i)->HasTag("PLAYER")) {
				if (glm::distance(position, (*i)->position) > 80) {
					m_pSprite->m_sCurrentAction = "walking";
					m_pSprite->MoveTo((*i)->position, position);
					break;
				}
				else {
					break;
				}
			}
		}
	}
}

void Actor::DetectOthers()
{
	nearbyPawns.clear();
	if (m_pScene != nullptr && !HasTag("PLAYER") && m_pAIType != nullptr) {
		m_pScene->GetNearbyObjectTypes(nearbyPawns, this, m_pAIType->m_fDetectRange);
	}
}

std::string Actor::CheckAttitude(const Actor* otherActor) const
{
	if (otherActor != nullptr && m_pAIType != nullptr) {
		if (this->m_sActorType == otherActor->m_sActorType) {
			return this->m_pAIType->m_sAttitudeToFamily;
		}
		else if (otherActor->m_sActorType == "Player") {
			return this->m_pAIType->m_sAttitudeToPlayer;
		}
		else {
			return this->m_pAIType->m_sAttitudeToOthers;
		}
	}
	return "";
}

void Actor::InputChecks() {
	if (inputs.empty() || m_pInput == nullptr || m_pSprite == nullptr) {
		return;
	}

	if (m_pInput->IsMouseButtonHeld(MOUSE_BUTTON_LEFT)) {
		if (HasTag("PLAYER")) {
			m_pSprite->m_sCurrentAction = inputs["MouseClickLeftMap"];
			m_pSprite->MoveTo(m_pInput->GetMousePosition(), position);
		}
	}
}

void Actor::MouseLeftClick()
{
}

// --- Attributes ---
bool Actor::HasAttribute(const std::string& name) const
{
	return m_pAttributes && m_pAttributes->HasAttribute(name);
}

int Actor::GetInt(const std::string& name) const
{
	return m_pAttributes ? m_pAttributes->GetAttribute<int>(name) : 0;
}

float Actor::GetFloat(const std::string& name) const
{
	return m_pAttributes ? m_pAttributes->GetAttribute<float>(name) : 0.0f;
}

double Actor::GetDouble(const std::string& name) const
{
	return m_pAttributes ? m_pAttributes->GetAttribute<double>(name) : 0.0;
}

std::string Actor::GetString(const std::string& name) const
{
	if (!m_pAttributes) return "";
	char* val = m_pAttributes->GetAttribute<char*>(name);
	return val ? std::string(val) : "";
}

void Actor::SetInt(const std::string& name, int value)
{
	if (!m_pAttributes) m_pAttributes = new Attributes();
	m_pAttributes->SetAttribute(name, value);
}

void Actor::SetFloat(const std::string& name, float value)
{
	if (!m_pAttributes) m_pAttributes = new Attributes();
	m_pAttributes->SetAttribute(name, value);
}

void Actor::SetDouble(const std::string& name, double value)
{
	if (!m_pAttributes) m_pAttributes = new Attributes();
	m_pAttributes->SetAttribute(name, value);
}

void Actor::SetString(const std::string& name, const std::string& value)
{
	if (!m_pAttributes) m_pAttributes = new Attributes();
	m_pAttributes->SetAttributeString(name, value);
}

// --- Movement & Animation ---
void Actor::MoveTo(float x, float y)
{
	if (m_pSprite)
	{
		m_pSprite->MoveTo(glm::vec2(x, y), position);
	}
}

void Actor::StopMoving()
{
	if (m_pSprite) m_pSprite->StopMoving();
}

bool Actor::IsMoving() const
{
	return m_pSprite ? m_pSprite->IsMoving() : false;
}

void Actor::SetSpeed(float speed)
{
	if (m_pSprite) m_pSprite->m_fSpeed = speed;
}

float Actor::GetSpeed() const
{
	return m_pSprite ? m_pSprite->m_fSpeed : 0.0f;
}

void Actor::PlayAnimation(const std::string& name)
{
	if (m_pSprite) m_pSprite->Play(name);
}

void Actor::SetFacing(const std::string& dir)
{
	if (m_pSprite) m_pSprite->SetFacingDirectionByName(dir);
}

std::string Actor::GetFacing() const
{
	return m_pSprite ? m_pSprite->GetFacingDirectionName() : "";
}

void Actor::SetAction(const std::string& action)
{
	if (m_pSprite) m_pSprite->SetAction(action);
}

std::string Actor::GetAction() const
{
	return m_pSprite ? m_pSprite->GetAction() : "";
}

std::string Actor::GetCurrentAnimation() const
{
	return m_pSprite ? m_pSprite->GetCurrentAnimationName() : "";
}

std::vector<std::string> Actor::GetAnimationNames() const
{
	return m_pSprite ? m_pSprite->GetAnimationNames() : std::vector<std::string>{};
}

// --- Rendering & Shaders ---
void Actor::SetShader(const std::string& vertPath, const std::string& fragPath)
{
	if (m_pSprite)
	{
		m_pSprite->SetShader(vertPath, fragPath);
		m_sShaderVert = vertPath;
		m_sShaderFrag = fragPath;
	}
}

void Actor::SetBlendMode(int blendMode)
{
	if (m_pSprite && blendMode >= Graphic::BLEND_NONE && blendMode <= Graphic::BLEND_MULTIPLY)
	{
		m_pSprite->blend = static_cast<Graphic::BlendType>(blendMode);
	}
}

void Actor::SetBlendModeByName(const std::string& name)
{
	if (!m_pSprite) return;
	std::string lower = name;
	std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	if (lower == "none") m_pSprite->blend = Graphic::BLEND_NONE;
	else if (lower == "alpha") m_pSprite->blend = Graphic::BLEND_ALPHA;
	else if (lower == "additive") m_pSprite->blend = Graphic::BLEND_ADDITIVE;
	else if (lower == "multiply") m_pSprite->blend = Graphic::BLEND_MULTIPLY;
	else Warning("Unknown blend mode '%s' on Actor '%s'.", name.c_str(), m_sObjectName.c_str());
}

std::string Actor::GetBlendModeName() const
{
	if (!m_pSprite) return "alpha";
	switch (m_pSprite->blend)
	{
	case Graphic::BLEND_NONE:     return "none";
	case Graphic::BLEND_ALPHA:    return "alpha";
	case Graphic::BLEND_ADDITIVE: return "additive";
	case Graphic::BLEND_MULTIPLY: return "multiply";
	default:                      return "alpha";
	}
}

std::vector<Actor*> Actor::GetNearbyActors() const
{
	std::vector<Actor*> out;
	out.reserve(nearbyPawns.size());
	for (Object* obj : nearbyPawns)
	{
		if (Actor* a = dynamic_cast<Actor*>(obj))
		{
			out.push_back(a);
		}
	}
	return out;
}