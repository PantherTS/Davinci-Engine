#ifndef ACTOR_H
#define ACTOR_H

#include "graphics/SpriteAnimation.h"
#include "scene/AIType.h"
#include "scene/Attribute.h"
#include "scene/Object.h"
#include <list>
#include <sol/sol.hpp>
#include <string>
#include <vector>

namespace DavinciEngine{

	class TextureAtlas;
	class Attributes;

	////////////////////////////////////////////////////////////////////////////////////////////////////
	/// <summary> The Actor object represents any pawn in the game (players, NPCs, props). </summary>
	////////////////////////////////////////////////////////////////////////////////////////////////////
	class Actor : public Object
	{
	public:
		static bool LoadActor(const char *actorType, float xPos = 0.0f, float yPos = 0.0f);
		static Actor* SpawnActor(const char *actorType, float xPos = 0.0f, float yPos = 0.0f, const char* instanceName = nullptr);

		// Typed attribute accessors (safe for C++ and Lua)
		bool HasAttribute(const std::string& name) const;
		int GetInt(const std::string& name) const;
		float GetFloat(const std::string& name) const;
		double GetDouble(const std::string& name) const;
		std::string GetString(const std::string& name) const;
		void SetInt(const std::string& name, int value);
		void SetFloat(const std::string& name, float value);
		void SetDouble(const std::string& name, double value);
		void SetString(const std::string& name, const std::string& value);

		void MouseLeftClick();

		const std::string &GetType() override { return m_sActorType; }
		TextureAtlas *GetTextureAtlas() const { return m_pTextureAtlas; }
		SpriteAnimation *GetSprite() const { return m_pSprite; }
		AIType *GetAIType() const { return m_pAIType; }
		Attributes *GetAttributes() const { return m_pAttributes; }

		// Movement & animation
		void MoveTo(float x, float y);
		void StopMoving();
		bool IsMoving() const;
		void SetSpeed(float speed);
		float GetSpeed() const;

		void PlayAnimation(const std::string& name);
		void SetFacing(const std::string& dir);
		std::string GetFacing() const;
		void SetAction(const std::string& action);
		std::string GetAction() const;
		std::string GetCurrentAnimation() const;
		std::vector<std::string> GetAnimationNames() const;

		// Rendering & shaders
		void SetShader(const std::string& vertPath, const std::string& fragPath);
		const std::string& GetShaderVert() const { return m_sShaderVert; }
		const std::string& GetShaderFrag() const { return m_sShaderFrag; }
		void SetBlendMode(int blendMode);
		void SetBlendModeByName(const std::string& name);
		std::string GetBlendModeName() const;

		// Scripting & behavior flags
		void SetScript(const std::string& scriptPath);
		bool LoadScriptEnvironment();
		void SetUseDefaultInput(bool enabled) { m_bUseDefaultInput = enabled; }
		bool GetUseDefaultInput() const { return m_bUseDefaultInput; }
		void SetUseDefaultAI(bool enabled) { m_bUseDefaultAI = enabled; }
		bool GetUseDefaultAI() const { return m_bUseDefaultAI; }

		std::vector<Actor*> GetNearbyActors() const;

	protected:
		~Actor() override;

	private:
		Actor();
		Actor(const Actor &other, const std::string &instanceName = "");

		bool LoadXML(const std::string &xmlDocument);
		void AIRoutine();
		void Update() override;
		void OnAdd() override;
		void OnRemove() override;
		void CheckCollisions(glm::vec2 &prePosition);
		void InputChecks() override;
		void DetectOthers();
		std::string CheckAttitude(const Actor *otherActor) const;
		static void Copy(Actor &newActor, const Actor &other, const std::string &instanceName = "");

		SpriteAnimation *m_pSprite = nullptr;
		AIType *m_pAIType = nullptr;
		std::string m_sActorType;
		Attributes *m_pAttributes = nullptr;
		TextureAtlas *m_pTextureAtlas = nullptr;
		std::list<Object*> nearbyPawns;

		// Per-instance Lua scripting state
		sol::environment m_scriptEnv;
		bool m_bScriptLoaded = false;
		bool m_bUseDefaultInput = true;
		bool m_bUseDefaultAI = true;

		// Tracked for scene serialization
		std::string m_sShaderVert;
		std::string m_sShaderFrag;
	};
};
#endif