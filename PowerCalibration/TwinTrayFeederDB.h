#pragma once
#include "GlobalDefine.h"
#include "CSqlite3File.h"

using namespace std;
#pragma comment(lib, "sqlite3.lib")
#include "sqlite3.h"

typedef struct {
	CString table;
	CString column_Base;
	CString column_HookInPos;
	CString column_HookOutPos;
	CString column_MagazineRefillPos;
	CString column_CurrPalletNum;
	CString column_LastOrderPalletNum;
	CString column_HookTorqueLimit;
	CString column_MagazineTorqueLimit;
	CString column_HookSpeed;
	CString column_MagazineSpeed;
	CString column_HookStanbyPos;
}TTFRunDB;

class TwinTrayFeederDB : public CSqlite3File
{
private:
	CString m_FilePathName;
	CString m_FilePath;
	CString m_FileName;
	TTFRunDB m_TTFDB;

public:
	TwinTrayFeederDB();
	~TwinTrayFeederDB();

	bool checkDBOpen();
	bool initTwinTrayFeederDB();

	bool loadTwinTrayFeederDB();
	bool loadTwinTrayFeederDBSpeed();

	bool saveTwinTrayFeederDB();
	bool saveTwinTrayFeederDBPalletNum();

	long updateHookInPos(sqlite3* db, const long ttfType, const double pos);
	long updateHookOutPos(sqlite3* db, const long ttfType, const double pos);
	long updateHookStanbyPos(sqlite3* db, const long ttfType, const double pos);
	long updateMagazineRefillPos(sqlite3* db, const long ttfType, const double pos);
	long updateHookTorqueLimit(sqlite3* db, const long ttfType, const double torque);
	long updateMagazineTorqueLimit(sqlite3* db, const long ttfType, const double torque);
	long updateHookSpeed(sqlite3* db, const long ttfType, const long speed);
	long updateMagazineSpeed(sqlite3* db, const long ttfType, const long speed);
	long updateCurrPalletNum(sqlite3* db, const long ttfType, const int num);
	long updateLastOrderPalletNum(sqlite3* db, const long ttfType, const int num);

	CString toStringTTFName(long ttfType);

};

extern TwinTrayFeederDB* CTTF_DB;

