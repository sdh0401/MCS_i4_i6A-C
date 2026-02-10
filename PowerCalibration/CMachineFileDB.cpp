#include "pch.h"
#include "CMachineFileDB.h"
#include "CPowerCalibrationData.h"
#include "CPowerConveyorData.h"
#include "GlobalData.h"
#include "LockDef.h"
#include "Trace.h"
#include "CPowerLog.h"
#include "AxisInformation.h"
#include "CMachineConfig.h"
#include "CPowerConveyorData.h"
#include <typeinfo>
#include "TwinTrayFeederDB.h"

#pragma comment(lib, "sqlite3.lib")
#include "sqlite3.h"
#include "SingleTrayFeederDB.h"

CMachineFileDB* gcMachineFileDB;
CMachineFileDB::CMachineFileDB() {
	m_FileName.Format(_T("C:\\Power\\i6.0\\MCS\\MachineConfig\\CalibrationData.db"));
	m_ColumnDate = _T("Date");
	m_sqlMax = 500;

	// Axis Parameter
	m_AxisParameter.table = _T("AxisParameter");
	m_AxisParameter.column_AxisNumber = _T("AxisNumber");
	m_AxisParameter.column_AxisName = _T("AxisName");
	m_AxisParameter.column_HomePosition = _T("HomePosition");
	m_AxisParameter.column_MinusLimit = _T("MinusLimit");
	m_AxisParameter.column_PlusLimit = _T("PlusLimit");
	m_AxisParameter.column_HomeShiftDistance = _T("HomeShiftDistance");

	// 1D
	m_1dConfig.table = _T("Compen1dConfig");
	m_1dConfig.column_Gantry = _T("Gantry");
	m_1dConfig.column_StartY = _T("StartPositionY");
	m_1dConfig.column_Pitch = _T("Pitch");

	m_1dTableFront.table = _T("Compen1dTableFront");
	m_1dTableFront.column_Index = _T("CompenIndex");
	m_1dTableFront.column_CompenY = _T("CompenY");

	m_1dTableRear = m_1dTableFront;
	m_1dTableRear.table = _T("Compen1dTableRear");
	m_1dTableClinchingC = m_1dTableFront;
	m_1dTableClinchingC.table = _T("Compen1dTableClinchingC");

	// 2D
	m_2dConfig.table = _T("Compen2dConfig");
	m_2dConfig.column_Gantry = _T("Gantry");
	m_2dConfig.column_StartX = _T("StartPositionX");
	m_2dConfig.column_StartY = _T("StartPositionY");
	m_2dConfig.column_CountX = _T("CountX");
	m_2dConfig.column_CountY = _T("CountY");

	m_2dTableFront.table = _T("Compen2dTableFront");
	m_2dTableFront.column_Index = _T("CompenIndex");
	m_2dTableFront.column_CompenX = _T("CompenX");
	m_2dTableFront.column_CompenY = _T("CompenY");

	m_2dTableRear = m_2dTableFront;
	m_2dTableRear.table = _T("Compen2dTableRear");

	m_2dTableClinchingXY = m_2dTableFront;
	m_2dTableClinchingXY.table = _T("Compen2dTableClinchingXY");

	// Align
	m_Align.table = _T("Align");
	m_Align.column_Base = _T("Base");
	m_Align.column_AlignCamera = _T("AlignCamera");
	m_Align.column_PosiionX = _T("PositionX");
	m_Align.column_PosiionY = _T("PositionY");

	// Recog Position
	RecognitionModule.table = _T("RecognitionModule");
	RecognitionModule.column_Head = _T("HeadName");
	RecognitionModule.column_PositionX = _T("PositionX");
	RecognitionModule.column_PositionY = _T("PositionY");
	RecognitionModule.column_VisionOffsetX = _T("VisionOffsetX");
	RecognitionModule.column_VisionOffsetY = _T("VisionOffsetY");

	// Head Offset
	m_HeadOffset.table = _T("HeadOffset");
	m_HeadOffset.column_Head = _T("Head");
	m_HeadOffset.column_OffsetX = _T("OffsetX");
	m_HeadOffset.column_OffsetY = _T("OffsetY");
	m_HeadOffset.column_Radius = _T("Radius");

	// Height Measurement
	m_HeightMeasure.table = _T("HeightMeasurement");
	m_HeightMeasure.column_Gantry = _T("Gantry");
	m_HeightMeasure.column_OffsetX = _T("OffsetX");
	m_HeightMeasure.column_OffsetY = _T("OffsetY");
	m_HeightMeasure.column_OffsetZero = _T("OffsetZero");

	// ANC
	m_AncConfig.table = _T("AncConfig");
	m_AncConfig.column_Base = _T("Base");
	m_AncConfig.column_Mark1PositionX = _T("Mark1PositionX");
	m_AncConfig.column_Mark1PositionY = _T("Mark1PositionY");
	m_AncConfig.column_Mark2PositionX = _T("Mark2PositionX");
	m_AncConfig.column_Mark2PositionY = _T("Mark2PositionY");

	m_AncFront.table = _T("AncFront");
	m_AncFront.column_HoleNumber = _T("HoleNumber");
	m_AncFront.column_HolePositionX = _T("HolePositionX");
	m_AncFront.column_HolePositionY = _T("HolePositionY");
	m_AncFront.column_HolePositionR = _T("HolePositionR");
	m_AncFront.column_HolePositionZ = _T("HolePositionZ");

	m_AncRear = m_AncFront;
	m_AncRear.table = _T("AncRear");

	// PCB fix
	m_PcbFix.table = _T("PcbFixPosition");
	m_PcbFix.column_Base = _T("Base");
	m_PcbFix.column_PositionX = _T("FixPositionX");
	m_PcbFix.column_PositionY = _T("FixPositionY");

	// Feeder Refer
	m_FeederReference.table = _T("FeederReference");
	m_FeederReference.column_Base = _T("Base");
	m_FeederReference.column_FeederNumber = _T("ReferenceFeederNumber");
	m_FeederReference.column_PositionX = _T("ReferencePositionX");
	m_FeederReference.column_PositionY = _T("ReferencePositionY");
	m_FeederReference.column_Pitch = _T("Pitch");
	// Runtime Front Conveyor
	//m_RunTimeFrontConveyor.table = _T("RuntimeData");
	//m_RunTimeFrontConveyor.column_Base = _T("Base");
	//m_RunTimeFrontConveyor.column_LastWidth = _T("LastPositionWidth");
	//m_RunTimeFrontConveyor.column_LastPusherZ = _T("LastPositionPusherZ");

		// InsertOffset4532
	m_InsertOffset4532.table = _T("InsertOffset4532");
	m_InsertOffset4532.column_Head = _T("HeadName");
	m_InsertOffset4532.column_OffsetX_0 = _T("OffsetX_0");
	m_InsertOffset4532.column_OffsetY_0 = _T("OffsetY_0");
	m_InsertOffset4532.column_OffsetX_90 = _T("OffsetX_90");
	m_InsertOffset4532.column_OffsetY_90 = _T("OffsetY_90");
	m_InsertOffset4532.column_OffsetX_180 = _T("OffsetX_180");
	m_InsertOffset4532.column_OffsetY_180 = _T("OffsetY_180");
	m_InsertOffset4532.column_OffsetX_270 = _T("OffsetX_270");
	m_InsertOffset4532.column_OffsetY_270 = _T("OffsetY_270");

	//LED Cal Offset
	m_LEDOffset.table = _T("LEDOffset");
	m_LEDOffset.column_CamChSection = _T("CamChannelSection");
	m_LEDOffset.column_LEDOffset = _T("Offset");

	//LED Cal Camera Exposure Time
	m_LEDCal_CamExpTime.table = _T("LEDCalExpTime");
	m_LEDCal_CamExpTime.column_CamTypeChannel = _T("CamChannel");
	m_LEDCal_CamExpTime.column_ExposureTime = _T("ExposureTime");

	m_ClinchingRotateOffset.table = _T("ClinchingRotateOffset");
	m_ClinchingRotateOffset.column_Degree = _T("Degree");
	m_ClinchingRotateOffset.column_OffsetX = _T("OffsetX");
	m_ClinchingRotateOffset.column_OffsetY = _T("OffsetY");
}

CMachineFileDB::~CMachineFileDB() {
}

bool CMachineFileDB::CheckDBOpen() {
	bool result;
	sqlite3* db = OpenDB(m_FileName, &result);
	sqlite3_close(db);

	return result;
}

long CMachineFileDB::InitialAndCopyFromOld() {
	InitialAxisParameter();
	SaveAxisParameter();

	Initial1dConfig();
	Initial1dTable(m_1dTableFront);
	Initial1dTable(m_1dTableRear);
	Save1d(FRONT_GANTRY);
	Save1d(REAR_GANTRY);

	Initial2dConfig();
	Initial2dTable(FRONT_GANTRY);
	Initial2dTable(REAR_GANTRY);
	Save2d(FRONT_GANTRY);
	Save2d(REAR_GANTRY);

	InitialAlign();
	SaveAlign();
	InitialRecognitionModule();
	SaveRecogPosition();
	SaveRecogOffset();

	InitialHeadOffset();
	SaveHeadOffset();

	InitialHeightMeasurement();
	SaveHeightMeasurement();

	InitialAncConfig();
	SaveAncConfig();

	InitialAnc(FRONT_STAGE);
	InitialAnc(REAR_STAGE);
	SaveAncHolePosition(FRONT_STAGE);
	SaveAncHolePosition(REAR_STAGE);

	InitialPcbFix();
	SavePcbFix();

	InitialFeederReference();
	SaveFeederReference();

	return 0;
}

long CMachineFileDB::AllLoadFromDB() {

	LoadAxisParameterFromDB();
	Load1dFromDB(FRONT_GANTRY);
	//Load1dFromDB(REAR_GANTRY);

	Load2dFromDB(FRONT_GANTRY);
	//Load2dFromDB(REAR_GANTRY);

	LoadAlignFromDB();
	LoadRecogPositionFromDB();

	LoadHeadOffsetFromDB();
	LoadHeightMeasurementFromDB();

	LoadAncCofigFromDB();
	LoadAncFromDB(FRONT_STAGE);
	LoadAncFromDB(REAR_STAGE);
	LoadPcbFixFromDB();
	LoadFeederReferenceFromDB();

	InitialInsertOffset4532FromDB();
	LoadInsertOffset4532FromDB();

	InitLEDOffset_DB();
	LoadLEDOffsetFromDB();

	InitLEDCalCamExpTimeDB();
	LoadLEDCalCamExpTimeFromDB();

	if (GetClinchingUse() == true) {
		Initial1dTable(m_1dTableClinchingC);
		Load1dClinchingCFromDB();

		InitialClinchingXY2dTable();
		InitialClinchingXY2d();
		LoadClinchingXY2dFromDB();

		InitClinchingRotateOffset();
		LoadClinchingRotateOffset();
	}

	if (GetTTFUse() == true) {
		CTTF_DB = new TwinTrayFeederDB();
		if (CTTF_DB->checkDBOpen() == true) {
			CTTF_DB->loadTwinTrayFeederDB();
		}
		else {
			CTTF_DB->initTwinTrayFeederDB();
			CTTF_DB->saveTwinTrayFeederDB();
			CTTF_DB->loadTwinTrayFeederDB();
		}
	}

	if (GetUseSingleTrayFeeder() == true) {
		SingleTrayFeederDB::GetInstance().InitialTable();
		SingleTrayFeederDB::GetInstance().LoadFromTable();
	}

	SetLoadComplete(true);
	return 0;
}

bool CMachineFileDB::InitialAxisParameter() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	CString strTable = m_AxisParameter.table;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' INT PRIMARY KEY NOT NULL,'%s' TEXT, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)strTable,
		(LPCTSTR)m_AxisParameter.column_AxisNumber,
		(LPCTSTR)m_AxisParameter.column_AxisName,
		(LPCTSTR)m_AxisParameter.column_HomePosition,
		(LPCTSTR)m_AxisParameter.column_MinusLimit,
		(LPCTSTR)m_AxisParameter.column_PlusLimit,
		(LPCTSTR)m_AxisParameter.column_HomeShiftDistance);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		rc = sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}
	//SqlAddColumn(db, strTable, m_AxisParameter.column_AxisName);
	//SqlAddColumn(db, strTable, m_AxisParameter.column_HomePosition);
	//SqlAddColumn(db, strTable, m_AxisParameter.column_MinusLimit);
	//SqlAddColumn(db, strTable, m_AxisParameter.column_PlusLimit);
	//SqlAddColumn(db, strTable, m_AxisParameter.column_HomeShiftDistance);

	BeginTransaction(db);
	for (long axisNo = 0; axisNo < MAXAXISNO; axisNo++) {
		SqlInsertValue(db, strTable, m_AxisParameter.column_AxisNumber, ToStringInt(axisNo));
	}
	EndTransaction(db);

	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::Initial1dConfig() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	CONFIG_1D dataConfig = m_1dConfig;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' DOUBLE);"),
		(LPCTSTR)dataConfig.table, (LPCTSTR)dataConfig.column_Gantry, (LPCTSTR)dataConfig.column_StartY);
	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	SqlInsertValue(db, dataConfig.table, dataConfig.column_Gantry, ToStringGantry(FRONT_GANTRY));
	SqlInsertValue(db, dataConfig.table, dataConfig.column_Gantry, ToStringGantry(REAR_GANTRY));

	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}


bool CMachineFileDB::Initial1dTable(TABLE_1D data) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	CArray<CString> strIndex;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	if (CheckColumnExist(db, data.table, data.column_Index) == true) {
		TRACE(_T("[PWR] %s skip.)\n"), strFunc);
		rc = sqlite3_close(db);
		return true;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' INT PRIMARY KEY NOT NULL, '%s' DOUBLE);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_Index, (LPCTSTR)data.column_CompenY);
	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long i = 0; i < BUFSIZE; i++) {
		SqlInsertValue(db, data.table, data.column_Index, ToStringInt(i));
	}

	EndTransaction(db);

	BeginTransaction(db);

	for (long i = 0; i < BUFSIZE; i++) {
		SqlupdateValue(db, data.table, data.column_CompenY, ToStringDouble(0.000), data.column_Index, ToStringInt(i));
	}

	EndTransaction(db);


	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}


bool CMachineFileDB::Initial2dConfig() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	CONFIG_2D dataConfig = m_2dConfig;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)dataConfig.table, (LPCTSTR)dataConfig.column_Gantry, (LPCTSTR)dataConfig.column_StartX, (LPCTSTR)dataConfig.column_StartY);
	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	SqlInsertValue(db, dataConfig.table, dataConfig.column_Gantry, ToStringGantry(FRONT_GANTRY));
	SqlInsertValue(db, dataConfig.table, dataConfig.column_Gantry, ToStringGantry(REAR_GANTRY));

	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::Initial2dTable(long Gantry) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	CArray<CString> strIndex;
	TABLE_2D data;

	if (Gantry == FRONT_GANTRY) {
		data = m_2dTableFront;
	}
	else {
		data = m_2dTableRear;
	}

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}


	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' INT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_Index, (LPCTSTR)data.column_CompenX, (LPCTSTR)data.column_CompenY);
	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long i = 0; i < CAL_2D_MAXDISKCOUNT; i++) {
		SqlInsertValue(db, data.table, data.column_Index, ToStringInt(i));
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::InitialAlign() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	ALIGN dataConfig = m_Align;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' INT, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)dataConfig.table,
		(LPCTSTR)dataConfig.column_Base, (LPCTSTR)dataConfig.column_AlignCamera,
		(LPCTSTR)dataConfig.column_PosiionX, (LPCTSTR)dataConfig.column_PosiionY);
	strSql = CT2CA(strTemp);
	CString column_CameraBase;
	CString column_AlignCamera;
	CString column_PosiionX;
	CString column_PosiionY;
	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	SqlInsertValue(db, dataConfig.table, dataConfig.column_Base, ToStringGantry(FRONT_GANTRY));
	SqlInsertValue(db, dataConfig.table, dataConfig.column_Base, ToStringGantry(REAR_GANTRY));

	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::InitialRecognitionModule() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	RECOGNITION data = RecognitionModule;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)data.table,
		(LPCTSTR)data.column_Head,
		(LPCTSTR)data.column_PositionX, (LPCTSTR)data.column_PositionY,
		(LPCTSTR)data.column_VisionOffsetX, (LPCTSTR)data.column_VisionOffsetY);
	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long head = 1; head <= MAXUSEDHEADNO; head++) {
		SqlInsertValue(db, data.table, data.column_Head, ToStringHead(FRONT_GANTRY, head));
	}

	for (long head = 1; head <= MAXUSEDHEADNO; head++) {
		SqlInsertValue(db, data.table, data.column_Head, ToStringHead(REAR_GANTRY, head));
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}



bool CMachineFileDB::InitialHeadOffset() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	HEAD_OFFSET data = m_HeadOffset;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_Head, (LPCTSTR)data.column_OffsetX, (LPCTSTR)data.column_OffsetY);
	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		for (long head = TBL_HEAD1; head <= MAXUSEDHEADNO; head++) {
			SqlInsertValue(db, data.table, data.column_Head, ToStringHead(Gantry, head));
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::InitialHeightMeasurement() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	HEIGHT_MEASUREMENT data = m_HeightMeasure;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE, '%s' INT);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_Gantry, (LPCTSTR)data.column_OffsetX, (LPCTSTR)data.column_OffsetY, (LPCTSTR)data.column_OffsetZero);
	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		SqlInsertValue(db, data.table, data.column_Gantry, ToStringGantry(Gantry));
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::InitialAncConfig() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	ANC_CONFIG data = m_AncConfig;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_Base,
		(LPCTSTR)data.column_Mark1PositionX, (LPCTSTR)data.column_Mark1PositionY,
		(LPCTSTR)data.column_Mark2PositionX, (LPCTSTR)data.column_Mark2PositionY);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		SqlInsertValue(db, data.table, data.column_Base, ToStringGantry(Gantry));
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::InitialAnc(long Base) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	ANC_HOLE data;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	if (Base == FRONT_STAGE) {
		data = m_AncFront;
	}
	else {
		data = m_AncRear;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' INT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_HoleNumber,
		(LPCTSTR)data.column_HolePositionX, (LPCTSTR)data.column_HolePositionY,
		(LPCTSTR)data.column_HolePositionR, (LPCTSTR)data.column_HolePositionZ);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	if (Base == FRONT_STAGE) {
		for (long holeNo = 1; holeNo <= MAX_ANC_HOLE; holeNo++) {
			SqlInsertValue(db, data.table, data.column_HoleNumber, ToStringInt(holeNo));
		}
	}
	else {
		for (long holeNo = REAR_ANC_1ST; holeNo < REAR_ANC_1ST + MAX_ANC_HOLE; holeNo++) {
			SqlInsertValue(db, data.table, data.column_HoleNumber, ToStringInt(holeNo));
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::InitialPcbFix() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	PCB_FIX data = m_PcbFix;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_Base,
		(LPCTSTR)data.column_PositionX, (LPCTSTR)data.column_PositionY);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		SqlInsertValue(db, data.table, data.column_Base, ToStringGantry(Gantry));
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::InitialFeederReference() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	FEEDER_REFRENCE data = m_FeederReference;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' INT, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_Base,
		(LPCTSTR)data.column_FeederNumber, (LPCTSTR)data.column_PositionX, (LPCTSTR)data.column_PositionY);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		SqlInsertValue(db, data.table, data.column_Base, ToStringGantry(Gantry));
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}


bool CMachineFileDB::InitialInsertOffset4532FromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	INSERT_OFFSET data = m_InsertOffset4532;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_Head,
		(LPCTSTR)data.column_OffsetX_0, (LPCTSTR)data.column_OffsetY_0,
		(LPCTSTR)data.column_OffsetX_90, (LPCTSTR)data.column_OffsetY_90,
		(LPCTSTR)data.column_OffsetX_180, (LPCTSTR)data.column_OffsetY_180,
		(LPCTSTR)data.column_OffsetX_270, (LPCTSTR)data.column_OffsetY_270);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		for (long HeadNo = 1; HeadNo <= MAXUSEDHEADNO; HeadNo++) {
			SqlInsertValue(db, data.table, data.column_Head, ToStringHead(Gantry, HeadNo));
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::InitialClinchingXY2d() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;

	bool result = false;
	sqlite3* db;

	CONFIG_2D dataConfig = m_2dConfig;
	TABLE_2D dataTable = m_2dTableClinchingXY;

	std::deque<Point_XYRE> compendata;
	long cntX, cntY;

	cntX = cntY = 0;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	Point_XY cliXY2DStart;
	cliXY2DStart.x = cliXY2DStart.y = 0.000;
	long cliXY2DCntX = 0;
	long cliXY2DCntY = 0;

	if (SqlInsertValue(db, dataConfig.table, dataConfig.column_Gantry, ToStringClinchingXY()) == true) {
		TRACE(_T("[PWR] %s Update\n"), strFunc);

		SqlupdateValue(db, dataConfig.table, dataConfig.column_StartX, ToStringDouble(0.000), dataConfig.column_Gantry, ToStringClinchingXY());
		SqlupdateValue(db, dataConfig.table, dataConfig.column_StartY, ToStringDouble(0.000), dataConfig.column_Gantry, ToStringClinchingXY());
		SqlupdateValue(db, dataConfig.table, dataConfig.column_CountX, ToStringInt(0), dataConfig.column_Gantry, ToStringClinchingXY());
		SqlupdateValue(db, dataConfig.table, dataConfig.column_CountY, ToStringInt(0), dataConfig.column_Gantry, ToStringClinchingXY());
	}

	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::InitLEDOffset_DB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	LED_OFFSET data = m_LEDOffset;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' INT);"),
		(LPCTSTR)data.table,
		(LPCTSTR)data.column_CamChSection,
		(LPCTSTR)data.column_LEDOffset);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long CamNo = 0; CamNo < MAXCAMNO; CamNo++) {
		for (long Channel = 0; Channel < LED_CHANNEL_CNT; Channel++) {
			for (long Section = 0; Section < LED_CAL_SECTION_COUNT; Section++) {
				SqlInsertValue(db, data.table, data.column_CamChSection, ToStringLED(CamNo, Channel, Section));
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}


bool CMachineFileDB::InitLEDCalCamExpTimeDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);


	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	LED_CAL_EXPOSURETIME data = m_LEDCal_CamExpTime;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s Create DB File error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' INT);"),
		(LPCTSTR)data.table,
		(LPCTSTR)data.column_CamTypeChannel,
		(LPCTSTR)data.column_ExposureTime);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long CamType = 0; CamType < CAM_TYPE_NUM; CamType++) {
		for (long Channel = 0; Channel < LED_CHANNEL_CNT; Channel++) {
			SqlInsertValue(db, data.table, data.column_CamTypeChannel, ToStringLEDCalExpTime(CamType, Channel));
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::InitClinchingRotateOffset() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);


	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	CLINCHING_ROTATEOFFSET data = m_ClinchingRotateOffset;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s Create DB File error.)\n"), strFunc);
		return false;
	}

	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' INT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)data.table,
		(LPCTSTR)data.column_Degree, (LPCTSTR)data.column_OffsetX, (LPCTSTR)data.column_OffsetY);

	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long i = 0; i < 36; i++) {
		if (SqlInsertValue(db, data.table, data.column_Degree, ToStringInt(10 * i)) == true) {
			SqlupdateValue(db, data.table, data.column_OffsetX, ToStringDouble(0.000), data.column_Degree, ToStringInt(10 * i));
			SqlupdateValue(db, data.table, data.column_OffsetY, ToStringDouble(0.000), data.column_Degree, ToStringInt(10 * i));
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

//bool CMachineFileDB::InitialRuntimeConveyor()
//{
//	CString strFunc(__func__);
//
//	TRACE(_T("[PWR] %s start\n"), strFunc);
//
//	char* zErrMsg = 0;
//	int rc;
//	bool result = false;
//	sqlite3* db;
//	CString strTemp;
//	std::string strSql;
//	CString strErr;
//	RUNTIME_CONVEYOR data = m_RunTimeFrontConveyor;
//
//	db = OpenCreateDB(m_FileNameRuntimeFrontConveyor, &result);
//	if (result == false)
//	{
//		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
//		return false;
//	}
//
//	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' TEXT PRIMARY KEY NOT NULL, '%s' INT, '%s' DOUBLE, '%s' DOUBLE);"),
//		(LPCTSTR)data.table, (LPCTSTR)data.column_Base,
//		(LPCTSTR)data.column_OptionWidth,(LPCTSTR)data.column_LastWidth, (LPCTSTR)data.column_LastPusherZ);
//
//	strSql = CT2CA(strTemp);
//
//	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
//	if (rc != SQLITE_OK)
//	{
//		sqlite3_close(db);
//		strErr = (LPCSTR)(LPSTR)zErrMsg;
//		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
//		return false;
//	}
//
//	BeginTransaction(db);
//
//	SqlInsertValue(db, data.table, data.column_Base, ToStringGantry(FRONT_STAGE));	
//
//	EndTransaction(db);
//	rc = sqlite3_close(db);
//
//	TRACE(_T("[PWR] %s end\n"), strFunc);
//	return true;
//}


bool CMachineFileDB::SaveAxisParameter() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName = m_AxisParameter.table;
	CString strColNameNameAxisNumber = m_AxisParameter.column_AxisNumber;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	CArray<CString> colUpdate;
	CArray<CString> valUpdate;

	for (long axisNo = 0; axisNo < MAXAXISNO; axisNo++) {
		strAxisNo = ToStringInt(axisNo);
		strAxisName = GetAxisNameByAxisIndex(axisNo);

		colUpdate.RemoveAll();
		valUpdate.RemoveAll();

		colUpdate.Add(m_AxisParameter.column_AxisName);
		valUpdate.Add(strAxisName);

		strUpdateVal.Format(_T("%.3f"), gGetHomePosition(axisNo));
		colUpdate.Add(m_AxisParameter.column_HomePosition);
		valUpdate.Add(strUpdateVal);

		strUpdateVal.Format(_T("%.3f"), GetLimit(axisNo).minus);
		colUpdate.Add(m_AxisParameter.column_MinusLimit);
		valUpdate.Add(strUpdateVal);

		strUpdateVal.Format(_T("%.3f"), GetLimit(axisNo).plus);
		colUpdate.Add(m_AxisParameter.column_PlusLimit);
		valUpdate.Add(strUpdateVal);


		if (GetAxisY2(FRONT_GANTRY).CompareNoCase(strAxisName) == 0) {
			strUpdateVal.Format(_T("%.3f"), gcPowerCalibrationData->GetHomeShiftDistance(FRONT_GANTRY));
			colUpdate.Add(m_AxisParameter.column_HomeShiftDistance);
			valUpdate.Add(strUpdateVal);

		}
		else if (GetAxisY2(REAR_GANTRY).CompareNoCase(strAxisName) == 0) {
			strUpdateVal.Format(_T("%.3f"), gcPowerCalibrationData->GetHomeShiftDistance(REAR_GANTRY));
			colUpdate.Add(m_AxisParameter.column_HomeShiftDistance);
			valUpdate.Add(strUpdateVal);
		}
		else {
			colUpdate.Add(m_AxisParameter.column_HomeShiftDistance);
			valUpdate.Add(_T("0.000"));
		}
		SqlupdateValueMulti(db, strTableName, &colUpdate, &valUpdate, strColNameNameAxisNumber, strAxisNo);
	}

	EndTransaction(db);

	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::Save1d(long Gantry) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;

	CONFIG_1D dataConfig;
	TABLE_1D dataTable;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	if (Gantry == FRONT_GANTRY) {
		dataConfig = m_1dConfig;
		dataTable = m_1dTableFront;
	}
	else {
		dataConfig = m_1dConfig;
		dataTable = m_1dTableRear;
	}

	BeginTransaction(db);

	strUpdateVal = ToStringDouble(gcPowerCalibrationData->Get1DStartCompensationData(Gantry));
	SqlupdateValue(db, dataConfig.table, dataConfig.column_StartY, strUpdateVal, dataConfig.column_Gantry, ToStringGantry(Gantry));

	for (long index = 0; index < BUFSIZE; index++) {
		strUpdateVal.Format(_T("%.3f"), gcPowerCalibrationData->Get1DCompensationData(Gantry, index));
		SqlupdateValue(db, dataTable.table, dataTable.column_CompenY, strUpdateVal, dataTable.column_Index, ToStringInt(index));
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::Save2d(long Gantry) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	CONFIG_2D dataConfig;
	TABLE_2D dataTable;
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	dataConfig = m_2dConfig;

	if (Gantry == FRONT_GANTRY) {
		dataTable = m_2dTableFront;
	}
	else {
		dataTable = m_2dTableRear;
	}

	BeginTransaction(db);

	strUpdateVal.Format(_T("%.3f"), gcPowerCalibrationData->Get2DStartPosition(Gantry).x);
	SqlupdateValue(db, dataConfig.table, dataConfig.column_StartX, strUpdateVal, dataConfig.column_Gantry, ToStringGantry(Gantry));

	strUpdateVal.Format(_T("%.3f"), gcPowerCalibrationData->Get2DStartPosition(Gantry).y);
	SqlupdateValue(db, dataConfig.table, dataConfig.column_StartY, strUpdateVal, dataConfig.column_Gantry, ToStringGantry(Gantry));


	for (long index = 0; index < CAL_2D_MAXDISKCOUNT; index++) {
		strUpdateVal.Format(_T("%.3f"), gcPowerCalibrationData->Get2DCompensationData(Gantry, index).x);
		SqlupdateValue(db, dataTable.table, dataTable.column_CompenX, strUpdateVal, dataTable.column_Index, ToStringInt(index));

		strUpdateVal.Format(_T("%.3f"), gcPowerCalibrationData->Get2DCompensationData(Gantry, index).y);
		SqlupdateValue(db, dataTable.table, dataTable.column_CompenY, strUpdateVal, dataTable.column_Index, ToStringInt(index));
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveClinchingXY2d() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	CONFIG_2D dataConfig;
	TABLE_2D dataTable;
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	dataConfig = m_2dConfig;
	dataTable = m_2dTableClinchingXY;

	double readValueF;

	readValueF = gcPowerCalibrationData->GetClinchingXY2DStart().x;
	SqlupdateValue(db, dataConfig.table, dataConfig.column_StartX, ToStringDouble(readValueF), dataConfig.column_Gantry, ToStringClinchingXY());

	readValueF = gcPowerCalibrationData->GetClinchingXY2DStart().y;
	SqlupdateValue(db, dataConfig.table, dataConfig.column_StartY, ToStringDouble(readValueF), dataConfig.column_Gantry, ToStringClinchingXY());

	long cntX = 0, cntY = 0;
	gcPowerCalibrationData->GetClinchingXY2DCount(&cntX, &cntY);
	SqlupdateValue(db, dataConfig.table, dataConfig.column_CountX, ToStringInt(cntX), dataConfig.column_Gantry, ToStringClinchingXY());
	SqlupdateValue(db, dataConfig.table, dataConfig.column_CountY, ToStringInt(cntY), dataConfig.column_Gantry, ToStringClinchingXY());


	BeginTransaction(db);
	for (long index = 0; index < CAL_2D_MAXDISKCOUNT; index++) {
		readValueF = gcPowerCalibrationData->GetClinchingXY2DCompen(index).x;
		SqlupdateValue(db, dataTable.table, dataTable.column_CompenX, ToStringDouble(readValueF), dataTable.column_Index, ToStringInt(index));

		readValueF = gcPowerCalibrationData->GetClinchingXY2DCompen(index).y;
		SqlupdateValue(db, dataTable.table, dataTable.column_CompenY, ToStringDouble(readValueF), dataTable.column_Index, ToStringInt(index));
	}
	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveAlign() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	ALIGN dataConfig = m_Align;
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		strUpdateVal = ToStringInt(gcPowerCalibrationData->GetAlignCamera(Gantry));
		SqlupdateValue(db, dataConfig.table, dataConfig.column_AlignCamera, strUpdateVal, dataConfig.column_Base, ToStringGantry(Gantry));

		strUpdateVal = ToStringDouble(gcPowerCalibrationData->GetCameraAlignPosition(Gantry).x);
		SqlupdateValue(db, dataConfig.table, dataConfig.column_PosiionX, strUpdateVal, dataConfig.column_Base, ToStringGantry(Gantry));

		strUpdateVal = ToStringDouble(gcPowerCalibrationData->GetCameraAlignPosition(Gantry).y);
		SqlupdateValue(db, dataConfig.table, dataConfig.column_PosiionY, strUpdateVal, dataConfig.column_Base, ToStringGantry(Gantry));
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveRecogPosition() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	//RECOGNITION data;
	Point_XY posXY;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		for (long head = TBL_HEAD1; head <= MAXUSEDHEADNO; head++) {
			posXY = gcPowerCalibrationData->GetCameraRecognitionPosition(Gantry, head);
			UpdateRecognitionPosition(db, Gantry, head, posXY);
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveRecogOffset() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	//RECOGNITION data;
	Point_XY posXY;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		for (long head = TBL_HEAD1; head <= MAXUSEDHEADNO; head++) {
			posXY = gcPowerCalibrationData->GetCameraRecognitionOffset(Gantry, head);
			UpdateRecognitionOffset(db, Gantry, head, posXY);
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveHeadOffset() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	HEAD_OFFSET data;
	Point_XY posXY;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long head = TBL_HEAD1; head <= MAXUSEDHEADNO; head++) {
		posXY = gcPowerCalibrationData->GetHeadOffset(FRONT_GANTRY, head);
		UpdateHeadOffset(db, FRONT_GANTRY, head, posXY);

		posXY = gcPowerCalibrationData->GetHeadOffset(REAR_GANTRY, head);
		UpdateHeadOffset(db, REAR_GANTRY, head, posXY);
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveHeightMeasurement() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	HEAD_OFFSET data;
	Point_XY posXY;
	long zero;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	posXY = gcPowerCalibrationData->GetHMOffset(FRONT_GANTRY);
	zero = gcPowerCalibrationData->GetHMZero(FRONT_GANTRY);
	UpdateHeightMeasurement(db, FRONT_GANTRY, posXY, zero);

	posXY = gcPowerCalibrationData->GetHMOffset(REAR_GANTRY);
	zero = gcPowerCalibrationData->GetHMZero(REAR_GANTRY);
	UpdateHeightMeasurement(db, REAR_GANTRY, posXY, zero);

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveAncConfig() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	ANC_MARK_STRUCT MarkData;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long base = 0; base <= REAR_STAGE; base++) {
		MarkData.pt = gcPowerCalibrationData->GetANCMarkPosition(base, 0);
		UpdateAncMark(db, base, 1, MarkData.pt);

		MarkData.pt = gcPowerCalibrationData->GetANCMarkPosition(base, 1);
		UpdateAncMark(db, base, 2, MarkData.pt);
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveAncHolePosition(long Base) {
	// ANC는 XML 한번 거치는걸로.
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	Point_XYRZ holeData;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	if (Base == FRONT_STAGE) {
		for (long holeNo = 1; holeNo <= MAX_ANC_HOLE; holeNo++) {
			if (gcPowerCalibrationData->GetANCHoleRealPosition(holeNo, &holeData) == true) {
				UpdateAncHole(db, Base, holeNo, holeData);
			}
		}
	}
	else {
		for (long holeNo = REAR_ANC_1ST; holeNo < REAR_ANC_1ST + MAX_ANC_HOLE; holeNo++) {
			if (gcPowerCalibrationData->GetANCHoleRealPosition(holeNo, &holeData) == true) {
				UpdateAncHole(db, Base, holeNo, holeData);
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SavePcbFix() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	Point_XY posXY;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	posXY = gcPowerCalibrationData->GetPcbFixPosition(FRONT_STAGE);
	UpdatePcbFix(db, FRONT_STAGE, posXY);

	posXY = gcPowerCalibrationData->GetPcbFixPosition(FRONT_STAGE);
	UpdatePcbFix(db, REAR_STAGE, posXY);

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveFeederReference() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	Point_XY posXY;
	long feederRef;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);


	for (long base = 0; base <= REAR_STAGE; base++) {
		feederRef = gcPowerCalibrationData->GetReferenceFeederNo(base);
		posXY = gcPowerCalibrationData->GetReferenceFeederPosition(base);
		UpdateFeederReference(db, base, feederRef, posXY);
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}


bool CMachineFileDB::SaveInsertOffset4532FromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	INSERT_OFFSET dataConfig = m_InsertOffset4532;
	Point_XY offsetXY;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		for (long head = TBL_HEAD1; head <= MAXUSEDHEADNO; head++) {
			offsetXY = gcPowerCalibrationData->GetInsertOffset4532(Gantry, head, 0);
			SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetX_0, ToStringDouble(offsetXY.x), dataConfig.column_Head, ToStringHead(Gantry, head));
			SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetY_0, ToStringDouble(offsetXY.y), dataConfig.column_Head, ToStringHead(Gantry, head));

			offsetXY = gcPowerCalibrationData->GetInsertOffset4532(Gantry, head, 1);
			SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetX_90, ToStringDouble(offsetXY.x), dataConfig.column_Head, ToStringHead(Gantry, head));
			SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetY_90, ToStringDouble(offsetXY.y), dataConfig.column_Head, ToStringHead(Gantry, head));

			offsetXY = gcPowerCalibrationData->GetInsertOffset4532(Gantry, head, 2);
			SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetX_180, ToStringDouble(offsetXY.x), dataConfig.column_Head, ToStringHead(Gantry, head));
			SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetY_180, ToStringDouble(offsetXY.y), dataConfig.column_Head, ToStringHead(Gantry, head));

			offsetXY = gcPowerCalibrationData->GetInsertOffset4532(Gantry, head, 3);
			SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetX_270, ToStringDouble(offsetXY.x), dataConfig.column_Head, ToStringHead(Gantry, head));
			SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetY_270, ToStringDouble(offsetXY.y), dataConfig.column_Head, ToStringHead(Gantry, head));
		}
	}


	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveLEDOffsetToDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	LED_OFFSET data = m_LEDOffset;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long CamNo = 0; CamNo < MAXCAMNO; CamNo++) {
		for (long Channel = 0; Channel < LED_CHANNEL_CNT; Channel++) {
			for (long Section = 0; Section < LED_CAL_SECTION_COUNT; Section++) {
				int offset = gcPowerCalibrationData->GetLEDValueOffset(CamNo, Channel, Section);
				SqlupdateValue(db, data.table, data.column_LEDOffset, ToStringInt(offset), data.column_CamChSection, ToStringLED(CamNo, Channel, Section));
			}
		}
	}



	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::SaveClinchingRotateOffset() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	CLINCHING_ROTATEOFFSET data = m_ClinchingRotateOffset;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	std::deque<Point_XYR> calData = gcPowerCalibrationData->GetClinchingRotateOffset();

	for (long cnt = 0; cnt < calData.size(); cnt++) {
		SqlupdateValue(db, data.table, data.column_OffsetX, ToStringDouble(calData.at(cnt).x), data.column_Degree, ToStringInt((long)calData.at(cnt).r));
		SqlupdateValue(db, data.table, data.column_OffsetY, ToStringDouble(calData.at(cnt).y), data.column_Degree, ToStringInt((long)calData.at(cnt).r));
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

//bool CMachineFileDB::SaveRuntimeConveyor()
//{
//	CString strFunc(__func__);
//
//	TRACE(_T("[PWR] %s start\n"), strFunc);
//
//	char* zErrMsg = 0;
//	int rc;
//	bool result = false;
//	sqlite3* db;
//	CString strUpdateVal;
//	std::string strSql;
//	CString strErr;
//	CString strAxisName;
//	CString strAxisNo;
//	Point_XY posXY;
//	long feederRef;
//
//	db = OpenCreateDB(m_FileNameRuntimeFrontConveyor , &result);
//	if (result == false)
//	{
//		return false;
//	}
//
//	BeginTransaction(db);
//
//	feederRef = gcPowerConveyorData->GetWidth(base);
//	posXY = gcPowerCalibrationData->GetReferenceFeederPosition(base);
//	UpdateFeederReference(db, base, feederRef, posXY);	
//
//	EndTransaction(db);
//	rc = sqlite3_close(db);
//
//	TRACE(_T("[PWR] %s end\n"), strFunc);
//
//	return true;
//}

bool CMachineFileDB::LoadAxisParameterFromDB() {
	// 수정 필요
	/*if (fillAxisParameterRows() == false) {
		(void)SendAlarm(READ_FAIL_MACHINE_CONFIG, L"fillAxisParameterRows failed.");
		return false;
	}*/

	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strReadTable = m_AxisParameter.table;
	CString strReadColumn;
	CString strColumnAxisNumber = m_AxisParameter.column_AxisNumber;
	CString strTemp;

	size_t convertSize = 0;
	std::deque<double> homepos;
	std::deque<double> minuslimit;
	std::deque<double> pluslimit;
	std::deque<double> homeshift;
	double readResult;
	bool searchSuccess = false;
	CString strSearchValue;

	Limit swlimit;
	long count;
	double defaultValue = 0.0;

	count = GetDBRowCount();

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long axisNo = count; axisNo < MAXAXISNO; axisNo++) {
		SqlInsertValue(db, strReadTable, m_AxisParameter.column_AxisNumber, ToStringInt(axisNo));
	}

	for (long axisNo = 0; axisNo < MAXAXISNO; axisNo++) {
		SqlupdateValue(db, strReadTable, m_AxisParameter.column_AxisName, GetAxisNameByAxisIndex(axisNo), m_AxisParameter.column_AxisNumber, ToStringInt(axisNo));
	}

	for (long axisNo = 0; axisNo < MAXAXISNO; axisNo++) {
		if (SqlSearchValue(db, strReadTable, m_AxisParameter.column_HomePosition, m_AxisParameter.column_AxisNumber, ToStringInt(axisNo), &readResult) == true) {
			homepos.push_back(readResult);
		}
		else {
			homepos.push_back(defaultValue);
			SqlupdateValue(db, strReadTable, m_AxisParameter.column_HomePosition, ToStringDouble(defaultValue), m_AxisParameter.column_AxisNumber, ToStringInt(axisNo));
		}

		if (SqlSearchValue(db, strReadTable, m_AxisParameter.column_MinusLimit, m_AxisParameter.column_AxisNumber, ToStringInt(axisNo), &readResult) == true) {
			minuslimit.push_back(readResult);
		}
		else {
			minuslimit.push_back(defaultValue);
			SqlupdateValue(db, strReadTable, m_AxisParameter.column_MinusLimit, ToStringDouble(defaultValue), m_AxisParameter.column_AxisNumber, ToStringInt(axisNo));
		}

		if (SqlSearchValue(db, strReadTable, m_AxisParameter.column_PlusLimit, m_AxisParameter.column_AxisNumber, ToStringInt(axisNo), &readResult) == true) {
			pluslimit.push_back(readResult);
		}
		else {
			pluslimit.push_back(defaultValue);
			SqlupdateValue(db, strReadTable, m_AxisParameter.column_PlusLimit, ToStringDouble(defaultValue), m_AxisParameter.column_AxisNumber, ToStringInt(axisNo));
		}

		if (SqlSearchValue(db, strReadTable, m_AxisParameter.column_HomeShiftDistance, m_AxisParameter.column_AxisNumber, ToStringInt(axisNo), &readResult) == true) {
			homeshift.push_back(readResult);
		}
		else {
			homeshift.push_back(defaultValue);
			SqlupdateValue(db, strReadTable, m_AxisParameter.column_HomeShiftDistance, ToStringDouble(defaultValue), m_AxisParameter.column_AxisNumber, ToStringInt(axisNo));
		}
	}

	if (homepos.size() != MAXAXISNO || minuslimit.size() != MAXAXISNO || pluslimit.size() != MAXAXISNO || homeshift.size() != MAXAXISNO) {
		TRACE(_T("[PWR] %s fail. (%d,%d,%d,%d)\n"), strFunc, homepos.size(), minuslimit.size(), pluslimit.size(), homeshift.size());
		return false;
	}

	for (long axisNo = 0; axisNo < MAXAXISNO; axisNo++) {
		gcPowerCalibrationData->SetHomePosition(axisNo, homepos.at(axisNo));
	}

	for (long axisNo = 0; axisNo < MAXAXISNO; axisNo++) {
		swlimit.minus = minuslimit.at(axisNo);
		swlimit.plus = pluslimit.at(axisNo);
		gcPowerCalibrationData->SetLimit(axisNo, swlimit);
	}

	for (long axisNo = 0; axisNo < MAXAXISNO; axisNo++) {
		if (GetAxisY2(FRONT_GANTRY).CompareNoCase(GetAxisNameByAxisIndex(axisNo)) == 0) {
			gcPowerCalibrationData->SetHomeShiftDistance(FRONT_GANTRY, homeshift.at(axisNo));
		}
		else if (GetAxisY2(REAR_GANTRY).CompareNoCase(GetAxisNameByAxisIndex(axisNo)) == 0) {
			gcPowerCalibrationData->SetHomeShiftDistance(REAR_GANTRY, homeshift.at(axisNo));
		}
	}

	EndTransaction(db);
	CloseDB(db);

	return true;
}

bool CMachineFileDB::Load1dFromDB(long Gantry) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;

	CONFIG_1D dataConfig;
	TABLE_1D dataTable;

	double readResult;

	std::deque<double> compendata;


	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	if (Gantry == FRONT_GANTRY) {
		dataConfig = m_1dConfig;
		dataTable = m_1dTableFront;
	}
	else {
		dataConfig = m_1dConfig;
		dataTable = m_1dTableRear;
	}

	BeginTransaction(db);

	if (SqlSearchValue(db, dataConfig.table, dataConfig.column_StartY, dataConfig.column_Gantry, ToStringGantry(Gantry), &readResult) == true) {
		gcPowerCalibrationData->Set1DStartCompensationData(Gantry, readResult);
	}

	for (long index = 0; index < BUFSIZE; index++) {
		if (SqlSearchValue(db, dataTable.table, dataTable.column_CompenY, dataTable.column_Index, ToStringInt(index), &readResult) == true) {
			compendata.push_back(readResult);
		}
	}

	if (compendata.size() == BUFSIZE) {
		for (long index = 0; index < BUFSIZE; index++) {
			gcPowerCalibrationData->Set1DCompensationData(Gantry, index, compendata.at(index));
		}
	}
	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::Load1dClinchingCFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strUpdateVal;
	std::string strSql;
	CString strErr;
	CString strAxisName;
	CString strAxisNo;
	CString strTableName;
	CString strTemp;

	CONFIG_1D dataConfig;
	TABLE_1D dataTable;

	double readResult;

	std::deque<double> compendata;


	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	dataConfig = m_1dConfig;
	dataTable = m_1dTableClinchingC;

	if (CheckColumnExist(db, dataConfig.table, dataConfig.column_Pitch) == false) {
		SqlAddColumn(db, dataConfig.table, dataConfig.column_Pitch, _T("DOUBLE"));

		SqlInsertValue(db, dataConfig.table, dataConfig.column_Gantry, ToStringClinchingC());
		SqlupdateValue(db, dataConfig.table, dataConfig.column_StartY, ToStringDouble(0.000), dataConfig.column_Gantry, ToStringClinchingC());
		SqlupdateValue(db, dataConfig.table, dataConfig.column_Pitch, ToStringDouble(1.554), dataConfig.column_Gantry, ToStringClinchingC());
	}

	BeginTransaction(db);

	///////////////////////////////////////////////

	if (SqlSearchValue(db, dataConfig.table, dataConfig.column_StartY, dataConfig.column_Gantry, ToStringClinchingC(), &readResult) == false) {
		readResult = 0.000;
	}
	gcPowerCalibrationData->SetClinchingC1DStartCompensationData(readResult);

	///////////////////////////////////////////////

	if (SqlSearchValue(db, dataConfig.table, dataConfig.column_Pitch, dataConfig.column_Gantry, ToStringClinchingC(), &readResult) == false) {
		readResult = 0.000;
	}
	gcPowerCalibrationData->SetClinchingC1DPitch(readResult);

	///////////////////////////////////////////////
	EndTransaction(db);

	BeginTransaction(db);

	for (long index = 0; index < BUFSIZE; index++) {
		if (SqlSearchValue(db, dataTable.table, dataTable.column_CompenY, dataTable.column_Index, ToStringInt(index), &readResult) == true) {
			compendata.push_back(readResult);
		}
		else {
			break;
		}
	}

	EndTransaction(db);

	for (long index = 0; index < compendata.size(); index++) {
		gcPowerCalibrationData->SetClinchingC1DCompensationData(index, compendata.at(index));
	}

	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::Load2dFromDB(long Gantry) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;

	bool result = false;
	sqlite3* db;

	CONFIG_2D dataConfig;
	TABLE_2D dataTable;

	std::deque<Point_XYRE> compendata;
	Point_XY ptXY;
	Point_XYRE ptXYRE;
	long cntX, cntY;

	cntX = cntY = 0;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	if (Gantry == FRONT_GANTRY) {
		dataConfig = m_2dConfig;
		dataTable = m_2dTableFront;
	}
	else {
		dataConfig = m_2dConfig;
		dataTable = m_2dTableRear;
	}


	if (SqlSearchValue(db, dataConfig.table, dataConfig.column_StartX, dataConfig.column_Gantry, ToStringGantry(Gantry), &ptXY.x) == true) {
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_StartY, dataConfig.column_Gantry, ToStringGantry(Gantry), &ptXY.y) == true) {
			gcPowerCalibrationData->Set2DStartPosition(Gantry, ptXY);

			Point_XYRZE ptAging;
			ptAging.x = ptXY.x;
			ptAging.y = ptXY.y;
			ptAging.r = 0.000;
			ptAging.exe = 1;
			gcPowerCalibrationData->SetAgingPosition(Gantry, 0, ptAging);

		}
	}

	if (CheckColumnExist(db, dataConfig.table, dataConfig.column_CountX) == false) {
		if (gcPowerCalibrationData->Get2DCount(Gantry, &cntX, &cntY) == true) {
			SqlAddColumn(db, dataConfig.table, dataConfig.column_CountX, _T("INT"));
			SqlAddColumn(db, dataConfig.table, dataConfig.column_CountY, _T("INT"));
			SqlupdateValue(db, dataConfig.table, dataConfig.column_CountX, ToStringInt(cntX), dataConfig.column_Gantry, ToStringGantry(FRONT_GANTRY));
			SqlupdateValue(db, dataConfig.table, dataConfig.column_CountY, ToStringInt(cntY), dataConfig.column_Gantry, ToStringGantry(FRONT_GANTRY));
			SqlupdateValue(db, dataConfig.table, dataConfig.column_CountX, ToStringInt(cntX), dataConfig.column_Gantry, ToStringGantry(REAR_GANTRY));
			SqlupdateValue(db, dataConfig.table, dataConfig.column_CountY, ToStringInt(cntY), dataConfig.column_Gantry, ToStringGantry(REAR_GANTRY));
		}
	}
	else {
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_CountX, dataConfig.column_Gantry, ToStringGantry(Gantry), &cntX) == true) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_CountY, dataConfig.column_Gantry, ToStringGantry(Gantry), &cntY) == true) {
				gcPowerCalibrationData->Set2DCount(Gantry, cntX, cntY);
			}
		}
	}

	BeginTransaction(db);

	for (long index = 0; index < CAL_2D_MAXDISKCOUNT; index++) {
		if (SqlSearchValue(db, dataTable.table, dataTable.column_CompenX, dataTable.column_Index, ToStringInt(index), &ptXYRE.x) == true) {
			if (SqlSearchValue(db, dataTable.table, dataTable.column_CompenY, dataTable.column_Index, ToStringInt(index), &ptXYRE.y) == true) {
				gcPowerCalibrationData->Set2DCompensationData(Gantry, index, ptXYRE);
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadClinchingXY2dFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;

	bool result = false;
	sqlite3* db;

	CONFIG_2D dataConfig = m_2dConfig;
	TABLE_2D dataTable = m_2dTableClinchingXY;

	std::deque<Point_XYRE> compendata;
	Point_XYRE ptXYRE;
	long cntX, cntY;

	cntX = cntY = 0;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	Point_XY cliXY2DStart;
	cliXY2DStart.x = cliXY2DStart.y = 0.000;
	long cliXY2DCntX = 0;
	long cliXY2DCntY = 0;

	if (SqlSearchValue(db, dataConfig.table, dataConfig.column_StartX, dataConfig.column_Gantry, ToStringClinchingXY(), &cliXY2DStart.x) == false) {
		cliXY2DStart.x = 0.000;
	}
	if (SqlSearchValue(db, dataConfig.table, dataConfig.column_StartY, dataConfig.column_Gantry, ToStringClinchingXY(), &cliXY2DStart.y) == false) {
		cliXY2DStart.y = 0.000;
	}

	if (SqlSearchValue(db, dataConfig.table, dataConfig.column_CountX, dataConfig.column_Gantry, ToStringClinchingXY(), &cliXY2DCntX) == false) {
		cliXY2DCntX = 0;
	}

	if (SqlSearchValue(db, dataConfig.table, dataConfig.column_CountY, dataConfig.column_Gantry, ToStringClinchingXY(), &cliXY2DCntY) == false) {
		cliXY2DCntY = 0;
	}

	gcPowerCalibrationData->SetClinchingXY2DStart(cliXY2DStart);
	gcPowerCalibrationData->SetClinchingXY2DCount(cliXY2DCntX, cliXY2DCntY);

	BeginTransaction(db);

	dataTable = m_2dTableClinchingXY;

	for (long index = 0; index < CAL_2D_MAXDISKCOUNT; index++) {
		if (SqlSearchValue(db, dataTable.table, dataTable.column_CompenX, dataTable.column_Index, ToStringInt(index), &ptXYRE.x) == true) {
			if (SqlSearchValue(db, dataTable.table, dataTable.column_CompenY, dataTable.column_Index, ToStringInt(index), &ptXYRE.y) == true) {
				gcPowerCalibrationData->SetClinchingXY2DCompen(index, ptXYRE);
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::Load2dConfigFromDB(long Gantry) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;

	bool result = false;
	sqlite3* db;

	CONFIG_2D dataConfig;
	TABLE_2D dataTable;

	std::deque<Point_XYRE> compendata;
	Point_XY ptXY;
	//Point_XYRE ptXYRE;
	long cntX, cntY;

	cntX = cntY = 0;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	if (Gantry == FRONT_GANTRY) {
		dataConfig = m_2dConfig;
		dataTable = m_2dTableFront;
	}
	else {
		dataConfig = m_2dConfig;
		dataTable = m_2dTableRear;
	}

	BeginTransaction(db);

	if (SqlSearchValue(db, dataConfig.table, dataConfig.column_StartX, dataConfig.column_Gantry, ToStringGantry(Gantry), &ptXY.x) == true) {
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_StartY, dataConfig.column_Gantry, ToStringGantry(Gantry), &ptXY.y) == true) {
			gcPowerCalibrationData->Set2DStartPosition(Gantry, ptXY);
		}
	}

	if (CheckColumnExist(db, dataConfig.table, dataConfig.column_CountX) == false) {
		if (gcPowerCalibrationData->Get2DCount(Gantry, &cntX, &cntY) == true) {
			SqlAddColumn(db, dataConfig.table, dataConfig.column_CountX, _T("INT"));
			SqlAddColumn(db, dataConfig.table, dataConfig.column_CountY, _T("INT"));
			SqlupdateValue(db, dataConfig.table, dataConfig.column_CountX, ToStringInt(cntX), dataConfig.column_Gantry, ToStringGantry(Gantry));
			SqlupdateValue(db, dataConfig.table, dataConfig.column_CountY, ToStringInt(cntY), dataConfig.column_Gantry, ToStringGantry(Gantry));
		}
	}
	else {
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_CountX, dataConfig.column_Gantry, ToStringGantry(Gantry), &cntX) == true) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_CountY, dataConfig.column_Gantry, ToStringGantry(Gantry), &cntY) == true) {
				gcPowerCalibrationData->Set2DCount(Gantry, cntX, cntY);
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadAlignFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	ALIGN dataConfig = m_Align;
	Point_XY ptXY;
	long camera = 0;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long base = 0; base <= REAR_STAGE; base++) {
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_PosiionX, dataConfig.column_Base, ToStringGantry(base), &ptXY.x) == true) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_PosiionY, dataConfig.column_Base, ToStringGantry(base), &ptXY.y) == true) {
				gcPowerCalibrationData->SetCameraAlignPosition(base, ptXY);
			}
		}

		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_AlignCamera, dataConfig.column_Base, ToStringGantry(base), &camera) == true) {
			gcPowerCalibrationData->SetAlignCamera(base, camera);
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadRecogPositionFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	RECOGNITION dataConfig = RecognitionModule;
	Point_XY ptXY;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		for (long head = TBL_HEAD1; head <= MAXUSEDHEADNO; head++) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_PositionX, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.x) == true) {
				if (SqlSearchValue(db, dataConfig.table, dataConfig.column_PositionY, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.y) == true) {
					gcPowerCalibrationData->SetCameraRecognitionPosition(Gantry, head, ptXY);
				}
			}
		}
	}

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		for (long head = TBL_HEAD1; head <= MAXUSEDHEADNO; head++) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_VisionOffsetX, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.x) == true) {
				if (SqlSearchValue(db, dataConfig.table, dataConfig.column_VisionOffsetY, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.y) == true) {
					gcPowerCalibrationData->SetCameraRecognitionOffset(Gantry, head, ptXY);
				}
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadHeadOffsetFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	HEAD_OFFSET dataConfig = m_HeadOffset;
	Point_XY ptXY;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		for (long head = TBL_HEAD1; head <= MAXUSEDHEADNO; head++) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetX, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.x) == true) {
				if (SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetY, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.y) == true) {
					gcPowerCalibrationData->SetHeadOffset(Gantry, head, ptXY);
				}
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadHeightMeasurementFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	HEIGHT_MEASUREMENT dataConfig = m_HeightMeasure;
	Point_XY ptXY;
	long zeroset;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetX, dataConfig.column_Gantry, ToStringGantry(Gantry), &ptXY.x) == true) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetY, dataConfig.column_Gantry, ToStringGantry(Gantry), &ptXY.y) == true) {
				gcPowerCalibrationData->SetHMOffset(Gantry, ptXY);
			}
		}

		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetZero, dataConfig.column_Gantry, ToStringGantry(Gantry), &zeroset) == true) {
			gcPowerCalibrationData->SetHMZero(Gantry, zeroset);
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadAncCofigFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	ANC_CONFIG dataConfig = m_AncConfig;
	Point_XY ptXY;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_Mark1PositionX, dataConfig.column_Base, ToStringGantry(Gantry), &ptXY.x) == true) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_Mark1PositionY, dataConfig.column_Base, ToStringGantry(Gantry), &ptXY.y) == true) {
				gcPowerCalibrationData->SetANCMarkPosition(Gantry, 0, ptXY);
			}
		}

		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_Mark2PositionX, dataConfig.column_Base, ToStringGantry(Gantry), &ptXY.x) == true) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_Mark2PositionY, dataConfig.column_Base, ToStringGantry(Gantry), &ptXY.y) == true) {
				gcPowerCalibrationData->SetANCMarkPosition(Gantry, 1, ptXY);
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadAncFromDB(long Base) {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	ANC_HOLE dataConfig;
	Point_XYRZ ptXYRZ;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	if (Base == FRONT_STAGE) {
		dataConfig = m_AncFront;
		for (long holeNo = 1; holeNo <= MAX_ANC_HOLE; holeNo++) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HolePositionX, dataConfig.column_HoleNumber, ToStringInt(holeNo), &ptXYRZ.x) == true) {
				if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HolePositionY, dataConfig.column_HoleNumber, ToStringInt(holeNo), &ptXYRZ.y) == true) {
					if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HolePositionR, dataConfig.column_HoleNumber, ToStringInt(holeNo), &ptXYRZ.r) == true) {
						if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HolePositionZ, dataConfig.column_HoleNumber, ToStringInt(holeNo), &ptXYRZ.z) == true) {
							gcPowerCalibrationData->SetANCHoleRealPosition(holeNo, ptXYRZ);
						}
					}
				}
			}
		}
	}
	else {
		dataConfig = m_AncRear;

		for (long holeNo = REAR_ANC_1ST; holeNo < REAR_ANC_1ST + MAX_ANC_HOLE; holeNo++) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HolePositionX, dataConfig.column_HoleNumber, ToStringInt(holeNo), &ptXYRZ.x) == true) {
				if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HolePositionY, dataConfig.column_HoleNumber, ToStringInt(holeNo), &ptXYRZ.y) == true) {
					if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HolePositionR, dataConfig.column_HoleNumber, ToStringInt(holeNo), &ptXYRZ.r) == true) {
						if (SqlSearchValue(db, dataConfig.table, dataConfig.column_HolePositionZ, dataConfig.column_HoleNumber, ToStringInt(holeNo), &ptXYRZ.z) == true) {
							gcPowerCalibrationData->SetANCHoleRealPosition(holeNo, ptXYRZ);
						}
					}
				}
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadPcbFixFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	PCB_FIX dataConfig = m_PcbFix;
	Point_XY ptXY;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_PositionX, dataConfig.column_Base, ToStringGantry(Gantry), &ptXY.x) == true) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_PositionY, dataConfig.column_Base, ToStringGantry(Gantry), &ptXY.y) == true) {
				gcPowerCalibrationData->SetPcbFixPosition(Gantry, ptXY);
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadFeederReferenceFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	FEEDER_REFRENCE dataConfig = m_FeederReference;
	Point_XY ptXY;
	long feederNo;
	double pitch = 0.0;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	if (CheckColumnExist(db, dataConfig.table, dataConfig.column_Pitch) == false) {
		SqlAddColumn(db, dataConfig.table, dataConfig.column_Pitch, _T("DOUBLE"));

		SqlupdateValue(db, dataConfig.table, dataConfig.column_Pitch, ToStringDouble(13.000), dataConfig.column_Base, ToStringGantry(FRONT_GANTRY));
		SqlupdateValue(db, dataConfig.table, dataConfig.column_Pitch, ToStringDouble(13.000), dataConfig.column_Base, ToStringGantry(REAR_GANTRY));
	}

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_PositionX, dataConfig.column_Base, ToStringGantry(Gantry), &ptXY.x) == true) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_PositionY, dataConfig.column_Base, ToStringGantry(Gantry), &ptXY.y) == true) {
				gcPowerCalibrationData->SetReferenceFeederPosition(Gantry, ptXY);
			}
		}

		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_FeederNumber, dataConfig.column_Base, ToStringGantry(Gantry), &feederNo) == true) {
			gcPowerCalibrationData->SetReferenceFeederNo(Gantry, feederNo);
		}

		if (SqlSearchValue(db, dataConfig.table, dataConfig.column_Pitch, dataConfig.column_Base, ToStringGantry(Gantry), &pitch) == true) {
			gcPowerCalibrationData->SetFeederPitch(Gantry, pitch);
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}


bool CMachineFileDB::LoadInsertOffset4532FromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	INSERT_OFFSET dataConfig = m_InsertOffset4532;
	Point_XY ptXY;
	Point_XY offsetInit;
	bool readOK = false;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long Gantry = 0; Gantry <= REAR_GANTRY; Gantry++) {
		for (long head = TBL_HEAD1; head <= MAXUSEDHEADNO; head++) {
			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetX_0, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.x) == true
				&& SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetY_0, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.y) == true) {
				gcPowerCalibrationData->SetInsertOffset4532(Gantry, head, 0, ptXY);
			}
			else {
				offsetInit = gcPowerCalibrationData->GetInsertOffset4532(Gantry, head, 0);
				SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetX_0, ToStringDouble(offsetInit.x), dataConfig.column_Head, ToStringHead(Gantry, head));
				SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetY_0, ToStringDouble(offsetInit.y), dataConfig.column_Head, ToStringHead(Gantry, head));
			}

			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetX_90, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.x) == true
				&& SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetY_90, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.y) == true) {
				gcPowerCalibrationData->SetInsertOffset4532(Gantry, head, 1, ptXY);
			}
			else {
				offsetInit = gcPowerCalibrationData->GetInsertOffset4532(Gantry, head, 1);
				SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetX_90, ToStringDouble(offsetInit.x), dataConfig.column_Head, ToStringHead(Gantry, head));
				SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetY_90, ToStringDouble(offsetInit.y), dataConfig.column_Head, ToStringHead(Gantry, head));
			}


			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetX_180, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.x) == true
				&& SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetY_180, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.y) == true) {
				gcPowerCalibrationData->SetInsertOffset4532(Gantry, head, 2, ptXY);
			}
			else {
				offsetInit = gcPowerCalibrationData->GetInsertOffset4532(Gantry, head, 2);
				SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetX_180, ToStringDouble(offsetInit.x), dataConfig.column_Head, ToStringHead(Gantry, head));
				SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetY_180, ToStringDouble(offsetInit.y), dataConfig.column_Head, ToStringHead(Gantry, head));
			}


			if (SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetX_270, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.x) == true
				&& SqlSearchValue(db, dataConfig.table, dataConfig.column_OffsetY_270, dataConfig.column_Head, ToStringHead(Gantry, head), &ptXY.y) == true) {
				gcPowerCalibrationData->SetInsertOffset4532(Gantry, head, 3, ptXY);
			}
			else {
				offsetInit = gcPowerCalibrationData->GetInsertOffset4532(Gantry, head, 3);
				SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetX_270, ToStringDouble(offsetInit.x), dataConfig.column_Head, ToStringHead(Gantry, head));
				SqlupdateValue(db, dataConfig.table, dataConfig.column_OffsetY_270, ToStringDouble(offsetInit.y), dataConfig.column_Head, ToStringHead(Gantry, head));
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadLEDOffsetFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	LED_OFFSET data = m_LEDOffset;
	bool readOK = false;

	long offset;
	long offsetInit;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	for (long CamNo = 0; CamNo < MAXCAMNO; CamNo++) {
		for (long Channel = 0; Channel < LED_CHANNEL_CNT; Channel++) {
			for (long Section = 0; Section < LED_CAL_SECTION_COUNT; Section++) {
				if (SqlSearchValue(db, data.table, data.column_LEDOffset, data.column_CamChSection, ToStringLED(CamNo, Channel, Section), &offset)) {
					if (gcPowerCalibrationData->SetLEDValueOffset(CamNo, Channel, Section, offset) == false) {
						TRACE(_T("[PWR] %s SetLEDValueOffset - invalid index error! \n"), strFunc);
					}
				}
				else {
					offsetInit = gcPowerCalibrationData->GetLEDValueOffset(CamNo, Channel, Section);
					SqlupdateValue(db, data.table, data.column_LEDOffset, ToStringInt(offsetInit), data.column_CamChSection, ToStringLED(CamNo, Channel, Section));
				}
			}
		}
	}
	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadLEDCalCamExpTimeFromDB() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	LED_CAL_EXPOSURETIME data = m_LEDCal_CamExpTime;
	bool readOK = false;

	long getExpTime;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	BeginTransaction(db);

	bool bUpdateDefaultValue = false;
	for (long CamType = 0; CamType < CAM_TYPE_NUM; CamType++) {
		for (long Channel = 0; Channel < LED_CHANNEL_CNT; Channel++) {
			if (SqlSearchValue(db, data.table, data.column_ExposureTime, data.column_CamTypeChannel, ToStringLEDCalExpTime(CamType, Channel), &getExpTime)) {
				if (getExpTime > 0) {
					if (gcPowerCalibrationData->SetLEDCalCamExpTime(CamType, Channel, getExpTime) == false) {
						TRACE(_T("[PWR] %s SetLEDValueOffset - invalid index error! \n"), strFunc);
					}
				}
				else {
					bUpdateDefaultValue = true;
				}
			}
			else {
				bUpdateDefaultValue = true;
			}

			if (bUpdateDefaultValue) {
				int _expTime = 0;

				if (CamType == CAM_TYPE_MODULE) {
					if (Channel == 0) //TOP
					{
						_expTime = 6;
					}
					else if (Channel == 1) //Middle
					{
						_expTime = 9;
					}
					else if (Channel == 2) //bottom
					{
						_expTime = 7;
					}
				}
				else if (CamType == CAM_TYPE_HEAD) {
					if (Channel == 0) {
						_expTime = 30;
					}
					else if (Channel == 1) {
						_expTime = 15;
					}
				}

				SqlupdateValue(db, data.table, data.column_ExposureTime, ToStringInt(_expTime), data.column_CamTypeChannel, ToStringLEDCalExpTime(CamType, Channel));

				gcPowerCalibrationData->SetLEDCalCamExpTime(CamType, Channel, _expTime);
			}
		}
	}

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

bool CMachineFileDB::LoadClinchingRotateOffset() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CLINCHING_ROTATEOFFSET data = m_ClinchingRotateOffset;
	bool readOK = false;
	long totalRow = 0;
	Point_XYR readDataRow;
	std::deque<Point_XYR> readData;

	db = OpenDB(m_FileName, &result);
	if (result == false) {
		return false;
	}

	GetRowCount(db, data.table, data.column_Degree, &totalRow);

	BeginTransaction(db);

	for (long rowId = 0; rowId < totalRow; rowId++) {
		if (SqlSearchValue(db, data.table, data.column_Degree, rowId, &readDataRow.r) == true) {
			if (SqlSearchValue(db, data.table, data.column_OffsetX, rowId, &readDataRow.x) == true) {
				if (SqlSearchValue(db, data.table, data.column_OffsetY, rowId, &readDataRow.y) == true) {
					readData.push_back(readDataRow);
				}
			}
		}
	}

	gcPowerCalibrationData->SetClinchingRotateOffset(readData);

	EndTransaction(db);
	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);

	return true;
}

long CMachineFileDB::UpdateRecognitionPosition(sqlite3* db, long Gantry, long Head, Point_XY Pos) {
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;
	RECOGNITION data = RecognitionModule;

	colUpdate.Add(data.column_PositionX);
	valUpdate.Add(ToStringDouble(Pos.x));

	colUpdate.Add(data.column_PositionY);
	valUpdate.Add(ToStringDouble(Pos.y));

	return SqlupdateValueMulti(db, data.table, &colUpdate, &valUpdate, data.column_Head, ToStringHead(Gantry, Head));
}

long CMachineFileDB::UpdateRecognitionOffset(sqlite3* db, long Gantry, long Head, Point_XY offset) {
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;
	RECOGNITION data = RecognitionModule;

	colUpdate.Add(data.column_VisionOffsetX);
	valUpdate.Add(ToStringDouble(offset.x));

	colUpdate.Add(data.column_VisionOffsetY);
	valUpdate.Add(ToStringDouble(offset.y));

	return SqlupdateValueMulti(db, data.table, &colUpdate, &valUpdate, data.column_Head, ToStringHead(Gantry, Head));
}

long CMachineFileDB::UpdateHeadOffset(sqlite3* db, long Gantry, long Head, Point_XY offset) {
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;
	HEAD_OFFSET data = m_HeadOffset;

	colUpdate.Add(data.column_OffsetX);
	valUpdate.Add(ToStringDouble(offset.x));

	colUpdate.Add(data.column_OffsetY);
	valUpdate.Add(ToStringDouble(offset.y));

	return SqlupdateValueMulti(db, data.table, &colUpdate, &valUpdate, data.column_Head, ToStringHead(Gantry, Head));
}

long CMachineFileDB::UpdateHeadRadius(long Gantry, long Head, double Radius) {
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;
	HEAD_OFFSET data = m_HeadOffset;
	bool result = false;
	long Err = 0;

	sqlite3* db = OpenDB(m_FileName, &result);
	if (result == false) {
		sqlite3_close(db);
		return false;
	}

	if (CheckColumnExist(db, data.table, data.column_Radius) == false) {
		SqlAddColumn(db, data.table, data.column_Radius, _T("DOUBLE"));
	}

	colUpdate.Add(data.column_Radius);
	valUpdate.Add(ToStringDouble(Radius));

	Err = SqlupdateValueMulti(db, data.table, &colUpdate, &valUpdate, data.column_Head, ToStringHead(Gantry, Head));

	sqlite3_close(db);

	return Err;
}

long CMachineFileDB::UpdateHeightMeasurement(sqlite3* db, long Gantry, Point_XY offsetXY, long offsetZero) {
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;
	HEIGHT_MEASUREMENT data = m_HeightMeasure;

	colUpdate.Add(data.column_OffsetX);
	valUpdate.Add(ToStringDouble(offsetXY.x));

	colUpdate.Add(data.column_OffsetY);
	valUpdate.Add(ToStringDouble(offsetXY.y));

	colUpdate.Add(data.column_OffsetZero);
	valUpdate.Add(ToStringDouble(offsetZero));

	return SqlupdateValueMulti(db, data.table, &colUpdate, &valUpdate, data.column_Gantry, ToStringGantry(Gantry));
}

long CMachineFileDB::UpdateAncMark(sqlite3* db, long Base, long MarkNo, Point_XY positionXY) {
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;
	ANC_CONFIG data = m_AncConfig;

	if (MarkNo == 1) {
		colUpdate.Add(data.column_Mark1PositionX);
		valUpdate.Add(ToStringDouble(positionXY.x));

		colUpdate.Add(data.column_Mark1PositionY);
		valUpdate.Add(ToStringDouble(positionXY.y));
	}
	else if (MarkNo == 2) {
		colUpdate.Add(data.column_Mark2PositionX);
		valUpdate.Add(ToStringDouble(positionXY.x));

		colUpdate.Add(data.column_Mark2PositionY);
		valUpdate.Add(ToStringDouble(positionXY.y));
	}
	else {
		return 0;
	}

	return SqlupdateValueMulti(db, data.table, &colUpdate, &valUpdate, data.column_Base, ToStringGantry(Base));
}

long CMachineFileDB::UpdateAncHole(sqlite3* db, long Base, long HoleNo, Point_XYRZ positionXYRZ) {
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;
	ANC_HOLE data;

	if (Base == FRONT_STAGE) {
		data = m_AncFront;
	}
	else {
		data = m_AncRear;
	}

	colUpdate.Add(data.column_HolePositionX);
	valUpdate.Add(ToStringDouble(positionXYRZ.x));

	colUpdate.Add(data.column_HolePositionY);
	valUpdate.Add(ToStringDouble(positionXYRZ.y));

	colUpdate.Add(data.column_HolePositionR);
	valUpdate.Add(ToStringDouble(positionXYRZ.r));

	colUpdate.Add(data.column_HolePositionZ);
	valUpdate.Add(ToStringDouble(positionXYRZ.z));

	return SqlupdateValueMulti(db, data.table, &colUpdate, &valUpdate, data.column_HoleNumber, ToStringInt(HoleNo));
}

long CMachineFileDB::UpdatePcbFix(sqlite3* db, long Base, Point_XY positionXY) {
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;
	PCB_FIX data = m_PcbFix;

	colUpdate.Add(data.column_PositionX);
	valUpdate.Add(ToStringDouble(positionXY.x));

	colUpdate.Add(data.column_PositionY);
	valUpdate.Add(ToStringDouble(positionXY.y));

	return SqlupdateValueMulti(db, data.table, &colUpdate, &valUpdate, data.column_Base, ToStringGantry(Base));

	return 0;
}

long CMachineFileDB::UpdateFeederReference(sqlite3* db, long Base, long FeederNo, Point_XY positionXY) {
	CArray<CString> colUpdate;
	CArray<CString> valUpdate;
	FEEDER_REFRENCE data = m_FeederReference;

	colUpdate.Add(data.column_PositionX);
	valUpdate.Add(ToStringDouble(positionXY.x));

	colUpdate.Add(data.column_PositionY);
	valUpdate.Add(ToStringDouble(positionXY.y));

	colUpdate.Add(data.column_FeederNumber);
	valUpdate.Add(ToStringInt(FeederNo));

	return SqlupdateValueMulti(db, data.table, &colUpdate, &valUpdate, data.column_Base, ToStringGantry(Base));

	return 0;
}

void CMachineFileDB::SaveMachineReferenceHisotry(MachineReferenceMark MachineRefMark, MachineReferenceMark RefResult) {
	bool openReuslt = false;
	CString fileName = _T("C:\\Power\\i6.0\\MCS\\MachineReferenceHisotry.db");
	std::string strSql;
	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;

	CSqlite3File* sqlFile = new CSqlite3File();

	db = sqlFile->OpenCreateDB(fileName, &openReuslt);
	if (openReuslt == false) {
		sqlite3_close(db);
		delete sqlFile;
		return;
	}

	CString strTable;
	CString strCol;

	strCol = _T("'Mark1PosX' DOUBLE, 'Mark1PosY' DOUBLE");
	for (long i = 2; i <= 4; i++) {
		strCol.AppendFormat(_T(", 'Mark%dPosX' DOUBLE, 'Mark%dPosY' DOUBLE"), i, i);
	}

	for (long i = 1; i <= 4; i++) {
		strCol.AppendFormat(_T(", 'Mark%dVisX' DOUBLE, 'Mark%dVisY' DOUBLE"), i, i);
	}

	strTable.Format(_T("CREATE TABLE IF NOT EXISTS 'History' (timestamp DATE DEFAULT (datetime('now','localtime')), %s);"), (LPCTSTR)strCol);

	strSql = CT2CA(strTable);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		delete sqlFile;
		return;
	}

	strCol = _T("'Mark1PosX', 'Mark1PosY'");
	for (long i = 2; i <= 4; i++) {
		strCol.AppendFormat(_T(", 'Mark%dPosX', 'Mark%dPosY'"), i, i);
	}

	for (long i = 1; i <= 4; i++) {
		strCol.AppendFormat(_T(", 'Mark%dVisX', 'Mark%dVisY'"), i, i);
	}

	CString strVal;
	strVal.Format(_T("'%.3f', '%.3f'"), MachineRefMark.Mark[0].x, MachineRefMark.Mark[0].y);
	for (long i = 1; i <= 3; i++) {
		strVal.AppendFormat(_T(", '%.3f', '%.3f'"), MachineRefMark.Mark[i].x, MachineRefMark.Mark[i].y);
	}

	for (long i = 0; i <= 3; i++) {
		strVal.AppendFormat(_T(", '%.3f', '%.3f'"), RefResult.Mark[i].x, RefResult.Mark[i].y);
	}

	strTable.Format(_T("INSERT INTO 'History' (%s) VALUES(%s);"), (LPCTSTR)strCol, (LPCTSTR)strVal);
	strSql = CT2CA(strTable);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		delete sqlFile;

		return;
	}

	sqlite3_close(db);
	delete sqlFile;
}

void CMachineFileDB::SaveAncHisotry(CString action, CString head, long nozzleNo) {
	return;

	bool openReuslt = false;
	CString fileName = _T("C:\\Power\\i6.0\\MCS\\AncHisotry.db");
	std::string strSql;
	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	char** results;
	char* error;
	CSqlite3File* sqlFile = new CSqlite3File();

	db = sqlFile->OpenCreateDB(fileName, &openReuslt);
	if (openReuslt == false) {
		delete sqlFile;
		return;
	}

	CString strTable;

	strTable.Format(_T("CREATE TABLE IF NOT EXISTS 'History' (timestamp DATE DEFAULT (datetime('now','localtime')), 'Action' TEXT, 'Head' TEXT, 'NozzleNo' INT);"));

	strSql = CT2CA(strTable);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		delete sqlFile;
		return;
	}

	strTable.Format(_T("select count(*) from History;"));
	strSql = CT2CA(strTable);

	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);
	if (rc == 0 && results[1] != NULL) {
		if (atoi(results[1]) >= 1000000) {
			strTable.Format(_T("DELETE FROM	History WHERE ROWID IN(SELECT ROWID FROM History LIMIT 1);"));
			strSql = CT2CA(strTable);

			rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
			if (rc != SQLITE_OK) {
				sqlite3_close(db);
				return;
			}
		}
	}

	strTable.Format(_T("INSERT INTO 'History' ('Action', 'Head', 'NozzleNo') VALUES('%s', '%s', '%d');"), (LPCTSTR)action, (LPCTSTR)head, nozzleNo);
	strSql = CT2CA(strTable);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		return;
	}

	sqlite3_close(db);
	delete sqlFile;
}


bool CMachineFileDB::InitialClinchingXY2dTable() {
	CString strFunc(__func__);

	TRACE(_T("[PWR] %s start\n"), strFunc);

	std::string strFilePath = CT2CA(m_FileName);

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;
	CString strTemp;
	std::string strSql;
	CString strErr;
	CArray<CString> strIndex;
	TABLE_2D data = m_2dTableClinchingXY;

	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		TRACE(_T("[PWR] %s CreateCalFile error.)\n"), strFunc);
		return false;
	}

	if (CheckColumnExist(db, data.table, data.column_Index) == true) {
		TRACE(_T("[PWR] %s skip.)\n"), strFunc);
		sqlite3_close(db);
		return true;
	}
	strTemp.Format(_T("CREATE TABLE IF NOT EXISTS '%s' ('%s' INT PRIMARY KEY NOT NULL, '%s' DOUBLE, '%s' DOUBLE);"),
		(LPCTSTR)data.table, (LPCTSTR)data.column_Index, (LPCTSTR)data.column_CompenX, (LPCTSTR)data.column_CompenY);
	strSql = CT2CA(strTemp);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		strErr = (LPCSTR)(LPSTR)zErrMsg;
		TRACE(_T("[PWR] %s %s %s\n"), strFunc, strErr, strTemp);
		return false;
	}

	BeginTransaction(db);

	for (long i = 0; i < CAL_2D_MAXDISKCOUNT; i++) {
		SqlInsertValue(db, data.table, data.column_Index, ToStringInt(i));
	}

	EndTransaction(db);

	BeginTransaction(db);

	for (long i = 0; i < CAL_2D_MAXDISKCOUNT; i++) {
		SqlupdateValue(db, data.table, data.column_CompenX, ToStringDouble(0.000), data.column_Index, ToStringInt(i));
	}

	EndTransaction(db);

	BeginTransaction(db);

	for (long i = 0; i < CAL_2D_MAXDISKCOUNT; i++) {
		SqlupdateValue(db, data.table, data.column_CompenY, ToStringDouble(0.000), data.column_Index, ToStringInt(i));
	}

	EndTransaction(db);

	rc = sqlite3_close(db);

	TRACE(_T("[PWR] %s end\n"), strFunc);
	return true;
}

bool CMachineFileDB::fillAxisParameterRows() {
#define TRACE_CLASS_AND_METHOD_AND_THIS_    TRACE("[PWR] %s::%s -> %s", typeid(CMachineFileDB).name(), __func__, 
	sqlite3* db = nullptr;
	bool result = false;

	db = OpenDB(CString(m_FileName), &result);
	if (result == false) {
		sqlite3_close(db);
		TRACE_CLASS_AND_METHOD_AND_THIS_"OpenDB failed..");
return false;
	}

	//column은 이미 다 있다고 가정.
	BeginTransaction(db);

	for (int i = 0; i < MAXAXISNO; i++) {
		CString searchResult;
		CString conditionValue = CString();
		conditionValue.Format(L"%d", i);
		const bool searchValueResult = SqlSearchValue(db, m_AxisParameter.table, m_AxisParameter.column_AxisName, m_AxisParameter.column_AxisNumber, conditionValue, &searchResult);
		if (searchValueResult == false) {
			//아예 행이 없는 경우? -> 행 추가.

			int rc;
			CString cStrSql = CString();
			cStrSql.Format(L"INSERT INTO %s (%s, %s, %s, %s, %s, %s) VALUES (%s, '%s', %s, %s, %s, %s);",
				(LPCTSTR)m_AxisParameter.table,
				(LPCTSTR)m_AxisParameter.column_AxisNumber,
				(LPCTSTR)m_AxisParameter.column_AxisName,
				(LPCTSTR)m_AxisParameter.column_HomePosition,
				(LPCTSTR)m_AxisParameter.column_MinusLimit,
				(LPCTSTR)m_AxisParameter.column_PlusLimit,
				(LPCTSTR)m_AxisParameter.column_HomeShiftDistance,
				(LPCTSTR)conditionValue,
				(LPCTSTR)PowerAxisAliasName[i],
				L"0.0",
				L"0.0",
				L"0.0",
				L"0.0"
			);

			sqlite3_stmt* stmt = nullptr;

			rc = sqlite3_prepare_v2(db, (CStringA)cStrSql, -1, &stmt, NULL);
			if (rc != SQLITE_OK) {
				//쿼리 준비 오류.
				TRACE_CLASS_AND_METHOD_AND_THIS_"sqlite3_prepare_v2 error.");
				sqlite3_finalize(stmt);
				EndTransaction(db);
				sqlite3_close(db);
				return false;
			}

			rc = sqlite3_step(stmt);
			if (rc != SQLITE_DONE) {
				//쿼리 실행 오류.
				TRACE_CLASS_AND_METHOD_AND_THIS_"sqlite3_step error.");
				sqlite3_finalize(stmt);
				EndTransaction(db);
				sqlite3_close(db);
				return false;
			}

			TRACE_CLASS_AND_METHOD_AND_THIS_"insert result is good.");

			sqlite3_finalize(stmt);
		}

		if (searchValueResult == true && searchResult.CompareNoCase(PowerAxisAliasName[i]) != 0) {
			//행은 있는데 이름이 잘못된 경우. (ex. RES1 2 3 ..) -> 행의 데이터 수정.
			if (SqlupdateValue(db, m_AxisParameter.table, m_AxisParameter.column_AxisName, PowerAxisAliasName[i], m_AxisParameter.column_AxisName, searchResult) != SQLITE_OK) {
				TRACE_CLASS_AND_METHOD_AND_THIS_"SqlupdateValue failed..");
				EndTransaction(db);
				sqlite3_close(db);
				return false;
			}
			TRACE_CLASS_AND_METHOD_AND_THIS_"SqlupdateValue good.");
		}
	}

	EndTransaction(db);
	sqlite3_close(db);
	return true;
#undef TRACE_CLASS_AND_METHOD_AND_THIS_
}

long CMachineFileDB::GetDBRowCount() {
	sqlite3* db;
	CString strReadTable = m_AxisParameter.table;
	long count;
	bool result;

	TRACE(_T("[PWR] GetDBRowCount Lock Start\n"));
	Lock();
	db = OpenCreateDB(m_FileName, &result);
	if (result == false) {
		Unlock();

		return false;
	}

	BeginTransaction(db);

	GetRowCount(db, strReadTable, m_AxisParameter.column_AxisNumber, &count);

	EndTransaction(db);
	sqlite3_close(db);
	Unlock();
	return count;
}
