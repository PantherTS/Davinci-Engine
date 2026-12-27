#ifndef BUTTON_H
#define BUTTON_H

#include "ui/UIControl.h"
#include <functional>

namespace DavinciEngine {

	/// <summary>
	/// 
	/// </summary>
	class Button : public UIControl
	{
	public:
		Button();
		~Button() override;

		void Render(const glm::mat4& projection) override;
		void Update() override;
		void InputChecks() override;

		void SetOnClick(std::function<void()> callback) { m_onClick = std::move(callback); }
		bool IsHovered() const { return m_bIsHovered; }
		void Load(FileNode* fileNode) override;

	private:
		std::function<void()> m_onClick = nullptr;
	};
}
#endif