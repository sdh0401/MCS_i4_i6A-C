#include "pch.h"
#include "CMachineInformation.h"
#include "GlobalIODefine.h"
#include "GlobalDefine.h"
#include "DefineThreadLoopTime.h"
#include "AxisInformation.h"
#include "Trace.h"
#include "GlobalData.h"
#include "LockDef.h"
//#include "ErrorCode.h"
#include "CPowerLog.h"
#include "CPowerHMI.h"
//#include "ErrorCode.h"
#include <deque>
#pragma comment(lib, "sqlite3.lib")
#include "sqlite3.h"
#include "CSqlite3File.h"
#include "CWorkConveyor.h"
#include "CDiscard.h"
#include "CRoller_IO_Control.h"

using namespace std;
CMachineInformation* gcMachineInformation;
CMachineInformation::CMachineInformation() {
	m_ShowID = 0;
	//m_BowlFeederOffTime = TIME1MINUTE;
	ZeroMemory(&m_BowlFeederOff, sizeof(m_BowlFeederOff));
}

CMachineInformation::~CMachineInformation() {
}

UINT CMachineInformation::MonitoringMachineInformation(LPVOID wParam) {
	CString strLog, strSendMsg, strSendMsgOld;
	long Err = ErrorCode::None, ReadyIONo = 0, ReadyIO = 0, Length = 0;
	bool bLoop = true, bReady = false;
	CMachineInformation* pThis = reinterpret_cast<CMachineInformation*>(wParam);
	ULONGLONG GetTime = 0, Elapsed = 0;
	long AxisNo = 0, ServoOnAxis = 0;
	GetTime = _time_get();
	bool bEmg = false, bEmgOld = false;
	bool bFrontDoorOpen = false, bFrontDoorOpenOld = false;
	bool bRearDoorOpen = false, bRearDoorOpenOld = false;
	bool bLotoKeyOn = false, bLotoKeyOnOld = false;
	long bHighFX = 1, bHighFXOld = 2;
	long bHighFY1 = 1, bHighFY1Old = 2;
	long bHighFY2 = 1, bHighFY2Old = 2;
	long bHighRX = 1, bHighRXOld = 2;
	long bHighRY1 = 1, bHighRY1Old = 2;
	long bHighRY2 = 1, bHighRY2Old = 2;
	bool bServoOn = false, bServoOnOld = false;
	bool bExist = false;
	long bEntry = 0, bEntryOld = 2;
	long bWork = 0, bWorkOld = 2;
	long bExit = 0, bExitOld = 2;
	long trayDumpNo = 0;
	long bTrayDumpExist[10] = { IN_INIT, };
	long bTrayDumpExistOld[10] = { IN_INIT, };

	bool bSmemaPrevIn = false, bSmemaPrevOut = false, bSmemaPrevInOld = false, bSmemaPrevOutOld = false;
	bool bSmemaNextIn = false, bSmemaNextOut = false, bSmemaNextInOld = false, bSmemaNextOutOld = false;
	bool bFrAncLockIn = false, bFrAncUnlockIn = false, bFrAncLockInOld = false, bFrAncUnlockInOld = false;
	bool bFanStateLeftFront = false, bFanStateLeftRear = false, bFanStateRightFront = false, bFanStateRightRear = false;
	bool bFanStateLeftFrontOld = false, bFanStateLeftRearOld = false, bFanStateRightFrontOld = false, bFanStateRightRearOld = false;
	bool bAirPressLowOld = false, bAirPressLow = false;
	bool bFrontXTempHigh = false, bFrontY1TempHigh = false, bFrontY2TempHigh = false;
	bool bFrontXTempHighOld = false, bFrontY1TempHighOld = false, bFrontY2TempHighOld = false;
	std::deque<IO_MONITORING> IOStatusCurrnet;
	std::deque<IO_MONITORING> IOStatusOld;

	IO_MONITORING init;

	init.No = IN_FANC_BASE_UP;					init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FANC_BASE_DN;					init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FCONV_WORK1_PUSH_DN;			init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FCONV_WORK1_PUSH_UP;			init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FCONV_WORK1_STOP_DOWN;			init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FCONV_WORK1_STOP_UP;			init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_TURNUNIT_LEFT_TRAY_EXIST;		init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_TURNUNIT_LEFT_POCKET_DOWN;		init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_TURNUNIT_LEFT_POCKET_UP;		init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_TURNUNIT_LEFT_POCKET_EXIST;	init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_TURNUNIT_RIGHT_TRAY_EXIST;		init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_TURNUNIT_RIGHT_POCKET_DOWN;	init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_TURNUNIT_RIGHT_POCKET_UP;		init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_TURNUNIT_RIGHT_POCKET_EXIST;	init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_TURNUNIT_PUSHER_FORWARD;		init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_TURNUNIT_PUSHER_BACKWARD;		init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_DUMPBOX_CHECK_1;				init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_DUMPBOX_CHECK_2;				init.OnOff = -1;	IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FANSTATE_LEFT_FRONT;           init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FANSTATE_LEFT_REAR;            init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FANSTATE_RIGHT_FRONT;          init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FANSTATE_RIGHT_REAR;           init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);

	init.No = IN_FUSE_TURNUNIT_TURN_FORWARD;	    init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FUSE_TURNUNIT_TURN_BACKWARD;	    init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FUSE_TURNUNIT_PUSHER_FORWARD;	    init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FUSE_TURNUNIT_PUSHER_BACKWARD;		init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_FUSE_TURNUNIT_EXIST;				init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);

	init.No = IN_JIG_CLAMP_FORWARD;			init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_JIG_CLAMP_BACKWARD;	    init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_JIG_STOPPER_UP;		    init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_JIG_STOPPER_DOWN;			init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);

	init.No = IN_STF_UPPER_DOOR_CLOSE;			init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);
	init.No = IN_STF_LOWER_DOOR_CLOSE;			init.OnOff = -1;    IOStatusCurrnet.push_back(init);	IOStatusOld.push_back(init);

	init.No = IN_AIR_PRESS_LOW;             init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_FX_LMTEMP_LOW;             init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_FY1_LMTEMP_LOW;            init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_FY2_LMTEMP_LOW;            init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);

	init.No = IN_ROLLER_FRONT_DOOR;         init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER_REAR_DOOR;          init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);

	init.No = IN_ROLLER1_UP;                init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER1_DOWN;              init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER2_UP;                init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER2_DOWN;              init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER3_UP;                init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER3_DOWN;              init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER4_UP;                init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER4_DOWN;              init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER_FWD;                init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER_BWD;                init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);

	init.No = IN_ROLLER_STOP_UP;            init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER_STOP_DOWN;          init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER_BACK_STOP_UP;       init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER_BACK_STOP_DOWN;     init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER_PUSH_UP;            init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER_PUSH_DOWN;          init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER_RAIL_STOP_UP;       init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);
	init.No = IN_ROLLER_WIDTH_SAFETY_ON;    init.OnOff = -1;    IOStatusCurrnet.push_back(init);    IOStatusOld.push_back(init);

	bool homingComplete = false;
	pThis->InitialMotorAlarmHistory();

	std::deque<bool> ServoOnOld(MAXGANTRYAXISNO, false);
	long ServoOffAxisCount = 0;

	ULONGLONG GetTimeTest = 0;
	long testCnt = 0;

	while (pThis->GetRunning() == true) {
		if (pThis->IsTerminated(THREAD_MACHINE_MONITORINGTIME) == true) {
			TRACE(_T("[PWR] CMachineInformation(0x%x) Terminated\n"), pThis->m_ShowID);
			strLog.Format(_T("[PWR] CMachineInformation(0x%x) Terminated\n"), pThis->m_ShowID);
			gcPowerLog->Logging(strLog);
			break;
		}

		if (homingComplete == true || IsAllAxisHomingComplete() == true) {
			homingComplete = true;
			pThis->SaveAlarmCode();
		}

		if (IOStatusCurrnet.size() == IOStatusOld.size()) {
			long NoCurr, NoOld;
			for (long idx = 0; idx < IOStatusCurrnet.size(); idx++) {
				NoCurr = IOStatusCurrnet.at(idx).No;
				NoOld = IOStatusOld.at(idx).No;

				if (NoCurr == NoOld) {
					if (InputElapsedTimeOne(NoCurr, INON, TIME100MS) == true) {
						IOStatusCurrnet.at(idx).OnOff = INON;
					}
					else if (InputElapsedTimeOne(NoCurr, INOFF, TIME100MS) == true) {
						IOStatusCurrnet.at(idx).OnOff = INOFF;
					}

					if (IOStatusCurrnet.at(idx).OnOff != IOStatusOld.at(idx).OnOff) {
						if (IOStatusCurrnet.at(idx).OnOff == INON) {
							strSendMsg.Format(_T("%d,%d,%d"), NO_ERR, NoCurr, INON);
						}
						else if (IOStatusCurrnet.at(idx).OnOff == INOFF) {
							strSendMsg.Format(_T("%d,%d,%d"), NO_ERR, NoCurr, INOFF);
						}

						SendIOStatus(strSendMsg);
						IOStatusOld.at(idx).OnOff = IOStatusCurrnet.at(idx).OnOff;
					}
				}
			}
		}

		if (InputElapsedTimeOne(IN_FEMERGENCY, INOFF, TIME100MS) == true && InputElapsedTimeOne(IN_REMERGENCY, INOFF, TIME100MS) == true) {
			bEmg = false;
		}
		else {
			bEmg = true;
		}
		if (bEmgOld != bEmg) {
			bEmgOld = bEmg;
			if (bEmg == true) {
				TRACE(_T("[PWR] !!!!!!!!!!!!!!!!!!!!!\n"));
				TRACE(_T("[PWR] !!!!! Emergency !!!!!\n"));
				TRACE(_T("[PWR] !!!!!!!!!!!!!!!!!!!!!\n"));
				SendEmergencyStatus(0);
			}
			else {
				TRACE(_T("[PWR] !!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n"));
				TRACE(_T("[PWR] !!!!! Release Emergency !!!!!\n"));
				TRACE(_T("[PWR] !!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n"));
				SendEmergencyStatus(1);
			}
		}
		if (InputElapsedTimeOne(IN_FDOOR_KEY_OUT, INOFF, TIME100MS) == true) {
			bFrontDoorOpen = false;
		}
		else {
			bFrontDoorOpen = true;
		}
		if (InputElapsedTimeOne(IN_RDOOR_KEY_OUT, INOFF, TIME100MS) == true) {
			bRearDoorOpen = false;
		}
		else {
			bRearDoorOpen = true;
		}
		if (bFrontDoorOpenOld != bFrontDoorOpen) {
			bFrontDoorOpenOld = bFrontDoorOpen;
			if (bFrontDoorOpen == true) {
				TRACE(_T("[PWR] ||||||||||||||||||||||||||||\n"));
				TRACE(_T("[PWR] ||||| Front Open  Door |||||\n"));
				TRACE(_T("[PWR] ||||||||||||||||||||||||||||\n"));
				SendDoorStatus(0, FRONT_GANTRY); // Open
			}
			else {
				TRACE(_T("[PWR] ----------------------------\n"));
				TRACE(_T("[PWR] ----- Front Close Door -----\n"));
				TRACE(_T("[PWR] ----------------------------\n"));
				SendDoorStatus(1, FRONT_GANTRY); // Close
			}
		}
		if (bRearDoorOpenOld != bRearDoorOpen) {
			bRearDoorOpenOld = bRearDoorOpen;
			if (bRearDoorOpen == true) {
				TRACE(_T("[PWR] ||||||||||||||||||||||||||||\n"));
				TRACE(_T("[PWR] ||||| Rear Open  Door |||||\n"));
				TRACE(_T("[PWR] ||||||||||||||||||||||||||||\n"));
				SendDoorStatus(0, REAR_GANTRY); // Open
			}
			else {
				TRACE(_T("[PWR] ----------------------------\n"));
				TRACE(_T("[PWR] ----- Rear Close Door -----\n"));
				TRACE(_T("[PWR] ----------------------------\n"));
				SendDoorStatus(1, REAR_GANTRY); // Close
			}
		}
		if (InputOne(IN_LOTO_KEY_ON) == INOFF) {
			bLotoKeyOn = true;
		}
		else {
			bLotoKeyOn = false;
		}
		if (bLotoKeyOnOld != bLotoKeyOn) {
			bLotoKeyOnOld = bLotoKeyOn;
			if (bLotoKeyOn == true) {
				TRACE(_T("[PWR] ###########################\n"));
				TRACE(_T("[PWR] ##### LOTO Key   Lock #####\n"));
				TRACE(_T("[PWR] ###########################\n"));
				SendLotoKeyStatus(0); // Lock
			}
			else {
				TRACE(_T("[PWR] ###########################\n"));
				TRACE(_T("[PWR] ##### LOTO Key UnLock #####\n"));
				TRACE(_T("[PWR] ###########################\n"));
				SendLotoKeyStatus(1); // Unlock
			}
		}


		strSendMsg.Empty();
		AxisNo = 0, ServoOnAxis = 0;
		for (AxisNo = 0; AxisNo < MAXGANTRYAXISNO; ++AxisNo) {
			if (GetAxisMap(GetAxisNameByAxisIndex(AxisNo)) == NON) {
				ServoOnAxis++;
				continue;
			}
			if (CheckServoOn(PowerAxisAliasName[AxisNo]) == false) {
				break;
			}
			else {
				ServoOnAxis++;
			}
		}
		if (ServoOnAxis == 0) {
			bServoOn = false;
		}
		else {
			if (ServoOnAxis == MAXGANTRYAXISNO) {
				bServoOn = true;
			}
			else {
				bServoOn = false;
			}
		}
		if (bServoOnOld != bServoOn) {
			bServoOnOld = bServoOn;
			if (bServoOn == true) {
				//TRACE(_T("[PWR] $$$$$$$$$$$$$$$$$$$$$$$$$$$\n"));
				//TRACE(_T("[PWR] $$$$$$ All Servo  ON $$$$$$\n"));
				//TRACE(_T("[PWR] $$$$$$$$$$$$$$$$$$$$$$$$$$$\n"));
				SendServoStatus(ALLSERVO_ON); // On
			}
			else {
				//TRACE(_T("[PWR] $$$$$$$$$$$$$$$$$$$$$$$$$$$\n"));
				//TRACE(_T("[PWR] $$$$$$ All Servo OFF $$$$$$\n"));
				//TRACE(_T("[PWR] $$$$$$$$$$$$$$$$$$$$$$$$$$$\n"));
				SendServoStatus(ALLSERVO_OFF); // Off
			}
		}

		for (AxisNo = 0; AxisNo < ServoOnOld.size(); AxisNo++) {
			if (GetAxisMap(GetAxisNameByAxisIndex(AxisNo)) == NON) {
				continue;
			}

			bServoOn = CheckServoOn(PowerAxisAliasName[AxisNo]);
			if (bServoOn != ServoOnOld.at(AxisNo)) {
				ServoOnOld.at(AxisNo) = bServoOn;
				if (bServoOn == true) {
					TRACE(_T("[PWR] Servo status OFF -> ON (%s)\n"), GetAxisNameByAxisIndex(AxisNo));
				}
				else {
					TRACE(_T("[PWR] Servo status ON -> OFF (%s)\n"), GetAxisNameByAxisIndex(AxisNo));

					if (GetConvName(FRONT_CONV).CompareNoCase(GetAxisNameByAxisIndex(AxisNo)) == 0) {
						SetConvHomingComplete(false);
					}
				}
			}
		}

		bExist = IsExistAll(ENTRY_CONV);
		if (bExist == true) bEntry = 1;
		else bEntry = 0;
		bExist = IsExistAll(WORK1_CONV);
		if (bExist == true) bWork = 1;
		else bWork = 0;
		bExist = IsExistAll(EXIT_CONV);
		if (bExist == true) bExit = 1;
		else if (GetRollerUse() == true) {
			bExist = IsExistAll(ROLL_CONV);
			if (bExist == true) bExit = 1;
			else bExit = 0;
		}
		else bExit = 0;
		if (bEntryOld != bEntry) {
			bEntryOld = bEntry;
			strSendMsg.Format(_T("%d,%d,%d"), bEntry, bWork, bExit);
			SendPcbSensorStatus(strSendMsg);
		}
		if (bWorkOld != bWork) {
			bWorkOld = bWork;
			strSendMsg.Format(_T("%d,%d,%d"), bEntry, bWork, bExit);
			SendPcbSensorStatus(strSendMsg);
		}
		if (bExitOld != bExit) {
			bExitOld = bExit;
			strSendMsg.Format(_T("%d,%d,%d"), bEntry, bWork, bExit);
			SendPcbSensorStatus(strSendMsg);
		}

		strSendMsg.Empty();
		for (ReadyIONo = 0; ReadyIONo < MAX_READYIO_NO; ++ReadyIONo) {
			bReady = false;
			ReadyIO = GetReadyIONoFromReadyNo(ReadyIONo + 1);
			if (ReadyIO != IO_NOUSE) {
				bReady = InputTimeOne(ReadyIO, INON, TIME5MS);
			}
			if (bReady == true) {
				strSendMsg.AppendFormat(_T("%d,"), INON);
			}
			else {
				strSendMsg.AppendFormat(_T("%d,"), INOFF);
			}
		}
		for (ReadyIONo = MAX_FEEDER_READY_NO; ReadyIONo < MAX_FEEDER_READY_NO + MAX_READYIO_NO; ++ReadyIONo) {
			bReady = false;
			ReadyIO = GetReadyIONoFromReadyNo(ReadyIONo + 1);
			if (ReadyIO != IO_NOUSE) {
				bReady = InputElapsedTimeOne(ReadyIO, INON, TIME5MS);
			}
			if (bReady == true) {
				strSendMsg.AppendFormat(_T("%d,"), INON);
			}
			else {
				strSendMsg.AppendFormat(_T("%d,"), INOFF);
			}
		}
		if (strSendMsgOld.CompareNoCase(strSendMsg) == 0) {
			strSendMsg.Empty();
		}
		else {
			strSendMsgOld = strSendMsg;
			SendReadyIOStatus(strSendMsg);
			strSendMsg.Empty();
		}
		bSmemaPrevIn = InputElapsedTimeOne(IN_FCONV_PREV_IN, INON, TIME5MS);
		if (bSmemaPrevInOld != bSmemaPrevIn) {
			bSmemaPrevInOld = bSmemaPrevIn;
			if (bSmemaPrevIn == true) {
				strSendMsg.Format(_T("%d,%d,%d"), NO_ERR, IN_FCONV_PREV_IN, INON);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d"), NO_ERR, IN_FCONV_PREV_IN, INOFF);
			}
			SendIOStatus(strSendMsg);
		}
		bSmemaPrevOut = ReadOutputTimeOne(OUT_FCONV_PREV_OUT, OUTON, TIME5MS);
		if (bSmemaPrevOutOld != bSmemaPrevOut) {
			bSmemaPrevOutOld = bSmemaPrevOut;
			if (bSmemaPrevOut == true) {
				strSendMsg.Format(_T("%d,%d,%d"), NO_ERR, OUT_FCONV_PREV_OUT, OUTON);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d"), NO_ERR, OUT_FCONV_PREV_OUT, OUTOFF);
			}
			SendIOStatus(strSendMsg);
		}
		bSmemaNextIn = InputElapsedTimeOne(IN_FCONV_NEXT_IN, INON, TIME5MS);
		if (bSmemaNextInOld != bSmemaNextIn) {
			bSmemaNextInOld = bSmemaNextIn;
			if (bSmemaNextIn == true) {
				strSendMsg.Format(_T("%d,%d,%d"), NO_ERR, IN_FCONV_NEXT_IN, INON);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d"), NO_ERR, IN_FCONV_NEXT_IN, INOFF);
			}
			SendIOStatus(strSendMsg);
		}
		bSmemaNextOut = ReadOutputTimeOne(OUT_FCONV_NEXT_OUT, OUTON, TIME5MS);
		if (bSmemaNextOutOld != bSmemaNextOut) {
			bSmemaNextOutOld = bSmemaNextOut;
			if (bSmemaNextOut == true) {
				strSendMsg.Format(_T("%d,%d,%d"), NO_ERR, OUT_FCONV_NEXT_OUT, OUTON);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d"), NO_ERR, OUT_FCONV_NEXT_OUT, OUTOFF);
			}
			SendIOStatus(strSendMsg);
		}

		bFrAncLockIn = InputElapsedTimeOne(IN_FANC_CLAMP_LOCK, INON, TIME5MS);
		if (bFrAncLockIn != bFrAncLockInOld) {
			bFrAncLockInOld = bFrAncLockIn;

			if (bFrAncLockIn == true) {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANC_CLAMP_LOCK, INON, 0);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANC_CLAMP_LOCK, INOFF, 0);
			}
			SendIOStatus(strSendMsg);
		}

		bFrAncUnlockIn = InputElapsedTimeOne(IN_FANC_CLAMP_UNLOCK, INON, TIME5MS);
		if (bFrAncUnlockIn != bFrAncUnlockInOld) {
			bFrAncUnlockInOld = bFrAncUnlockIn;

			if (bFrAncUnlockIn == true) {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANC_CLAMP_UNLOCK, INON, 0);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANC_CLAMP_UNLOCK, INOFF, 0);
			}
			SendIOStatus(strSendMsg);
		}

		pThis->ExeBowlFeederOff();

		for (trayDumpNo = 0; trayDumpNo < 2; trayDumpNo++) {
			if (gcTrayDumpBox->CheckDumpBoxSensor(trayDumpNo, INOFF, TIME2000MS) == true) {
				bTrayDumpExist[trayDumpNo] = INOFF;
			}
			else if (gcTrayDumpBox->CheckDumpBoxSensor(trayDumpNo, INON, TIME2000MS) == true) {
				bTrayDumpExist[trayDumpNo] = INON;
			}

			if (bTrayDumpExistOld[trayDumpNo] == INON && bTrayDumpExist[trayDumpNo] == INOFF) {
				if (GetRunModeNoLog() == NORMAL_MODE) {
					TRACE(_T("[PWR] TrayDumpBox DumpNo:%d Clear NormalMode\n"), trayDumpNo);

					gcTrayDumpBox->SetRefilled(trayDumpNo, false);
					gcTrayDumpBox->SetDumpNowPocket(trayDumpNo, 0);
					SendTrayDumpBoxLastPocket(trayDumpNo, 0);
				}
				else if (GetRunModeNoLog() == PAUSE_MODE) {
					TRACE(_T("[PWR] TrayDumpBox DumpNo:%d Clear PauseMode\n"), trayDumpNo);
					gcTrayDumpBox->SetRefilled(trayDumpNo, true);
				}
			}

			if (bTrayDumpExistOld[trayDumpNo] != bTrayDumpExist[trayDumpNo]) {
				bTrayDumpExistOld[trayDumpNo] = bTrayDumpExist[trayDumpNo];
			}
		}

		bFanStateLeftFront = InputElapsedTimeOne(IN_FANSTATE_LEFT_FRONT, INON, TIME5MS);
		if (bFanStateLeftFront != bFanStateLeftFrontOld) {
			bFanStateLeftFrontOld = bFanStateLeftFront;

			if (bFanStateLeftFront == true) {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANSTATE_LEFT_FRONT, INON, 0);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANSTATE_LEFT_FRONT, INOFF, 0);
			}
			SendIOStatus(strSendMsg);
		}
		bFanStateLeftRear = InputElapsedTimeOne(IN_FANSTATE_LEFT_REAR, INON, TIME5MS);
		if (bFanStateLeftRear != bFanStateLeftRearOld) {
			bFanStateLeftRearOld = bFanStateLeftRear;

			if (bFanStateLeftRear == true) {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANSTATE_LEFT_REAR, INON, 0);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANSTATE_LEFT_REAR, INOFF, 0);
			}
			SendIOStatus(strSendMsg);
		}
		bFanStateRightFront = InputElapsedTimeOne(IN_FANSTATE_RIGHT_FRONT, INON, TIME5MS);
		if (bFanStateRightFront != bFanStateRightFrontOld) {
			bFanStateRightFrontOld = bFanStateRightFront;

			if (bFanStateRightFront == true) {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANSTATE_RIGHT_FRONT, INON, 0);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANSTATE_RIGHT_FRONT, INOFF, 0);
			}
			SendIOStatus(strSendMsg);
		}
		bFanStateRightRear = InputElapsedTimeOne(IN_FANSTATE_RIGHT_REAR, INON, TIME5MS);
		if (bFanStateRightRear != bFanStateRightRearOld) {
			bFanStateRightRearOld = bFanStateRightRear;

			if (bFanStateRightRear == true) {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANSTATE_RIGHT_REAR, INON, 0);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_FANSTATE_RIGHT_REAR, INOFF, 0);
			}
			SendIOStatus(strSendMsg);
		}
		bAirPressLow = InputElapsedTimeOne(IN_AIR_PRESS_LOW, INON, TIME100MS);
		if (bAirPressLowOld != bAirPressLow) {
			bAirPressLowOld = bAirPressLow;
			if (bAirPressLow == true) {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_AIR_PRESS_LOW, INON, 0);
			}
			else {
				strSendMsg.Format(_T("%d,%d,%d,%d"), NO_ERR, IN_AIR_PRESS_LOW, INOFF, 0);
			}
			SendIOStatus(strSendMsg);
		}
		if (GetUseRTDSensorFX() == 0) {
			bFrontXTempHigh = InputTimeOne(IN_FX_LMTEMP_LOW, INON, TIME5MS);
		}
		else {
			if (GetTemperature(_T("FX")) > HIGH_TEMPERATURE) {
				bFrontXTempHigh = false;
			}
			else {
				bFrontXTempHigh = true;
			}
		}
		if (GetUseRTDSensorFY1() == 0) {
			bFrontY1TempHigh = InputTimeOne(IN_FY1_LMTEMP_LOW, INON, TIME5MS);
		}
		else {
			if (GetTemperature(_T("FY1")) > HIGH_TEMPERATURE) {
				bFrontY1TempHigh = false;
			}
			else {
				bFrontY1TempHigh = true;
			}
		}
		if (GetUseRTDSensorFY2() == 0) {
			bFrontY2TempHigh = InputTimeOne(IN_FY2_LMTEMP_LOW, INON, TIME5MS);
		}
		else {
			if (GetTemperature(_T("FY2")) > HIGH_TEMPERATURE) {
				bFrontY2TempHigh = false;
			}
			else {
				bFrontY2TempHigh = true;
			}
		}
		if (bFrontXTempHighOld != bFrontXTempHigh || bFrontY1TempHighOld != bFrontY1TempHigh || bFrontY2TempHighOld != bFrontY2TempHigh) {
			bFrontXTempHighOld = bFrontXTempHigh;
			bFrontY1TempHighOld = bFrontY1TempHigh;
			bFrontY2TempHighOld = bFrontY2TempHigh;

			if (bFrontXTempHigh == true) {
				strSendMsg.Format(_T("%d,"), INOFF);
			}
			else {
				strSendMsg.Format(_T("%d,"), INON);
			}

			if (bFrontY1TempHigh == true) {
				strSendMsg.AppendFormat(_T("%d,"), INOFF);
			}
			else {
				strSendMsg.AppendFormat(_T("%d,"), INON);
			}

			if (bFrontY2TempHigh == true) {
				strSendMsg.AppendFormat(_T("%d,0,0,0"), INOFF);
			}
			else {
				strSendMsg.AppendFormat(_T("%d,0,0,0"), INON);
			}
			SendGantryTempStatus(strSendMsg);
		}

		ThreadSleep(THREAD_MACHINE_MONITORINGTIME);
	}
	TRACE(_T("[PWR] CMachineInformation(0x%x) Quit\n"), pThis->m_ShowID);
	strLog.Format(_T("[PWR] CMachineInformation(0x%x) Quit\n"), pThis->m_ShowID);
	gcPowerLog->Logging(strLog);

	pThis->SetRun(false);
	pThis->SetEnd(true);

	return 0;
}

void CMachineInformation::Run() {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetThreadName(_T("thMachineInformation"));
	SetRunning(true);
	SetEnd(false);
	lpStartAddress = (_beginthreadex_proc_type)MonitoringMachineInformation;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	m_ShowID = nID;
	TRACE(_T("[PWR] MachineInformation Thread ID:0x%04X(%s)\n"), m_ShowID, GetThreadName());
	strLog.Format(_T("[PWR] MachineInformation Thread ID:0x%04X(%s)"), m_ShowID, (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
}

void CMachineInformation::InitialMotorAlarmHistory() {
	bool openReuslt = false;
	CString fileName = _T("C:\\Power\\i6.0\\MCS\\MotorAlarm.db");
	std::string strSql;
	char* zErrMsg = 0;
	int rc;
	bool result = false;
	sqlite3* db;

	CSqlite3File* m_MotorAlarmHistory = new CSqlite3File();

	db = m_MotorAlarmHistory->OpenCreateDB(fileName, &openReuslt);
	if (openReuslt == false) {
		delete m_MotorAlarmHistory;
		return;
	}

	CString strTable;
	strTable.Format(_T("CREATE TABLE IF NOT EXISTS 'History' (timestamp DATE DEFAULT (datetime('now','localtime')), 'axis' TEXT, 'alarmcode' TEXT);"));

	strSql = CT2CA(strTable);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		delete m_MotorAlarmHistory;
		return;
	}

	Cwmx3Axis* pAxis = NULL;
	long code;
	for (long axis = 0; axis < GetWmx3AxisCount(); axis++) {
		pAxis = g_pWmx3AxisArray.GetAt(axis);

		code = pAxis->CheckAmpAlarmCode();
		m_AlarmCodeCurrent.push_back(code);
		m_AlarmCodeOld.push_back(code);
	}

	sqlite3_close(db);
	delete m_MotorAlarmHistory;

}

void CMachineInformation::InsertAlarmcode(CString strAxis, long alarmCode) {
	bool openReuslt = false;
	CString fileName = _T("C:\\Power\\i6.0\\MCS\\MotorAlarm.db");
	std::string strSql;
	char* zErrMsg = 0;
	int rc;
	sqlite3* db;
	char** results;
	char* error;

	CSqlite3File* m_MotorAlarmHistory = new CSqlite3File();

	db = m_MotorAlarmHistory->OpenCreateDB(fileName, &openReuslt);
	if (openReuslt == false) {
		delete m_MotorAlarmHistory;
		return;
	}

	CString strTable;

	strTable.Format(_T("select count(*) from History;"));
	strSql = CT2CA(strTable);

	rc = sqlite3_get_table(db, strSql.c_str(), &results, NULL, NULL, &error);
	if (rc == 0 && results[1] != NULL) {
		if (atoi(results[1]) >= 10000) {
			strTable.Format(_T("DELETE FROM	History WHERE ROWID IN(SELECT ROWID FROM History LIMIT 1);"));
			strSql = CT2CA(strTable);

			rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
			if (rc != SQLITE_OK) {
				sqlite3_close(db);
				delete m_MotorAlarmHistory;
				return;
			}
		}
	}

	strTable.Format(_T("INSERT INTO 'History' ('axis', 'alarmcode') VALUES('%s', '0x%X');"), (LPCTSTR)strAxis, alarmCode);
	strSql = CT2CA(strTable);

	rc = sqlite3_exec(db, strSql.c_str(), 0, 0, &zErrMsg);
	if (rc != SQLITE_OK) {
		sqlite3_close(db);
		delete m_MotorAlarmHistory;
		return;
	}

	sqlite3_close(db);
	delete m_MotorAlarmHistory;

}

void CMachineInformation::SaveAlarmCode() {
	Cwmx3Axis* pAxis = NULL;
	long code;
	bool alarmstate;

	for (long axis = 0; axis < m_AlarmCodeOld.size(); axis++) {
		pAxis = g_pWmx3AxisArray.GetAt(axis);
		alarmstate = pAxis->CheckAmpAlarm();
		code = pAxis->CheckAmpAlarmCode();

		//if (m_AlarmCodeOld.at(axis) != code && alarmstate == true)
		if (m_AlarmCodeOld.at(axis) != code) {
			m_AlarmCodeOld.at(axis) = code;
			InsertAlarmcode(pAxis->GetAxisName(), code);
		}
	}

}

void CMachineInformation::SetBowlFeederOffTime(BOWLFEEDER_OFFTIME data) {
	Lock();
	m_BowlFeederOff = data;

	CString strMsg;
	strMsg.Format(_T("[PWR] SetBowlFeederOff"));

	strMsg.AppendFormat(_T(" Front:%d"), m_BowlFeederOff.ReadyOnTimeFront[0]);
	for (long idx = 1; idx < MAX_READYIO_NO; idx++) {
		strMsg.AppendFormat(_T(",%d"), m_BowlFeederOff.ReadyOnTimeFront[idx]);
	}

	strMsg.AppendFormat(_T(" Rear:%d"), m_BowlFeederOff.ReadyOnTimeRear[0]);
	for (long idx = 1; idx < MAX_READYIO_NO; idx++) {
		strMsg.AppendFormat(_T(",%d"), m_BowlFeederOff.ReadyOnTimeRear[idx]);
	}

	TRACE(_T("%s\n"), strMsg);
	Unlock();
}

BOWLFEEDER_OFFTIME CMachineInformation::GetBowlFeederOffTime() {
	Lock();

	BOWLFEEDER_OFFTIME data = m_BowlFeederOff;

	Unlock();

	return data;
}

void CMachineInformation::ExeBowlFeederOff() {
	BOWLFEEDER_OFFTIME data = GetBowlFeederOffTime();
	long readyIONo;
	long realeaseIONo;
	ULONGLONG onTime;
	long readyOffCountFront = 0;
	long readyOffCountRear = 0;

	for (long idx = 0; idx < MAX_READYIO_NO; idx++) {
		readyIONo = GetReadyIONoFromReadyNo(idx + 1);
		realeaseIONo = GetReleaseIONoFromReleaseNo(idx + 1);
		onTime = (ULONGLONG)data.ReadyOnTimeFront[idx];
		if (onTime == 0) {
			continue;
		}

		if (InputElapsedTimeOne(readyIONo, INON, onTime) == true) {

		}
		else {
			readyOffCountFront++;
		}
	}

	for (long idx = 0; idx < MAX_READYIO_NO; idx++) {
		readyIONo = GetReadyIONoFromReadyNo(idx + 1);
		realeaseIONo = GetReleaseIONoFromReleaseNo(idx + 1);
		onTime = (ULONGLONG)data.ReadyOnTimeFront[idx];

		if (onTime == 0) {
			continue;
		}

		if (readyOffCountFront == 0) {
			OutputOne(realeaseIONo, OUTON);
		}
		else {
			OutputOne(realeaseIONo, OUTOFF);
		}
	}

	for (long idx = 0; idx < MAX_READYIO_NO; idx++) {
		readyIONo = GetReadyIONoFromReadyNo(idx + 1 + MAX_FEEDER_READY_NO);
		realeaseIONo = GetReleaseIONoFromReleaseNo(idx + 1 + MAX_FEEDER_READY_NO);
		onTime = (ULONGLONG)data.ReadyOnTimeRear[idx];

		if (onTime == 0) {
			continue;
		}

		if (InputElapsedTimeOne(readyIONo, INON, onTime) == true) {

		}
		else {
			readyOffCountRear++;
		}
	}

	for (long idx = 0; idx < MAX_READYIO_NO; idx++) {
		readyIONo = GetReadyIONoFromReadyNo(idx + 1 + MAX_FEEDER_READY_NO);
		realeaseIONo = GetReleaseIONoFromReleaseNo(idx + 1 + MAX_FEEDER_READY_NO);
		onTime = (ULONGLONG)data.ReadyOnTimeRear[idx];

		if (onTime == 0) {
			continue;
		}

		if (readyOffCountRear == 0) {
			OutputOne(realeaseIONo, OUTON);
		}
		else {
			OutputOne(realeaseIONo, OUTOFF);
		}
	}
}
