#include "pch.h"
#include "TwinTrayFeederDB.h"
#include "CPowerCalibrationData.h"
#include "GlobalData.h"
#include "LockDef.h"
#include "Trace.h"
#include "CPowerLog.h"
#include "AxisInformation.h"
#include "CMachineConfig.h"

#include "TwinTrayFeeder.h"

using namespace std;
#pragma comment(lib, "sqlite3.lib")
#include "sqlite3.h"

TwinTrayFeederDB* CTTF_DB;
TwinTrayFeederDB::TwinTrayFeederDB()
{
	m_FilePath.Format(_T("C:\\Power\\i6.0\\MCS\\MachineConfig"));
	m_FileName.Format(_T("TwinTrayFeederRunDB.db"));
	m_FilePathName.Format(_T("%s\\%s"), (LPCTSTR)m_FilePath, (LPCTSTR)m_FileName);

	m_TTFDB.table = _T("TTFConfig");
	m_TTFDB.column_Base = _T("Base");
	m_TTFDB.column_HookInPos = _T("HookInPos");
	m_TTFDB.column_HookOutPos = _T("HookOutPos");
	m_TTFDB.column_HookStanbyPos = _T("HookStanbyPos");
	m_TTFDB.column_MagazineRefillPos = _T("MagazineRefillPos");
	m_TTFDB.column_HookTorqueLimit = _T("HookTorqueLimit");
	m_TTFDB.column_MagazineTorqueLimit = _T("MagazineTorqueLimit");
	m_TTFDB.column_HookSpeed = _T("HookSpeed");
	m_TTFDB.column_MagazineSpeed = _T("MagazineSpeed");
	m_TTFDB.column_CurrPalletNum = _T("CurrPalletNum");
	m_TTFDB.column_LastOrderPalletNum = _T("LastOrderPalletNum");
}

TwinTrayFeederDB::~TwinTrayFeederDB()
{

}

bool TwinTrayFeederDB::checkDBOpen() {
	bool result;
	sqlite3* db = OpenDB(m_FilePathName, &result);
	sqlite3_close(db);

	return result;
}

bool TwinTrayFeederDB::initTwinTrayFeederDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	TTFRunDB data = m_TTFDB;

	db = OpenCreateDB(m_FilePathName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' INT, '%s' INT, '%s' INT, '%s' INT);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_Base,
		(LPCTSTR)data.column_HookInPos, (LPCTSTR)data.column_HookOutPos, (LPCTSTR)data.column_HookStanbyPos, (LPCTSTR)data.column_MagazineRefillPos,
		(LPCTSTR)data.column_HookTorqueLimit, (LPCTSTR)data.column_MagazineTorqueLimit,
		(LPCTSTR)data.column_HookSpeed, (LPCTSTR)data.column_MagazineSpeed,
		(LPCTSTR)data.column_CurrPalletNum, (LPCTSTR)data.column_LastOrderPalletNum);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	SqlInsertValue(db, data.table, data.column_Base, toStringTTFName(TTF1));
	SqlInsertValue(db, data.table, data.column_Base, toStringTTFName(TTF2));

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR][NEW TTF DB] initTwinTrayFeederDB End\n"));
	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool TwinTrayFeederDB::loadTwinTrayFeederDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	TTFRunDB dataConfig = m_TTFDB;
	double hookInPos = 0.0;
	double hookOutPos = 0.0;
	double hookStanbyPos = 0.0;
	double magazineRefillPos = 0.0;

	double hookTorqueLimit = 0.0;
	double magazineTorqueLimit = 0.0;
	long hookSpeed = 0;
	long magazineSpeed = 0;

	long currPalletNum = 0;
	long lastOrderPalletNum = 0;


	db = OpenDB(m_FilePathName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);
	
	for (long ttfIndex = TTF1; ttfIndex < TTF2 + 1; ttfIndex++) {
		// TTF1 : 0, TTF2 : 1
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HookInPos, dataConfig.column_Base, toStringTTFName(ttfIndex), &hookInPos) == true) {
			CTTF->TTFUnit[ttfIndex].setHookInOutPos(true, hookInPos);
		}
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HookOutPos, dataConfig.column_Base, toStringTTFName(ttfIndex), &hookOutPos) == true) {
			CTTF->TTFUnit[ttfIndex].setHookInOutPos(false, hookOutPos);
		}
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HookStanbyPos, dataConfig.column_Base, toStringTTFName(ttfIndex), &hookStanbyPos) == true) {
			CTTF->TTFUnit[ttfIndex].setHookStanbyPos(hookStanbyPos);
		}
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_MagazineRefillPos, dataConfig.column_Base, toStringTTFName(ttfIndex), &magazineRefillPos) == true) {
			CTTF->TTFUnit[ttfIndex].setMagazineRefillPos(magazineRefillPos);
		}
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HookTorqueLimit, dataConfig.column_Base, toStringTTFName(ttfIndex), &hookTorqueLimit) == true) {
			CTTF->TTFUnit[ttfIndex].setHookTorqueLimit(hookTorqueLimit);
		}
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_MagazineTorqueLimit, dataConfig.column_Base, toStringTTFName(ttfIndex), &magazineTorqueLimit) == true) {
			CTTF->TTFUnit[ttfIndex].setMagazineTorqueLimit(magazineTorqueLimit);
		}
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HookSpeed, dataConfig.column_Base, toStringTTFName(ttfIndex), &hookSpeed) == true) {
			for (int i = 1; i <= 50; i++) {
				CTTF->TTFUnit[ttfIndex].setHookSpeed(i, hookSpeed);
			}
		}
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_MagazineSpeed, dataConfig.column_Base, toStringTTFName(ttfIndex), &magazineSpeed) == true) {
			CTTF->TTFUnit[ttfIndex].setMagazineSpeed(magazineSpeed);
		}
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_CurrPalletNum, dataConfig.column_Base, toStringTTFName(ttfIndex), &currPalletNum) == true) {
			CTTF->TTFUnit[ttfIndex].setCurrPalletNum(currPalletNum);
		}
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_LastOrderPalletNum, dataConfig.column_Base, toStringTTFName(ttfIndex), &lastOrderPalletNum) == true) {
			CTTF->TTFUnit[ttfIndex].setLastOrderPalletNum(lastOrderPalletNum);
		}
		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setHookInOutPos, value : %.2f\n"), toStringTTFName(ttfIndex), hookInPos);
		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setHookInOutPos, value : %.2f\n"), toStringTTFName(ttfIndex), hookOutPos);
		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setHookStanbyPos, value : %.2f\n"), toStringTTFName(ttfIndex), hookStanbyPos);
		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setMagazineRefillPos, value : %.2f\n"), toStringTTFName(ttfIndex), magazineRefillPos);

		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setHookTorqueLimit, value : %.2f\n"), toStringTTFName(ttfIndex), hookTorqueLimit);
		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setMagazineTorqueLimit, value : %.2f\n"), toStringTTFName(ttfIndex), magazineTorqueLimit);
		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setHookSpeed, value : %d\n"), toStringTTFName(ttfIndex), hookSpeed);
		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setMagazineSpeed, value : %d\n"), toStringTTFName(ttfIndex), magazineSpeed);

		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setCurrPalletNum, value : %d\n"), toStringTTFName(ttfIndex), currPalletNum);
		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setLastOrderPalletNum, value : %d\n"), toStringTTFName(ttfIndex), lastOrderPalletNum);
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB End\n"));
	SetLoadComplete(true);

	return true;
}

bool TwinTrayFeederDB::loadTwinTrayFeederDBSpeed() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	TTFRunDB dataConfig = m_TTFDB;
	
	long hookSpeed = 0;
	long magazineSpeed = 0;


	db = OpenDB(m_FilePathName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long ttfIndex = TTF1; ttfIndex < TTF2 + 1; ttfIndex++) {
		// TTF1 : 0, TTF2 : 1
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HookSpeed, dataConfig.column_Base, toStringTTFName(ttfIndex), &hookSpeed) == true) {
			for (int i = 1; i <= 50; i++) {
				CTTF->TTFUnit[ttfIndex].setHookSpeed(i, hookSpeed);
			}
		}
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_MagazineSpeed, dataConfig.column_Base, toStringTTFName(ttfIndex), &magazineSpeed) == true) {
			CTTF->TTFUnit[ttfIndex].setMagazineSpeed(magazineSpeed);
		}
		
		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setHookSpeed, value : %d\n"), toStringTTFName(ttfIndex), hookSpeed);
		TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB %s, setMagazineSpeed, value : %d\n"), toStringTTFName(ttfIndex), magazineSpeed);
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	TRACE(_T("[PWR][NEW TTF DB] loadTwinTrayFeederDB End\n"));
	SetLoadComplete(true);

	return true;
}

bool TwinTrayFeederDB::saveTwinTrayFeederDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	int rc;
	bool result = false;
	sqlite3* db;
	double hookInPos = 0.0;
	double hookOutPos = 0.0;
	double hookStanbyPos = 0.0;
	double magazineRefillPos = 0.0;

	double hookTorqueLimit = 0.0;
	double magazineTorqueLimit = 0.0;
	long hookSpeed = 0;
	long magazineSpeed = 0;

	long currPalletNum = 0;
	long lastOrderPalletNum = 0;

	db = OpenCreateDB(m_FilePathName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);
	
	for (long ttfIndex = TTF1; ttfIndex <= TTF2; ttfIndex++) {
		// TTF1 : 0, TTF2 : 1
		hookInPos = CTTF->TTFUnit[ttfIndex].getHookInOutPos(true);
		hookOutPos = CTTF->TTFUnit[ttfIndex].getHookInOutPos(false);
		hookStanbyPos = CTTF->TTFUnit[ttfIndex].getHookStanbyPos();
		magazineRefillPos = CTTF->TTFUnit[ttfIndex].getMagazineRefillPos();

		hookTorqueLimit = CTTF->TTFUnit[ttfIndex].getHookTorqueLimit();
		magazineTorqueLimit = CTTF->TTFUnit[ttfIndex].getMagazineTorqueLimit();
		hookSpeed = (long)(CTTF->TTFUnit[ttfIndex].getHookSpeed(1) * 100.0);
		magazineSpeed = (long)(CTTF->TTFUnit[ttfIndex].getMagazineSpeed() * 100.0);

		currPalletNum = CTTF->TTFUnit[ttfIndex].getCurrPalletNum();
		lastOrderPalletNum = CTTF->TTFUnit[ttfIndex].getLastOrderPalletNum();

		updateHookInPos(db, ttfIndex, hookInPos);
		updateHookOutPos(db, ttfIndex, hookOutPos);
		updateHookStanbyPos(db, ttfIndex, hookStanbyPos);
		updateMagazineRefillPos(db, ttfIndex, magazineRefillPos);

		updateHookTorqueLimit(db, ttfIndex, hookTorqueLimit);
		updateMagazineTorqueLimit(db, ttfIndex, magazineTorqueLimit);
		updateHookSpeed(db, ttfIndex, hookSpeed);
		updateMagazineSpeed(db, ttfIndex, magazineSpeed);

		updateCurrPalletNum(db, ttfIndex, currPalletNum);
		updateLastOrderPalletNum(db, ttfIndex, lastOrderPalletNum);
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	TRACE(_T("[PWR][NEW TTF DB] saveTwinTrayFeederDB End\n"));
	return true;
}

bool TwinTrayFeederDB::saveTwinTrayFeederDBPalletNum() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	int rc;
	bool result = false;
	sqlite3* db;
	long currPalletNum = 0;
	long lastOrderPalletNum = 0;

	db = OpenCreateDB(m_FilePathName, &result);
	if (result == false)
	{
		return false;
	}

	BeginTransaction(db);

	for (long ttfIndex = TTF1; ttfIndex <= TTF2; ttfIndex++) {
		// TTF1 : 0, TTF2 : 1
		currPalletNum = CTTF->TTFUnit[ttfIndex].getCurrPalletNum();
		lastOrderPalletNum = CTTF->TTFUnit[ttfIndex].getLastOrderPalletNum();

		updateCurrPalletNum(db, ttfIndex, currPalletNum);
		updateLastOrderPalletNum(db, ttfIndex, lastOrderPalletNum);
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	TRACE(_T("[PWR][NEW TTF DB] saveTwinTrayFeederDBPalletNum End\n"));
	return true;
}

long TwinTrayFeederDB::updateHookInPos(sqlite3* db, const long ttfType, const double pos) {
	TTFRunDB data = m_TTFDB;

	return SqlupdateValue(db, data.table, data.column_HookInPos, ToStringDouble(pos), data.column_Base, toStringTTFName(ttfType));
}

long TwinTrayFeederDB::updateHookOutPos(sqlite3* db, const long ttfType, const double pos) {
	TTFRunDB data = m_TTFDB;

	return SqlupdateValue(db, data.table, data.column_HookOutPos, ToStringDouble(pos), data.column_Base, toStringTTFName(ttfType));
}

long TwinTrayFeederDB::updateHookStanbyPos(sqlite3* db, const long ttfType, const double pos) {
	TTFRunDB data = m_TTFDB;

	return SqlupdateValue(db, data.table, data.column_HookStanbyPos, ToStringDouble(pos), data.column_Base, toStringTTFName(ttfType));
}

long TwinTrayFeederDB::updateMagazineRefillPos(sqlite3* db, const long ttfType, const double pos) {
	TTFRunDB data = m_TTFDB;

	return SqlupdateValue(db, data.table, data.column_MagazineRefillPos, ToStringDouble(pos), data.column_Base, toStringTTFName(ttfType));
}

long TwinTrayFeederDB::updateHookTorqueLimit(sqlite3* db, const long ttfType, const double torque) {
	TTFRunDB data = m_TTFDB;

	return SqlupdateValue(db, data.table, data.column_HookTorqueLimit, ToStringDouble(torque), data.column_Base, toStringTTFName(ttfType));
}

long TwinTrayFeederDB::updateMagazineTorqueLimit(sqlite3* db, const long ttfType, const double torque) {
	TTFRunDB data = m_TTFDB;

	return SqlupdateValue(db, data.table, data.column_MagazineTorqueLimit, ToStringDouble(torque), data.column_Base, toStringTTFName(ttfType));
}

long TwinTrayFeederDB::updateHookSpeed(sqlite3* db, const long ttfType, const long speed) {
	TTFRunDB data = m_TTFDB;

	return SqlupdateValue(db, data.table, data.column_HookSpeed, ToStringInt(speed), data.column_Base, toStringTTFName(ttfType));
}

long TwinTrayFeederDB::updateMagazineSpeed(sqlite3* db, const long ttfType, const long speed) {
	TTFRunDB data = m_TTFDB;

	return SqlupdateValue(db, data.table, data.column_MagazineSpeed, ToStringInt(speed), data.column_Base, toStringTTFName(ttfType));
}

long TwinTrayFeederDB::updateCurrPalletNum(sqlite3* db, const long ttfType, const int num) {
	TTFRunDB data = m_TTFDB;

	return SqlupdateValue(db, data.table, data.column_CurrPalletNum, ToStringInt(num), data.column_Base, toStringTTFName(ttfType));
}

long TwinTrayFeederDB::updateLastOrderPalletNum(sqlite3* db, const long ttfType, const int num) {
	TTFRunDB data = m_TTFDB;

	return SqlupdateValue(db, data.table, data.column_LastOrderPalletNum, ToStringInt(num), data.column_Base, toStringTTFName(ttfType));
}

CString TwinTrayFeederDB::toStringTTFName(long ttfType) {
	if (ttfType == TTF1) {
		return _T("TTF1");
	}
	else {
		return _T("TTF2");
	}
}

