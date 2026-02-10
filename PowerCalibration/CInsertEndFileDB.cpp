#include "pch.h"
#include "CInsertEndFileDB.h"
#include "CApplicationTime.h"
#include "GlobalDefine.h"
#include "GlobalData.h"
#include "CPowerLog.h"
#include "LockDef.h"
#include "Trace.h"
#include "CReadJobFile.h"

CInsertEndFileDB* gcInsertEndFileDB;
CInsertEndFileDB::CInsertEndFileDB() {
	//m_Lock = CreateMutex(NULL, FALSE, NULL);
	m_FileName.Format(_T("C:\\Power\\i6.0\\MCS\\InsertionStatus.db"));
	//m_strTable.Format(_T("InsertionStatus"));
	//m_strGantry.Format(_T("Gantry"));
	//m_strConveyor.Format(_T("Conveyor"));
	m_strBlockNo.Format(_T("BlockNumber"));
	m_strInsertNo.Format(_T("InsertNumber"));
	m_strInsertEnd.Format(_T("InsertEnd"));
	m_strLocationID.Format(_T("LocationID"));
}

CInsertEndFileDB::~CInsertEndFileDB() {
}

//void CInsertEndFileDB::Lock()
//{
//	SEM_LOCK(m_Lock, INFINITE);
//}
//
//void CInsertEndFileDB::Unlock()
//{
//	SEM_UNLOCK(m_Lock);
//}



bool CInsertEndFileDB::CreateInsertDB(long Gantry, long Conv) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s OpenCreateDB error.)\n"), strFunc);
		return false;
	}

	//strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT, '%s' INT, '%s' INT, '%s' INT, UNIQUE(%s, %s) ON CONFLICT REPLACE);"),
	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT NOT NULL, '%s' INT NOT NULL, '%s' INT NOT NULL, '%s' INT NOT NULL, PRIMARY KEY(%s, %s) ON CONFLICT REPLACE);"),
		(LPCTSTR)GetTableName(Gantry, Conv),
		(LPCTSTR)m_strLocationID,
		(LPCTSTR)m_strBlockNo,
		(LPCTSTR)m_strInsertNo,
		(LPCTSTR)m_strInsertEnd,
		(LPCTSTR)m_strBlockNo,
		(LPCTSTR)m_strInsertNo);

	strSql = ToStdString(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		rc = sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);


		return false;
	}

	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

void CInsertEndFileDB::DeleteInsertMemory(long Gantry, long Conv) {
	if (Gantry == FRONT_GANTRY) {
		if (Conv == FRONT_CONV) {
			m_InsertFrontGantryFrontConv.clear();
		}
		else {
			m_InsertFrontGantryRearConv.clear();
		}
	}
	else {
		if (Conv == FRONT_CONV) {
			m_InsertRearGantryFrontConv.clear();
		}
		else {
			m_InsertRearGantryRearConv.clear();
		}
	}
}

void CInsertEndFileDB::UpdateInsertMemory(long Gantry, long Conv, INSERT_MEMORY data) {
	CString strFunc(__func__);
	std::deque<INSERT_MEMORY>* insertMemory;
	insertMemory = GetInsertMemory(Gantry, Conv);
	bool alreadyExist = false;

	for (long idx = 0; idx < insertMemory->size(); idx++) {
		if (insertMemory->at(idx).BlockNo == data.BlockNo && insertMemory->at(idx).InsertNo == data.InsertNo) {
			insertMemory->at(idx) = data;
			break;
		}
	}

	if (alreadyExist == false) {
		insertMemory->push_back(data);
	}
}

bool CInsertEndFileDB::DeleteInsertDB(long Gantry, long Conv) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strTableName = GetTableName(Gantry, Conv);

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}
	SqlDelete(db, strTableName);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	sqlite3_close(db);

	return true;
}

bool CInsertEndFileDB::ReadInsertDB(long Gantry, long Conv) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	long rowCount = 0;
	CString tableName = GetTableName(Gantry, Conv);
	INSERT_MEMORY readData;
	bool readResult = true;

	DeleteInsertMemory(Gantry, Conv);

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s OpenDB error.)\n"), strFunc);
		sqlite3_close(db);

		return false;
	}

	CArray<CString> searchBlockNo;
	CArray<CString> searchInsertNo;
	CArray<CString> searchInsertEnd;
	CArray<CString> searchLocationID;

	SqlSearchValue(db, tableName, m_strBlockNo, &searchBlockNo);
	SqlSearchValue(db, tableName, m_strInsertNo, &searchInsertNo);
	SqlSearchValue(db, tableName, m_strInsertEnd, &searchInsertEnd);
	SqlSearchValue(db, tableName, m_strLocationID, &searchLocationID);

	if (searchBlockNo.GetSize() != searchInsertNo.GetSize() || searchInsertNo.GetSize() != searchInsertEnd.GetSize()
		|| searchInsertEnd.GetSize() != searchLocationID.GetSize()) {
		TRACE(_T("[PWR] %s size error. Block:%d InsertNo:%d InsertEnd:%d LocationID:%d)\n"),
			searchBlockNo.GetSize(), searchInsertNo.GetSize(), searchInsertEnd.GetSize(), searchLocationID.GetSize());

		sqlite3_close(db);
		return false;
	}

	if (searchBlockNo.GetSize() == 0) {
		TRACE(_T("[PWR] %s Emptry\n"), strFunc);
		return true;
	}

	for (long idx = 0; idx < searchBlockNo.GetSize(); idx++) {
		readData.BlockNo = ConvertCStringToInt(searchBlockNo.GetAt(idx));
		readData.InsertNo = ConvertCStringToInt(searchInsertNo.GetAt(idx));
		readData.InsertEnd = ConvertCStringToInt(searchInsertEnd.GetAt(idx));
		readData.LocationID = searchBlockNo.GetAt(idx);

		UpdateInsertMemory(Gantry, Conv, readData);
	}

	TRACE(_T("[PWR] %s end\n"), strFunc);
	sqlite3_close(db);

	ShowInsertMemory(Gantry, Conv);

	return true;
}

bool CInsertEndFileDB::UpdateInsertDB(long Gantry, long Conv, INSERT_MEMORY data) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	long rowCount = 0;
	CString tableName = GetTableName(Gantry, Conv);

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s OpenDB error.)\n"), strFunc);
		sqlite3_close(db);

		return false;
	}

	//CArray<CString> ConditionColumn;
	//CArray<CString> ConditionValue;
	//long temp = 0;
	//ConditionColumn.Add(m_strBlockNo);
	//ConditionColumn.Add(m_strInsertNo);

	//ConditionValue.Add(ToStringInt(data.BlockNo));
	//ConditionValue.Add(ToStringInt(data.InsertNo));

	//if (SqlSearchValueMulti(db, tableName, m_strBlockNo, &ConditionColumn, &ConditionValue, &temp) == true)
	//{
	//	TRACE(_T("[PWR] %s Alreay Exist. Gantry:%d Conv:%d BlockNo:%d InsertNo:%d)\n"), strFunc, Gantry, Conv, data.BlockNo, data.InsertNo);
	//	return true;
	//}

	CArray<CString> addColumn;
	CArray<CString> addValue;
	addColumn.Add(m_strLocationID);
	addColumn.Add(m_strBlockNo);
	addColumn.Add(m_strInsertNo);
	addColumn.Add(m_strInsertEnd);

	addValue.Add(data.LocationID);
	addValue.Add(ToStringInt(data.BlockNo));
	addValue.Add(ToStringInt(data.InsertNo));
	addValue.Add(ToStringInt(data.InsertEnd));

	//SqlInsertValueMulti(db, tableName, &addColumn, &addValue);
	SqlReplaceValueMulti(db, tableName, &addColumn, &addValue);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	sqlite3_close(db);

	return true;
}

long CInsertEndFileDB::GetInsertEndStatus(long Gantry, long Conv, long BlockNo, long InsertNo) {
	CString strFunc(__func__);
	long result = INSERT_CLEAR;

	std::deque<INSERT_MEMORY>* data = GetInsertMemory(Gantry, Conv);

	for (long idx = 0; idx < data->size(); idx++) {
		if (data->at(idx).BlockNo == BlockNo && data->at(idx).InsertNo == InsertNo) {
			result = data->at(idx).InsertEnd;
			break;
		}
	}

	return result;
}

bool CInsertEndFileDB::SetInsertEndStatus(long Gantry, long Conv, CString LocId, long BlockNo, long InsertNo, long InsertEnd) {
	CString strFunc(__func__);
	CString strTableName = GetTableName(Gantry, Conv);
	bool result = false;
	INSERT_MEMORY data;

	data.BlockNo = BlockNo;
	data.InsertNo = InsertNo;
	data.InsertEnd = InsertEnd;
	data.LocationID = LocId;

	UpdateInsertMemory(Conv, Gantry, data);
	UpdateInsertDB(Conv, Gantry, data);

	return true;
}

CString CInsertEndFileDB::GetTableName(long Gantry, long Conv) {
	CString strTable;

	strTable.Format(_T("%sGantry%sConveyor"), (LPCTSTR)ToStringGantry(Gantry), (LPCTSTR)ToStringGantry(Conv));

	return strTable;
}

std::deque<INSERT_MEMORY>* CInsertEndFileDB::GetInsertMemory(long Gantry, long Conv) {
	if (Gantry == FRONT_GANTRY) {
		if (Conv == FRONT_CONV) {
			return &m_InsertFrontGantryFrontConv;
		}
		else {
			return &m_InsertFrontGantryRearConv;
		}
	}
	else {
		if (Conv == FRONT_CONV) {
			return &m_InsertRearGantryFrontConv;
		}
		else {
			return &m_InsertRearGantryRearConv;
		}
	}

}

void CInsertEndFileDB::ShowInsertMemory(long Gantry, long Conv) {
	std::deque<INSERT_MEMORY>* insertMember;

	insertMember = GetInsertMemory(Gantry, Conv);

	CString strFunc(__func__);

	TRACE(_T("[PWR] %s Gantry:%d Conv:%d Count:%d)\n"), strFunc, Conv, Gantry, insertMember->size());

	for (long idx = 0; idx < insertMember->size(); idx++) {
		TRACE(_T("[PWR] Idx:%d Loc:%s Block:%d Insert:%d End:%d\n"),
			idx + 1, insertMember->at(idx).LocationID, insertMember->at(idx).BlockNo, insertMember->at(idx).InsertNo, insertMember->at(idx).InsertEnd);
	}
}
