#include "pch.h"
#include "CSqlite3File.h"
#include "LockDef.h"
#include "Trace.h"
#include <string>
#include <filesystem>

using namespace std;
namespace fs = std::filesystem;
#pragma comment(lib, "sqlite3.lib")
#include "sqlite3.h"

CSqlite3File* gcSqlite3File;
CSqlite3File::CSqlite3File() {
	m_LoadComplete = false;
	m_Lock = CreateMutex(NULL, FALSE, NULL);
}

CSqlite3File::~CSqlite3File() {
	CloseHandle(m_Lock);
}

CString CSqlite3File::ToStringInt(long index) {
	CString str;
	str.Format(_T("%d"), index);

	return str;
}

CString CSqlite3File::ToStringDouble(double value) {
	CString str;
	str.Format(_T("%.3f"), value);
	return str;
}

CString CSqlite3File::ToStringGantry(long Gantry) {
	CString str;

	if (Gantry == FRONT_GANTRY) {
		return _T("Front");
	}
	else {
		return _T("Rear");
	}
}

CString CSqlite3File::ToStringBase(long Base) {
	CString str;

	if (Base == FRONT_CONV) {
		return _T("Front");
	}
	else if (Base == ROLLER_CONV) {
		return _T("Roller");
	}
	else {
		return _T("Rear");
	}
}

CString CSqlite3File::ToStringClinchingC() {
	return _T("ClinchingC");
}

CString CSqlite3File::ToStringClinchingXY() {
	return _T("ClinchingXY");
}

CString CSqlite3File::ToStringHead(long Gantry, long HeadNo) {
	CString strHead;

	if (Gantry == FRONT_GANTRY) {
		strHead.Format(_T("FrontHead%d"), HeadNo);
	}
	else {
		strHead.Format(_T("RearHead%d"), HeadNo);
	}
	return strHead;
}


CString CSqlite3File::ToStringLED(long Cam, long Channel, long Section) {
	CString strLED;

	strLED.Format(_T("CAM%d_CH%d_SECT%d"), Cam + 1, Channel + 1, Section + 1);

	return strLED;
}

CString CSqlite3File::ToStringLEDCalExpTime(long CamType, long Channel) {
	CString strLED = _T("");

	if (CamType == CAM_TYPE_MODULE)
		strLED.Format(_T("MODULE_CAM_CH%d"), Channel + 1);
	else if (CamType == CAM_TYPE_HEAD)
		strLED.Format(_T("HEAD_CAM_CH%d"), Channel + 1);

	return strLED;
}

std::string CSqlite3File::ToStdString(CString strText) {
	std::string strTemp = CT2CA(strText);

	return strTemp;
}

sqlite3* CSqlite3File::OpenCreateDB(CString fileName, bool* result) {
	CString strFunc(__func__);
	std::string strFilePath = CT2CA(fileName);
	int rc;

	char* zErrMsg = 0;
	sqlite3* db;

	rc = sqlite3_open_v2(strFilePath.c_str(), &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
	if (rc) {
		TRACE(_T("[PWR] %s Error:%d, %s)\n"), strFunc, rc, fileName);
		sqlite3_free(zErrMsg);
		*result = false;
	}
	else {
		TRACE(_T("[PWR] %s Success. %s\n"), strFunc, fileName);
		*result = true;
	}

	return db;
}

sqlite3* CSqlite3File::OpenDB(CString fileName, bool* result) {
	CString strFunc(__func__);
	std::string strFilePath = CT2CA(fileName);
	int rc;

	char* zErrMsg = 0;
	sqlite3* db;

	rc = sqlite3_open_v2(strFilePath.c_str(), &db, SQLITE_OPEN_READWRITE, NULL);
	if (rc) {
		TRACE(_T("[PWR] %s Error:%d, %s)\n"), strFunc, rc, fileName);
		sqlite3_free(zErrMsg);
		*result = false;
	}
	else {
		TRACE(_T("[PWR] %s Success. %s\n"), strFunc, fileName);
		*result = true;
	}

	return db;
}

void CSqlite3File::CloseDB(sqlite3* db) {
	CString strFunc(__func__);
	int rc = sqlite3_close(db);

	if (rc) {
		TRACE(_T("[PWR] %s Error:%d)\n"), strFunc, rc);
	}
	else {
		TRACE(_T("[PWR] %s Success.\n"), strFunc);
	}

}

long CSqlite3File::BeginTransaction(sqlite3* db) {
	char* zErrMsg = 0;
	return sqlite3_exec(db, "BEGIN TRANSACTION", NULL, NULL, &zErrMsg);
}

long CSqlite3File::EndTransaction(sqlite3* db) {
	char* zErrMsg = 0;
	return 	sqlite3_exec(db, "END TRANSACTION", NULL, NULL, &zErrMsg);
}

//bool CSqlite3File::CheckTableExist(sqlite3* db, CString TableName)
//{
//	CString strFunc(__func__);
//	char* zErrMsg = 0;
//	int rc;
//	bool result = false;
//
//	sqlite3* db2;
//
//	rc = sqlite3_open_v2(strFilePath.c_str(), &db2, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
//	if (rc)
//	{
//		TRACE(_T("[PWR] %s Error:%d, %s)\n"), strFunc, rc, m_FileNameCalDB);
//		sqlite3_free(zErrMsg);
//	}
//	else
//	{
//		TRACE(_T("[PWR] %s Success. %s\n"), strFunc, m_FileNameCalDB);
//		result = true;
//	}
//
//
//
//	CString strTemp;
//	strTemp.Format(_T("SELECT name FROM sqlite_master WHERE type='table' AND name='{%s}';"), (LPCTSTR)TableName);
//	CString sql = _T("CREATE TABLE IF NOT EXISTS TB_SETTING(SEQ INTEGER PRIMARY KEY AUTOINCREMENT, SET1 TEXT, SET2 TEXT, SET3 TEXT); ");
//	std::string strSql = CT2CA(sql);
//
//	rc = sqlite3_exec(db2, strSql.c_str(), 0, 0, &zErrMsg);
//
//	if (rc)
//	{
//		TRACE(_T("[PWR] %s Table:%s None.)\n"), strFunc, TableName);
//	}
//	else
//	{
//		TRACE(_T("[PWR] %s Table:%s Exist.)\n"), strFunc, TableName);
//		result = true;
//	}
//
//	return result;
//}

CString CSqlite3File::SqlCreateTable(CString TableName, CArray<CString>* ColumnName) {
	CString strT;
	CString strC = _T("");
	CString strSql = _T("");

	for (long i = 0; i < ColumnName->GetCount(); i++) {
		strC.Format(_T(", %s TEXT PRIMARY KEY NOT NULL"), (LPCTSTR)ColumnName->GetAt(i));

		//if (i == 0)
		//{
		//	strC.Format(_T(", %s TEXT PRIMARY KEY NOT NULL"), (LPCTSTR)ColumnName->GetAt(i));
		//}
		//else
		//{
		//	strC.AppendFormat(_T(", %s TEXT"), (LPCTSTR)ColumnName->GetAt(i));
		//}
	}

	strSql.Format(_T("%s (%s);"), (LPCTSTR)strT, (LPCTSTR)strC);
	return strSql;
}

long CSqlite3File::SqlAddColumn(sqlite3* db, CString TableName, CString ColumnName, CString Type) {
	std::string strSql;
	CString strTemp;
	char* zErrMsg = 0;
	CString strFunc(__func__);
	strTemp.Format(_T("ALTER TABLE '%s' ADD COLUMN '%s'[%s];"), (LPCTSTR)TableName, (LPCTSTR)ColumnName, (LPCTSTR)Type);
	strSql = CT2CA(strTemp);
	int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc == SQLITE_OK) {
		TRACE(_T("[PWR] %s AddColumn %s %s\n"), strFunc, TableName, ColumnName);
	}
	return rc;
}

bool CSqlite3File::SqlInsertValue(sqlite3* db, CString TableName, CString ColumnName, CString Value) {
	std::string strSql;
	CString strTemp;
	char* zErrMsg = 0;
	CString strFunc(__func__);
	strTemp.Format(_T("INSERT INTO '%s' ('%s') VALUES ('%s');"), (LPCTSTR)TableName, (LPCTSTR)ColumnName, (LPCTSTR)Value);
	strSql = CT2CA(strTemp);
	int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);

	if (rc != SQLITE_OK) {
		TRACE(_T("[PWR] %s Err:%d %s %s %s\n"), strFunc, rc, TableName, ColumnName, Value);
		return false;
	}


	return true;
}

bool CSqlite3File::SqlInsertValue(sqlite3* db, const CString TableName, const CString ColumnName1, const CString Value1, const CString ColumnName2, const CString Value2, const CString ColumnName3, const CString Value3) {
	std::string strSql = std::string();
	CString strTemp = CString();
	char* zErrMsg = 0;
	CString strFunc(__func__);

	strTemp.Format(L"INSERT INTO '%s' ('%s', '%s', '%s') VALUES ('%s', '%s', '%s');", (LPCTSTR)TableName, (LPCTSTR)ColumnName2, (LPCTSTR)ColumnName1, (LPCTSTR)ColumnName3, (LPCTSTR)Value1, (LPCTSTR)Value2, (LPCTSTR)Value3);
	strSql = CT2CA(strTemp);
	const int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);

	if (rc != SQLITE_OK) {
		TRACE(_T("[PWR] %s Err:%d %s %s %s %s %s %s %s\n"), strFunc, rc, TableName, ColumnName1, Value1, ColumnName2, Value2, ColumnName3, Value3);
		return false;
	}


	return true;
}

long CSqlite3File::SqlInsertValueMulti(sqlite3* db, CString TableName, CArray<CString>* ColumnName, CArray<CString>* Value) {
	std::string strSql;
	CString strTemp;
	char* zErrMsg = 0;
	CString strFunc(__func__);

	CString strColumn;
	CString strValue;

	for (long i = 0; i < ColumnName->GetCount(); i++) {
		if (i == 0) {
			strColumn.Format(_T("'%s'"), (LPCTSTR)ColumnName->GetAt(i));
		}
		else {
			strColumn.AppendFormat(_T(", '%s'"), (LPCTSTR)ColumnName->GetAt(i));
		}
	}

	for (long i = 0; i < Value->GetCount(); i++) {
		if (i == 0) {
			strValue.Format(_T("'%s'"), (LPCTSTR)Value->GetAt(i));
		}
		else {
			strValue.AppendFormat(_T(", '%s'"), (LPCTSTR)Value->GetAt(i));
		}
	}


	strTemp.Format(_T("INSERT INTO '%s' (%s) VALUES (%s);"), (LPCTSTR)TableName, (LPCTSTR)strColumn, (LPCTSTR)strValue);
	strSql = CT2CA(strTemp);
	int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);

	if (rc != SQLITE_OK) {
		TRACE(_T("[PWR] %s Err:%d %s %s %s\n"), strFunc, rc, TableName, strColumn, strValue);
	}


	return rc;
}

long CSqlite3File::SqlReplaceValueMulti(sqlite3* db, CString TableName, CArray<CString>* ColumnName, CArray<CString>* Value) {
	std::string strSql;
	CString strTemp;
	char* zErrMsg = 0;
	CString strFunc(__func__);

	CString strColumn;
	CString strValue;

	for (long i = 0; i < ColumnName->GetCount(); i++) {
		if (i == 0) {
			strColumn.Format(_T("'%s'"), (LPCTSTR)ColumnName->GetAt(i));
		}
		else {
			strColumn.AppendFormat(_T(", '%s'"), (LPCTSTR)ColumnName->GetAt(i));
		}
	}

	for (long i = 0; i < Value->GetCount(); i++) {
		if (i == 0) {
			strValue.Format(_T("'%s'"), (LPCTSTR)Value->GetAt(i));
		}
		else {
			strValue.AppendFormat(_T(", '%s'"), (LPCTSTR)Value->GetAt(i));
		}
	}


	strTemp.Format(_T("REPLACE INTO '%s' (%s) VALUES (%s);"), (LPCTSTR)TableName, (LPCTSTR)strColumn, (LPCTSTR)strValue);
	strSql = CT2CA(strTemp);
	int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);

	if (rc != SQLITE_OK) {
		TRACE(_T("[PWR] %s Err:%d %s %s %s\n"), strFunc, rc, TableName, strColumn, strValue);
	}


	return rc;
}

long CSqlite3File::SqlInsertValueMultiRow(sqlite3* db, CString TableName, CString ColumnName, CArray<CString>* Value) {
	std::string strSql;
	CString strTemp;
	char* zErrMsg = 0;
	CString strFunc(__func__);
	CString strValue;

	for (long i = 0; i < Value->GetCount(); i++) {
		if (i == 0) {
			strValue.Format(_T("('%s')"), (LPCTSTR)Value->GetAt(i));
		}
		else {
			strValue.AppendFormat(_T(", ('%s')"), (LPCTSTR)Value->GetAt(i));
		}
	}

	strTemp.Format(_T("INSERT INTO '%s' ('%s') VALUES %s;"), (LPCTSTR)TableName, (LPCTSTR)ColumnName, (LPCTSTR)strValue);
	strSql = CT2CA(strTemp);
	int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);

	if (rc != SQLITE_OK) {
		TRACE(_T("[PWR] %s Err:%d %s\n"), strFunc, rc, TableName);
	}

	return rc;
}

long CSqlite3File::SqlupdateValue(sqlite3* db, CString Table, CString UpdateColumn, CString UpdateValue, CString ConditionColumn, CString ConditionValue) {
	std::string strSql;
	CString strTemp;
	char* zErrMsg = 0;
	CString strFunc(__func__);
	strTemp.Format(_T("UPDATE '%s' SET %s = '%s' WHERE %s = '%s';"),
		(LPCTSTR)Table, (LPCTSTR)UpdateColumn, (LPCTSTR)UpdateValue, (LPCTSTR)ConditionColumn, (LPCTSTR)ConditionValue);
	strSql = CT2CA(strTemp);
	int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);

	if (rc != SQLITE_OK) {
		TRACE(_T("[PWR] %s Err:%d %s\n"), strFunc, rc, strTemp);

	}

	return rc;
}

long CSqlite3File::SqlupdateValueMulti(sqlite3* db, CString Table, CArray<CString>* UpdateColumn, CArray<CString>* UpdateValue, CString ConditionColumn, CString ConditionValue) {
	std::string strSql;
	CString strTemp;
	char* zErrMsg = 0;
	CString strFunc(__func__);

	CString strUpdate;

	for (long i = 0; i < UpdateColumn->GetCount(); i++) {
		if (i == 0) {
			strUpdate.Format(_T("%s = '%s'"), (LPCTSTR)UpdateColumn->GetAt(i), (LPCTSTR)UpdateValue->GetAt(i));
		}
		else {
			strUpdate.AppendFormat(_T(",%s = '%s'"), (LPCTSTR)UpdateColumn->GetAt(i), (LPCTSTR)UpdateValue->GetAt(i));
		}
	}


	strTemp.Format(_T("UPDATE '%s' SET %s WHERE %s = '%s';"),
		(LPCTSTR)Table, (LPCTSTR)strUpdate, (LPCTSTR)ConditionColumn, (LPCTSTR)ConditionValue);
	strSql = CT2CA(strTemp);
	int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);

	return rc;
}

long CSqlite3File::SqlupdateValueMulti(sqlite3* db, CString Table, CArray<CString>* UpdateColumn, CArray<CString>* UpdateValue, CArray<CString>* ConditionColumn, CArray<CString>* ConditionValue) {
	std::string strSql;
	CString strTemp;
	char* zErrMsg = 0;
	CString strFunc(__func__);

	CString strUpdate;
	CString strConditionColumn;
	CString strConditionValue;

	for (long i = 0; i < UpdateColumn->GetCount(); i++) {
		if (i == 0) {
			strUpdate.Format(_T("%s = '%s'"), (LPCTSTR)UpdateColumn->GetAt(i), (LPCTSTR)UpdateValue->GetAt(i));
		}
		else {
			strUpdate.AppendFormat(_T(",%s = '%s'"), (LPCTSTR)UpdateColumn->GetAt(i), (LPCTSTR)UpdateValue->GetAt(i));
		}
	}

	// (MinusLimit, AxisName) = ('-2.0', 'FZ4');

	for (long i = 0; i < ConditionColumn->GetCount(); i++) {
		if (i == 0) {
			strConditionColumn.Format(_T("%s"), (LPCTSTR)ConditionColumn->GetAt(i));
		}
		else {
			strConditionColumn.AppendFormat(_T(", %s"), (LPCTSTR)ConditionColumn->GetAt(i));
		}
	}

	for (long i = 0; i < ConditionValue->GetCount(); i++) {
		if (i == 0) {
			strConditionValue.Format(_T("%s"), (LPCTSTR)ConditionValue->GetAt(i));
		}
		else {
			strConditionValue.AppendFormat(_T(", %s"), (LPCTSTR)ConditionValue->GetAt(i));
		}
	}

	strTemp.Format(_T("UPDATE '%s' SET %s WHERE %s = '%s';"),
		(LPCTSTR)Table, (LPCTSTR)strUpdate, (LPCTSTR)strConditionColumn, (LPCTSTR)strConditionValue);
	strSql = CT2CA(strTemp);
	int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);

	return rc;
}
long CSqlite3File::SqlDelete(sqlite3* db, CString Table) {
	std::string strSql;
	CString strTemp;
	char* zErrMsg = 0;
	CString strFunc(__func__);

	strTemp.Format(_T("DELETE FROM '%s';"), (LPCTSTR)Table);

	strSql = CT2CA(strTemp);
	int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);

	return rc;
}
long CSqlite3File::SqlDeleteMulti(sqlite3* db, CString Table, CArray<CString>* ConditionColumn, CArray<CString>* ConditionValue) {
	std::string strSql;
	CString strTemp;
	char* zErrMsg = 0;
	CString strFunc(__func__);

	CString strConditionColumn;
	CString strConditionValue;


	for (long i = 0; i < ConditionColumn->GetCount(); i++) {
		if (i == 0) {
			strConditionColumn.Format(_T("%s"), (LPCTSTR)ConditionColumn->GetAt(i));
		}
		else {
			strConditionColumn.AppendFormat(_T(", %s"), (LPCTSTR)ConditionColumn->GetAt(i));
		}
	}

	for (long i = 0; i < ConditionValue->GetCount(); i++) {
		if (i == 0) {
			strConditionValue.Format(_T("%s"), (LPCTSTR)ConditionValue->GetAt(i));
		}
		else {
			strConditionValue.AppendFormat(_T(", %s"), (LPCTSTR)ConditionValue->GetAt(i));
		}
	}

	strTemp.Format(_T("DELETE FROM '%s' WHERE %s = '%s';"),
		(LPCTSTR)Table, (LPCTSTR)strConditionColumn, (LPCTSTR)strConditionValue);



	strSql = CT2CA(strTemp);
	int rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);

	return rc;
}
bool CSqlite3File::SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, CString ConditionColumn, CString ConditionValue, double* SearchResult) {
	CString strFunc(__func__);
	char* zErrMsg = 0;
	int rc;
	std::string strSql;
	CString strTemp;
	char** results;
	char* error;
	char* end;
	double convert;

	strTemp.Format(_T("SELECT %s FROM %s WHERE %s = '%s';"), (LPCTSTR)SearchColumn, (LPCTSTR)SearchTable, (LPCTSTR)ConditionColumn, (LPCTSTR)ConditionValue);
	strSql = CT2CA(strTemp);
	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);

	if (rc != SQLITE_OK || results[1] == NULL) {
		TRACE(_T("[PWR] %s SqlErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	convert = std::strtold(results[1], &end);
	if (*end != '\0') {
		TRACE(_T("[PWR] %s ConvertErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	*SearchResult = convert;

	return true;
}

bool CSqlite3File::SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, CString ConditionColumn, CString ConditionValue, long* SearchResult) {
	CString strFunc(__func__);
	char* zErrMsg = 0;
	int rc;
	std::string strSql;
	CString strTemp;
	char** results;
	char* error;
	char* end;
	long convert;

	strTemp.Format(_T("SELECT %s FROM %s WHERE %s = '%s';"), (LPCTSTR)SearchColumn, (LPCTSTR)SearchTable, (LPCTSTR)ConditionColumn, (LPCTSTR)ConditionValue);
	strSql = CT2CA(strTemp);
	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);

	if (rc != SQLITE_OK || results[1] == NULL) {
		TRACE(_T("[PWR] %s SqlErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	convert = std::strtol(results[1], &end, 10);
	if (*end != '\0') {
		TRACE(_T("[PWR] %s ConvertErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	*SearchResult = convert;

	return true;
}

bool CSqlite3File::SqlSearchValue(sqlite3* db, const CString SearchTable, const CString SearchColumn, const CString ConditionColumn, const CString ConditionValue, CString* SearchResult) {
	CString strFunc(__func__);
	char* zErrMsg = 0;
	int rc;
	std::string strSql;
	CString strTemp;
	char** results;
	char* error;

	strTemp.Format(_T("SELECT %s FROM %s WHERE %s = '%s';"), (LPCTSTR)SearchColumn, (LPCTSTR)SearchTable, (LPCTSTR)ConditionColumn, (LPCTSTR)ConditionValue);
	strSql = CT2CA(strTemp);
	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);

	if (rc != SQLITE_OK || results[1] == NULL) {
		TRACE(_T("[PWR] %s SqlErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	*SearchResult = (LPCSTR)(LPSTR)results[1];
	if (SearchResult->IsEmpty() == true) {
		TRACE(_T("[PWR] %s isEmpty : (%s)\n"), strFunc, strTemp);
		return false;
	}

	return true;
}

bool CSqlite3File::SqlSearchValueMulti(sqlite3* db, CString SearchTable, CString SearchColumn, CArray<CString>* ConditionColumn, CArray<CString>* ConditionValue, long* SearchResult) {
	CString strFunc(__func__);
	char* zErrMsg = 0;
	int rc;
	std::string strSql;
	CString strTemp;
	char** results;
	char* error;
	char* end;
	long convert;

	CString strConditionColumn;
	CString strConditionValue;

	for (long i = 0; i < ConditionColumn->GetCount(); i++) {
		if (i == 0) {
			strConditionColumn.Format(_T("%s"), (LPCTSTR)ConditionColumn->GetAt(i));
		}
		else {
			strConditionColumn.AppendFormat(_T(", %s"), (LPCTSTR)ConditionColumn->GetAt(i));
		}
	}

	for (long i = 0; i < ConditionValue->GetCount(); i++) {
		if (i == 0) {
			strConditionValue.Format(_T("%s"), (LPCTSTR)ConditionValue->GetAt(i));
		}
		else {
			strConditionValue.AppendFormat(_T(", %s"), (LPCTSTR)ConditionValue->GetAt(i));
		}
	}

	strTemp.Format(_T("SELECT %s FROM %s WHERE (%s) = (%s);"), (LPCTSTR)SearchColumn, (LPCTSTR)SearchTable, (LPCTSTR)strConditionColumn, (LPCTSTR)strConditionValue);
	strSql = CT2CA(strTemp);
	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);

	TRACE(_T("[PWR] sql (%s)\n"), (CString)strTemp);



	if (rc != SQLITE_OK || results[1] == NULL) {
		TRACE(_T("[PWR] %s SqlErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	convert = std::strtol(results[1], &end, 10);
	if (*end != '\0') {
		TRACE(_T("[PWR] %s ConvertErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	*SearchResult = convert;

	return true;
}

bool CSqlite3File::SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, long rowId, long* SearchResult) {
	CString strFunc(__func__);
	char* zErrMsg = 0;
	int rc;
	std::string strSql;
	CString strTemp;
	char** results;
	char* error;
	char* end;
	long convert;

	strTemp.Format(_T("SELECT %s FROM %s LIMIT 1 OFFSET %d;"), (LPCTSTR)SearchColumn, (LPCTSTR)SearchTable, rowId);
	strSql = CT2CA(strTemp);
	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);

	if (rc != SQLITE_OK || results[1] == NULL) {
		TRACE(_T("[PWR] %s SqlErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	convert = std::strtol(results[1], &end, 10);
	if (*end != '\0') {
		TRACE(_T("[PWR] %s ConvertErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	*SearchResult = convert;

	return true;
}

bool CSqlite3File::SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, long rowId, double* SearchResult) {
	CString strFunc(__func__);
	char* zErrMsg = 0;
	int rc;
	std::string strSql;
	CString strTemp;
	char** results;
	char* error;
	char* end;
	double convert;

	strTemp.Format(_T("SELECT %s FROM %s LIMIT 1 OFFSET %d;"), (LPCTSTR)SearchColumn, (LPCTSTR)SearchTable, rowId);

	strSql = CT2CA(strTemp);
	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);

	if (rc != SQLITE_OK || results[1] == NULL) {
		TRACE(_T("[PWR] %s SqlErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	convert = std::strtold(results[1], &end);
	if (*end != '\0') {
		TRACE(_T("[PWR] %s ConvertErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	*SearchResult = convert;

	return true;
}

bool CSqlite3File::SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, long rowId, CString* SearchResult) {
	CString strFunc(__func__);
	char* zErrMsg = 0;
	int rc;
	std::string strSql;
	CString strTemp;
	char** results;
	char* error;
	CString convert;

	strTemp.Format(_T("SELECT %s FROM %s LIMIT 1 OFFSET %d;"), (LPCTSTR)SearchColumn, (LPCTSTR)SearchTable, rowId);

	strSql = CT2CA(strTemp);
	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);

	if (rc != SQLITE_OK || results[1] == NULL) {
		TRACE(_T("[PWR] %s SqlErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	convert = (CString)results[1];
	if (convert.IsEmpty() == true) {
		TRACE(_T("[PWR] %s ConvertErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	*SearchResult = convert;

	return true;
}

bool CSqlite3File::SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, CArray<CString>* SearchResult) {
	CString strFunc(__func__);
	char* zErrMsg = 0;
	int rc;
	std::string strSql;
	CString strTemp;
	char** results;
	char* error;
	CString convert;
	int pnRow = 0;
	int pnColumn = 0;

	SearchResult->RemoveAll();

	strTemp.Format(_T("SELECT %s FROM %s;"), (LPCTSTR)SearchColumn, (LPCTSTR)SearchTable);

	strSql = CT2CA(strTemp);
	rc = sqlite3_get_table(db, strSql.c_str(), &results, &pnRow, &pnColumn, &error);

	if (rc != SQLITE_OK || results[1] == NULL) {
		TRACE(_T("[PWR] %s SqlErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	if (pnRow == 0) {
		TRACE(_T("[PWR] %s %s Column Empty\n"), strFunc, SearchColumn);
		return true;
	}

	for (long i = 0; i < pnRow; i++) {
		convert = (CString)results[1 + i];
		if (convert.IsEmpty() == true) {
			TRACE(_T("[PWR] %s ConvertErr:%d (%s)\n"), strFunc, rc, strTemp);
			return false;
		}

		SearchResult->Add(convert);
	}


	return true;
}

//bool CSqlite3File::SqlExistValue(sqlite3* db, CString SearchTable, CString SearchColumn, CString Value)
//{
//	CString strFunc(__func__);
//	char* zErrMsg = 0;
//	int rc;
//	std::string strSql;
//	CString strTemp;
//	char** results;
//	char* error;
//
//	strTemp.Format(_T("SELECT %s FROM %s WHERE %s = '%s';"), (LPCTSTR)SearchColumn, (LPCTSTR)SearchTable, (LPCTSTR)SearchColumn, (LPCTSTR)Value);
//	strSql = CT2CA(strTemp);
//	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);
//
//	if (rc != SQLITE_OK || results[1] == NULL)
//	{
//		TRACE(_T("[PWR] %s SqlErr:%d (%s)\n"), strFunc, rc, strTemp);
//		return false;
//	}
//
//	return true;
//}

//bool CSqlite3File::SqlExistValue(sqlite3* db, CString SearchTable, CString SearchColumn, CString Value)
//{
//	CString strFunc(__func__);
//	int rc;
//	std::string strSql;
//	sqlite3_stmt* stmt;
//	CString strTemp;
//
//	strTemp.Format(_T("SELECT COUNT(*) FROM %s WHERE %s = ?;"), (LPCTSTR)SearchTable, (LPCTSTR)SearchColumn);
//	strSql = CT2CA(strTemp);
//
//	rc = sqlite3_prepare_v2(db, strSql.c_str(), -1, &stmt, nullptr);
//	if (rc != SQLITE_OK)
//	{
//		TRACE(_T("[PWR] %s Prepare Error:%d (%s)\n"), strFunc, rc, strSql.c_str());
//		return false;
//	}
//
//	rc = sqlite3_bind_text(stmt, 1, CT2CA(Value), -1, SQLITE_STATIC);
//	if (rc != SQLITE_OK)
//	{
//		TRACE(_T("[PWR] %s Bind Error:%d\n"), strFunc, rc);
//		sqlite3_finalize(stmt);
//		return false;
//	}
//
//	rc = sqlite3_step(stmt);
//	if (rc == SQLITE_ROW)
//	{
//		int count = sqlite3_column_int(stmt, 0);
//		if (count > 0)
//		{
//			TRACE(_T("[PWR] %s Exist %s, %s, %s)\n"), strFunc, (LPCTSTR)SearchTable, (LPCTSTR)SearchColumn, (LPCTSTR)Value);
//
//			sqlite3_finalize(stmt);
//			return true;
//		}
//	}
//	TRACE(_T("[PWR] %s None %s, %s, %s)\n"), strFunc, (LPCTSTR)SearchTable, (LPCTSTR)SearchColumn, (LPCTSTR)Value);
//
//	sqlite3_finalize(stmt);
//	return false;
//}

void CSqlite3File::SetLoadComplete(bool set) {
	m_LoadComplete = set;
}

bool CSqlite3File::GetLoadComplete() {
	return m_LoadComplete;
}

bool CSqlite3File::CheckTableExist(sqlite3* db, const CString tableName, bool* tableExist) {
	//출처 : 구글 Gemini AI!
	int rc;

	// 테이블 존재 여부 확인 쿼리
	CString cStrSql = CString();
	cStrSql.Format(L"SELECT name FROM sqlite_master WHERE type = 'table' AND name = '%s';", (LPCTSTR)tableName);

	// 쿼리 실행
	sqlite3_stmt* stmt;
	rc = sqlite3_prepare_v2(db, (CStringA)cStrSql, -1, &stmt, NULL);
	if (rc != SQLITE_OK) {
		//fprintf(stderr, "쿼리 준비 오류: %s\n", sqlite3_errmsg(db));
		TRACE(L"[PWR] %s query prepare error : %s", (LPCTSTR)CString(__func__), (LPCTSTR)tableName);//
		sqlite3_finalize(stmt);
		return false;
	}

	// 쿼리 실행 결과 처리
	rc = sqlite3_step(stmt);
	if (rc == SQLITE_ROW) {
		// 테이블 존재
		TRACE(L"[PWR] %s table exists : %s", (LPCTSTR)CString(__func__), (LPCTSTR)tableName);
		*tableExist = true;
	}
	else if (rc == SQLITE_DONE) {
		// 테이블 없음
		TRACE(L"[PWR] %s table doesn't exist : %s", (LPCTSTR)CString(__func__), (LPCTSTR)tableName);
		*tableExist = false;
	}
	else {
		// 오류
		TRACE(L"[PWR] %s query execution error %s", (LPCTSTR)CString(__func__), (LPCTSTR)tableName);
		//fprintf(stderr, "쿼리 실행 오류: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(stmt);
		return false;
	}

	// 쿼리 종료
	sqlite3_finalize(stmt);

	return true;
}

bool CSqlite3File::CheckColumnExist(sqlite3* db, CString TableName, CString ColumnName) {
	CString strFunc(__func__);
	char* zErrMsg = 0;
	int rc;
	std::string strSql;
	CString strTemp;

	strTemp.Format(_T("SELECT %s FROM %s WHERE ROWID = 1;"), (LPCTSTR)ColumnName, (LPCTSTR)TableName);
	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc == SQLITE_OK) {
		TRACE(_T("[PWR] %s Table:%s Column:%s Exist)\n"), strFunc, TableName, ColumnName);
		return true;
	}

	TRACE(_T("[PWR] %s Table:%s Column:%s None)\n"), strFunc, TableName, ColumnName);
	return false;
}

bool CSqlite3File::GetRowCount(sqlite3* db, CString TableName, CString ColumnName, long* count) {
	CString strFunc(__func__);
	char* zErrMsg = 0;
	int rc;
	std::string strSql;
	CString strTemp;
	char** results;
	char* error;
	char* end;
	long convert;

	strTemp.Format(_T("SELECT count(%s) FROM %s;"), (LPCTSTR)ColumnName, (LPCTSTR)TableName);
	strSql = CT2CA(strTemp);
	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);

	if (rc != SQLITE_OK || results[1] == NULL) {
		TRACE(_T("[PWR] %s SqlErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	convert = std::strtol(results[1], &end, 10);
	if (*end != '\0') {
		TRACE(_T("[PWR] %s ConvertErr:%d (%s)\n"), strFunc, rc, strTemp);
		return false;
	}

	*count = convert;

	return true;
}

void CSqlite3File::Lock() {
	SEM_LOCK(m_Lock, INFINITE);

}

void CSqlite3File::Unlock() {
	SEM_UNLOCK(m_Lock);

}


