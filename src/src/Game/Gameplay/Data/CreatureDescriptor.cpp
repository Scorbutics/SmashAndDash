#include "CreatureDescriptor.h"
#include "Base/IO/Readers/IniReader.h"

CreatureDescriptor::CreatureDescriptor()
{
	m_name = "mob";
	m_type1 = "Aucun";
	m_type2 = "Aucun";
	m_class = "mob";
	m_description = "Aucune";
	m_captureRate = 0;
}

std::string CreatureDescriptor::getName()
{
	return m_name;
}

std::string CreatureDescriptor::getType(unsigned int number)
{
	if(number == 1)
		return m_type1;
	else
		return m_type2;
}

std::string CreatureDescriptor::getDescription()
{
	return m_description;
}

char CreatureDescriptor::getCaptureRate()
{
	return m_captureRate;
}

void CreatureDescriptor::setName(std::string name)
{
	m_name = name;
}

void CreatureDescriptor::setType(unsigned int number, std::string type)
{
	if(number == 1)
		m_type1 = type;
	else if(number == 2)
		m_type2 = type;
}

void CreatureDescriptor::setDescription(std::string description)
{
	m_description = description;
}

void CreatureDescriptor::setCaptureRate(char captureRate)
{
	m_captureRate = captureRate;
}

void CreatureDescriptor::setClass( std::string classe )
{
	m_class = classe;
}

std::string CreatureDescriptor::getClass()
{
	return m_class;
}

bool CreatureDescriptor::load(const ska::IniReader& data, const std::string& block)
{
	if(data.isLoaded()) {
		// A missing field has a default value (some monsters have no "class")
		const auto text = [&data, &block](const std::string& field, const std::string& defaultValue) {
			return data.exists(block + " " + field) ? data.get<std::string>(block + " " + field) : defaultValue;
		};
		m_name = text("name", "?");
		m_type1 = text("type1", "");
		m_type2 = text("type2", "");
		m_class = text("class", "");
		m_description = text("description", "");
		m_captureRate = static_cast<char>(data.exists(block + " capture_rate") ? data.get<int>(block + " capture_rate") : 0);

		return true;
	}


	return false;
}

CreatureDescriptor::~CreatureDescriptor()
{}

