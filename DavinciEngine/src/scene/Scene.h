#ifndef SCENE_H
#define SCENE_H

#include "platform/Window.h"
#include "scene/Camera.h"
#include "scene/Object.h"
#include "ui/GUI.h"
#include <list>
#include <map>
#include <regex>
#include <sol/sol.hpp>
#include <sstream>
#include <string>
#include <vector>

namespace DavinciEngine{
		
		class Object;
		class GUI;

		////////////////////////////////////////////////////////////////////////////////////////////////////
		/// <summary> The Scene Manager. Holds all Objects within it, manages cameras,
		///           declarative Scene XML loading/saving, and per-scene Lua lifecycle scripts. </summary>
		////////////////////////////////////////////////////////////////////////////////////////////////////
		class Scene
		{
		public:
			static Scene *GetInstance();

			void Add(Object *object);
			void Remove(Object *object);
			void Destroy();

			void Update();
			void Render();

			// Scene loading / saving / scripting
			bool LoadScene(const std::string& sceneNameOrPath);
			void QueueSceneLoad(const std::string& sceneNameOrPath);
			bool SaveSceneXML(const std::string& scenePath);
			const std::string& GetSceneName() const { return m_sSceneName; }

			static Object *Duplicate(const std::string &objectType);
			bool VerifyExists(const std::string &objectName);

			Object &GetPlayer();
			Object *GetPlayerPtr();
			Object *FindObject(const std::string& objectName);
			std::vector<Object*> GetObjectsByTag(const std::string& tag);
			std::vector<Object*> GetAllObjects();

			void ClearScene();
			void SetObjectLayer(Object* object, int newLayer);

			void GetNearbyObjectTypes(std::list<Object*> &objects, Object* otherObject, float range);

			void ObjectAddTag(Object *object, const std::string& tag);
			void ObjectRemoveTag(Object *object, const std::string& tag);
			Object *GetFirstTag(const std::string& tag);
			std::list<Object*> *GetAllTags(const std::string& tag);
			const int GetTagCount(const std::string& tag);

			// Camera Functions
			void AddCamera(OrthographicCamera* camera);
			OrthographicCamera* GetCamera(int cameraIndex = 0);

			bool m_bIsVisible;
			GUI* m_pGUI;

		protected:
			void ResolveObjectChanges();
			
		private:
			Scene();
			~Scene();

			bool LoadSceneXML(const std::string& resolvedXmlPath);
			bool LoadSceneScript(const std::string& scriptPath);
			void UnloadSceneScript();
			void DestroyAllCameras();
			void UpdateLayerList(Object *object, bool remove);
			bool IsNameInUse(const std::string& name) const;
			std::string MakeUniqueName(const std::string& baseName) const;
			
			static Scene *m_pScene;
			Window *m_pWindow;

			static std::map<std::string, Object*> SceneObjects;
			static std::multimap<int, Object*> LayeredSceneObjects;
			static std::map<std::string, Object*> toAdd;
			static std::map<std::string, Object*> toRemove;
			static std::list<OrthographicCamera*> cameras;
			static std::map<std::string, std::list<Object*>> tagMap;
			static std::list<UIControl*> UIControls;

			std::string m_sSceneName;
			std::string m_sSceneScriptPath;
			std::string m_sPendingSceneLoad;
			bool m_bIsUpdating = false;
			sol::environment m_sceneScriptEnv;
			bool m_bSceneScriptLoaded = false;
		};
};
#endif