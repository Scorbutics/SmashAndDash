#pragma once

#include <iostream>
#include "Base/IO/Readers/IniReader.h"


class CreatureDescriptor
{
	public:
	CreatureDescriptor();

	bool load(const ska::IniReader& data, const std::string& block);

	std::string getName();
	std::string getType(unsigned int number);
	std::string getDescription();
	char getCaptureRate();
	std::string getClass();

	void setName(std::string name);
	void setClass(std::string classe);
	void setType(unsigned int number, std::string type);
	void setDescription(std::string description);
	void setCaptureRate(char captureRate);

	~CreatureDescriptor();

	private:
	std::string m_name, m_class;
	std::string m_type1;
	std::string m_type2;
	std::string m_description;
	char m_captureRate;

};
