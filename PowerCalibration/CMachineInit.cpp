#include "pch.h"
#include "CMachineInit.h"
#include "CStartCalibrationFunc.h"
//#include "CMachineFile.h"
//#include "CRunFile.h"
#include "CInsertEndFile.h"
#include "CPowerCalibrationData.h"
#include "CPowerConveyorData.h"
#include "Cwmx3Init.h"
#include "CPowerVision.h"
#include "EthernetVision.h"
#include "CPowerConveyorControl.h"
#include "CPowerConveyorManualControl.h"
#include "CPowerFeederControl.h"
#include "CPowerMainControl.h"
#include "CEntryConveyor.h"
#include "CWorkConveyor.h"
#include "CExitConveyor.h"
#include "CPowerMain.h"
#include "CPcbExist.h"
#include "CTowerLamp.h"
#include "CSmemaControl.h"
#include "CReturnToEntrance.h"
#include "CPowerTeachBox.h"
#include "CPowerGantry.h"
#include "CLedControl.h"
#include "Cwmx3LinearIntplPos.h"
#include "CPowerCleaner.h"
#include "AxisInformation.h"
#include "GlobalIODefine.h"
#include "Trace.h"
#include "CMotorPower.h"
#include "CMachineInformation.h"
#include "CPowerSwitchPanel.h"
#include "CReadJobFile.h"
#include "CAdvancedMotionFile.h"
#include "CMotorProfile.h"
#include "CPowerBuzzer.h"
//#include "ErrorCode.h"
#include "CPowerLog.h"
#include "CAutoNozzleChange.h"
#include "CStep.h"
#include "CMachineFileDB.h"
#include "CRunFileConveyorDB.h"
#include "CInsertEndFileDB.h"
#include "tinyxml2.h"
#include "CSqlite3File.h"
#include "CBarcodeControl.h"
#include "CBarcodeFile.h"
#include "CVirtualSerialControl.h"
#include "EthernetBarcode.h"
#include "CRollerConveyor.h"
#include "CRoller_IO_Control.h"
#include "TwinTrayFeeder.h"

CMachineInit* gcMachineInit;
CMachineInit::CMachineInit(bool bSimulation) {
	m_bSimulationMode = bSimulation;
	m_RunMode = 0;
	m_StopMode = 0;
	SetRunMode(NORMAL_MODE);
	TRACE(_T("[PWR] CMachineInit Start\n"));
	m_UserTowerLamp.Normal.Red = 1;
	m_UserTowerLamp.Normal.Yel = 0;
	m_UserTowerLamp.Normal.Grn = 1;

	m_UserTowerLamp.Run.Red = 1;
	m_UserTowerLamp.Run.Yel = 1;
	m_UserTowerLamp.Run.Grn = 0;

	m_UserTowerLamp.Wait.Red = 1;
	m_UserTowerLamp.Wait.Yel = 0;
	m_UserTowerLamp.Wait.Grn = 1;

	m_UserTowerLamp.Alarm.Red = 0;
	m_UserTowerLamp.Alarm.Yel = 1;
	m_UserTowerLamp.Alarm.Grn = 1;

	m_UserTowerLamp.Empty.Red = 1;
	m_UserTowerLamp.Empty.Yel = 0;
	m_UserTowerLamp.Empty.Grn = 1;

	m_UserTowerLamp.OpendDoor.Red = 0;
	m_UserTowerLamp.OpendDoor.Yel = 1;
	m_UserTowerLamp.OpendDoor.Grn = 0;

	m_UseRearCamera = 0;
}

CMachineInit::~CMachineInit() {
	gQuitMachine();
}

void CMachineInit::VariableInit() {
	ZeroMemory(Camera, sizeof(Camera));
}

void CMachineInit::SystemFileInit() {
	gcCAutoNozzleChange = new CAutoNozzleChange();
	gcMachineFileDB = new CMachineFileDB();
	gcRuntimeConveyorDB = new CRunFileConveyorDB();

	gcCAutoNozzleChange->InitNozzleStatus();

	bool openCalDB = gcMachineFileDB->CheckDBOpen();
	bool openRunConvDB = gcRuntimeConveyorDB->CheckDBOpen();

	if (openCalDB == true) {
		gcMachineFileDB->AllLoadFromDB();
	}
	else {
		gcMachineFileDB->InitialAndCopyFromOld();
		gcMachineFileDB->AllLoadFromDB();
	}

	if (openRunConvDB == true) {
		gcRuntimeConveyorDB->LoadRuntimeConveyor(FRONT_CONV);

		if (GetRollerUse() == true && gcRuntimeConveyorDB->GetDBRowCount() == 1) {
			gcRuntimeConveyorDB->InitialRuntimeConveyor(ROLLER_CONV);
			gcRuntimeConveyorDB->SaveRuntimeConveyor(ROLLER_CONV);
			gcRuntimeConveyorDB->LoadRuntimeConveyor(ROLLER_CONV);
		}
	}
	else {
		gcRuntimeConveyorDB->InitialRuntimeConveyor(FRONT_CONV);
		gcRuntimeConveyorDB->SaveRuntimeConveyor(FRONT_CONV);
		gcRuntimeConveyorDB->LoadRuntimeConveyor(FRONT_CONV);
		if (GetRollerUse() == true) {
			gcRuntimeConveyorDB->InitialRuntimeConveyor(ROLLER_CONV);
			gcRuntimeConveyorDB->SaveRuntimeConveyor(ROLLER_CONV);
			gcRuntimeConveyorDB->LoadRuntimeConveyor(ROLLER_CONV);
		}
	}

	gcInsertEndFileDB = new CInsertEndFileDB();

	for (long conv = 0; conv <= REAR_CONV; conv++) {
		for (long gantry = 0; gantry <= REAR_GANTRY; gantry++) {
			if (gcInsertEndFileDB->CreateInsertDB(gantry, conv) == true) {
				ThreadSleep(TIME10MS);
				gcInsertEndFileDB->ReadInsertDB(gantry, conv);
			}
		}
	}

}

void CMachineInit::CalibrationDataInit() {
	gcPowerCalibrationData = new CPowerCalibrationData();
}

void CMachineInit::ConveyorDataInit() {
	gcPowerConveyorData = new CPowerConveyorData();
}

long CMachineInit::MotionInit(bool bReverse) {
	long Err = NO_ERR;
	gcWmx3Init = new Cwmx3Init(m_bSimulationMode, bReverse);
	if (gcWmx3Init) {
		Err = gcWmx3Init->InitializeWmx3(_T("PowerMCS"));
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Please Re-Initialize after shutdown cause fail to initializeWmx3"));
			TRACE(_T("[PWR] InitializeWmx3 Fail Err:%d\n"), Err);
			exit(0);
			return Err;
		}
		ThreadSleep(TIME100MS);
		gcWmx3Init->Run();
	}
	gcStartCalibrationFunc = new CStartCalibrationFunc();
	if (gcStartCalibrationFunc->PingThread(TIME100MS)) {
		ThreadId_t id;
		gcStartCalibrationFunc->GetId(&id);
		TRACE(_T("[PWR] gcStartCalibrationFunc Id(0x%04X) Ready\n"), id);
	}
	gcWmx3LinearIntplPos = new Cwmx3LinearIntplPos();
	return Err;
}

void CMachineInit::VisionInit() {
	ThreadId_t id;
	gcPowerVision = new CPowerVision(m_bSimulationMode);
	if (gcPowerVision->PingThread(TIME100MS)) {
		gcPowerVision->GetId(&id);
		TRACE(_T("[PWR] CPowerVision Id(0x%04X) Ready\n"), id);
	}
	gcEthernetVision = new CEthernetVision(m_bSimulationMode);
	if (gcEthernetVision->PingThread(TIME100MS)) {
		gcEthernetVision->GetId(&id);
		TRACE(_T("[PWR] CEthernetVision Id(0x%04X) Ready\n"), id);
	}
	ThreadSleep(TIME500MS);
}

void CMachineInit::ConveyorInit(bool bReverse) {
	ThreadId_t id;
	gcPcbExist = new CPcbExist();
	if (gcPcbExist) {
		gcPcbExist->SetPCBSensorIO(ENTRY_CONV, IN_FCONV_ENTRY_ENT, IO_NOUSE, IN_FCONV_ENTRY_EXIST, IO_NOUSE, IO_NOUSE);
		gcPcbExist->SetPCBSensorIO(WORK1_CONV, IO_NOUSE, IN_FCONV_WORK1_LOW, IN_FCONV_WORK1_EXIST, IN_FCONV_WORK1_OUT, IO_NOUSE);
		gcPcbExist->SetPCBSensorIO(EXIT_CONV, IO_NOUSE, IO_NOUSE, IN_FCONV_EXIT_EXIST, IO_NOUSE, IO_NOUSE);
		if (GetRollerUse() == true)
			gcPcbExist->SetPCBSensorIO(ROLL_CONV, IN_ROLLER_ENT, IO_NOUSE, IN_ROLLER_EXIST, IN_ROLLER_OUT, IO_NOUSE);

		gcPcbExist->Run();
		ThreadSleep(TIME1000MS);
	}
	gcSmemaControl = new CSmemaControl();
	if (gcSmemaControl) {
		gcSmemaControl->SetIO(ENTRY_CONV, IN_FCONV_PREV_IN, OUT_FCONV_PREV_OUT);
		if (GetRollerUse() == false) {
			gcSmemaControl->SetIO(EXIT_CONV, IN_FCONV_NEXT_IN, OUT_FCONV_NEXT_OUT);
		}
		else {
			gcSmemaControl->SetIO(ROLL_CONV, IN_FCONV_NEXT_IN, OUT_FCONV_NEXT_OUT);
		}
		gcSmemaControl->ShowSmemaIO();
	}
	gcPowerConveyorControl = new CPowerConveyorControl();
	if (gcPowerConveyorControl) {
		if (gcPowerConveyorControl->PingThread(TIME100MS)) {
			gcPowerConveyorControl->GetId(&id);
			TRACE(_T("[PWR] CPowerConveyorControl Id(0x%04X) Ready\n"), id);
		}
	}
	gcEntryConveyor = new CEntryConveyor(bReverse);
	gcWorkConveyor = new CWorkConveyor(bReverse);
	gcExitConveyor = new CExitConveyor(bReverse);
	if (GetRollerUse() == true) {
		gcRollerConveyor = new CRollerConveyor(bReverse);
		TRACE(_T("[PWR] Roller_io_Control Create\n"));
		CRollerIo = new CRoller_IO_Control();
		CRollerIo->rollerAxisSetUp();

		if (gcRollerConveyor->OpenPortAll() == false) {
			SendAlarmForNormal(ROLLER_CONVEYOR_LOADCELL_OPENPORT_FAIL, _T("RollerConveyor Serial Port Open Fail"));
			TRACE(_T("[PWR] RollerConveyor OpenPortAll Fail!!!\n"));
		}
		else {
			TRACE(_T("[PWR] RollerConveyor OpenPortAll Success!!!\n"));
		}
	}

	conveyors[CONVEYOR_Entry] = gcEntryConveyor;
	conveyors[CONVEYOR_Work] = gcWorkConveyor;
	conveyors[CONVEYOR_Exit] = gcExitConveyor;
	if (GetRollerUse() == true) {
		conveyors[CONVEYOR_Roller] = gcRollerConveyor;
	}
	
	gcPowerConveyorManualControl = new CPowerConveyorManualControl();
	if (gcPowerConveyorManualControl) {
		if (gcPowerConveyorManualControl->PingThread(TIME100MS)) {
			gcPowerConveyorManualControl->GetId(&id);
			TRACE(_T("[PWR] CPowerConveyorManualControl Id(0x%04X) Ready\n"), id);
		}
	}
}

void CMachineInit::MainInit() {
	gcPowerMainControl = new CPowerMainControl();
	if (gcPowerMainControl) {
		if (gcPowerMainControl->PingThread(TIME100MS)) {
			ThreadId_t id;
			gcPowerMainControl->GetId(&id);
			TRACE(_T("[PWR] CPowerMainControl Id(0x%04X) Ready\n"), id);
		}
	}
	gcPowerMain = new CPowerMain();
}

void CMachineInit::FeederInit() {
	gcPowerFeederControl = new CPowerFeederControl();
	if (gcPowerFeederControl) {
		if (gcPowerFeederControl->PingThread(TIME100MS)) {
			ThreadId_t id;
			gcPowerFeederControl->GetId(&id);
			TRACE(_T("[PWR] CPowerFeederControl Id(0x%04X) Ready\n"), id);
		}
	}
}

void CMachineInit::TeachBoxInit() {
	gcPowerTeachBox = new CPowerTeachBox();
	if (gcPowerTeachBox) {
		if (gcPowerTeachBox->PingThread(TIME100MS)) {
			ThreadId_t id;
			gcPowerTeachBox->GetId(&id);
			TRACE(_T("[PWR] CPowerTeachBox Id(0x%04X) Ready\n"), id);
		}
	}
}

void CMachineInit::GantryInit() {
	gcPowerGantry = new CPowerGantry();
	if (gcPowerGantry) {
		TRACE(_T("[PWR] CPowerGantry Ready\n"));
	}
	gcAdvancedMotionFile = new CAdvancedMotionFile();

	long Err = gcAdvancedMotionFile->ReadFile();
	TRACE(_T("[PWR] Init AdvancedMotionFile Err(%d) \n"), Err);

	ClearAllEvent();
	SetDefaultTorqueLimitEvent(FRONT_GANTRY);
	SetDefaultAreaSensorEvent();
	
	if (GetTTFUse() == true && CTTF) {
		CTTF->initTTFTorqueLimitEvent();
	}
}

void CMachineInit::LedControlInit() {
	gcLedControl = new CLedControl();
	if (gcLedControl) {
		CString strPort;
		strPort.Format(_T(LED_CONTROL_COM));
		gcLedControl->OpenPort(strPort, LED_CONTROL_BAUDRATE);
	}
}

void CMachineInit::CleanerInit() {
	gcPowerCleaner = new CPowerCleaner();
	if (gcPowerCleaner) {
		gcPowerCleaner->Run();
	}
}

void CMachineInit::MachineFileInit() {
	gcReadJobFile = new CReadJobFile();
	//gcAdvancedMotionFile = new CAdvancedMotionFile();
	gcMotorProfile = new CMotorProfile();
}

void CMachineInit::MotorPowerInit() {
	/////////////////////////////////////////////////////////////////////////
	gcMotorPower = new CMotorPower();
	gcMotorPower->Run();
	gcMotorPower->SetStep(MotorPowerStep::STOP);
	/////////////////////////////////////////////////////////////////////////
}

void CMachineInit::MonitoringMachineInformationInit() {
	gcMachineInformation = new CMachineInformation();
	gcMachineInformation->Run();
}

long CMachineInit::WaitMotorPowerOn(long TimeOut) {
	/////////////////////////////////////////////////////////////////////////
	long Err = NO_ERR;
	Err = gcMotorPower->WaitMotorPowerOn(TimeOut);

	if (Err != NO_ERR) {
		if (gcMotorPower->ExitThreadLoop() == false) {
			gcMotorPower->ExitThreadLoop();
		}
	}

	return Err;
	/////////////////////////////////////////////////////////////////////////
}

void CMachineInit::SwitchPanelInit() {
	gcPowerSwitchPanel = new CPowerSwitchPanel();
	gcPowerSwitchPanel->Run();
	gcPowerSwitchPanel->SetStep(SwitchPanelStep::STOP);
}

void CMachineInit::TowerLampInit() {
	gcTowerLamp = new CTowerLamp();
	if (gcTowerLamp) {
		if (gcTowerLamp->PingThread(TIME100MS)) {
			ThreadId_t id;
			gcTowerLamp->GetId(&id);
			TRACE(_T("[PWR] CTowerLamp Id(0x%04X) Ready\n"), id);
		}
	}
}

void CMachineInit::BuzzerInit() {
	gcPowerBuzzer = new CPowerBuzzer();
	gcPowerBuzzer->Run();
}
/*
void CMachineInit::WosAxisNameInitXML()
{
	CString strFunc(__func__);
	CString strTemp = _T("C:\\Program Files\\SoftServo\\WMX3\\WOS\\WOSPack\\Project\\WOS\\DB\\AxisConfigDB.db");
	std::string strFileName = CT2CA(strTemp);

	tinyxml2::XMLDocument DocumentXML;
	tinyxml2::XMLError ErrXML = DocumentXML.LoadFile(strFileName.c_str());

	long Err = NO_ERR;

	if (ErrXML != tinyxml2::XMLError::XML_SUCCESS)
	{
		TRACE(_T("[PWR] %s File Open Error.\n"), strFunc);
		return;
	}

	tinyxml2::XMLHandle docHandle(&DocumentXML);
	tinyxml2::XMLElement* element = docHandle.FirstChildElement("AxisConfigDB").FirstChildElement("AxisNames").ToElement();
	if (element == NULL)
	{
		TRACE(_T("[PWR] %s Element null\n"), strFunc);
	}

	std::map<long, CString> nameMap;
	std::map<long, CString>::iterator iter;
	for (long axis = 0; axis < MAXAXISNO; axis++)
	{
		CString axisName = GetAxisNameByAxisIndex(axis);
		long axisMap = GetAxisMap(axisName);
		nameMap.insert({ axisMap, axisName });
	}

	long axisMapCnt = 0;
	for (tinyxml2::XMLElement* ele = element; ele != 0; ele = ele->NextSiblingElement("string"))
	{
		iter = nameMap.find(axisMapCnt);
		if (iter != nameMap.end())
		{
			std::string axisName = CT2CA(iter->second);
			ele->SetText(axisName.c_str());
			axisMapCnt++;
		}
	}

	DocumentXML.SaveFile(strFileName.c_str());

}
void CMachineInit::WosAxisNameInitDB()
{
	CString strFunc(__func__);
	CString strFileName = _T("C:\\Program Files\\SoftServo\\WMX3\\WOS\\WOSPack\\Project\\WOS\\DB\\WosMainDB.sqlite");

	char* zErrMsg = 0;
	int rc;
	bool result = false;
	CSqlite3File* sqlFile = new CSqlite3File();
	sqlite3* db;

	db = sqlFile->OpenDB(strFileName, &result);
	if (result == false)
	{
		delete sqlFile;

		return;
	}

	sqlFile->BeginTransaction(db);

	for (long axis = 0; axis < MAXAXISNO; axis++)
	{
		CString axisName = GetAxisNameByAxisIndex(axis);
		long axisMap = GetAxisMap(axisName);
		if (axisMap != NON)
		{
			CString strAxisMap;
			strAxisMap.Format(_T("%d"), axisMap);
			sqlFile->SqlupdateValue(db, _T("AxisProperties"), _T("Name"), axisName, _T("AxisNo"), strAxisMap);
		}
	}

	sqlFile->EndTransaction(db);

	rc = sqlite3_close(db);

	delete sqlFile;
}
*/


long CMachineInit::PauseMachine() {
	long Err = NO_ERR;
	if (gcPowerGantry) {
		CString strLog;
		CApplicationTime* pTime = new CApplicationTime();
		gcPowerGantry->PauseGantry();
		TRACE(_T("[PWR] Pause Front Gantry Elapsed:%d[ms]\n"), pTime->TimeElapsed());
		strLog.Format(_T("[PWR] Pause Front Gantry Elapsed:%d[ms]"), pTime->TimeElapsed());
		gcPowerLog->Logging(strLog);
		delete pTime;
		Err = NO_ERR;
	}
	else {
		Err = INVALID_GANTRY;
	}
	return Err;
}

long CMachineInit::ResumeMachine() {
	long Err = NO_ERR;
	if (gcPowerGantry) {
		CString strLog;
		ULONGLONG GetTime = 0, Elapsed = 0;
		GetTime = _time_get();
		gcPowerGantry->ResumeGantry();
		Elapsed = _time_elapsed(GetTime);
		TRACE(_T("[PWR] Resume Front Gantry Elapsed:%d[ms]\n"), Elapsed);
		strLog.Format(_T("[PWR] Resume Front Gantry Elapsed:%d[ms]"), (int)Elapsed);
		gcPowerLog->Logging(strLog);
		Err = NO_ERR;
	}
	else {
		Err = INVALID_GANTRY;
	}
	return Err;
}

long CMachineInit::ReleaseMachine() {
	long Err = NO_ERR;
	if (gcPowerGantry) {
		CString strLog;
		ULONGLONG GetTime = 0, Elapsed = 0;
		GetTime = _time_get();
		gcPowerGantry->ReleaseGantry();
		Elapsed = _time_elapsed(GetTime);
		TRACE(_T("[PWR] Release Front Gantry Elapsed:%d[ms]\n"), Elapsed);
		strLog.Format(_T("[PWR] Release Front Gantry Elapsed:%d[ms]"), (int)Elapsed);
		gcPowerLog->Logging(strLog);
		Err = NO_ERR;
	}
	else {
		Err = INVALID_GANTRY;
	}
	return Err;
}

long CMachineInit::StopMachine() {
	long Err = NO_ERR;
	CString strLog;
	CPowerThread* pThread;
	TRACE(_T("[PWR] Start to stop Front Gantry\n"));
	strLog.Format(_T("[PWR] Start to stop Front Gantry"));
	gcPowerLog->Logging(strLog);
	ULONGLONG GetTime = 0, Elapsed = 0;
	GetTime = _time_get();
	for (INT_PTR indx = 0; indx < GetRunThreadCount(); ++indx) {
		pThread = GetRunThread(indx);
		if (pThread != NULL) {
			DestroyRunThread(indx);
		}
	}
	Elapsed = _time_elapsed(GetTime);
	TRACE(_T("[PWR] Stop Front Gantry Elapsed:%d[ms]\n"), Elapsed);
	strLog.Format(_T("[PWR] Stop Front Gantry Elapsed:%d[ms]"), (int)Elapsed);
	gcPowerLog->Logging(strLog);
	return Err;
}

void CMachineInit::SetRunMode(long Mode) {
	SEM_LOCK(gRUN_MODE, INFINITE);
	if (m_RunMode != Mode) {
		if (Mode == PROD_RUN) {
			SendToChangeMachineState(TimeStatics::RUN);
		}
		else if (Mode == PAUSE_MODE) {
			SendToChangeMachineState(TimeStatics::PAUSE);
		}
		else if (Mode == NORMAL_MODE) {
			SendToChangeMachineState(TimeStatics::STOP);
		}
	}
	m_RunMode = Mode;
	SEM_UNLOCK(gRUN_MODE);
}

long CMachineInit::GetRunMode() {
	long RunMode = 0;
	SEM_LOCK(gRUN_MODE, INFINITE);
	RunMode = m_RunMode;
	SEM_UNLOCK(gRUN_MODE);
	return RunMode;
}

void CMachineInit::SetStopMode(long Mode) {
	SEM_LOCK(gRUN_MODE, INFINITE);
	m_StopMode = Mode;
	SEM_UNLOCK(gRUN_MODE);
}

long CMachineInit::GetStopMode() {
	long mode = 0;
	SEM_LOCK(gRUN_MODE, INFINITE);
	mode = m_StopMode;
	SEM_UNLOCK(gRUN_MODE);
	return mode;
}

void CMachineInit::InitCStep(long Gantry) {
	SEM_LOCK(gRUN_MODE, INFINITE);

	gcStep = NULL;
	TRACE(_T("[PWR] InitCStep Complete:%d\n"), Gantry);

	SEM_UNLOCK(gRUN_MODE);
}

void CMachineInit::DeleteCStep(long Gantry) {
	SEM_LOCK(gRUN_MODE, INFINITE);

	if (gcStep != NULL) {
		delete gcStep;
		gcStep = NULL;
		TRACE(_T("[PWR] DeleteCStep Complete:%d\n"), Gantry);
	}
	else {
		TRACE(_T("[PWR] DeleteCStep Skip:%d\n"), Gantry);
	}
	SEM_UNLOCK(gRUN_MODE);
}

void CMachineInit::CreateCStep(long Gantry) {
	SEM_LOCK(gRUN_MODE, INFINITE);

	if (gcStep == NULL) {
		gcStep = new CStep;
		TRACE(_T("[PWR] CreateCStep Complete:%d\n"), Gantry);
	}
	else {
		TRACE(_T("[PWR] CreateCStep Skip:%d\n"), Gantry);
	}
	SEM_UNLOCK(gRUN_MODE);
}

bool CMachineInit::IsAliveCStep(long Gantry) {
	bool result = false;
	SEM_LOCK(gRUN_MODE, INFINITE);
	if (gcStep == NULL) {
		result = false;
		TRACE(_T("[PWR] IsAliveCStep false:%d\n"), Gantry);
	}
	else {
		result = true;
		TRACE(_T("[PWR] IsAliveCStep true:%d\n"), Gantry);
	}
	SEM_UNLOCK(gRUN_MODE);
	return result;
}

long CMachineInit::SetTowerLamp(TowerLampLed UserLamp) {
	m_UserTowerLamp = UserLamp;
	TRACE(_T("[PWR] SetTowerLamp\n"));
	TRACE(_T("[PWR] Normal     Red,Yel,Grn(%d,%d,%d)\n"), UserLamp.Normal.Red, UserLamp.Normal.Yel, UserLamp.Normal.Grn);
	TRACE(_T("[PWR] Run        Red,Yel,Grn(%d,%d,%d)\n"), UserLamp.Run.Red, UserLamp.Run.Yel, UserLamp.Run.Grn);
	TRACE(_T("[PWR] Wait       Red,Yel,Grn(%d,%d,%d)\n"), UserLamp.Wait.Red, UserLamp.Wait.Yel, UserLamp.Wait.Grn);
	TRACE(_T("[PWR] Alarm      Red,Yel,Grn(%d,%d,%d)\n"), UserLamp.Alarm.Red, UserLamp.Alarm.Yel, UserLamp.Alarm.Grn);
	TRACE(_T("[PWR] Empty      Red,Yel,Grn(%d,%d,%d)\n"), UserLamp.Empty.Red, UserLamp.Empty.Yel, UserLamp.Empty.Grn);
	TRACE(_T("[PWR] OpendDoor  Red,Yel,Grn(%d,%d,%d)\n"), UserLamp.OpendDoor.Red, UserLamp.OpendDoor.Yel, UserLamp.OpendDoor.Grn);
	return NO_ERR;
}

TowerLampLed CMachineInit::GetTowerLamp() {
	TowerLampLed UserLamp;
	UserLamp = m_UserTowerLamp;
	return UserLamp;
}

long CMachineInit::InitGantryPosition() {
	gcPowerGantry->InitializeValue();
	return 0;
}

void CMachineInit::SetUseRearCamera(long UseRearCamera) {
	m_UseRearCamera = UseRearCamera;
	TRACE(_T("[PWR] SetUseRearCamera:%d\n"), m_UseRearCamera);
}

long CMachineInit::GetUseRearCamera() {
	TRACE(_T("[PWR] GetUseRearCamera:%d\n"), m_UseRearCamera);
	return m_UseRearCamera;
}

void CMachineInit::BarcodeInit() {
	gcBarcodeControl = new CBarcodeControl();
	if (gcBarcodeControl) {
		CString strPort;
		strPort.Format(_T(BARCODE_CONTROL_COM2));
		gcBarcodeControl->OpenPort(strPort, BARCODE_CONTROL_BAUDRATE);
	}
	gEthernetBarcode = new EthernetBarcode();
}

void CMachineInit::VirtualSerialInit() {
	gcVirtualSerialControl = new CVirtualSerialControl();
	if (gcVirtualSerialControl) {
		CString strPort;
		strPort.Format(_T(VIRTUAL_SERIAL_COM));
		gcVirtualSerialControl->OpenPort(strPort, VIRTUAL_SERIAL_CONTROL_BAUDRATE);
	}
}
