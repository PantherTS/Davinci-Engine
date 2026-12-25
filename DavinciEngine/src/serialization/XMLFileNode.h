#ifndef XMLFILENODE_H
#define XMLFILENODE_H

#include "core/FileNode.h"
#include "core/SystemTypes.h"
#include "glm/glm.hpp"
#include "tinyxml2.h"

namespace DavinciEngine
{
	class XMLFileNode : public FileNode
	{
	public:
		XMLFileNode();
		XMLFileNode(tinyxml2::XMLElement *element);

		void Write(const std::string &name, const int &value) override;
		void Write(const std::string &name, const float &value) override;
		void Write(const std::string &name, const double &value) override;
		void Write(const std::string &name, const char *&value) override;
		void Write(const std::string &name, const std::string &value) override;
		void Write(const std::string &name, const glm::vec2 &value) override;
		//void Write(const std::string &name, const Color &value);
		void Write(const std::string &name, const bool &value) override;

		void Read(const std::string &name, int &value) override;
		void Read(const std::string &name, float &value) override;
		void Read(const std::string &name, double &value) override;
		void Read(const std::string &name, char *&value) override;
		void Read(const std::string &name, std::string &value) override;
		void Read(const std::string &name, glm::vec2 &value) override;
		//void Read(const std::string &name, Color &value);
		void Read(const std::string &name, bool &value) override;

		tinyxml2::XMLElement *element;
	};
}
#endif