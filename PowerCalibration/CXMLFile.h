#pragma once

#include "GlobalDefine.h"
#include "tinyxml2.h"
#include <string>
using namespace std;

class CXmlFile
{
public:
	CXmlFile();
	~CXmlFile();

	bool LoadFile(CString fileName);
	bool SetElementFromDoc(CString strEleName1);
	bool SetElementFromDoc(CString strEleName1, tinyxml2::XMLElement* element);
	//tinyxml2::XMLElement SetElementFromDocTest(CString strEleName1);
	bool SetElement(CString strEleName1);
	//bool GetElementFromDoc(tinyxml2::XMLDocument* doc, CString strEleName1, CString strEleName2, tinyxml2::XMLElement* element);
	//bool GetElementFromDoc(tinyxml2::XMLDocument* doc, CString strEleName1, CString strEleName2, CString strEleName3, tinyxml2::XMLElement* element);
	//bool GetElementFromElement(tinyxml2::XMLElement* elementOrigin, CString strEleName1, tinyxml2::XMLElement* elementResult);
	//bool GetElementFromElement(tinyxml2::XMLElement* element, CString strEleName1);
	//bool GetNextSiblingElementFromElement(tinyxml2::XMLElement* elementOrigin, CString strEleName1, tinyxml2::XMLElement* elementResult);

	bool TextToString(CString* strText);
	bool TextToInt(int* result);
	bool TextToBool(bool* result);
	bool TextToDouble(double* result);

	bool TextToString(tinyxml2::XMLElement* element, CString* strText);
	bool TextToInt(tinyxml2::XMLElement* element, int* result);
	bool TextToBool(tinyxml2::XMLElement* element, bool* result);
	bool TextToDouble(tinyxml2::XMLElement* element, double* result);

	std::string ToStdString(CString string);
	CString GetErrorString(tinyxml2::XMLError error);

	tinyxml2::XMLDocument m_Document;
	tinyxml2::XMLElement* m_Element;

private:


};

