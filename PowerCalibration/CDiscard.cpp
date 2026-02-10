#include "pch.h"
#include "CDiscard.h"
#include "AxisInformation.h"
#include "Vision.h"
#include "VisionData.h"
#include "CPowerCalibrationData.h"
#include "GlobalData.h"
#include "CPowerLog.h"
#include "CPowerConveyorControl.h"
#include "GlobalDefine.h"
#include "CSyncGantryConveyor.h"
//#include "ErrorCode.h"
#include "GlobalData.h"
#include "Trace.h"
#include "CStep.h"
#include "CReadJobFile.h"
#include "CCamDropCheck.h"
#include "CPTFSS24DL.h"
#include "LockDef.h"
#include "SingleTrayFeeder.h"
#include "TwinTrayFeeder.h"

CDiscard* gcDiscard;
CDiscard::CDiscard(long Gantry) {
	m_Gantry = Gantry;
	m_ProdRunMode = RUN_REAL;
}

CDiscard::~CDiscard() {
}

void CDiscard::SetProdRunMode(long ProdRunMode) {
	m_ProdRunMode = ProdRunMode;
}

long CDiscard::GetProdRunMode() {
	return m_ProdRunMode;
}

long CDiscard::SetSendEmpty(long FeederNo, bool bSendEmpty) {
	gcStep->SetSendEmpty(FeederNo, bSendEmpty);
	return NO_ERR;
}

long CDiscard::GetMaxInsertOrder() {
	long RetMaxOrder = 0;
	RetMaxOrder = gcStep->GetMaxInsertOrder();
	return RetMaxOrder;
}

long CDiscard::GetHeadNoFromInsertOrder(long insertOrd) {
	long HeadNo = 0;
	HeadNo = gcStep->GetHeadNoFromInsertOrder(insertOrd);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetHeadNoFromInsertOrder:%d HeadNo:%d\n"), insertOrd, HeadNo);
	}
	return HeadNo;
}

long CDiscard::GetFdNoFromInsertOrder(long insertOrd) {
	long FdNo = 0;
	FdNo = gcStep->GetFdNoFromInsertOrder(insertOrd);
	return FdNo;
}

long CDiscard::GetReadyTimeOutEmpty(long FeederNo) {
	long ReadyTimeOutEmpty = 0;
	ReadyTimeOutEmpty = gcStep->GetReadyTimeOutEmpty(FeederNo);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetReadyTimeOutEmpty FeederNo:%d ReadyTimeOutEmpty:%d\n"), FeederNo, ReadyTimeOutEmpty);
	}
	return ReadyTimeOutEmpty;
}

long CDiscard::GetReadyTimeOutEmptyByHeadNo(long HeadNo) {
	long ReadyTimeOutEmpty = 0;
	ReadyTimeOutEmpty = gcStep->GetReadyTimeOutEmptyByHeadNo(HeadNo);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetReadyTimeOutEmptyByHeadNo HeadNo:%d ReadyTimeOutEmpty:%d\n"), HeadNo, ReadyTimeOutEmpty);
	}
	return ReadyTimeOutEmpty;
}

long CDiscard::GetVisionErrorEmpty(long FeederNo) {
	long VisionErrorEmpty = 0;
	VisionErrorEmpty = gcStep->GetVisionErrorEmpty(FeederNo);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetVisionErrorEmpty FeederNo:%d VisionErrorEmpty:%d\n"), FeederNo, VisionErrorEmpty);
	}
	return VisionErrorEmpty;
}

double CDiscard::GetPickupZStandBy() {
	double StandByZ = 50.0;
	StandByZ = gcStep->GetPickupZStandBy();
	return StandByZ;
}

long CDiscard::DiscardOneBeforePicking(long HeadNo, Ratio_XYRZ Ratio) {
	CString strFunc(__func__);

	long Err = NO_ERR, Ms = TIME100MS, TimeOut = TIME5000MS;
	double InposXY = 0.1, InposR = 1.000, InposZ = 0.050;
	Point_XY pt;
	//Ratio_XYRZ Ratio;
	Point_XYRZ Discard;
	CString strRAxis, strZAxis;
	ULONGLONG GetTime = _time_get(), Elapsed = 0;
	ZeroMemory(&Discard, sizeof(Discard));
	strRAxis = GetRAxisFromHeadNo(m_Gantry, HeadNo);
	strZAxis = GetZAxisFromHeadNo(m_Gantry, HeadNo);
	//Ratio.xy = Ratio.r = Ratio.z = 0.7;
	Discard = GetGlobalDiscardPosition();

	long trayDumpNo = 0;
	bool trayDumpUse = false;

	if (gcTrayDumpBox->GetDumpNoFromZAxis(strZAxis, &trayDumpNo) == true) {
		trayDumpUse = true;

		Err = gcTrayDumpBox->CheckDumpBoxReady(strZAxis, &Discard);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR] %s CheckDumpBoxReady Err:%d\n"), strFunc, Err);
			return Err;
		}
	}

	pt.x = Discard.x;
	pt.y = Discard.y;

	double StandByZ = GetRuntimeSafetyZ(m_Gantry);
	GetTime = _time_get();
	Err = WaitAllZIdle(FRONT_GANTRY, TIME5000MS);
	if (_time_elapsed(GetTime) > 0) {
		TRACE(_T("[PWR] DiscardOneBeforePicking WaitAllZIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
	}
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforePicking WaitAllZIdle Err:%d\n"), Err);
		return Err;
	}
	//Err = MoveZStandy(m_Gantry, StandByZ, Ratio.z);

	//Err = StartAllZAxisWaitMotion(m_Gantry, StandByZ, Ratio.z, TIME5000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforePicking MoveZStandy Err:%d\n"), Err);
		return Err;
	}
	//Err = WaitZStandy(m_Gantry, StandByZ);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforePicking WaitZStandy Err:%d\n"), Err);
		return Err;
	}

	Err = MoveZSafetyPosition(Ratio.z);
	if (Err != NO_ERR) {
		TRACE("[PWR] DiscardOneBeforePicking MoveZSafetyPosition Err : %d\n", Err);
		return Err;
	}

	GetTime = _time_get();
	Err = WaitAllRIdle(FRONT_GANTRY, TIME5000MS);
	if (_time_elapsed(GetTime) > 0) {
		TRACE(_T("[PWR] DiscardOneBeforePicking WaitAllRIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
	}
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforePicking WaitAllRIdle Err:%d\n"), Err);
		return Err;
	}

	if (trayDumpUse == true) {
		Err = StartPosWaitDelayedInposition(strRAxis, Ratio.r, TimeOut, Discard.r, InposR, Ms, true);
		if (Err != NO_ERR) {
			return Err;
		}
	}

	// 대형 자재 때문에 R축 구동 삭제.
	//Err = StartAllRAxisWaitMotion(m_Gantry, GetStandByR(m_Gantry), Ratio.r, TIME5000MS);
	//if (Err != NO_ERR)
	//{
	//	TRACE(_T("[PWR] DiscardOneBeforePicking StartAllRAxisWaitMotion Err:%d\n"), Err);
	//	return Err;
	//}

	GetTime = _time_get();
	Err = WaitGantryIdle(FRONT_GANTRY, TIME5000MS);
	if (_time_elapsed(GetTime) > 0) {
		TRACE(_T("[PWR] DiscardOneBeforePicking WaitGantryIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
	}
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforePicking WaitGantryIdle Err:%d\n"), Err);
		return Err;
	}

	Err = LinearIntplPosWaitDelayedPosSet(m_Gantry, HeadNo, pt, Ratio.xy, InposXY, Ms, TimeOut);
	//Err = LinearIntplPosWaitMotion(m_Gantry, HeadNo, pt, Ratio.xy, TIME5000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforePicking LinearIntplPosWaitMotion Err:%d\n"), Err);
		return Err;
	}

	if (trayDumpUse == true) {
		if (gcTrayDumpBox->CheckDumpBoxSensor(trayDumpNo, INON, TIME10MS) == false) {
			TRACE(_T("[PWR] %s Head:%d TrayDump:%d Not Ready Before Z Down\n"), strFunc, HeadNo, trayDumpNo);
			Err = SendAlarm(ERR_TRAYDUMPBOX_NOT_READY(trayDumpNo), _T("TrayDumpBox Not Ready Before Z Down"));
			return Err;
		}
	}

	Limit limit = GetLimit(GetAxisIndexFromAliasName(strZAxis));
	if (limit.minus > Discard.z) {
		TRACE(_T("[PWR] DiscardOneBeforePicking Target position,%.3f is under minus limit,%.3f\n"), Discard.z, limit.minus);
		Discard.z = limit.minus + 1.0;
	}
	Err = StartPosWaitDelayedInposition(strZAxis, Ratio.z, TimeOut, Discard.z, InposZ, Ms, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforePicking StartPosWaitDelayedInposition Err:%d\n"), Err);
		return Err;
	}
	Err = SuctionOne(m_Gantry, HeadNo, false);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforePicking SuctionOne Err:%d\n"), Err);
		return Err;
	}

	if (trayDumpUse == true) {
		gcTrayDumpBox->IncreaseNowPocket(trayDumpNo);
	}

	ThreadSleep(TIME500MS);

	Err = MoveZStandy(m_Gantry, StandByZ, Ratio.z);
	//Err = StartAllZAxisWaitMotion(m_Gantry, StandByZ, Ratio.z, TIME5000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforePicking MoveZStandy Err:%d\n"), Err);
		return Err;
	}
	Err = WaitZStandy(m_Gantry, StandByZ);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforePicking WaitZStandy Err:%d\n"), Err);
		return Err;
	}

	return Err;
}

long CDiscard::DiscardAllBeforePicking(Ratio_XYRZ ratio) {
	if (IsAccTest() == true) {
		return NO_ERR;

	}
	double maxRatio = 0.5;
	if (ratio.xy > maxRatio) {
		ratio.xy = maxRatio;
	}
	if (ratio.r > maxRatio) {
		ratio.r = maxRatio;
	}
	if (ratio.z > maxRatio) {
		ratio.z = maxRatio;
	}
	long Err = NO_ERR, Gantry = FRONT_GANTRY, SuctionIONo = IO_NOUSE;
	UBYTE ucStatus = OUTOFF;
	for (long HeadNo = 0; HeadNo < GetZAxisCount(); ++HeadNo) {
		if (GetGlobalStatusError() == true) {
			TRACE(_T("[PWR] DiscardAllBeforePicking GetGlobalStatusError(%d)\n"), GetGlobalStatusError());
			Err = STOP_NOW;
			break;
		}
		if (GetMachineState() == STATE_STOPNOW) {
			TRACE(_T("[PWR] DiscardAllBeforePicking GetMachineState(%d)\n"), GetMachineState());
			Err = STOP_NOW;
			break;
		}
		SuctionIONo = GetSuctionIONo(Gantry, HeadNo + TBL_HEAD1);
		if (SuctionIONo != IO_NOUSE) {
			ucStatus = ReadOutputOne(SuctionIONo);
			if (gcPowerLog->IsShowRunLog() == true) {
				TRACE(_T("[PWR] DiscardAllBeforePicking HeadNo:%02d Suction:%d\n"), HeadNo + TBL_HEAD1, ucStatus);
			}
			if (ucStatus == OUTON || gcLastPickFront->GetHeadData(HeadNo + TBL_HEAD1).Exist == true) {
				if (gcLastPickFront->GetHeadData(HeadNo + TBL_HEAD1).Enable == true) {
					TRACE(_T("[PWR] DiscardAllBeforePicking Skip LastPick %s\n"), GetZAxisFromHeadNo(Gantry, HeadNo + TBL_HEAD1));

					Err = MoveZStandy(m_Gantry, GetRuntimeSafetyZ(Gantry), 0.3);
					if (Err != NO_ERR) {
						return Err;
					}

					Err = WaitZStandy(m_Gantry, GetRuntimeSafetyZ(Gantry));
					if (Err != NO_ERR) {
						return Err;
					}
				}
				else {
					TRACE(_T("[PWR] DiscardAllBeforePicking Start %s\n"), GetZAxisFromHeadNo(Gantry, HeadNo + TBL_HEAD1));

					Err = DiscardOneBeforePicking(HeadNo + TBL_HEAD1, ratio);
					if (Err != NO_ERR) {
						TRACE(_T("[PWR] DiscardOneBeforePicking Err:%d\n"), Err);
						return Err;
					}
				}
			}
		}
	}
	return Err;
}

long CDiscard::DiscardOneBeforeAlignChecking(long FeederNo, long HeadNo) {
	CString strFunc(__func__);

	long Err = NO_ERR, Ms = TIME100MS, TimeOut = TIME5000MS, PickRetry = 0, NozzleNo = 0;
	double InposXY = 0.1, InposR = 1.000, InposZ = 0.050;
	Point_XY pt;
	Ratio_XYRZ Ratio;
	Point_XYRZ Discard;
	CString strRAxis, strZAxis;
	//NOZZLE Nozzle = gcStep->GetNozzle(FeederNo);
	ULONGLONG GetTime = _time_get(), Elapsed = 0;
	ZeroMemory(&Discard, sizeof(Discard));
	Discard = gcStep->GetDiscardPoint(FeederNo);
	strRAxis = GetRAxisFromHeadNo(m_Gantry, HeadNo);
	strZAxis = GetZAxisFromHeadNo(m_Gantry, HeadNo);
	Ratio = gcStep->GetRatioFromFdNo(FeederNo);
	PickRetry = gcStep->GetPickRetryFromFdNo(FeederNo);

	long trayDumpNo = 0;
	bool trayDumpUse = false;

	if (gcTrayDumpBox->GetDumpNoFromZAxis(strZAxis, &trayDumpNo) == true) {
		trayDumpUse = true;

		Err = gcTrayDumpBox->CheckDumpBoxReady(strZAxis, &Discard);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR] %s CheckDumpBoxReady Err:%d\n"), strFunc, Err);
			return Err;
		}
	}

	pt.x = Discard.x;
	pt.y = Discard.y;
	NozzleNo = GetGlobalNozzleNo(HeadNo);
	NOZZLE Nozzle = GetGlobalNozzleInformation(NozzleNo);
	GetTime = _time_get();
	double StandByZ = GetStandByZ(m_Gantry);
	Err = WaitAllZIdle(FRONT_GANTRY, TIME5000MS);
	if (_time_elapsed(GetTime) > 0) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking WaitAllZIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
	}
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking WaitAllZIdle Err:%d\n"), Err);
		return Err;
	}
	//Err = MoveZStandy(m_Gantry, StandByZ, Ratio.z);
	//Err = StartAllZAxisWaitMotion(m_Gantry, StandByZ, Ratio.z, TIME5000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking MoveZStandy Err:%d\n"), Err);
		return Err;
	}
	//Err = WaitZStandy(m_Gantry, StandByZ);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking WaitZStandy Err:%d\n"), Err);
		return Err;
	}

	Err = MoveZSafetyPosition(Ratio.z);
	if (Err != NO_ERR) {
		TRACE("[PWR] DiscardOneBeforeAlignChecking MoveZSafetyPosition Err : %d\n", Err);
		return Err;
	}

	GetTime = _time_get();
	Err = WaitAllRIdle(FRONT_GANTRY, TIME5000MS);
	if (_time_elapsed(GetTime) > 0) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking WaitAllRIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
	}
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking WaitAllRIdle Err:%d\n"), Err);
		return Err;
	}

	if (trayDumpUse == true) {
		Err = StartPosWaitDelayedInposition(strRAxis, Ratio.r, TimeOut, Discard.r, InposR, Ms, true);
		if (Err != NO_ERR) {
			return Err;
		}
	}

	// 대형 자재 때문에 R축 구동 삭제.
	//Err = StartAllRAxisWaitMotion(m_Gantry, GetStandByR(m_Gantry), Ratio.r, TIME5000MS);
	//if (Err != NO_ERR)
	//{
	//	TRACE(_T("[PWR] DiscardOneBeforeAlignChecking StartAllRAxisWaitMotion Err:%d\n"), Err);
	//	return Err;
	//}

	GetTime = _time_get();
	Err = WaitGantryIdle(FRONT_GANTRY, TIME5000MS);
	if (_time_elapsed(GetTime) > 0) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking WaitGantryIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
	}
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking WaitGantryIdle Err:%d\n"), Err);
		return Err;
	}

	Err = LinearIntplPosWaitMotion(m_Gantry, HeadNo, pt, Ratio.xy, TIME5000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking LinearIntplPosWaitMotion Err:%d\n"), Err);
		return Err;
	}

	if (trayDumpUse == true) {
		if (gcTrayDumpBox->CheckDumpBoxSensor(trayDumpNo, INON, TIME10MS) == false) {
			TRACE(_T("[PWR] %s Head:%d TrayDump:%d Not Ready Before Z Down\n"), strFunc, HeadNo, trayDumpNo);
			Err = SendAlarm(ERR_TRAYDUMPBOX_NOT_READY(trayDumpNo), _T("TrayDumpBox Not Ready Before Z Down"));
			return Err;
		}
	}

	//Err = StartPosWaitDelayedInposition(strRAxis, Ratio.r, TimeOut, Discard.r, InposR, Ms, true);
	//if (Err != NO_ERR)
	//{
	//	TRACE(_T("[PWR] DiscardOneBeforeAlignChecking StartPosWaitDelayedInposition Err:%d\n"), Err);
	//	return Err;
	//}
	Discard.z = Discard.z - Nozzle.TipHeight + Nozzle.PusherHeight;
	TRACE(_T("[PWR] DiscardOneBeforeAlignChecking TipHeight:%.3f PusherHeight:%.3f Target:%.3f\n"),
		Nozzle.TipHeight, Nozzle.PusherHeight, Discard.z);
	Limit limit = GetLimit(GetAxisIndexFromAliasName(strZAxis));
	if (limit.minus > Discard.z) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking Target position,%.3f is under minus limit,%.3f\n"), Discard.z, limit.minus);
		Discard.z = limit.minus + 1.0;
	}
	Err = StartPosWaitDelayedInposition(strZAxis, Ratio.z, TimeOut, Discard.z, InposZ, Ms, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking StartPosWaitDelayedInposition Err:%d\n"), Err);
		return Err;
	}
	Err = SuctionOne(m_Gantry, HeadNo, false);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking SuctionOne Err:%d\n"), Err);
		return Err;
	}

	if (trayDumpUse == true) {
		gcTrayDumpBox->IncreaseNowPocket(trayDumpNo);
	}

	ThreadSleep(TIME500MS);
	if (GetProdRunMode() == RUN_REAL) {
		if (GetReadyTimeOutEmpty(FeederNo) == 1) {
			if (GetFeederEmptyDisplay(FeederNo) == false) {
				SetFeederEmptyDisplay(FeederNo, true);
				SendEmpty(FeederNo, EMPTY_READY_TIMEOUT, _T("Ready IO TimeOut"));
			}
			SetSendEmpty(FeederNo, true);
		}
	}
	Err = StartPosWaitDelayedInposition(strZAxis, Ratio.z, TimeOut, GetStandByZ(FRONT_GANTRY), InposZ, Ms, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneBeforeAlignChecking StartPosWaitDelayedInposition Err:%d\n"), Err);
		return Err;
	}
	return Err;
}

long CDiscard::DiscardAllBeforeAlignChecking() {
	if (IsAccTest() == true) {
		return NO_ERR;

	}

	long Err = NO_ERR, FeederNo = 0, HeadNo = 0;
	TRACE(_T("[PWR] DiscardAllBeforeAlignChecking MaxInsertOrder:%d\n"), GetMaxInsertOrder());
	for (long insertOrd = 0; insertOrd < GetMaxInsertOrder(); ++insertOrd) {
		if (GetGlobalStatusError() == true) {
			TRACE(_T("[PWR] DiscardAllBeforeAlignChecking GetGlobalStatusError(%d)\n"), GetGlobalStatusError());
			Err = STOP_NOW;
			break;
		}
		if (GetMachineState() == STATE_STOPNOW) {
			TRACE(_T("[PWR] DiscardAllBeforeAlignChecking GetMachineState(%d)\n"), GetMachineState());
			Err = STOP_NOW;
			break;
		}
		HeadNo = GetHeadNoFromInsertOrder(insertOrd + 1);
		FeederNo = GetFdNoFromInsertOrder(insertOrd + 1);
		TRACE(_T("[PWR] DiscardAllBeforeAlignChecking FdNo:%d HdNo:%d\n"), FeederNo, HeadNo);
		if (GetReadyTimeOutEmptyByHeadNo(HeadNo) == 1) {
			Err = DiscardOneBeforeAlignChecking(FeederNo, HeadNo);
			if (Err != NO_ERR) {
				TRACE(_T("[PWR] DiscardAllBeforeAlignChecking HeadNo:%d FeederNo:%d Err:%d\n"), HeadNo, FeederNo, Err);
				break;
			}
		}
	}

	//Err = AllBeforeAlignChecking();

	return Err;
}

//long CDiscard::DiscardOneAfterAlignChecking(long FeederNo, long HeadNo)
//{
//	if (IsAccTest() == true)
//	{
//		return NO_ERR;
//
//	}
//
//	long Err = NO_ERR, Ms = TIME100MS, TimeOut = TIME5000MS, PickRetry = 0, NozzleNo = 0;
//	double InposXY = 0.1, InposR = 1.000, InposZ = 0.050;
//	Point_XY pt;
//	Ratio_XYRZ Ratio;
//	Point_XYRZ Discard;
//	CString strRAxis, strZAxis;
//	NOZZLE Nozzle = gcStep->GetNozzle(FeederNo);
//	ULONGLONG GetTime = _time_get(), Elapsed = 0;
//	NozzleNo = GetGlobalNozzleNo(HeadNo);
//	NOZZLE Nozzle = GetGlobalNozzleInformation(NozzleNo);
//	ZeroMemory(&Discard, sizeof(Discard));
//	Discard = gcStep->GetDiscardPoint(FeederNo);
//	strRAxis = GetRAxisFromHeadNo(m_Gantry, HeadNo);
//	strZAxis = GetZAxisFromHeadNo(m_Gantry, HeadNo);
//	Ratio = gcStep->GetRatioFromFdNo(FeederNo);
//	PickRetry = gcStep->GetPickRetryFromFdNo(FeederNo);
//	pt.x = Discard.x;
//	pt.y = Discard.y;
//	double StandByZ = GetStandByZ(m_Gantry);
//	GetTime = _time_get();
//	Err = WaitAllZIdle(FRONT_GANTRY, TIME5000MS);
//	if (_time_elapsed(GetTime) > 0)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking WaitAllZIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
//	}
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking WaitAllZIdle Err:%d\n"), Err);
//		return Err;
//	}
//	Err = StartAllZAxisWaitMotion(m_Gantry, StandByZ, Ratio.z, TIME5000MS);
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking StartAllZAxisWaitMotion Err:%d\n"), Err);
//		return Err;
//	}
//	Err = MoveZStandy(m_Gantry, StandByZ, Ratio.z);
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking MoveZStandy Err:%d\n"), Err);
//		return Err;
//	}
//	Err = WaitZStandy(m_Gantry, StandByZ);
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking WaitZStandy Err:%d\n"), Err);
//		return Err;
//	}
//	GetTime = _time_get();
//	Err = WaitAllRIdle(FRONT_GANTRY, TIME5000MS);
//	if (_time_elapsed(GetTime) > 0)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking WaitAllRIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
//	}
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking WaitAllRIdle Err:%d\n"), Err);
//		return Err;
//	}
//
//	 대형 자재 때문에 R축 구동 삭제.
//	Err = StartAllRAxisWaitMotion(m_Gantry, GetStandByR(m_Gantry), Ratio.r, TIME5000MS);
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking StartAllRAxisWaitMotion Err:%d\n"), Err);
//		return Err;
//	}
//
//	GetTime = _time_get();
//	Err = WaitGantryIdle(FRONT_GANTRY, TIME5000MS);
//	if (_time_elapsed(GetTime) > 0)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking WaitGantryIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
//	}
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking WaitGantryIdle Err:%d\n"), Err);
//		return Err;
//	}
//	
//	Err = LinearIntplPosWaitMotion(m_Gantry, HeadNo, pt, Ratio.xy, TIME5000MS);
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking LinearIntplPosWaitMotion Err:%d\n"), Err);
//		return Err;
//	}
//	Err = StartPosWaitDelayedInposition(strRAxis, Ratio.r, TimeOut, Discard.r, InposR, Ms, true);
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking StartPosWaitDelayedInposition Err:%d\n"), Err);
//		return Err;
//	}
//	Discard.z = Discard.z - Nozzle.TipHeight + Nozzle.PusherHeight;
//	TRACE(_T("[PWR] DiscardOneAfterAlignChecking TipHeight:%.3f PusherHeight:%.3f Target:%.3f\n"),
//		Nozzle.TipHeight, Nozzle.PusherHeight, Discard.z);
//	Limit limit = GetLimit(GetAxisIndexFromAliasName(strZAxis));
//	if (limit.minus > Discard.z)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking Target position,%.3f is under minus limit,%.3f\n"), Discard.z, limit.minus);
//		Discard.z = limit.minus + 1.0;
//	}
//	Err = StartPosWaitDelayedInposition(strZAxis, Ratio.z, TimeOut, Discard.z, InposZ, Ms, true);
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking StartPosWaitDelayedInposition Err:%d\n"), Err);
//		return Err;
//	}
//
//	SendDiscardStatics(FeederNo, HeadNo);
//
//	Err = SuctionOne(m_Gantry, HeadNo, false);
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking SuctionOne Err:%d\n"), Err);
//		return Err;
//	}
//	ThreadSleep(TIME500MS);
//	if (GetProdRunMode() == RUN_REAL)
//	{
//		if (GetReadyTimeOutEmpty(FeederNo) == 1)
//		{
//			if (GetFeederEmptyDisplay(FeederNo) == false)
//			{
//				SetFeederEmptyDisplay(FeederNo, true);
//				SendEmpty(FeederNo, EMPTY_READY_TIMEOUT, _T("Ready IO TimeOut"));
//			}
//			SetSendEmpty(FeederNo, true);
//		}
//		else if (GetVisionErrorEmpty(FeederNo) > PickRetry)
//		{
//			if (GetFeederEmptyDisplay(FeederNo) == false)
//			{
//				SetFeederEmptyDisplay(FeederNo, true);
//				SendEmpty(FeederNo, EMPTY_PICKRETRY_VISERROR, _T("Over Pick Retry"));
//			}
//			SetSendEmpty(FeederNo, true);
//		}
//	}
//	Err = StartPosWaitDelayedInposition(strZAxis, Ratio.z, TimeOut, GetStandByZ(FRONT_GANTRY), InposZ, Ms, true);
//	if (Err != NO_ERR)
//	{
//		TRACE(_T("[PWR] DiscardOneAfterAlignChecking StartPosWaitDelayedInposition Err:%d\n"), Err);
//		return Err;
//	}
//	return Err;
//}
//
//long CDiscard::DiscardAllAfterAlignChecking()
//{
//	if (IsAccTest() == true)
//	{
//		return NO_ERR;
//
//	}
//
//	long Err = NO_ERR, FeederNo = 0, HeadNo = 0;
//	for (long insertOrd = 0; insertOrd < GetMaxInsertOrder(); ++insertOrd)
//	{
//		if (GetGlobalStatusError() == true)
//		{
//			TRACE(_T("[PWR] DiscardAllAfterAlignChecking GetGlobalStatusError(%d)\n"), GetGlobalStatusError());
//			Err = STOP_NOW;
//			break;
//		}
//		if (GetMachineState() == STATE_STOPNOW)
//		{
//			TRACE(_T("[PWR] DiscardAllAfterAlignChecking GetMachineState(%d)\n"), GetMachineState());
//			Err = STOP_NOW;
//			break;
//		}
//		HeadNo = GetHeadNoFromInsertOrder(insertOrd + 1);
//		FeederNo = GetFdNoFromInsertOrder(insertOrd + 1);
//		if (GetVisionErrorEmpty(FeederNo) > 0 || GetReadyTimeOutEmptyByHeadNo(HeadNo) == 1)
//		{
//			Err = DiscardOneAfterAlignChecking(FeederNo, HeadNo);
//			if (Err != NO_ERR)
//			{
//				TRACE(_T("[PWR] DiscardAllAfterAlignChecking HeadNo:%d FeederNo:%d Err:%d\n"), HeadNo, FeederNo, Err);
//				break;
//			}
//		}
//	}
//
//
//
//	return Err;
//}

long CDiscard::DiscardOneAfterInserting(long FeederNo, long HeadNo) {
	if (IsAccTest() == true) {
		return NO_ERR;

	}

	CString strFunc(__func__);

	long Err = NO_ERR, Ms = TIME100MS, TimeOut = TIME5000MS, PickRetry = 0, NozzleNo = 0;
	double InposXY = 0.5, InposR = 1.000, InposZ = 0.050, MaxComponentHeight = 30.0;
	long method = gcStep->GetDiscardMethod(FeederNo);
	long feederType = gcStep->GetFeederType(FeederNo);
	DISCARD_PICK DiscardToPick;
	bool discardToPickTTF = false;
	bool discardToSingleTrayFeeder = false;
	bool discardToTwinTrayFeeder = false;

	Point_XY pt;
	Ratio_XYRZ Ratio;
	Point_XYRZ Discard;
	CString strRAxis, strZAxis;
	//NOZZLE Nozzle = gcStep->GetNozzle(FeederNo);
	ULONGLONG GetTime = _time_get(), Elapsed = 0;
	ZeroMemory(&Discard, sizeof(Discard));
	NozzleNo = GetGlobalNozzleNo(HeadNo);
	NOZZLE Nozzle = GetGlobalNozzleInformation(NozzleNo);
	Discard = gcStep->GetDiscardPoint(FeederNo);
	strRAxis = GetRAxisFromHeadNo(m_Gantry, HeadNo);
	strZAxis = GetZAxisFromHeadNo(m_Gantry, HeadNo);
	Ratio = gcStep->GetRatioFromFdNo(FeederNo);
	PickRetry = gcStep->GetPickRetryFromFdNo(FeederNo);
	MaxComponentHeight = gcStep->GetMaxComponentHeight();
	double StandByZ = GetStandByZ(m_Gantry) - MaxComponentHeight;
	TRACE(_T("[PWR] DiscardOneAfterInserting FeederNo:%d HeadNo:%d Ratio XY:%.1f R:%.1f Z:%.1f\n"),
		FeederNo, HeadNo, Ratio.xy, Ratio.r, Ratio.z);

	long trayDumpNo = 0;
	bool trayDumpUse = false;
	TTFRunMessage TTFCurrMsg;

	if (gcTrayDumpBox->GetDumpNoFromZAxis(strZAxis, &trayDumpNo) == true) {
		trayDumpUse = true;

		Err = gcTrayDumpBox->CheckDumpBoxReady(strZAxis, &Discard);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR] %s CheckDumpBoxReady Err:%d\n"), strFunc, Err);
			return Err;
		}
	}

	pt.x = Discard.x;
	pt.y = Discard.y;

	DiscardToPick.FeederNo = 0;
	DiscardToPick.pt = Discard;
	long palletNo = 0;
	if (method == 0 && gcStep->GetDiscardToPick(HeadNo, &DiscardToPick) == true) {
		if (IsPTFSS24DL(feederType) == true) {
			discardToPickTTF = true;
			pt.x = DiscardToPick.pt.x;
			pt.y = DiscardToPick.pt.y;
			Discard.r = DiscardToPick.pt.r;
			Discard.z = DiscardToPick.pt.z - 1.0;
			palletNo = gcStep->GetPalletNoFromFeederNo(DiscardToPick.FeederNo);

			TRACE(_T("[PWR] DiscardOneAfterInserting DiscardTTF Hd:%d Fd:%d\n"), HeadNo, FeederNo);
		}
		if (feederType == TYPE_SINGLE_TRAY_FEEDER) {
			discardToSingleTrayFeeder = true;
			pt.x = DiscardToPick.pt.x;
			pt.y = DiscardToPick.pt.y;
			Discard.r = DiscardToPick.pt.r;
			Discard.z = DiscardToPick.pt.z - 1.0;
			palletNo = gcStep->GetPalletNoFromFeederNo(DiscardToPick.FeederNo);

			TRACE(_T("[PWR] DiscardOneAfterInserting DiscardSTF Hd:%d Fd:%d\n"), HeadNo, FeederNo);
		}
		if (IsTwinTrayFeeder(feederType) == true) {
			discardToTwinTrayFeeder = true;
			pt.x = DiscardToPick.pt.x;
			pt.y = DiscardToPick.pt.y;
			Discard.r = DiscardToPick.pt.r;
			Discard.z = DiscardToPick.pt.z - 1.0;
			palletNo = gcStep->GetPalletNoFromFeederNo(DiscardToPick.FeederNo);

			TRACE(_T("[PWR] DiscardOneAfterInserting DiscardTTF Hd:%d Fd:%d\n"), HeadNo, FeederNo);
			if (palletNo == 0 && GetReadyTimeOutEmptyByHeadNo(HeadNo) == 1) {
				TRACE(_T("[PWR][NEW TTF] DiscardOneAfterInserting DiscardTTF, No PickUpOrder Skip Discard, Hd:%d Fd:%d\n"), HeadNo, FeederNo);
				return Err;
			}
		}
	}

	GetTime = _time_get();
	Err = WaitAllZIdle(FRONT_GANTRY, TIME5000MS);
	TRACE(_T("[PWR] DiscardOneAfterInserting WaitAllZIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneAfterInserting WaitAllZIdle Err:%d\n"), Err);
		return Err;
	}
	//Err = StartAllZAxisWaitMotion(m_Gantry, StandByZ, Ratio.z, TIME5000MS);
	//if (Err != NO_ERR)
	//{
	//	TRACE(_T("[PWR] DiscardOneAfterInserting StartAllZAxisWaitMotion Err:%d\n"), Err);
	//	return Err;
	//}

	//Err = MoveZStandy(m_Gantry, StandByZ, Ratio.z);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneAfterInserting MoveZStandy Err:%d\n"), Err);
		return Err;
	}
	//Err = WaitZStandy(m_Gantry, StandByZ);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneAfterInserting WaitZStandy Err:%d\n"), Err);
		return Err;
	}

	Err = MoveZSafetyPosition(Ratio.z);
	if (Err != NO_ERR) {
		TRACE("[PWR] DiscardOneAfterInserting MoveZSafetyPosition Err : %d\n", Err);
		return Err;
	}

	GetTime = _time_get();
	Err = WaitAllRIdle(FRONT_GANTRY, TIME5000MS);
	TRACE(_T("[PWR] DiscardOneAfterInserting WaitAllRIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneAfterInserting WaitAllRIdle Err:%d\n"), Err);
		return Err;
	}

	if (trayDumpUse == true) {
		Err = StartPosWaitDelayedInposition(strRAxis, Ratio.r, TimeOut, Discard.r, InposR, Ms, true);
		if (Err != NO_ERR) {
			return Err;
		}
	}

	// 대형 자재 때문에 R축 구동 삭제.
	//Err = StartAllRAxisWaitMotion(m_Gantry, GetStandByR(m_Gantry), Ratio.r, TIME5000MS);
	//if (Err != NO_ERR)
	//{
	//	TRACE(_T("[PWR] DiscardOneAfterInserting StartAllRAxisWaitMotion Err:%d\n"), Err);
	//	return Err;
	//}

	if (discardToPickTTF == true) {
		gcPTFSS24DL->RunPalletPull(palletNo, false, TIME100MS);
	}
	else if (discardToSingleTrayFeeder == true) {
		SingleTrayFeeder::GetInstance().PullPallet(palletNo, false, false);
	}
	else if (discardToTwinTrayFeeder == true && IsTwinTrayFeeder(feederType) == true) {
		if (GetTTFUse() == true && CTTF) {
			TTFCurrMsg = CTTF->requestTTFPallet(feederType, FeederNo, palletNo);
		}
		else {
			Err = TTF_SUPPLY_TIMEOUT(feederType);
			discardToPickTTF = false;
		}
	}

	GetTime = _time_get();
	Err = WaitGantryIdle(FRONT_GANTRY, TIME5000MS);
	TRACE(_T("[PWR] DiscardOneAfterInserting WaitGantryIdle Elasped:%d[ms]"), _time_elapsed(GetTime));
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneAfterInserting WaitGantryIdle Err:%d\n"), Err);
		return Err;
	}
	Err = LinearIntplPosWaitMotion(m_Gantry, HeadNo, pt, Ratio.xy, TIME5000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneAfterInserting LinearIntplPosWaitDelayedPosSet Err:%d\n"), Err);
		return Err;
	}

	if (trayDumpUse == true) {
		if (gcTrayDumpBox->CheckDumpBoxSensor(trayDumpNo, INON, TIME10MS) == false) {
			TRACE(_T("[PWR] %s Head:%d TrayDump:%d Not Ready Before Z Down\n"), strFunc, HeadNo, trayDumpNo);
			Err = SendAlarm(ERR_TRAYDUMPBOX_NOT_READY(trayDumpNo), _T("TrayDumpBox Not Ready Before Z Down"));
			return Err;
		}
	}

	//Err = StartPosWaitDelayedInposition(strRAxis, Ratio.r, TimeOut, Discard.r, InposR, Ms, true);
	//if (Err != NO_ERR)
	//{
	//	TRACE(_T("[PWR] DiscardOneAfterInserting StartPosWaitDelayedInposition Err:%d\n"), Err);
	//	return Err;
	//}
	if (discardToPickTTF == true) {
		bool waitNormalToRun = false;
		long reply = PTFSS24DL_REPLY_TIMEOUT;

		if (IsPTFSS24DL(feederType) == true && gcPTFSS24DL->RunPalletPull(palletNo, true, TIME20000MS) != palletNo) {
			Err = SendAlarm(PTFSS24DL_ERR_SUPPLY, _T("TF Supply Error"));
			return Err;
		}
	}
	else if (discardToSingleTrayFeeder == true) {
		int err;
		SingleTrayFeeder::GetInstance().PullPallet(err, palletNo, false, true);

		if (err != 0) {
			TRACE(_T("[PWR] DiscardOneAfterInserting SingleTrayFeeder PullPallet err(%d)\n"), err);
			return STOP_NOW;//이거 수정해야되나?
		}

		Err = StartPosWaitDelayedInposition(strZAxis, Ratio.z, TimeOut, Discard.z, InposZ, Ms, true);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR] DiscardOneAfterInserting StartPosWaitDelayedInposition Err:%d\n"), Err);
			return Err;
		}
	}
	else if (discardToTwinTrayFeeder == true) {
		if (IsTwinTrayFeeder(feederType) == true) {
			Err = CTTF->waitTTFPallet(feederType, TTFCurrMsg);
			if (Err != NO_ERR) {
				SendAlarm(Err, _T("TTF Pallet Supply TimeOut"));
				return Err;
			}
		}
		Err = StartPosWaitDelayedInposition(strZAxis, Ratio.z, TimeOut, Discard.z, InposZ, Ms, true);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR] DiscardOneAfterInserting StartPosWaitDelayedInposition Err:%d\n"), Err);
			return Err;
		}
	}
	else {
		Discard.z = Discard.z - Nozzle.TipHeight + Nozzle.PusherHeight;
		TRACE(_T("[PWR] DiscardOneAfterInserting TipHeight:%.3f PusherHeight:%.3f Target:%.3f\n"),
			Nozzle.TipHeight, Nozzle.PusherHeight, Discard.z);
		Limit limit = GetLimit(GetAxisIndexFromAliasName(strZAxis));
		if (limit.minus > Discard.z) {
			TRACE(_T("[PWR] DiscardOneAfterInserting Target position,%.3f is under minus limit,%.3f\n"), Discard.z, limit.minus);
			Discard.z = limit.minus + 1.0;
		}
		Err = StartPosWaitDelayedInposition(strZAxis, Ratio.z, TimeOut, Discard.z, InposZ, Ms, true);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR] DiscardOneAfterInserting StartPosWaitDelayedInposition Err:%d\n"), Err);
			return Err;
		}
	}


	SendDiscardStatics(FeederNo, HeadNo);

	Err = SuctionOne(m_Gantry, HeadNo, false);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneAfterInserting SuctionOne Err:%d\n"), Err);
		return Err;
	}

	if (trayDumpUse == true) {
		gcTrayDumpBox->IncreaseNowPocket(trayDumpNo);
	}

	ThreadSleep(TIME500MS);
	if (GetProdRunMode() == RUN_REAL) {
		if (GetReadyTimeOutEmpty(FeederNo) == 1) {
			if (GetFeederEmptyDisplay(FeederNo) == false) {
				SetFeederEmptyDisplay(FeederNo, true);
				SendEmpty(FeederNo, EMPTY_READY_TIMEOUT, _T("Ready IO TimeOut"));
			}
			SetSendEmpty(FeederNo, true);
		}
		else if (GetVisionErrorEmpty(FeederNo) > PickRetry) {
			if (GetFeederEmptyDisplay(FeederNo) == false) {
				SetFeederEmptyDisplay(FeederNo, true);
				SendEmpty(FeederNo, EMPTY_PICKRETRY_VISERROR, _T("Over Pick Retry"));
			}
			SetSendEmpty(FeederNo, true);

			if (gcStep->GetFeederType(FeederNo) == TYPE_SINGLE_TRAY_FEEDER) {
				TRACE("[PWR] CDiscard Over Pick Retry -> SingleTrayFeeder AUTO_SET_PALLET_EMPTY");
				const long palletNumber = gcStep->GetPalletNoFromFeederNo(FeederNo);//1~40.
				SingleTrayFeeder::GetInstance().TreatMessage(STFCommand::AUTO_SET_PALLET_EMPTY, palletNumber - 1);//0~39로 전달.
			}
		}
	}
	Err = StartPosWaitDelayedInposition(strZAxis, Ratio.z, TimeOut, GetStandByZ(FRONT_GANTRY), InposZ, Ms, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] DiscardOneAfterInserting StartPosWaitDelayedInposition Err:%d\n"), Err);
		return Err;
	}
	return Err;
}

long CDiscard::DiscardAllAfterInserting() {
	if (IsAccTest() == true) {
		return NO_ERR;

	}

	long Err = NO_ERR, FeederNo = 0, HeadNo = 0;
	for (long insertOrd = 0; insertOrd < GetMaxInsertOrder(); ++insertOrd) {
		if (GetGlobalStatusError() == true) {
			TRACE(_T("[PWR] DiscardAllAfterInserting GetGlobalStatusError(%d)\n"), GetGlobalStatusError());
			Err = STOP_NOW;
			break;
		}
		if (GetMachineState() == STATE_STOPNOW) {
			TRACE(_T("[PWR] DiscardAllAfterInserting GetMachineState(%d)\n"), GetMachineState());
			Err = STOP_NOW;
			break;
		}
		HeadNo = GetHeadNoFromInsertOrder(insertOrd + 1);
		FeederNo = GetFdNoFromInsertOrder(insertOrd + 1);
		TRACE(_T("[PWR] DiscardAllAfterInserting(%d) Hd:%d Fd:%d GetVisionErrorEmptyByFeeder:%d GetReadyTimeOutEmptyByHeadNo:%d GetVisionErrorByInsertOrd:%d\n"),
			insertOrd, HeadNo, FeederNo, GetVisionErrorEmpty(FeederNo), GetReadyTimeOutEmptyByHeadNo(HeadNo), GetVisionError(insertOrd + 1));
		if (GetReadyTimeOutEmptyByHeadNo(HeadNo) == 1 || GetVisionError(insertOrd + 1) == 1) {
			//gcLastPickFront->ClearHeadData(HeadNo);
			Err = DiscardOneAfterInserting(FeederNo, HeadNo);
			if (Err != NO_ERR) {
				TRACE(_T("[PWR] DiscardAllAfterInserting HeadNo:%d FeederNo:%d Err:%d\n"), HeadNo, FeederNo, Err);
				break;
			}
		}

		SuctionOne(FRONT_GANTRY, HeadNo, false);
	}
	return Err;
}

long CDiscard::GetVisionError(long insertOrd) {
	long VisionError = 0;
	VisionError = gcStep->GetVisionError(insertOrd);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetVisionError insertOrd:%d VisionError:%d\n"), insertOrd, VisionError);
	}
	return VisionError;
}

//void CDiscard::PartDropLedOn(long CamTable)
//{
//	if (gcReadJobFile->GetPartDrop().Use == false) return;
//
//	MODULE_LED led = gcReadJobFile->GetPartDrop().led;
//
//	if (CamTable == FRONT_GANTRY)
//	{
//		gLedOn(CAM1, led.Top, led.Mid, led.Bot);
//		gLedOn(CAM2, led.Top, led.Mid, led.Bot);
//	}
//	else
//	{
//		gLedOn(RCAM1, led.Top, led.Mid, led.Bot);
//		gLedOn(RCAM2, led.Top, led.Mid, led.Bot);
//	}
//
//	TRACE(_T("[PWR] PartDropLedOn(%d) Led:%d,%d,%d\n"), CamTable, led.Top, led.Mid, led.Bot);
//}
//
//void CDiscard::PartDropProcess(long CamTable)
//{
//	if (gcReadJobFile->GetPartDrop().Use == false) return;
//
//	PowerThreadMessage* msgSend = new PowerThreadMessage();
//	ThreadId_t id;
//	msgSend->SetThreadMsg(_T("0"));
//	msgSend->SetThreadSubMsg(0, 0, 0);
//	if (gcCamDropCheck[CamTable])
//	{
//		gcCamDropCheck[CamTable]->InitDropResult();
//
//		gcCamDropCheck[CamTable]->GetId(&id);
//		msgSend->SetID(id);
//		if (gcCamDropCheck[CamTable]->PingThread(TIME1MS))
//		{
//			gcCamDropCheck[CamTable]->Event((LPVOID)msgSend);
//			TRACE(_T("[PWR] PartDropProcess(%d) Send ProcessMsg\n"), CamTable);
//		}
//	}
//}
//
//long CDiscard::PartDropGetResult(long CamTable)
//{
//	if (gcReadJobFile->GetPartDrop().Use == false) return NO_ERR;
//
//	ULONGLONG time = _time_get();
//	long result = NO_ERR;
//	long timeOut = TIME1000MS;
//
//	while (1)
//	{
//		if (_time_elapsed(time) > timeOut)
//		{
//			TRACE(_T("[PWR] PartDropGetResult(%d) TimeOut\n"), CamTable);
//
//			return FCAMERA_DROP_ERROR + CamTable;
//		}
//
//		if (gcCamDropCheck[CamTable]->GetDropResult(&result) == true)
//		{
//			TRACE(_T("[PWR] PartDropGetResult(%d) Result:%d WaitTime:%d\n"), CamTable, result, _time_elapsed(time));
//
//			return result;
//		}
//
//		ThreadSleep(TIME1MS);
//	}
//
//	return NO_ERR;
//}

//long CDiscard::PartDropCheckRear()
//{
//	long Gantry = FRONT_GANTRY;
//	long Err = NO_ERR;
//	double ratio = 1.0;
//	long Stage = gcStep->GetRecogTableBy1stInsertOrder();
//	
//	if (gcReadJobFile->GetPartDrop().Use == false) return NO_ERR;
//	if (Stage != REAR_STAGE) return NO_ERR;
//
//	TRACE(_T("[PWR] Discard PartDropCheckRear start\n"));
//
//	gPartDropLedOn(Stage);
//	STANDBY standbyPt = gcReadJobFile->GetStandyBy();
//
//	Err = MoveZStandy(Gantry, standbyPt.pt.z, ratio);
//	if (Err != NO_ERR)
//	{
//		return Err;
//	}
//
//	Point_XY ptXY;
//	ptXY.x = standbyPt.pt.x;
//	ptXY.y = standbyPt.pt.y;
//
//	Err = MoveStandByXY(Gantry, FHCAM, ptXY, ratio, TIME5000MS);
//	if (Err != NO_ERR)
//	{
//		return Err;
//	}
//
//	gPartDropProcess(Stage);
//
//	Err = gPartDropGetResult(Stage);
//	if (Err != NO_ERR)
//	{
//		Err = SendAlarm(Err, _T("Drop object on the camera"));
//		return Err;
//	}
//
//	return Err;
//}
void CDiscard::SetFeederEmptyDisplay(long FeederNo, bool set) {
	gcStep->SetFeederEmptyDisplay(FeederNo, set);
}

bool CDiscard::GetFeederEmptyDisplay(long FeederNo) {
	return gcStep->GetFeederEmptyDisplay(FeederNo);
}

void CDiscard::SendDiscardStatics(long FeederNo, long HeadNo) {
	long errCode = 0;
	long OutputIO = 0;
	long InsertOrder = 0;

	if (GetProdRunMode() != REAL_RUN) {
		return;
	}

	OutputIO = GetSuctionIONo(m_Gantry, HeadNo);

	if (ReadOutputOne(OutputIO) == OUTOFF) {
		TRACE(_T("[PWR] SendDiscardStatics Skip Suction. Ord:%d Fd:%d Head:%d ErrCode:%d\n"), InsertOrder, FeederNo, HeadNo, errCode);
		return;
	}


	for (InsertOrder = 1; InsertOrder <= GetMaxInsertOrder(); InsertOrder++) {
		if (GetHeadNoFromInsertOrder(InsertOrder) == HeadNo) {
			errCode = gGetRunVisionErrorCode(m_Gantry, InsertOrder - 1);

			if (errCode == 0 || errCode == 503) {
				TRACE(_T("[PWR] SendDiscardStatics Skip Errocode. Ord:%d Fd:%d Head:%d ErrCode:%d\n"), InsertOrder, FeederNo, HeadNo, errCode);
				return;
			}

			TRACE(_T("[PWR] SendDiscardStatics. Ord:%d Fd:%d Head:%d ErrCode:%d\n"), InsertOrder, FeederNo, HeadNo, errCode);
			SendToRunTimeDiscardStatistics(FeederNo, GetGlobalNozzleNo(HeadNo));
		}
	}

	return;
}

long CDiscard::DiscardAllNormalMode(Ratio_XYRZ ratio) {
	long Err = NO_ERR;
	long SuctionIONo = IO_NOUSE;

	for (long headNo = TBL_HEAD1; headNo <= TBL_HEAD6; headNo++) {
		SuctionIONo = GetSuctionIONo(m_Gantry, headNo);

		if (ReadOutputOne(SuctionIONo) == OUTON) {
			TRACE(_T("[PWR] DiscardAllNormalMode Head:%d\n"), headNo);

			Err = DiscardOneBeforePicking(headNo, ratio);
			if (Err != NO_ERR) {
				break;
			}
		}
	}

	return Err;
}

CTrayDumpBox* gcTrayDumpBox;
CTrayDumpBox::CTrayDumpBox() {
	for (long i = 0; i < 2; i++) {
		m_dumpbox[i].Use = false;
		//m_dumpbox[i].MaxPocket = 0;
		m_dumpbox[i].NowPocket = 0;
		m_dumpbox[i].AssignZAxis.clear();
		m_dumpbox[i].ExistSensorNo = IO_NOUSE;
		m_dumpbox[i].Refilled = false;
		ZeroMemory(m_dumpbox[i].trayInfo.pt, sizeof(m_dumpbox[i].trayInfo.pt));
	}

	m_Lock = CreateMutex(NULL, FALSE, NULL);
}

CTrayDumpBox::~CTrayDumpBox() {

}

bool CTrayDumpBox::IsInvalidDumpNo(long DumpNo) {
	if (DumpNo == 0 || DumpNo == 1) {
		return false;
	}
	return true;
}

bool CTrayDumpBox::IsInvalidPocketNo(long PocketNo) {
	if (PocketNo >= 0 && PocketNo < MAXPOCKETNO) {
		return false;
	}
	return true;
}

void CTrayDumpBox::SetBoxInfo(long DumpNo, DUMP_TRAY Data) {
	CString strFunc(__func__);
	CString strHead;

	if (IsInvalidDumpNo(DumpNo) == true) {
		TRACE(_T("[PWR] TrayDumpBox %s No:%d IsInvalidDumpNo\n"), strFunc, DumpNo);
		return;
	}

	m_dumpbox[DumpNo] = Data;

	for (size_t i = 0; i < m_dumpbox[DumpNo].AssignZAxis.size(); i++) {
		strHead.AppendFormat(_T(" %s"), (LPCTSTR)m_dumpbox[DumpNo].AssignZAxis.at(i));
	}

	TRACE(_T("[PWR] TrayDumpBox %s No:%d Use:%d TrayName:%s Max:%d Now:%d Sensor:%d Head:%s\n"),
		strFunc, DumpNo, m_dumpbox[DumpNo].Use, m_dumpbox[DumpNo].trayInfo.Name, m_dumpbox[DumpNo].trayInfo.MaxPocket, m_dumpbox[DumpNo].NowPocket, m_dumpbox[DumpNo].ExistSensorNo, strHead);

}

bool CTrayDumpBox::GetUseDump() {
	CString strFunc(__func__);

	if (m_dumpbox[0].AssignZAxis.size() > 0) {
		return true;
	}

	if (m_dumpbox[1].AssignZAxis.size() > 0) {
		return true;
	}

	return false;
}

bool CTrayDumpBox::GetDumpNoFromZAxis(CString strZAxis, long* DumpNo) {
	long dump;
	CString strAssignZAxis;

	for (dump = 0; dump < 2; dump++) {
		if (m_dumpbox[dump].Use == false) {
			continue;
		}

		for (size_t zaxis = 0; zaxis < m_dumpbox[dump].AssignZAxis.size(); zaxis++) {
			strAssignZAxis = m_dumpbox[dump].AssignZAxis.at(zaxis);
			if (strAssignZAxis.CompareNoCase(strZAxis) == 0) {
				*DumpNo = dump;
				return true;
			}
		}
	}

	return false;
}

void CTrayDumpBox::SetDumpNowPocket(long DumpNo, long PocketNo) {
	CString strFunc(__func__);

	if (IsInvalidDumpNo(DumpNo) == true) {
		TRACE(_T("[PWR] TrayDumpBox %s DumpNo:%d IsInvalidDumpNo\n"), strFunc, DumpNo);
		return;
	}

	Lock();
	if (m_dumpbox[DumpNo].NowPocket != PocketNo) {
		TRACE(_T("[PWR] TrayDumpBox %s No:%d Now:%d -> %d\n"), strFunc, DumpNo, m_dumpbox[DumpNo].NowPocket, PocketNo);
	}

	m_dumpbox[DumpNo].NowPocket = PocketNo;
	Unlock();

	return;
}

long CTrayDumpBox::GetDumpNowPocket(long DumpNo) {
	CString strFunc(__func__);
	long pocket = 0;
	if (IsInvalidDumpNo(DumpNo) == true) {
		TRACE(_T("[PWR] TrayDumpBox %s DumpNo:%d IsInvalidDumpNo\n"), strFunc, DumpNo);
		return MAXPOCKETNO;
	}

	Lock();
	pocket = m_dumpbox[DumpNo].NowPocket;
	Unlock();

	return pocket;
}

long CTrayDumpBox::GetDumpMaxPocket(long DumpNo) {
	CString strFunc(__func__);

	if (IsInvalidDumpNo(DumpNo) == true) {
		TRACE(_T("[PWR] TrayDumpBox %s DumpNo:%d IsInvalidDumpNo\n"), strFunc, DumpNo);
		return MAXPOCKETNO;
	}

	return m_dumpbox[DumpNo].trayInfo.MaxPocket;
}

Point_XYRZ CTrayDumpBox::GetDumpPosition(long DumpNo, long PocketNo) {
	CString strFunc(__func__);
	Point_XYRZ pt;
	pt.x = pt.y = pt.r = pt.z = 9999.9;

	if (IsInvalidDumpNo(DumpNo) == true) {
		TRACE(_T("[PWR] TrayDumpBox %s DumpNo:%d IsInvalidDumpNo\n"), strFunc, DumpNo);
		return pt;
	}

	if (IsInvalidPocketNo(PocketNo) == true) {
		TRACE(_T("[PWR] TrayDumpBox %s PocketNo:%d IsInvalidPocketNo\n"), strFunc, PocketNo);
		return pt;
	}
	pt = m_dumpbox[DumpNo].ptRef;

	pt.x = pt.x + m_dumpbox[DumpNo].trayInfo.pt[PocketNo].x;
	pt.y = pt.y + m_dumpbox[DumpNo].trayInfo.pt[PocketNo].y;

	return pt;
}

bool CTrayDumpBox::CheckDumpBoxSensor(long DumpNo, long OnOff, long time) {
	CString strFunc(__func__);

	if (IsInvalidDumpNo(DumpNo) == true) {
		TRACE(_T("[PWR] TrayDumpBox %s DumpNo:%d IsInvalidDumpNo\n"), strFunc, DumpNo);
		return false;
	}

	if (m_dumpbox[DumpNo].ExistSensorNo == IO_NOUSE) {
		return false;
	}

	//if (GetSimulLoading() == 1)
	//{

	//}
	//else if (GetGlobalSimulationMode() == true)
	//{
	//	return true;
	//}

	bool result = InputElapsedTimeOne(m_dumpbox[DumpNo].ExistSensorNo, OnOff, time);

	return result;
}

void CTrayDumpBox::SetRefilled(long DumpNo, bool set) {
	CString strFunc(__func__);

	if (IsInvalidDumpNo(DumpNo) == true) {
		TRACE(_T("[PWR] TrayDumpBox %s DumpNo:%d IsInvalidDumpNo\n"), strFunc, DumpNo);
		return;
	}

	if (m_dumpbox[DumpNo].Refilled != set) {
		TRACE(_T("[PWR] TrayDumpBox %s No:%d Refilled:%d -> %d\n"), strFunc, DumpNo, m_dumpbox[DumpNo].Refilled, set);
	}

	m_dumpbox[DumpNo].Refilled = set;
}

bool CTrayDumpBox::GetRefilled(long DumpNo) {
	CString strFunc(__func__);

	if (IsInvalidDumpNo(DumpNo) == true) {
		TRACE(_T("[PWR] TrayDumpBox %s DumpNo:%d IsInvalidDumpNo\n"), strFunc, DumpNo);
		return false;
	}

	return m_dumpbox[DumpNo].Refilled;
}

void CTrayDumpBox::ExeRefill(long DumpNo) {
	if (gcTrayDumpBox->GetRefilled(DumpNo) == true) {
		gcTrayDumpBox->SetDumpNowPocket(DumpNo, 0);
		gcTrayDumpBox->SetRefilled(DumpNo, false);
		SendTrayDumpBoxLastPocket(DumpNo, 0);
	}
}

void CTrayDumpBox::Lock() {
	SEM_LOCK(m_Lock, INFINITE);
}

void CTrayDumpBox::Unlock() {
	SEM_UNLOCK(m_Lock);
}

long CTrayDumpBox::CheckDumpBoxReady(CString strZAxis, Point_XYRZ* DiscardXYRZ) {
	CString strFunc(__func__);
	CString strMsg;

	long trayDumpNo = 0;
	long trayDumpMaxPocket = 0;
	long trayDumpNowPocket = 0;
	long Err = NO_ERR;
	long ErrSend = NO_ERR;
	long startRunMode = GetRunModeNoLog();

	if (gcTrayDumpBox->GetDumpNoFromZAxis(strZAxis, &trayDumpNo) == false) {
		return Err;
	}

	trayDumpMaxPocket = gcTrayDumpBox->GetDumpMaxPocket(trayDumpNo);

	while (true) {
		gcTrayDumpBox->ExeRefill(trayDumpNo);
		trayDumpNowPocket = gcTrayDumpBox->GetDumpNowPocket(trayDumpNo);

		if (gcTrayDumpBox->CheckDumpBoxSensor(trayDumpNo, INON, TIME2000MS) == false) {
			Err = ERR_TRAYDUMPBOX_NOT_READY(trayDumpNo);
		}
		else if (trayDumpNowPocket >= trayDumpMaxPocket) {
			Err = ERR_TRAYDUMPBOX_FULL(trayDumpNo);
		}
		else {
			Err = NO_ERR;
		}

		if (Err == NO_ERR) {
			*DiscardXYRZ = gcTrayDumpBox->GetDumpPosition(trayDumpNo, trayDumpNowPocket);
			TRACE(_T("[PWR] %s TrayDump:%d Now:%d XYRZ:%.3f, %.3f, %.3f, %.3f\n"),
				strFunc, trayDumpNo, trayDumpNowPocket, DiscardXYRZ->x, DiscardXYRZ->y, DiscardXYRZ->r, DiscardXYRZ->z);

			if (ErrSend != NO_ERR) {
				TowerLampRun();
				SendPopupClose();
			}
			break;
		}
		else {
			if (startRunMode == NORMAL_MODE) {
				TRACE(_T("[PWR] %s TrayDump:%d Wait Error\n"), strFunc, trayDumpNo);
				Err = SendAlarm(Err, _T("TrayDumpBox Error"));
				break;
			}

			if (GetGlobalStatusError() == true || GetMachineState() == STATE_STOPNOW || GetRunModeNoLog() == NORMAL_MODE) {
				TRACE(_T("[PWR] %s TrayDump:%d Wait StopNow\n"), strFunc, trayDumpNo);
				//Err = SendAlarm(Err, _T("TrayDumpBox Error"));
				break;
			}

			if (ErrSend != Err) {
				if (Err == ERR_TRAYDUMPBOX_NOT_READY(trayDumpNo)) {
					strMsg.Format(_T("Please check dump box. (No.%d)"), trayDumpNo + 1);
				}
				else if (Err == ERR_TRAYDUMPBOX_FULL(trayDumpNo)) {
					strMsg.Format(_T("Please empty dump box. (No.%d)"), trayDumpNo + 1);
				}

				SendPopupMessage(strMsg);
				TowerLampEmpty(Err);
				BuzzerOn(GetGlobalEmptyBuzzerTime());
				//SendAlarmOnlyBuzzer(Err, strMsg);
				ErrSend = Err;

			}
		}

		ThreadSleep(TIME10MS);
	}

	return Err;
}

void CTrayDumpBox::IncreaseNowPocket(long DumpNo) {
	long trayDumpNowPocket = GetDumpNowPocket(DumpNo);

	trayDumpNowPocket++;
	SetDumpNowPocket(DumpNo, trayDumpNowPocket);
	SendTrayDumpBoxLastPocket(DumpNo, trayDumpNowPocket);
}
