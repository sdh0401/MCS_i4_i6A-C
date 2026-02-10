#include "pch.h"
#include "CMotorProfile.h"
#include "AxisInformation.h"
#include "GlobalDefine.h"
//#include "ErrorCode.h"
#include "GlobalData.h"
#include "CTokenizer.h"
#include "Trace.h"
#include "CPowerLog.h"
#include "CStep.h"
#include "CSqlite3File.h"
#include <typeinfo>
#include <fstream>
#include <filesystem>

CMotorProfile* gcMotorProfile;
CMotorProfile::CMotorProfile() {
	Initial();
	SetDir(_T("C:\\Power\\i6.0\\MCS\\Advanced"));
	SetHeader(_T("Motor"));
	SetExtension(_T("Profile"));
	MakeFileName();
	if (GetFlieLineCount() != 62)
		ModifyFile();
	ReadFile();
}

CMotorProfile::~CMotorProfile() {
}

void CMotorProfile::MakeFileName() {
	m_StrFileName.Format(_T("%s\\%s.%s"), (LPCTSTR)m_StrDir, (LPCTSTR)m_StrHeader, (LPCTSTR)m_StrExtension);
}

CString CMotorProfile::GetFileName() {
	return m_StrFileName;
}

void CMotorProfile::SetDir(CString Dir) {
	m_StrDir = Dir;
}

void CMotorProfile::SetHeader(CString Header) {
	m_StrHeader = Header;
}

void CMotorProfile::SetExtension(CString Ext) {
	m_StrExtension = Ext;
}

void CMotorProfile::Initial() {
}

long CMotorProfile::GetFlieLineCount() {
	long Err = NO_ERR;
	CString line;
	int lineCount = 0;
	Initial();
	CStdioFile* cFile = new CStdioFile();
	if (cFile->Open((LPCTSTR)GetFileName(), CFile::modeRead
		| CFile::modeNoInherit
		//| CFile::shareExclusive, 
		| CFile::shareDenyNone,
		NULL) == TRUE) {
		while (cFile->ReadString(line)) {
			lineCount++;
		}
	}
	cFile->Close();
	delete cFile;
	TRACE(_T("[PWR] MotorProfile Line Count : %d\n"), lineCount);
	return lineCount;
}

long CMotorProfile::ReadFile() {
	long Err = NO_ERR;
	ULONGLONG GetTime = 0, Elapsed = 0;
	Initial();
	CStdioFile* cFile = new CStdioFile();
	if (cFile->Open((LPCTSTR)GetFileName(), CFile::modeRead
		| CFile::modeNoInherit
		//| CFile::shareExclusive, 
		| CFile::shareDenyNone,
		NULL) == false) {
		TRACE(_T("[PWR] CMotorProfile(%s) Open Failed\n"), (LPCTSTR)GetFileName());
		SendAlarm(JOBFILE_OPEN_FAIL, _T("ReadFile Open Fail"));
		delete cFile;
		return JOBFILE_OPEN_FAIL;
	}
	TRACE(_T("[PWR] CMotorProfile(%s) Open Success\n"), (LPCTSTR)GetFileName());
	GetTime = _time_get();
	Err = ReadProfile(cFile);
	if (Err != NO_ERR) {
		cFile->Close();
		delete cFile;
		return Err;
	}
	TRACE(_T("[PWR] CMotorProfile(%s) Complete Elapsed:%d[ms] Err:%d\n"), (LPCTSTR)GetFileName(), _time_elapsed(GetTime), Err);
	cFile->Close();
	delete cFile;
	return Err;
}

long CMotorProfile::WriteFile()//참조 없음.
{
	long Err = NO_ERR;
	ULONGLONG GetTime = 0, Elapsed = 0;
	CString strProfile;
	Initial();
	CStdioFile* cFile = new CStdioFile();
	if (cFile->Open((LPCTSTR)GetFileName(),
		CFile::modeWrite
		| CFile::modeCreate
		| CFile::modeNoInherit
		//| CFile::shareExclusive, 
		| CFile::shareDenyNone,
		NULL) == false) {
		TRACE(_T("[PWR] CMotorProfile(%s) Open Failed\n"), (LPCTSTR)GetFileName());
		SendAlarm(JOBFILE_OPEN_FAIL, _T("WriteFile Open Fail"));
		delete cFile;
		return JOBFILE_OPEN_FAIL;
	}
	TRACE(_T("[PWR] CMotorProfile(%s) Open Success\n"), (LPCTSTR)GetFileName());
	GetTime = _time_get();
	cFile->WriteString(_T("[PROFILE]\n"));
	for (long AxisNo = 0; AxisNo < MAXAXISNO; ++AxisNo) {
		strProfile.Format(_T("%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f\n"),
			PowerAxisMoveParam[AxisNo].velocity,
			PowerAxisMoveParam[AxisNo].acc,
			PowerAxisMoveParam[AxisNo].dec,
			PowerAxisMoveParam[AxisNo].jerkAcc,
			PowerAxisMoveParam[AxisNo].jerkDec,
			PowerAxisMoveParam[AxisNo].jerkAccRatio,
			PowerAxisMoveParam[AxisNo].jerkDecRatio,
			PowerAxisMoveParam[AxisNo].accTimeMilliseconds,
			PowerAxisMoveParam[AxisNo].decTimeMilliseconds,
			PowerAxisMoveParam[AxisNo].startingVelocity,
			PowerAxisMoveParam[AxisNo].endVelocity,
			PowerAxisMoveParam[AxisNo].secondVelocity,
			PowerAxisMoveParam[AxisNo].movingAverageTimeMilliseconds);
		cFile->WriteString((LPCTSTR)strProfile);
	}
	cFile->WriteString(_T("[EOF_PROFILE]\n"));
	if (Err != NO_ERR) {
		cFile->Close();
		delete cFile;
		return Err;
	}
	TRACE(_T("[PWR] CMotorProfile(%s) Write Complete Elapsed:%d[ms] Err:%d\n"), (LPCTSTR)GetFileName(), _time_elapsed(GetTime), Err);
	cFile->Close();
	delete cFile;
	return Err;
}

long CMotorProfile::ModifyFile() {
	long Err = NO_ERR;
	ULONGLONG GetTime = 0, Elapsed = 0;
	CString strProfile;
	CString line;
	long lineCount = 0;
	Initial();
	CStdioFile* cReadFile = new CStdioFile();
	CStdioFile* cWriteFile = new CStdioFile();
	if (cReadFile->Open((LPCTSTR)GetFileName(),
		CFile::modeRead
		| CFile::modeNoInherit
		//| CFile::shareExclusive, 
		| CFile::shareDenyNone,
		NULL) == false) {
		TRACE(_T("[PWR] CMotorProfile(%s) Open Failed\n"), (LPCTSTR)GetFileName());
		SendAlarm(JOBFILE_OPEN_FAIL, _T("ReadFile Open Fail"));
		delete cReadFile;
		return JOBFILE_OPEN_FAIL;
	}

	CString tempPath;
	tempPath.Format(_T("%s\\%s_.%s"), (LPCTSTR)m_StrDir, (LPCTSTR)m_StrHeader, (LPCTSTR)m_StrExtension);
	if (cWriteFile->Open((LPCTSTR)tempPath,
		CFile::modeWrite
		| CFile::modeCreate
		| CFile::modeNoInherit
		//| CFile::shareExclusive, 
		| CFile::shareDenyNone,
		NULL) == false) {
		TRACE(_T("[PWR] CMotorProfile(%s) Open Failed\n"), (LPCTSTR)GetFileName());
		SendAlarm(JOBFILE_OPEN_FAIL, _T("WriteFile Open Fail"));
		delete cWriteFile;
		return JOBFILE_OPEN_FAIL;
	}

	GetTime = _time_get();

	while (cReadFile->ReadString(line)) {
		if (line == "[EOF_PROFILE]")
			break;

		cWriteFile->WriteString(line + _T("\n"));
		lineCount++;
	}
	TRACE(_T("[PWR] MotorProfile Read Line Count : %d\n"), lineCount);
	if (lineCount == 0) {
		cWriteFile->WriteString(_T("[PROFILE]\n"));
		lineCount++;
	}

	for (long AxisNo = lineCount - 1; AxisNo < MAXAXISNO; ++AxisNo) {
		strProfile.Format(_T("%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f\n"),
			PowerAxisMoveParam[AxisNo].velocity,
			PowerAxisMoveParam[AxisNo].acc,
			PowerAxisMoveParam[AxisNo].dec,
			PowerAxisMoveParam[AxisNo].jerkAcc,
			PowerAxisMoveParam[AxisNo].jerkDec,
			PowerAxisMoveParam[AxisNo].jerkAccRatio,
			PowerAxisMoveParam[AxisNo].jerkDecRatio,
			PowerAxisMoveParam[AxisNo].accTimeMilliseconds,
			PowerAxisMoveParam[AxisNo].decTimeMilliseconds,
			PowerAxisMoveParam[AxisNo].startingVelocity,
			PowerAxisMoveParam[AxisNo].endVelocity,
			PowerAxisMoveParam[AxisNo].secondVelocity,
			PowerAxisMoveParam[AxisNo].movingAverageTimeMilliseconds);
		cWriteFile->WriteString((LPCTSTR)strProfile);
	}
	cWriteFile->WriteString(_T("[EOF_PROFILE]\n"));
	if (Err != NO_ERR) {
		cReadFile->Close();
		cWriteFile->Close();
		delete cReadFile;
		delete cWriteFile;
		return Err;
	}
	TRACE(_T("[PWR] CMotorProfile(%s) Write Complete Elapsed:%d[ms] Err:%d\n"), (LPCTSTR)GetFileName(), _time_elapsed(GetTime), Err);
	cReadFile->Close();
	cWriteFile->Close();
	delete cReadFile;
	delete cWriteFile;

	CFile::Remove(GetFileName());            // 원본 삭제
	CFile::Rename(tempPath, GetFileName());
	return Err;
}


long CMotorProfile::ReadProfile(CStdioFile* cFile) {
	//if (LoadMotorProfileFromDB() == true)
	//{
	//	//return NO_ERR;
	//}

	long Err = NO_ERR;
	BOOL bRet = false;
	CString str;
	bRet = cFile->ReadString(str);			// [PROFILE]
	WMX3_AXIS_POSCOMMANDPROFILE Profile;

	if (bRet == false) {
		return JOBFILE_READSTRING_FAIL;
	}
	for (long AxisNo = 0; AxisNo < MAXAXISNO; ++AxisNo) {
		bRet = cFile->ReadString(str);
		CTokenizer* cTokenizer = new CTokenizer(str, _T(","), FALSE);
		ASSERT(cTokenizer->GetCount() > 0);
		if (gcPowerLog->IsShowCommunicationLog() == true) {
			TRACE("[PWR] CMotorProfile Profile TokenCount:%d\n", cTokenizer->GetCount());
		}
		long iCnt = 0, dCnt = 0;
		CString strValue;
		int iValue[20];
		double dValue[20];
		ZeroMemory(&iValue, sizeof(iValue));
		ZeroMemory(&dValue, sizeof(dValue));
		ZeroMemory(&Profile, sizeof(Profile));
		for (int i = 0; i < cTokenizer->GetCount(); i++) {
			strValue = cTokenizer->GetString(i);
			if (strValue.Find(_T(".")) >= 0) {
				dValue[dCnt] = cTokenizer->GetDouble(i);
				dCnt++;
			}
			else {
				iValue[iCnt] = cTokenizer->GetInt(i);
				iCnt++;
			}
		}
		TRACE(_T("[PWR] AxisNo:%d Vel:%.1f Acc:%.1f Dec:%.1f jerkAcc:%.1f jerkDec:%.1f jerkAccRatio:%.1f jerkDecRatio:%.1f\n"),
			AxisNo, dValue[0], dValue[1], dValue[2], dValue[3], dValue[4], dValue[5], dValue[6]);
		Profile.velocity = dValue[0];
		Profile.acc = dValue[1];
		Profile.dec = dValue[2];
		Profile.jerkAcc = dValue[3];
		Profile.jerkDec = dValue[4];
		Profile.jerkAccRatio = dValue[5];
		Profile.jerkDecRatio = dValue[6];
		//문제점. -> Cwmx3Init 할 때 JerkRatio로 설정되었는데 여기서 덮어씌울 때 할당이 안되어있어서 기본값 (0) trapezodial로 바뀌어버린다. -> 다른축은 건드리지말고 임시로 싱글트레이피더 축만 jerkratio로 사용하도록.
		Cwmx3Axis* wmx3Axis = GetWmx3AxisByName(GetAxisNameByAxisIndex(AxisNo));
		if (wmx3Axis != NULL && wmx3Axis->IsSingleTrayFeeder() == true) {
			TRACE(_T("[PWR] this axis is SingleTrayFeeder. profile type modified from %d to %d (0:Trapezoidal, 2:JerkRatio)"), static_cast<int>(Profile.type), static_cast<int>(WMX3ProfileType::JerkRatio));
			Profile.type = WMX3ProfileType::JerkRatio;
		}
		//TRACE(_T("[PWR] profile type is ... %d (0:Trapezoidal)"), static_cast<int>(Profile.type));//출력해보면 기본적으로 모두 0(Trapezoidal)으로 나온다.
		SetMoveProfile(GetAxisNameByAxisIndex(AxisNo), Profile);
		delete cTokenizer;
		cTokenizer = NULL;
	}
	bRet = cFile->ReadString(str);			// [EOF_PROFILE]
	if (bRet == false) {
		return JOBFILE_READSTRING_FAIL;
	}
	return Err;
}

CString CMotorProfile::GetFileNameMotorProfile() {
	return _T("C:\\Power\\i6.0\\MCS\\MachineConfig\\MotorProfile.db");
}

/*
bool CMotorProfile::LoadMotorProfileFromDB()
{
	CString strFunc(__func__);

	CSqlite3File* sql = new CSqlite3File();
	CString strFileName = GetFileNameMotorProfile();
	bool result = false;

	CString strTable = _T("MotorProfile");
	CString strColumnAxisNumber = _T("AxisNumber");
	CString strColumnAxisName = _T("AxisName");
	CString strColumnVelocity = _T("Velocity");
	CString strColumnAcc = _T("Acc");
	CString strColumnDec = _T("Dec");
	CString strColumnjerkAcc = _T("jerkAcc");
	CString strColumnjerkDec = _T("jerkDec");
	CString strColumnjerkAccRatio = _T("jerkAccRatio");
	CString strColumnjerkDecRatio = _T("jerkDecRatio");

	WMX3_AXIS_POSCOMMANDPROFILE readData;
	std::deque<WMX3_AXIS_POSCOMMANDPROFILE> profileList;

	ZeroMemory(&readData, sizeof(readData));

	sqlite3* db = sql->OpenDB(strFileName, &result);
	if (result == false)
	{
		return false;
	}

	InitialMotorProfile();


	sql->BeginTransaction(db);


	for (long axisNo = 0; axisNo < MAXAXISNO; axisNo++)
	{
		if (sql->SqlSearchValue(db, strTable, strColumnVelocity, strColumnAxisNumber, sql->ToStringInt(axisNo), &readData.velocity) == false)
		{
			break;
		}

		if (sql->SqlSearchValue(db, strTable, strColumnAcc, strColumnAxisNumber, sql->ToStringInt(axisNo), &readData.acc) == false)
		{
			break;
		}

		if (sql->SqlSearchValue(db, strTable, strColumnDec, strColumnAxisNumber, sql->ToStringInt(axisNo), &readData.dec) == false)
		{
			break;
		}

		if (sql->SqlSearchValue(db, strTable, strColumnjerkAcc, strColumnAxisNumber, sql->ToStringInt(axisNo), &readData.jerkAcc) == false)
		{
			break;
		}

		if (sql->SqlSearchValue(db, strTable, strColumnjerkDec, strColumnAxisNumber, sql->ToStringInt(axisNo), &readData.jerkDec) == false)
		{
			break;
		}

		if (sql->SqlSearchValue(db, strTable, strColumnjerkAccRatio, strColumnAxisNumber, sql->ToStringInt(axisNo), &readData.jerkAccRatio) == false)
		{
			break;
		}

		if (sql->SqlSearchValue(db, strTable, strColumnjerkDecRatio, strColumnAxisNumber, sql->ToStringInt(axisNo), &readData.jerkDecRatio) == false)
		{
			break;
		}

		profileList.push_back(readData);

	}

	if (profileList.size() != MAXAXISNO)
	{
		TRACE(_T("[PWR] %s read size error.\n"), strFunc, profileList.size());
		return false;
	}

	sql->EndTransaction(db);
	sql->CloseDB(db);

	for (long axisNo = 0; axisNo < profileList.size(); axisNo++)
	{
		SetMoveProfile(GetAxisNameByAxisIndex(axisNo), profileList.at(axisNo));
	}

	delete sql;

	return true;
}

bool CMotorProfile::InitialMotorProfile()
{
	CString strFunc(__func__);

	CSqlite3File* sql = new CSqlite3File();
	CString strFileName = GetFileNameMotorProfile();
	bool result = false;
	CString strTemp;
	std::string strSql;
	char* zErrMsg = 0;
	int rc;
	CString strErr;

	CString strTable = _T("MotorProfile");
	CString strColumnAxisNumber = _T("AxisNumber");
	CString strColumnAxisName = _T("AxisName");
	CString strColumnVelocity = _T("Velocity");
	CString strColumnAcc = _T("Acc");
	CString strColumnDec = _T("Dec");
	CString strColumnjerkAcc = _T("jerkAcc");
	CString strColumnjerkDec = _T("jerkDec");
	CString strColumnjerkAccRatio = _T("jerkAccRatio");
	CString strColumnjerkDecRatio = _T("jerkDecRatio");

	CString strTableLimitFX = _T("ProfileLimitByDistanceFX");
	CString strTableLimitFY1 = _T("ProfileLimitByDistanceFY1");
	CString strColumnDistance = _T("Distance");


	sqlite3* db = sql->OpenCreateDB(strFileName, &result);
	if (result == false)
	{
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' INT PRIMARY KEY NOT NULL,'%s' TEXT, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)strTable, (LPCTSTR)strColumnAxisNumber, (LPCTSTR)strColumnAxisName, (LPCTSTR)strColumnVelocity, (LPCTSTR)strColumnAcc, (LPCTSTR)strColumnDec,
		(LPCTSTR)strColumnjerkAcc, (LPCTSTR)strColumnjerkDec, (LPCTSTR)strColumnjerkAccRatio, (LPCTSTR)strColumnjerkDecRatio);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK)
	{
		rc = sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	sql->BeginTransaction(db);
	for (long axisNo = 0; axisNo < MAXAXISNO; axisNo++)
	{
		sql->SqlInsertValue(db, strTable, strColumnAxisNumber, sql->ToStringInt(axisNo));
	}

	for (long axisNo = 0; axisNo < MAXAXISNO; axisNo++)
	{
		sql->SqlInsertValue(db, strTable, strColumnAxisNumber, sql->ToStringInt(axisNo));
	}

	sql->EndTransaction(db);

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' DOUBLE,'%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)strTableLimitFX, (LPCTSTR)strColumnDistance, (LPCTSTR)strColumnVelocity, (LPCTSTR)strColumnAcc, (LPCTSTR)strColumnDec);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK)
	{
		rc = sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' DOUBLE,'%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)strTableLimitFY1, (LPCTSTR)strColumnDistance, (LPCTSTR)strColumnVelocity, (LPCTSTR)strColumnAcc, (LPCTSTR)strColumnDec);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK)
	{
		rc = sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	sqlite3_close(db);

	return true;
}
*/
