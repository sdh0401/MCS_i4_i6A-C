#pragma once
#include "GlobalDefine.h"
#include "CSqlite3File.h"

using namespace std;

typedef struct _INSERT_MEMORY {
	//long Gantry;
	//long Conveyor;
	long BlockNo = 0;
	long InsertNo = 0;
	long InsertEnd = 0;
	CString LocationID = _T("");
}INSERT_MEMORY;

class CInsertEndFileDB : public CSqlite3File {
public:
	CInsertEndFileDB();
	~CInsertEndFileDB();
	//void Lock();
	//void Unlock();

	bool CreateInsertDB(long Gantry, long Conv);
	void DeleteInsertMemory(long Gantry, long Conv);
	void UpdateInsertMemory(long Gantry, long Conv, INSERT_MEMORY data);
	bool DeleteInsertDB(long Gantry, long Conv);
	bool ReadInsertDB(long Gantry, long Conv);
	bool UpdateInsertDB(long Gantry, long Conv, INSERT_MEMORY data);
	long GetInsertEndStatus(long Gantry, long Conv, long BlockNo, long InsertNo);
	bool SetInsertEndStatus(long Gantry, long Conv, CString LocId, long BlockNo, long InsertNo, long InsertEnd);
	CString GetTableName(long Gantry, long Conv);
	std::deque<INSERT_MEMORY>* GetInsertMemory(long Gantry, long Conv);
	void ShowInsertMemory(long Gantry, long Conv);
private:

	//sqlite3* m_handleDB;

	//HANDLE m_Lock;
	CString m_FileName;

	//CString m_strTable;
	//CString m_strGantry;
	//CString m_strConveyor;
	CString m_strBlockNo;
	CString m_strInsertNo;
	CString m_strInsertEnd;
	CString m_strLocationID;

	std::deque<INSERT_MEMORY> m_InsertFrontGantryFrontConv;
	std::deque<INSERT_MEMORY> m_InsertFrontGantryRearConv;
	std::deque<INSERT_MEMORY> m_InsertRearGantryFrontConv;
	std::deque<INSERT_MEMORY> m_InsertRearGantryRearConv;
};

extern CInsertEndFileDB* gcInsertEndFileDB;