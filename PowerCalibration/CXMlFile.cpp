#include "pch.h"
#include "CXMLFile.h"
#include "GlobalDefine.h"
#include "tinyxml2.h"
#include <string>
using namespace std;

CXmlFile::CXmlFile()
{
	m_Element = NULL;
}

CXmlFile::~CXmlFile()
{
}

bool CXmlFile::LoadFile(CString fileName)
{
	CString strFunc(__func__);
	CString strErr;
	tinyxml2::XMLError ErrXML;
	
	ErrXML = m_Document.LoadFile(ToStdString(fileName).c_str());
	strErr = GetErrorString(ErrXML);

	if (ErrXML != tinyxml2::XMLError::XML_SUCCESS)
	{
		TRACE(_T("[PWR] %s Error:%s\n"), strFunc, strErr);
		return false;
	}

	return true;
}

bool CXmlFile::SetElementFromDoc(CString strEleName1)
{
	CString strFunc(__func__);
	tinyxml2::XMLHandle docHandle(m_Document);	

	m_Element = docHandle.FirstChildElement(ToStdString(strEleName1).c_str()).ToElement();
	if (m_Element == NULL)
	{
		TRACE(_T("[PWR] %s Element is Null (%s)\n"), strFunc, strEleName1);
		return false;
	}

	return true;
}

bool CXmlFile::SetElementFromDoc(CString strEleName1, tinyxml2::XMLElement* element)
{
	CString strFunc(__func__);
	tinyxml2::XMLHandle docHandle(m_Document);
	static tinyxml2::XMLElement* temp;




	m_Element = docHandle.FirstChildElement(ToStdString(strEleName1).c_str()).ToElement();
	if (m_Element == NULL)
	{
		TRACE(_T("[PWR] %s Element is Null (%s)\n"), strFunc, strEleName1);
		return false;
	}
	m_Element->DeepClone();
	m_Element = m_Document.FirstChildElement(ToStdString(strEleName1).c_str());
	element = m_Element;
	return true;
}

//tinyxml2::XMLElement CXmlFile::SetElementFromDocTest(CString strEleName1)
//{
//	CString strFunc(__func__);
//	tinyxml2::XMLHandle docHandle(m_Document);
//	tinyxml2::XMLElement temp;
//
//	m_Element = docHandle.FirstChildElement(ToStdString(strEleName1).c_str()).ToElement();
//	if (m_Element == NULL)
//	{
//		TRACE(_T("[PWR] %s Element is Null (%s)\n"), strFunc, strEleName1);
//		return false;
//	}
//
//	element = m_Element;
//
//	return true;
//}

bool CXmlFile::SetElement(CString strEleName1)
{
	CString strFunc(__func__);

	m_Element = m_Element->FirstChildElement(ToStdString(strEleName1).c_str())->ToElement();
	if (m_Element == NULL)
	{
		TRACE(_T("[PWR] %s Element is Null (%s)\n"), strFunc, strEleName1);
		return false;
	}

	return true;
}



//
//bool CXmlFile::GetElementFromDoc(tinyxml2::XMLDocument* doc, CString strEleName1, CString strEleName2, tinyxml2::XMLElement* element)
//{
//	tinyxml2::XMLHandle docHandle(doc);
//	std::string strName1 = CT2CA(strEleName1);
//	std::string strName2 = CT2CA(strEleName2);
//
//	//element = docHandle.FirstChildElement(strName1.c_str()).FirstChildElement(strName2.c_str()).ToElement();
//
//
//	if (GetElementFromDoc(doc, strEleName1, element) == true)
//	{
//		if (GetElementFromElement(element, strEleName2) == true)
//		{
//			return true;
//		}
//	}
//
//
//	return true;
//}
//
//bool CXmlFile::GetElementFromDoc(tinyxml2::XMLDocument* doc, CString strEleName1, CString strEleName2, CString strEleName3, tinyxml2::XMLElement* element)
//{
//	tinyxml2::XMLHandle docHandle(doc);
//	std::string strName1 = CT2CA(strEleName1);
//	std::string strName2 = CT2CA(strEleName2);
//	std::string strName3 = CT2CA(strEleName3);
//
//	//element = docHandle.FirstChildElement(strName1.c_str()).FirstChildElement(strName2.c_str()).FirstChildElement(strName3.c_str()).ToElement();
//
//	if (GetElementFromDoc(doc, strEleName1, element) == true)
//	{
//		if (element == NULL)
//		{
//			TRACE(_T("[PWR] 11111111\n"));
//
//		}
//
//		if (GetElementFromElement(element, strEleName2) == true)
//		{
//			if (element == NULL)
//			{
//				TRACE(_T("[PWR] 11111111\n"));
//
//			}
//
//			if (GetElementFromElement(element, strEleName3) == true)
//			{
//				return true;
//			}
//		}
//	}
//
//
//	return true;
//}
//
//bool CXmlFile::GetElementFromElement(tinyxml2::XMLElement* elementOrigin, CString strEleName1, tinyxml2::XMLElement* elementResult)
//{
//	if (elementOrigin == NULL)
//	{
//		return false;
//	}
//
//	std::string strName1 = CT2CA(strEleName1);
//
//	elementResult = elementOrigin->FirstChildElement(strName1.c_str())->ToElement();
//	if (elementResult == NULL)
//	{
//		return false;
//	}
//
//	return true;
//}
//
//bool CXmlFile::GetElementFromElement(tinyxml2::XMLElement* element, CString strEleName1)
//{
//	if (element == NULL)
//	{
//		return false;
//	}
//
//	std::string strName1 = CT2CA(strEleName1);
//
//	element = element->FirstChildElement(strName1.c_str())->ToElement();
//
//	if (element == NULL)
//	{
//		return false;
//	}
//
//	return true;
//}
//
//bool CXmlFile::GetNextSiblingElementFromElement(tinyxml2::XMLElement* elementOrigin, CString strEleName1, tinyxml2::XMLElement* elementResult)
//{
//	if (elementOrigin == NULL)
//	{
//		return false;
//	}
//
//	std::string strName1 = CT2CA(strEleName1);
//
//	elementResult = elementOrigin->NextSiblingElement(strName1.c_str());
//	if (elementResult == NULL)
//	{
//		return false;
//	}
//
//	return true;
//}

bool CXmlFile::TextToString(CString* strText)
{
	CString strTemp;
	strTemp.Empty();

	if (m_Element == NULL)
	{
		return false;
	}

	strTemp = (CString)m_Element->GetText();

	if (strTemp.IsEmpty() == true)
	{
		return false;
	}

	*strText = strTemp;
	return true;
}

bool CXmlFile::TextToInt(int* result)
{
	int value = 0;
	if (m_Element == NULL)
	{
		return false;
	}

	if (m_Element->QueryIntText(&value) != tinyxml2::XMLError::XML_SUCCESS)
	{
		return false;
	}

	*result = value;

	return true;
}

bool CXmlFile::TextToBool(bool* result)
{
	bool value = false;

	if (m_Element == NULL)
	{
		return false;
	}

	if (m_Element->QueryBoolText(&value) != tinyxml2::XMLError::XML_SUCCESS)
	{
		return false;
	}

	*result = value;

	return true;
}

bool CXmlFile::TextToDouble(double* result)
{
	double value = 0.000;

	if (m_Element == NULL)
	{
		return false;
	}

	if (m_Element->QueryDoubleText(&value) != tinyxml2::XMLError::XML_SUCCESS)
	{
		return false;
	}

	*result = value;

	return true;
}

bool CXmlFile::TextToString(tinyxml2::XMLElement* element, CString* strText)
{
	CString strTemp;
	strTemp.Empty();

	if (element == NULL)
	{
		return false;
	}

	strTemp = (CString)element->GetText();

	if (strTemp.IsEmpty() == true)
	{
		return false;
	}

	*strText = strTemp;
	return true;
}

bool CXmlFile::TextToInt(tinyxml2::XMLElement* element, int* result)
{
	int value = 0;
	if (element == NULL)
	{
		return false;
	}

	if (element->QueryIntText(&value) != tinyxml2::XMLError::XML_SUCCESS)
	{
		return false;
	}

	*result = value;

	return true;
}

bool CXmlFile::TextToBool(tinyxml2::XMLElement* element, bool* result)
{
	bool value = false;

	if (element == NULL)
	{
		return false;
	}

	if (element->QueryBoolText(&value) != tinyxml2::XMLError::XML_SUCCESS)
	{
		return false;
	}

	*result = value;

    return true;
}

bool CXmlFile::TextToDouble(tinyxml2::XMLElement* element, double* result)
{
	double value = 0.000;

	if (element == NULL)
	{
		return false;
	}

	if (element->QueryDoubleText(&value) != tinyxml2::XMLError::XML_SUCCESS)
	{
		return false;
	}

	*result = value;

	return true;
}

std::string CXmlFile::ToStdString(CString string)
{
	std::string result = CT2CA(string);

	return result;
}

CString CXmlFile::GetErrorString(tinyxml2::XMLError error)
{
	CString strErr(tinyxml2::XMLDocument::ErrorIDToName(error));

	return strErr;

}
