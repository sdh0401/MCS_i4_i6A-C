#pragma once

#include "GlobalDefine.h"

using namespace std;
#pragma comment(lib, "sqlite3.lib")
#include "sqlite3.h"
#include <string>

class CSqlite3File {
public:
	CSqlite3File();
	~CSqlite3File();

	CString ToStringInt(long index);
	CString ToStringDouble(double value);
	CString ToStringGantry(long Gantry);
	CString ToStringBase(long Base);
	CString ToStringClinchingC();
	CString ToStringClinchingXY();
	CString ToStringHead(long Gantry, long HeadNo);
	CString ToStringLED(long Cam, long Channel, long Section);
	CString ToStringLEDCalExpTime(long Cam, long Channel);
	std::string ToStdString(CString strText);

	sqlite3* OpenCreateDB(CString fileName, bool* result);
	sqlite3* OpenDB(CString fileName, bool* result);
	void CloseDB(sqlite3* db);

	long BeginTransaction(sqlite3* db);
	long EndTransaction(sqlite3* db);
	//bool CheckTableExist(sqlite3* db, CString TableName);
	CString SqlCreateTable(CString TableName, CArray<CString>* ColumnName);
	long SqlAddColumn(sqlite3* db, CString TableName, CString ColumnName, CString Type);
	bool SqlInsertValue(sqlite3* db, CString TableName, CString ColumnName, CString Value);
	//쓸줄 알고 만들었는데 안쓰네;
	bool SqlInsertValue(sqlite3* db, const CString TableName, const CString ColumnName1, const CString Value1, const CString ColumnName2, const CString Value2, const CString ColumnName3, const CString Value3);
	long SqlInsertValueMulti(sqlite3* db, CString TableName, CArray<CString>* ColumnName, CArray<CString>* Value);
	long SqlReplaceValueMulti(sqlite3* db, CString TableName, CArray<CString>* ColumnName, CArray<CString>* Value);
	long SqlInsertValueMultiRow(sqlite3* db, CString TableName, CString ColumnName, CArray<CString>* Value);
	long SqlupdateValue(sqlite3* db, CString Table, CString UpdateColumn, CString UpdateValue, CString ConditionColumn, CString ConditionValue);
	long SqlupdateValueMulti(sqlite3* db, CString Table, CArray<CString>* UpdateColumn, CArray<CString>* UpdateValue, CString ConditionColumn, CString ConditionValue);
	long SqlupdateValueMulti(sqlite3* db, CString Table, CArray<CString>* UpdateColumn, CArray<CString>* UpdateValue, CArray<CString>* ConditionColumn, CArray<CString>* ConditionValue);
	long SqlDelete(sqlite3* db, CString Table);
	long SqlDeleteMulti(sqlite3* db, CString Table, CArray<CString>* ConditionColumn, CArray<CString>* ConditionValue);
	bool SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, CString ConditionColumn, CString ConditionValue, double* SearchResult);
	bool SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, CString ConditionColumn, CString ConditionValue, long* SearchResult);
	bool SqlSearchValue(sqlite3* db, const CString SearchTable, const CString SearchColumn, const CString ConditionColumn, const CString ConditionValue, CString* SearchResult);
	bool SqlSearchValueMulti(sqlite3* db, CString SearchTable, CString SearchColumn, CArray<CString>* ConditionColumn, CArray<CString>* ConditionValue, long* SearchResult);
	bool SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, long rowId, long* SearchResult);
	bool SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, long rowId, double* SearchResult);
	bool SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, long rowId, CString* SearchResult);
	bool SqlSearchValue(sqlite3* db, CString SearchTable, CString SearchColumn, CArray<CString>* SearchResult);
	//bool SqlExistValue(sqlite3* db, CString SearchTable, CString SearchColumn, CString Value);

	void SetLoadComplete(bool set);
	bool GetLoadComplete();
	bool _CreateDirectory(LPCWSTR lpszPath);
	bool CheckTableExist(sqlite3* db, const CString tableName, bool* tableExist);
	bool CheckColumnExist(sqlite3* db, CString TableName, CString ColumnName);
	bool GetRowCount(sqlite3* db, CString TableName, CString ColumnName, long* count);
	//bool _CreateDirectory(CString Path);

private:

	HANDLE m_Lock;
	bool m_LoadComplete;

protected:
	void Lock();
	void Unlock();
};


extern CSqlite3File* gcSqlite3File;