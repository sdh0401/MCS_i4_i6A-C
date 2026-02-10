#include "pch.h"
#include "CPick.h"
#include "AxisInformation.h"
#include "Vision.h"
#include "VisionData.h"
#include "CPowerCalibrationData.h"
#include "GlobalData.h"
#include "CPowerLog.h"
#include "CPowerConveyorControl.h"
#include "GlobalDefine.h"
#include "CSyncGantryConveyor.h"
#include "CFeeder.h"
//#include "ErrorCode.h"
#include "GlobalData.h"
#include "CAdvancedMotionFile.h"
#include "Trace.h"
#include "CStep.h"
#include "CReadJobFile.h"
#include "CCamDropCheck.h"
#include "CRecognitionDivide.h"
#include "CPTFSS24DL.h"
#include "CTurnUnit.h"
#include "CAutoNozzleChange.h"
#include "CClinching.h"
#include "SingleTrayFeeder.h"
#include "TwinTrayFeeder.h"


CPick* gcPick;
CPick::CPick(long Gantry) {
	m_Gantry = Gantry;
	m_MaxPickOrder = 0;
	m_ProdRunMode = RUN_REAL;
}

CPick::~CPick() {
}

void CPick::SetProdRunMode(long ProdRunMode) {
	m_ProdRunMode = ProdRunMode;
}

long CPick::GetProdRunMode() {
	return m_ProdRunMode;
}

long CPick::GetPickupHeadNo(long PickOrd) {
	long HeadNo = 0;
	HeadNo = gcStep->GetPickupHeadNo(PickOrd);
	return HeadNo;
}

long CPick::GetMaxPickOrder() {
	long RetMaxOrder = 0;
	RetMaxOrder = gcStep->GetMaxPickOrder();
	return RetMaxOrder;
}

void CPick::SetMaxPickOrder(long MaxPickOrd) {
	//if (MaxPickOrd > 0 && MaxPickOrd <= MAXUSEDHEADNO)
	//{
	//	m_MaxPickOrder = MaxPickOrd;
	//}
}

long CPick::GetFdNoFromPickOrder(long PickOrd) {
	long FdNo = 30;
	FdNo = gcStep->GetFdNoFromPickOrder(PickOrd);
	return FdNo;
}

long CPick::GetPickDelayFromFdNo(long FdNo) {
	long PickDelay;
	PickDelay = gcStep->GetPickDelayFromFdNo(FdNo);
	return PickDelay;
}

Ratio_XYRZ CPick::GetRatioFromFdNo(long FdNo) {
	Ratio_XYRZ ratio;
	ratio = gcStep->GetRatioFromFdNo(FdNo);
	return ratio;
}

Point_XYRZ CPick::GetPickOffsetFromFdNo(long FdNo) {
	Point_XYRZ pt;
	pt = gcStep->GetPickOffsetFromFdNo(FdNo);
	if (FdNo <= MAXHALFFEEDNO) {
		pt.r += 0.0;
	}
	else {
		pt.r += 180.0;
		TRACE(_T("[PWR] FdNo%03d Add PickOffsetR:%.3f\n"), FdNo, pt.r);
	}
	return pt;
}

long CPick::GetReadyNoFromFeederNo(long FeederNo) {
	long ReadyNo = 0;
	ReadyNo = gcStep->GetReadyNoFromFeederNo(FeederNo);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetReadyNoFromFeederNo FeederNo:%d ReadyNo:%d\n"), FeederNo, ReadyNo);
	}
	return ReadyNo;
}

long CPick::GetReleaseNoFromFeederNo(long FeederNo) {
	long ReleaseNo = 0;
	ReleaseNo = gcStep->GetReleaseNoFromFeederNo(FeederNo);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetReleaseNoFromFeederNo FeederNo:%d ReleaseNo:%d\n"), FeederNo, ReleaseNo);
	}
	return ReleaseNo;
}

long CPick::GetReadyTimeOutFromFeederNo(long FeederNo) {
	long TimeOut = 0;
	TimeOut = gcStep->GetReadyTimeOutFromFeederNo(FeederNo);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetReadyTimeOutFromFeederNo FeederNo:%d TimeOut:%d\n"), FeederNo, TimeOut);
	}
	return TimeOut;
}

long CPick::GetReadyWaitDelayFromFeederNo(long FeederNo) {
	long ReadyWaitDelay = 0;
	ReadyWaitDelay = gcStep->GetReadyWaitDelayFromFeederNo(FeederNo);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetReadyWaitDelayFromFeederNo FeederNo:%d ReadyWaitDelay:%d\n"), FeederNo, ReadyWaitDelay);
	}
	return ReadyWaitDelay;
}

long CPick::GetReadyTimeOutEmpty(long FeederNo) {
	long ReadyTimeOutEmpty = 0;
	ReadyTimeOutEmpty = gcStep->GetReadyTimeOutEmpty(FeederNo);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetReadyTimeOutEmpty FeederNo:%d ReadyTimeOutEmpty:%d\n"), FeederNo, ReadyTimeOutEmpty);
	}
	return ReadyTimeOutEmpty;
}

long CPick::SetReadyTimeOutEmpty(long FeederNo, long ReadyTimeOutEmpty) {
	long Err = NO_ERR;
	gcStep->SetReadyTimeOutEmpty(FeederNo, ReadyTimeOutEmpty);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] SetReadyTimeOutEmpty FeederNo:%d ReadyTimeOutEmpty:%d\n"), FeederNo, ReadyTimeOutEmpty);
	}
	return Err;
}

long CPick::GetReadyTimeOutEmptyByHeadNo(long HeadNo) {
	long ReadyTimeOutEmpty = 0;
	ReadyTimeOutEmpty = gcStep->GetReadyTimeOutEmptyByHeadNo(HeadNo);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] GetReadyTimeOutEmptyByHeadNo HeadNo:%d ReadyTimeOutEmpty:%d\n"), HeadNo, ReadyTimeOutEmpty);
	}
	return ReadyTimeOutEmpty;
}

long CPick::SetReadyTimeOutEmptyByHeadNo(long HeadNo, long ReadyTimeOutEmpty) {
	long Err = NO_ERR;
	gcStep->SetReadyTimeOutEmptyByHeadNo(HeadNo, ReadyTimeOutEmpty);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] SetReadyTimeOutEmptyByHeadNo HeadNo:%d ReadyTimeOutEmpty:%d\n"), HeadNo, ReadyTimeOutEmpty);
	}
	return Err;
}

long CPick::ClearReadyTimeOutEmptyByHeadNo(long HeadNo) {
	long Err = NO_ERR;
	gcStep->SetReadyTimeOutEmptyByHeadNo(HeadNo, 0);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] ClearReadyTimeOutEmptyByHeadNo HeadNo:%d\n"), HeadNo);
	}
	return Err;
}

bool CPick::GetSendEmpty(long FeederNo) {
	bool bSendEmpty = false;
	bSendEmpty = gcStep->GetSendEmpty(FeederNo);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] CPick GetSendEmpty FeederNo:%d bSendEmpty:%d\n"), FeederNo, bSendEmpty);
	}
	return bSendEmpty;
}

long CPick::SetSendEmpty(long FeederNo, bool bSendEmpty) {
	long Err = NO_ERR;
	gcStep->SetSendEmpty(FeederNo, bSendEmpty);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] CPick SetSendEmpty FeederNo:%d ReadyTimeOutEmpty:%d\n"), FeederNo, bSendEmpty);
	}
	return Err;
}

long CPick::SetEmptyError(long InsertOrd, long ReadyTimeOutEmpty) {
	long Err = NO_ERR;
	gcStep->SetEmptyError(InsertOrd, ReadyTimeOutEmpty);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] SetEmptyError InsertOrd:%d ReadyTimeOutEmpty:%d\n"), InsertOrd, ReadyTimeOutEmpty);
	}
	return Err;
}

double CPick::GetComponentHeight(long FeederNo) {
	double ComponentHeight = 10.0;
	ComponentHeight = gcStep->GetComponentHeightFromFdNo(FeederNo);
	return ComponentHeight;
}

double CPick::GetComponentLeadHeight(long FeederNo) {
	double ComponentLeadHeight = 10.0;
	ComponentLeadHeight = gcStep->GetComponentLeadHeightFromFdNo(FeederNo);
	return ComponentLeadHeight;
}

TwoStepMotion CPick::GetTwoStepPick(long FeederNo) {
	TwoStepMotion TwoStepPick;
	TwoStepPick = gcStep->GetTwoStepPick(FeederNo);
	return TwoStepPick;
}

double CPick::GetMaxComponentHeight() {
	double MaxComponentHeight = 10.0;
	MaxComponentHeight = gcStep->GetMaxComponentHeight();
	return MaxComponentHeight;
}

double CPick::GetPickupZStandBy() {
	double PickupZStandBy = 0.0;
	PickupZStandBy = gcStep->GetPickupZStandBy();
	return PickupZStandBy;
}

long CPick::GetFeederReadyIOType(long FeederNo) {
	long FeederReadyIOType = 0;
	FeederReadyIOType = gcStep->GetFeederReadyIOType(FeederNo);
	return FeederReadyIOType;
}

TRAY_INFO CPick::GetTrayInfo(long FeederNo) {
	TRAY_INFO Tray;
	Tray = gcStep->GetTray(FeederNo);
	return Tray;
}

long CPick::GetTrayMaxPocket(long FeederNo) {
	long TrayMaxPocket = 1;
	TrayMaxPocket = gcStep->GetTrayMaxPocket(FeederNo);
	return TrayMaxPocket;
}

long CPick::GetTrayNowPocket(long FeederNo) {
	long TrayNowPocket = 1;
	TrayNowPocket = gcStep->GetTrayNowPocket(FeederNo);
	return TrayNowPocket;
}

long CPick::GetFeederType(long FeederNo) {
	long FeederType;
	FeederType = gcStep->GetFeederType(FeederNo);
	return FeederType;
}


long CPick::WaitGantry(long Gantry, long TimeOut) {
	long Err = NO_ERR;
	Err = WaitGantryIdle(Gantry, TimeOut);
	return Err;
}

long CPick::FirstMoveAllZUp(long Gantry, double pt, double Ratio, long TimeOut) {
	if (IsAccTest() == true) {
		return NO_ERR;
	}

	long Err = NO_ERR;
	Err = StartAllZAxisWaitMotion(Gantry, pt, Ratio, TimeOut);
	return Err;
}

long CPick::MoveR(CString strAxis, double Ratio, long TimeOut, double Pos, double Inpos, long Time, bool Wait) {
	if (IsAccTest() == true) {
		return NO_ERR;
	}

	long Err = NO_ERR;
	Err = StartPosWaitDelayedInposition(strAxis, Ratio, TimeOut, Pos, Inpos, Time, Wait);
	return Err;
}

long CPick::MoveXy(long Gantry, long Target, Point_XY pt, double Ratio, double Inpos, long Ms, long TimeOut) {
	long Err = NO_ERR;
	Err = LinearIntplPosWaitDelayedPosSet(Gantry, Target, pt, Ratio, Inpos, Ms, TimeOut);
	return Err;
}

long CPick::WaitR(CString strAxis, double CmdPos, double Inpos, long TimeOut) {
	if (IsAccTest() == true) {
		return NO_ERR;
	}

	long Err = NO_ERR;
	Err = WaitOneDelayedPosSet(strAxis, CmdPos, Inpos, TimeOut);
	InitOneRatio(strAxis);
	return Err;
}

long CPick::MoveZDown(CString strAxis, double Ratio, long TimeOut, double Pos, double Inpos, long Time, bool Wait) {
	if (IsAccTest() == true) {
		return NO_ERR;
	}

	long Err = NO_ERR;
	Err = StartPosWaitDelayedInposition(strAxis, Ratio, TimeOut, Pos, Inpos, Time, Wait);
	return Err;
}

long CPick::MoveZUp(CString strAxis, double Ratio, long TimeOut, double Pos, double Inpos, long Time, bool Wait) {
	if (IsAccTest() == true) {
		return NO_ERR;
	}

	long Err = NO_ERR;
	Err = StartPosWaitInposition(strAxis, Ratio, TimeOut, Pos, Inpos, Time, Wait);
	return Err;
}

long CPick::ManualRecognitionMoveAllZUp(long Gantry, double pt, double Ratio, long TimeOut) {
	long Err = NO_ERR;
	Err = StartAllZAxisWaitMotion(Gantry, pt, Ratio, TimeOut);
	return Err;
}

long CPick::Run(bool bFirstPick, const bool bManualRecog) {
	long Err = NO_ERR, Gantry = m_Gantry, Stage = FRONT_STAGE;
	CString strZAxis, strRAxis, strOtherZAxis, strFileName;
	Ratio_XYRZ CompRatio[MAXUSEDHEADNO], OtherRatio, StepMinRatio, MoveRatio;
	long MsXy, MsZDn, MsZUp, MsR;
	MsXy = MsZDn = MsZUp = MsR = TIME30MS;
	long TimeOut = TIME5000MS, HeadNo[MAXUSEDHEADNO], JobPickDelay[MAXUSEDHEADNO], FdNo[MAXUSEDHEADNO];
	long OtherHeadNo = 0, OtherFdNo = 0;
	double InposXY = 0.10, InposR = 1.000, InposZDn = 0.050, InposZUp = 0.050;
	double RatioR = 1.0, RatioZ = 1.0, Pitch = 1.0, ComponentBodyHeight = 0.0, Angle = 0.0, ComponentLeadHeight = 0.0;
	double OtherComponentBodyHeight = 0.0, OtherComponentLeadHeight = 0.0;
	double PickupWithComponentZ = GetStandByZ(Gantry), PickupZStandBy = GetPickupZStandBy(), OtherPickupZStand = GetPickupZStandBy();
	double CurPos = 0.0, TargetPos = 0.0;
	long NozzleType = 0, ReadyTimeOutEmpty = 0, /*ReleaseIO = IO_NOUSE,*/ NozzleNo = 0, OtherNozzleNo = 0;//
	bool bFirstMoveR = true, bFirstMoveXY = true;
	//long FeederReadyIOType = 0;
	Point_XY pt, RefPt, CurPt;
	Point_XYRZ PickOffset[MAXUSEDHEADNO];
	NOZZLE Nozzle[MAXUSEDHEADNO], OtherNozzle;
	CFeeder* pFeeder[MAXUSEDHEADNO];
	CFeeder* pRetFeeder;
	long ReadyNo[MAXUSEDHEADNO];
	long ReleaseNo[MAXUSEDHEADNO];
	long ReadyTimeOut[MAXUSEDHEADNO];
	long ReadyWaitDelay[MAXUSEDHEADNO];
	TwoStepMotion TwoStepPick;
	bool bFirstMoveXYRatio = true;
	long FeederType = 0;
	long MaxPocket = 1, NowPocket = 1;
	TRAY_INFO Tray;
	PICK_LEVEL_CHECK PickLevelInfo;
	ULONGLONG GetTimeSuction = _time_get();
	long LevelBefore = 0;
	long LevelAfter = 0;
	double MeasureDifferntLevel = 0;
	double EmptyLevelMargin = 0.1;
	double DifferntLevelMargin = 0.5;
	double ZDownRatio = 1.0;
	bool PickHead[MAXUSEDHEADNO];
	bool NormalModeSTF = false;
	TURNUNIT_INFO infoTurnUnit;
	bool alreadyTurnUnit = false;
	long tunrunitTimeOut = TIME5000MS;
	LASTPICK lastPick;
	TTFRunMessage TTFCurrMsg;
	CString strPickZAxis, strPickRAxis;
	long headNo, pickNozzleNo, pickNozzleType;
	NOZZLE pickNozzle;

	ZeroMemory(&FdNo, sizeof(FdNo));
	ZeroMemory(&CurPt, sizeof(CurPt));
	ZeroMemory(&HeadNo, sizeof(HeadNo));
	ZeroMemory(&Nozzle, sizeof(Nozzle));
	ZeroMemory(&ReadyNo, sizeof(ReadyNo));
	ZeroMemory(&ReleaseNo, sizeof(ReleaseNo));
	ZeroMemory(&PickOffset, sizeof(PickOffset));
	ZeroMemory(&TwoStepPick, sizeof(TwoStepPick));
	ZeroMemory(&JobPickDelay, sizeof(JobPickDelay));
	ZeroMemory(&ReadyTimeOut, sizeof(ReadyTimeOut));
	ZeroMemory(&ReadyWaitDelay, sizeof(ReadyWaitDelay));
	ZeroMemory(&PickHead, sizeof(PickHead));

	//CApplicationTime* pTime = new CApplicationTime();
	ULONGLONG GetTime = _time_get(), Elapsed = 0;
	ULONGLONG PickupReadyGetTime = _time_get(), PickupReadyElapsed = 0;
	ULONGLONG TorqueMonitorGetTime = _time_get(), TorqueMonitorElapsed = 0;

	OtherRatio.xy = OtherRatio.r = OtherRatio.z = 1.0;
	StepMinRatio = GetMinRatio();
	MoveRatio.xy = MoveRatio.r = MoveRatio.z = 1.0;
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] Pick Run Step1\n"));
	}

	if (bManualRecog == true) {
		//gcLastPickFront->ClearAllHeadData();
	}

	if (bFirstPick == true) {
		RatioZ = GetMinRatioLastPickData().z;
		MoveZStandy(Gantry, GetStandByZ(FRONT_GANTRY), RatioZ);
		WaitZStandy(Gantry, GetStandByZ(FRONT_GANTRY));
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Picking FirstMoveAllZUp Err"));
			TRACE(_T("[PWR] Picking FirstMoveAllZUp Err:%d\n"), Err);
			return Err;
		}
	}
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] Pick Run ProdRunMode:%d\n"), GetProdRunMode());
		TRACE(_T("[PWR] Pick Run Step2 Err:%d GetMaxPickOrder(%d)\n"), Err, GetMaxPickOrder());
	}
	GetTime = _time_get();
	Err = WaitGantry(FRONT_GANTRY, TIME5000MS);
	Elapsed = _time_elapsed(GetTime);
	if (gcPowerLog->IsShowRunLog() == true || Elapsed > 0) {
		TRACE(_T("[PWR] CPick WaitGantry Elasped,%d"), Elapsed);
	}
	if (gcAdvancedMotionFile->UseAdvanceMotion() == 1) {
		MsXy = gcAdvancedMotionFile->GetPickDelayedMsXY();
		MsR = gcAdvancedMotionFile->GetPickDelayedMsR();
		MsZDn = gcAdvancedMotionFile->GetPickDelayedMsZDn();
		MsZUp = gcAdvancedMotionFile->GetPickDelayedMsZUp();
		InposXY = gcAdvancedMotionFile->GetPickInposXY();
		InposR = gcAdvancedMotionFile->GetPickInposR();
		InposZDn = gcAdvancedMotionFile->GetPickInposZDn();
		InposZUp = gcAdvancedMotionFile->GetPickInposZUp();
		TRACE(_T("[PWR] Pick Ms XY,%d R,%d ZDn,%d ZUp,%d Inpos XY,%.3f R,%.3f ZDn,%.3f ZUp,%.3f\n"),
			MsXy, MsR, MsZDn, MsZUp, InposXY, InposR, InposZDn, InposZUp);
	}
	for (long Head = 0; Head < MAXUSEDHEADNO; ++Head)
		ClearReadyTimeOutEmptyByHeadNo(Head + TBL_HEAD1);

	if (GetProdRunMode() != RUN_DRY) {
		for (long PickOrd = 0; PickOrd < GetMaxPickOrder(); ++PickOrd) {
			long Head = GetPickupHeadNo(PickOrd + 1);
			long Fd = GetFdNoFromPickOrder(PickOrd + 1);
			if (Head == 0) continue;
			if (Fd == 0) continue;


			NozzleNo = GetGlobalNozzleNo(Head);
			if (GetGlobalNozzleInformation(NozzleNo).Type != 0) continue;

			if (gcStep->GetPickLevelCheck(Fd).Use == false) continue;
			SuctionOne(Gantry, Head, true);
			TRACE(_T("[PWR] PickLabel PreSuctionOn(%s)\n"), GetZAxisFromHeadNo(Gantry, Head));
			GetTimeSuction = _time_get();
		}
	}

	//for (long PickOrd = 0; PickOrd < GetMaxPickOrder(); ++PickOrd)
	//{
	//	long Head = GetPickupHeadNo(PickOrd + 1);
	//	long Fd = GetFdNoFromPickOrder(PickOrd + 1);
	//	if (Head == 0) continue;
	//	if (Fd == 0) continue;

	//	strRAxis = GetRAxisFromHeadNo(Gantry, Head);
	//	Point_XYRZ offsetR = GetPickOffsetFromFdNo(Fd);

	//	Err = MoveR(strRAxis, 1.0, TimeOut, offsetR.r, InposR, MsR, false);
	//	if (Err != NO_ERR)
	//	{
	//		Err = SendAlarm(Err, _T("Pick MoveR Err"));
	//		TRACE(_T("[PWR] Pick(%s) MoveR Err:%d\n"), strRAxis, Err);
	//		return Err;
	//	}
	//}

	ClinchingPrepare();

	bool fuseTurnUnitInitialOnce = false;//매뉴얼 검사 시 퓨즈 턴유닛 상태 초기화 동작을 위한 변수.

	for (long PickOrd = 0; PickOrd < GetMaxPickOrder(); ++PickOrd) {
		if (GetGlobalStatusError() == true) {
			TRACE(_T("[PWR] Pick GetGlobalStatusError(%d)\n"), GetGlobalStatusError());
			Err = STOP_NOW;
			break;
		}
		if (GetMachineState() == STATE_STOPNOW) {
			TRACE(_T("[PWR] Pick GetMachineState(%d)\n"), GetMachineState());
			Err = STOP_NOW;
			break;
		}
		HeadNo[PickOrd] = GetPickupHeadNo(PickOrd + 1);
		FdNo[PickOrd] = GetFdNoFromPickOrder(PickOrd + 1);
		if (HeadNo[PickOrd] == 0) continue;
		if (FdNo[PickOrd] == 0) continue;
		SetReadyTimeOutEmpty(FdNo[PickOrd], 0);
		ReadyNo[PickOrd] = GetReadyNoFromFeederNo(FdNo[PickOrd]);
		ReleaseNo[PickOrd] = GetReleaseNoFromFeederNo(FdNo[PickOrd]);
		ReadyTimeOut[PickOrd] = GetReadyTimeOutFromFeederNo(FdNo[PickOrd]);
		ReadyWaitDelay[PickOrd] = GetReadyWaitDelayFromFeederNo(FdNo[PickOrd]);
		pRetFeeder = GetFeeder(FdNo[PickOrd]);
		ComponentBodyHeight = GetComponentHeight(FdNo[PickOrd]);
		ComponentLeadHeight = GetComponentLeadHeight(FdNo[PickOrd]);
		TwoStepPick = GetTwoStepPick(FdNo[PickOrd]);
		//FeederReadyIOType = GetFeederReadyIOType(FdNo[PickOrd]);
		FeederType = GetFeederType(FdNo[PickOrd]);
		infoTurnUnit = gcStep->GetTurnUnit(FdNo[PickOrd]);

		//맨 위에 놓고 싶었는데 ReleaseNo[PickOrd]랑 FdNo[PickOrd]값이 할당된 후에 초기화해야돼서 어쩔수 없이 여기다가 놓음.
		const long ReleaseIO = GetReleaseIONoFromReleaseNo(ReleaseNo[PickOrd]);
		const long FeederReadyIOType = GetFeederReadyIOType(FdNo[PickOrd]);

		if (bManualRecog == true && infoTurnUnit.Type == TurnUnitType::FuseTurn) {
			if (fuseTurnUnitInitialOnce == false) {
				gcFuseTurnUnit->UnitInitial();
			}
			fuseTurnUnitInitialOnce = true;
		}

		if (gcLastPickFront->GetReuseEnable(HeadNo[PickOrd]) == true) {
			TRACE(_T("[PWR] LastPickData Pick Skip %s\n"), GetZAxisFromHeadNo(Gantry, HeadNo[PickOrd]));
			continue;
		}
		if (IsLabelTypeFeeder(FeederType) == true) {
			Tray = GetTrayInfo(FdNo[PickOrd]);
			MaxPocket = GetTrayMaxPocket(FdNo[PickOrd]);
			NowPocket = GetTrayNowPocket(FdNo[PickOrd]);

			TRACE(_T("[PWR] PickLabel FeederNo(%03d) Pocket Max:%d Now:%d\n"), FdNo[PickOrd], MaxPocket, NowPocket);

			if (MaxPocket <= NowPocket) {
				NowPocket = 0;
				SetTrayNowPocket(FdNo[PickOrd], 0);
				SendTrayLastPocket(FdNo[PickOrd], 0);
			}
		}
		else if (IsTrayTypeFeeder(FeederType) == true) {
			Tray = GetTrayInfo(FdNo[PickOrd]);
			MaxPocket = GetTrayMaxPocket(FdNo[PickOrd]);
			NowPocket = GetTrayNowPocket(FdNo[PickOrd]);
			TRACE(_T("[PWR] Pick Tray FeederNo(%03d) Pocket Max:%d Now:%d\n"), FdNo[PickOrd], MaxPocket, NowPocket);
			if (MaxPocket <= NowPocket) {
				SetEmptyError(PickOrd + 1, 1);
				SetReadyTimeOutEmpty(FdNo[PickOrd], 1);
				SetReadyTimeOutEmptyByHeadNo(HeadNo[PickOrd], 1);
				SendEmpty(FdNo[PickOrd], EMPTY_READY_TIMEOUT, _T("Tray Pocket is out of range"));
				SetSendEmpty(FdNo[PickOrd], true);

				long palletNo = gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]);
				if (IsPTFSS24DL(FeederType) == true) {
					gcPTFSS24DL->RunSetEmptyOnePallet(palletNo);
				}
				if (FeederType == TYPE_SINGLE_TRAY_FEEDER) {
					SingleTrayFeeder::GetInstance().TreatMessage(STFCommand::AUTO_SET_PALLET_EMPTY, palletNo - 1);
				}
				continue;
			}
		}

		if (bManualRecog == true) {
			if (IsPTFSS24DL(FeederType) == true) {
				long speedY = gcReadJobFile->GetFeeder(FdNo[PickOrd]).SpeedPTFSS24DL;
				long palletNo = gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]);

				if (Err == NO_ERR) {
					gcPTFSS24DL->SendCmdPalletInfo(palletNo, speedY);
				}
			}
			if (FeederType == TYPE_SINGLE_TRAY_FEEDER) {
				SingleTrayFeeder::GetInstance().SetYPalletSpeed(gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]), gcReadJobFile->GetFeeder(FdNo[PickOrd]).SpeedPTFSS24DL);
			}
			if (IsTwinTrayFeeder(FeederType) == true) {
				if (GetTTFUse() == true && CTTF) {
					long ttfIndex = (FeederType == TYPE_TTF1) ? TTF1 : TTF2;
					long palletNo = gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]);
					int speedY = gcReadJobFile->GetFeeder(FdNo[PickOrd]).SpeedTTFY;

					CTTF->TTFUnit[ttfIndex].setHookSpeed(palletNo, speedY);
				}
			}
		}

		if (gcPowerLog->IsShowRunLog() == true)
			TRACE(_T("[PWR] Pick FeederNo(%03d) BodyHeight:%.3f LeadHeight:%.3f\n"), FdNo[PickOrd], ComponentBodyHeight, ComponentLeadHeight);

		if (ReadyNo[PickOrd] > 0) {
			if (pRetFeeder != NULL)
				pFeeder[PickOrd] = pRetFeeder;
			else {
				TRACE(_T("[PWR] Pick FeederNo(%03d) ReadyIO(%d) pRetFeeder is NULL\n"), FdNo[PickOrd], ReadyNo[PickOrd]);
				continue;
			}
		}
		strRAxis = GetRAxisFromHeadNo(Gantry, HeadNo[PickOrd]);
		strZAxis = GetZAxisFromHeadNo(Gantry, HeadNo[PickOrd]);
		if (FdNo[PickOrd] <= MAXHALFFEEDNO)
			Stage = FRONT_STAGE;
		else
			Stage = REAR_STAGE;
		RefPt = GetFeederPosition(Stage, FdNo[PickOrd], FeederType);
		PickOffset[PickOrd] = GetPickOffsetFromFdNo(FdNo[PickOrd]);

		if (bManualRecog == false) {
			if (IsTrayTypeFeeder(FeederType) == true || IsLabelTypeFeeder(FeederType) == true) {
				PickOffset[PickOrd].x += Tray.pt[NowPocket].x;
				PickOffset[PickOrd].y += Tray.pt[NowPocket].y;
			}
		}

		CompRatio[PickOrd] = GetRatioFromFdNo(FdNo[PickOrd]);
		JobPickDelay[PickOrd] = GetPickDelayFromFdNo(FdNo[PickOrd]);
		//Nozzle[PickOrd] = GetNozzle(FdNo[PickOrd]);
		NozzleNo = GetGlobalNozzleNo(HeadNo[PickOrd]);
		Nozzle[PickOrd] = GetGlobalNozzleInformation(NozzleNo);
		pt.x = RefPt.x + PickOffset[PickOrd].x;
		pt.y = RefPt.y + PickOffset[PickOrd].y;
		if (gcPowerLog->IsShowRunLog() == true) {
			TRACE(_T("[PWR] PickOffsetXYRZ,%.3f,%.3f,%.3f,%.3f\n"), PickOffset[PickOrd].x,
				PickOffset[PickOrd].y, PickOffset[PickOrd].r, PickOffset[PickOrd].z);
			TRACE(_T("[PWR] PickOrd(%d)(%s,%s) Run FeederNo:%d HeadNo:%d Delay:%d\n"),
				PickOrd, strRAxis, strZAxis,
				FdNo[PickOrd], HeadNo[PickOrd], JobPickDelay[PickOrd]);
			TRACE(_T("[PWR] PickOrd(%d) RatioXYRZ,%.3f,%.3f,%.3f\n"), PickOrd,
				CompRatio[PickOrd].xy,
				CompRatio[PickOrd].r, CompRatio[PickOrd].z);
		}
		NozzleType = Nozzle[PickOrd].Type;

		headNo = HeadNo[PickOrd];
		strPickRAxis = strRAxis;
		strPickZAxis = strZAxis;
		pickNozzleNo = NozzleNo;
		pickNozzle = Nozzle[PickOrd];
		pickNozzleType = NozzleType;

		if (infoTurnUnit.Type == TurnUnitType::PushAndTurn && headNo != infoTurnUnit.HeadNoPick) {
			headNo = infoTurnUnit.HeadNoPick;
			strPickZAxis = GetZAxisFromHeadNo(Gantry, headNo);
			strPickRAxis = GetRAxisFromHeadNo(Gantry, headNo);
			pickNozzleNo = GetGlobalNozzleNo(headNo);
			pickNozzle = GetGlobalNozzleInformation(pickNozzleNo);
			pickNozzleType = pickNozzle.Type;
		}

		GetTime = _time_get();
		Err = MoveR(strPickRAxis, /*CompRatio[PickOrd].r*/1.0, TimeOut, PickOffset[PickOrd].r, InposR, MsR, false);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Pick MoveR Err"));
			TRACE(_T("[PWR] Pick(%s) MoveR Err:%d\n"), strPickRAxis, Err);
			return Err;
		}
		if (gcPowerLog->IsShowElapsedLog() == true) {
			CurPt = gReadGantryPosition(Gantry);
		}

		if (bFirstMoveXYRatio == true) {
			bFirstMoveXYRatio = false;
			MoveRatio.xy = GetMinRatioLastPickData().xy;
			//MoveRatio.xy = 1.0;
			//	TRACE(_T("[PWR] Pick PickOrd:%d First Pick XY Spd,%03d%%"), PickOrd + 1, (long)(MoveRatio.xy * 100));
		}
		else {
			// HarkDo 20210127-1
			//for (long SearchPick = PickOrd; SearchPick < GetMaxPickOrder(); SearchPick++) // 동시 픽업할 때 나중에 확인
			{
				if (MoveRatio.xy > GetPickRatio(PickOrd + 1).xy) {
					MoveRatio.xy = GetPickRatio(PickOrd + 1).xy;
					TRACE(_T("[PWR] Pick PickOrd:%d Change XY Spd,%03d%%"), PickOrd + 1, (long)(MoveRatio.xy * 100));
				}
			}
		}

		if (bFirstMoveXY == true && gcStep->GetRecogTableBy1stInsertOrder() == FRONT_STAGE)
			gPartDropLedOn(FRONT_STAGE);

		if (IsPTFSS24DL(FeederType) == true) {
			long palletNo = gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]);
			if (bManualRecog == false) 
				gcPTFSS24DL->RunPalletPull(palletNo, false, TIME30000MS);
			else
				gcPTFSS24DL->PalletPull(palletNo, false, TIME30000MS);
		}

		if (FeederType == TYPE_SINGLE_TRAY_FEEDER) {
			SingleTrayFeeder::GetInstance().PullPallet(gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]), bManualRecog, false);
		}
		if (IsTwinTrayFeeder(FeederType) == true) {
			if (GetTTFUse() == true && CTTF) {
				long palletNo = gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]);
				TTFCurrMsg = CTTF->requestTTFPallet(FeederType, FdNo[PickOrd], palletNo);
			}
			else {
				Err = TTF_SUPPLY_TIMEOUT(FeederType);
				Err = SendAlarm(Err, _T("No Use TTF"));
				TRACE(_T("[PWR] Tequest TTF Pallet Err(%d) FeederType(%d)\n"), Err, FeederType);
				return Err;
			}
		}

		if (GetUseFrontFloatingSensor() == true && Stage == FRONT_STAGE) {
			if (CheckFloatingSensor(Stage) == true) {
				Err = DETECTED_FLOATING_SENSOR(FRONT_STAGE);
				Err = SendAlarm(Err, _T("Front Feeder Floating Sensor Detected"));
				TRACE(_T("[PWR] Front Feeder Floating Sensor Detected Feeder(%03d) Err:%d\n"), FdNo[PickOrd], Err);
				return Err;
			}
		}
		else if (GetUseRearFloatingSensor() == true && Stage == REAR_STAGE) {
			if (CheckFloatingSensor(Stage) == true) {
				Err = DETECTED_FLOATING_SENSOR(REAR_STAGE);
				Err = SendAlarm(Err, _T("Rear Feeder Floating Sensor Detected"));
				TRACE(_T("[PWR] Rear Feeder Floating Sensor Detected Feeder(%03d) Err:%d\n"), FdNo[PickOrd], Err);
				return Err;
			}
		}

		TRACE(_T("[PWR] Pick MoveXY %s, %.3f %.3f"), strPickZAxis, pt.x, pt.y);

		Err = MoveXy(Gantry, headNo, pt, MoveRatio.xy, InposXY, MsXy, TimeOut);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Pick MoveXy Feeder Err"));
			TRACE(_T("[PWR] Pick MoveXy Feeder(%03d) Err:%d\n"), FdNo[PickOrd], Err);
			return Err;
		}

		if (IsAccTest() == true) {
			continue;
		}

		if (bFirstMoveXY == true && gcStep->GetRecogTableBy1stInsertOrder() == FRONT_STAGE)
			gPartDropProcess(FRONT_STAGE);

		if (gcPowerLog->IsShowElapsedLog() == true) {
			Elapsed = _time_elapsed(GetTime);
			TRACE(_T("[PWR] Pick Feeder(%03d) Dist (%.3f,%.3f) XY Elapsed,%d\n"), FdNo[PickOrd], pt.x - CurPt.x, pt.y - CurPt.y, Elapsed);
		}
		GetTime = _time_get();
		if (GetProdRunMode() == RUN_REAL) {
			/*
			* 20251212_픽업 시작 시 Blow Off
			*/
			Err = BlowOne(Gantry, headNo, false);
			if (Err != NO_ERR) {
				TRACE(_T("[PWR] Pick NozzleType(%d) BlowOff Err:%d\n"), pickNozzleType, Err);
				return Err;
			}
			if (pickNozzleType == 0) // Suction
			{
				Err = SuctionOne(Gantry, headNo, true);
				if (Err != NO_ERR) {
					TRACE(_T("[PWR] Pick NozzleType(%d) SuctionOne Err:%d\n"), pickNozzleType, Err);
					return Err;
				}
			}
		}
		PickOffset[PickOrd].z = PickOffset[PickOrd].z - pickNozzle.TipHeight + pickNozzle.PusherHeight;
		if (GetProdRunMode() == RUN_DRY) {
			PickOffset[PickOrd].z -= GetDryRunZHeightOffset();
		}
		if (gcPowerLog->IsShowRunLog() == true) {
			TRACE(_T("[PWR] PickOrd(%d) Run TipHeight:%.3f PusherHeight:%.3f Target:%.3f\n"),
				PickOrd,
				pickNozzle.TipHeight, pickNozzle.PusherHeight, PickOffset[PickOrd].z);
		}
		if (GetProdRunMode() == RUN_REAL) {
			if (ReadyNo[PickOrd] > 0) {
				PickupReadyGetTime = _time_get();
				while (1) {
					if (bManualRecog == true) {
						if (GetGlobalStatusError() == true) {
							TRACE(_T("[PWR] Pick Feeder(%03d) Ready Wait StopNow\n"), FdNo[PickOrd]);
							return STOP_NOW;
						}
					}
					else {
						if (GetGlobalStatusError() == true || GetMachineState() == STATE_STOPNOW || GetRunModeNoLog() == NORMAL_MODE) {
							TRACE(_T("[PWR] Pick Feeder(%03d) Ready Wait StopNow\n"), FdNo[PickOrd]);
							return STOP_NOW;
						}
					}

					if (pFeeder[PickOrd]->GetStep() == FeederStep::READY) {
						SetEmptyError(PickOrd + 1, 0);
						SetReadyTimeOutEmpty(FdNo[PickOrd], 0);
						SetReadyTimeOutEmptyByHeadNo(headNo, 0);
						pFeeder[PickOrd]->SetEmtpy(false);
						break;
					}
					PickupReadyElapsed = _time_elapsed(PickupReadyGetTime);
					if (PickupReadyElapsed > ReadyTimeOut[PickOrd]) {
						SetEmptyError(PickOrd + 1, 1);
						SetReadyTimeOutEmpty(FdNo[PickOrd], 1);
						SetReadyTimeOutEmptyByHeadNo(headNo, 1);

						if (GetFeederEmptyDisplay(FdNo[PickOrd]) == false) {
							SetFeederEmptyDisplay(FdNo[PickOrd], true);
							SendEmpty(FdNo[PickOrd], EMPTY_READY_TIMEOUT, _T("Ready IO TimeOut"));
						}

						pFeeder[PickOrd]->SetEmtpy(true);
						break;
					}
					ThreadSleep(TIME1MS);
				}
				if (GetReadyTimeOutEmpty(FdNo[PickOrd]) == 1) {
					TRACE(_T("[PWR] Pick Feeder(%03d) ReadyIO TimeOut(%d)\n"), FdNo[PickOrd], ReadyTimeOut[PickOrd]);
					Err = WaitR(strPickRAxis, PickOffset[PickOrd].r, InposR, TimeOut);
					if (Err != NO_ERR)
						TRACE(_T("[PWR] Pick(%s) WaitR Err:%d\n"), strPickRAxis, Err);
					continue;
				}
			}
		}
		Err = WaitR(strPickRAxis, PickOffset[PickOrd].r, InposR, TimeOut);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Pick WaitR Err"));
			TRACE(_T("[PWR] Pick(%s) WaitR Err,%d\n"), strPickRAxis, Err);
			return Err;
		}
		if (gcPowerLog->IsShowElapsedLog() == true) {
			Elapsed = _time_elapsed(GetTime);
			TRACE(_T("[PWR] Pick(%s) R Elapsed,%d\n"), strPickRAxis, Elapsed);
		}

		GetTime = _time_get();
		if (bFirstMoveXY == true) // 첫번째 Pickup 시에 XY도착하고 다른 Head도 미리 Z축을 내린다.
		{
			double lastPickMaxComp = gcLastPickFront->GetMaxHeight();

			for (long OtherZ = 0; OtherZ < GetMaxPickOrder(); ++OtherZ) {
				OtherHeadNo = GetPickupHeadNo(OtherZ + 1);
				OtherFdNo = GetFdNoFromPickOrder(OtherZ + 1);
				if (OtherHeadNo == HeadNo[PickOrd]) OtherHeadNo = headNo;
				if (OtherHeadNo == 0) continue;
				if (OtherFdNo == 0) continue;

				if (GetReadyTimeOutEmpty(OtherFdNo) == 1) continue;

				PickHead[OtherHeadNo - 1] = true;
				TRACE(_T("[PWR] Pick Move Safety Head(%d)\n"), OtherHeadNo);

				strOtherZAxis = GetZAxisFromHeadNo(Gantry, OtherHeadNo);
				if (strOtherZAxis.CompareNoCase(strZAxis) == 0) continue;
				OtherNozzleNo = GetGlobalNozzleNo(OtherHeadNo);
				OtherNozzle = GetGlobalNozzleInformation(OtherNozzleNo);
				OtherPickupZStand = PickupZStandBy - OtherNozzle.TipHeight - lastPickMaxComp;

				Limit limitOtherZ = GetLimit(GetAxisIndexFromAliasName(strOtherZAxis));
				if (limitOtherZ.minus > OtherPickupZStand) {
					OtherPickupZStand = limitOtherZ.minus + 1.0;
				}

				Err = MoveZDown(strOtherZAxis, ZDownRatio, TimeOut, OtherPickupZStand, InposZDn, MsZDn, false);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("Pick OtherZPreDn Err"));
					TRACE(_T("[PWR] Pick(%s) OtherZPreDn Err,%d\n"), strOtherZAxis, Err);
					return Err;
				}
			}

			if (bManualRecog == false) {
				for (long head = 0; head < GetZAxisCount(); head++) {
					TRACE(_T("[PWR] Pick Move other Head No : %d\n"), head + 1);
					if (PickHead[head] == true) {
						continue;
					}
					TRACE(_T("[PWR] Pick Move other Head No2 : %d\n"), head + 1);
					strOtherZAxis = GetZAxisFromHeadNo(Gantry, head + 1);
					OtherNozzleNo = GetGlobalNozzleNo(OtherHeadNo);
					OtherNozzle = GetGlobalNozzleInformation(OtherNozzleNo);
					OtherPickupZStand = gcReadJobFile->GetStandyBy().pt.z - OtherNozzle.TipHeight;
					CurPos = ReadPosition(strOtherZAxis);

					if (CurPos > OtherPickupZStand) {
						TRACE(_T("[PWR] Pick Move Safety Position(%s,%.3f->%.3f)\n"), strOtherZAxis, CurPos, OtherPickupZStand);
						Err = MoveZDown(strOtherZAxis, ZDownRatio, TimeOut, OtherPickupZStand, InposZDn, MsZDn, false);
					}
					else {
						TRACE(_T("[PWR] Pick Move Safety Skip Position(%s,%.3f->%.3f)\n"), strOtherZAxis, CurPos, OtherPickupZStand);
					}
				}
			}

			bFirstMoveXY = false;
		}
		if (gcPowerLog->IsShowElapsedLog() == true)
			CurPos = ReadPosition(strPickZAxis);

		if (GetGlobalSimulationMode() == true)
			ThreadSleep(TIME1MS);

		PickLevelInfo = gcStep->GetPickLevelCheck(FdNo[PickOrd]);
		//StartMonitor(strZAxis, 0, 0, 0);

		double torqueLimit = GetMaxZTorqueLimit(Gantry, headNo);
		if (gcStep->GetPartTorqueLimit(FdNo[PickOrd]).PickDown.Use == true) {
			torqueLimit = gcStep->GetPartTorqueLimit(FdNo[PickOrd]).PickDown.TorqueLimit;
			RemoveSetHeadTorqueLimitEvent(Gantry, headNo, torqueLimit, GetTorqueOverSafetyZ());
		}

		if (IsPTFSS24DL(FeederType) == true) {
			long palletNo = gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]);
			bool waitNormalToRun = false;
			long reply = PTFSS24DL_REPLY_TIMEOUT;

			if (bManualRecog == false) {
				if (gcPTFSS24DL->RunPalletPull(palletNo, true, TIME20000MS) != palletNo) {
					Err = SendAlarm(PTFSS24DL_ERR_SUPPLY, _T("TF Supply Error"));
					return Err;
				}
			}
			else {
				if (gcPTFSS24DL->PalletPull(palletNo, true, TIME30000MS) != PTFSS24DL_REPLY_OK) {
					Err = SendAlarm(PTFSS24DL_ERR_SUPPLY, _T("TF Supply Error"));
					return Err;
				}
			}
		}
		else if (FeederType == TYPE_SINGLE_TRAY_FEEDER) {
			const int palletNo = gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]);
			SingleTrayFeeder::GetInstance().PullPallet(palletNo, bManualRecog, true);

			if (GetGlobalStatusError() == true)//바로 위에 PullPallet에서 SendAlarm 되었을 경우 여기에서 걸린다.
			{
				TRACE(_T("[PWR] CPick SingleTrayFeeder PullPallet GetGlobalStatusError(%d)\n"), GetGlobalStatusError());
				return STOP_NOW;
			}
		}
		else if (IsTwinTrayFeeder(FeederType) == true) {
			if (GetTTFUse() == true && CTTF) {
				long palletNo = gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]);
				Err = CTTF->waitTTFPallet(FeederType, TTFCurrMsg);
			}
			else {
				Err = TTF_SUPPLY_TIMEOUT(FeederType);
			}

			if (Err != NO_ERR) {
				SendAlarm(Err, _T("TTF Pallet Supply TimeOut"));
				return Err;
			}
		}

		lastPick = gcLastPickFront->DefaultHeadData(HeadNo[PickOrd]);
		if (bManualRecog == false) {
			User_PickOrder pickInfo = gcStep->GetUserPickOrderFromIndex(PickOrd + 1);
			INSERT insertInfo = gcReadJobFile->GetInsert(pickInfo.InsertCurNo);
			long package = gcReadJobFile->GetPackgeIndexFromFeederNo(insertInfo.FeederNo);

			if (gcReadJobFile->GetPcb().UseLastPickReUse == 1 && infoTurnUnit.Type == TurnUnitType::None) {
				lastPick.Enable = true;
			}
			else {
				lastPick.Enable = false;
			}

			lastPick.Insert = insertInfo;
			lastPick.Package = gcReadJobFile->GetPackage(package);
		}
		else {
			lastPick.Enable = false;
			lastPick.Exist = true;
			lastPick.Package.Height = gcStep->GetComponentHeightFromFdNo(FdNo[PickOrd]);
			lastPick.Package.LeadHeight = gcStep->GetComponentLeadHeightFromFdNo(FdNo[PickOrd]);
		}

		alreadyTurnUnit = false;

		if (infoTurnUnit.Type == TurnUnitType::FuseTurn) {
			Point_XY ptTray;
			ptTray.x = infoTurnUnit.PtTray.x;
			ptTray.y = infoTurnUnit.PtTray.y;
			Ratio_XYRZ ratioComp = CompRatio[PickOrd];
			long nozzleNoInsert = GetGlobalNozzleNo(HeadNo[PickOrd]);

			if (gcFuseTurnUnit->IsPartExist() == true) {
				TRACE(_T("[PWR] Pick %s Down Skip. FuseTurnUnit Exist\n"), strZAxis);

				if (gcStep->GetPartTorqueLimit(FdNo[PickOrd]).PickDown.Use == true || gcStep->GetPartTorqueLimit(FdNo[PickOrd]).PickDown2nd.Use == true) {
					torqueLimit = GetMaxZTorqueLimit(Gantry, HeadNo[PickOrd]);
					RemoveSetHeadTorqueLimitEvent(Gantry, HeadNo[PickOrd], torqueLimit, GetTorqueOverSafetyZ());
				}

				Point_XY ptPocket;
				ptPocket.x = infoTurnUnit.PtPocket.x;
				ptPocket.y = infoTurnUnit.PtPocket.y;

				Err = MoveR(strRAxis, 1.0, TimeOut, infoTurnUnit.PtPocket.r, InposR, MsR, false);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("FuseTurnUnit Pocket MoveR Err"));
					return Err;
				}

				Err = MoveXy(Gantry, HeadNo[PickOrd], ptPocket, 1.0, InposXY, MsXy, TimeOut);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("FuseTurnUnit Pocket MoveXY Err"));
					return Err;
				}

				Err = WaitR(strRAxis, infoTurnUnit.PtPocket.r, InposR, TimeOut);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("FuseTurnUnit Pocket WaitR Err"));
					return Err;
				}

				NOZZLE nozzleInfo = GetGlobalNozzleInformation(nozzleNoInsert);
				double turnunitPocketZ = infoTurnUnit.PtPocket.z - nozzleInfo.TipHeight + nozzleInfo.PusherHeight;
				Err = MoveZDown(strZAxis, ZDownRatio, TimeOut, turnunitPocketZ, InposZDn, MsZDn, true);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("FuseTurnUnit Pocket Pick Down Err"));
					return Err;
				}

				SuctionOne(Gantry, HeadNo[PickOrd], true);
				long PickDelay = gcStep->GetPickDelayFromFdNo(FdNo[PickOrd]);

				ThreadSleep(PickDelay);

				PickupWithComponentZ = GetInsertByZ(Gantry) - GetMaxComponentHeight() - nozzleInfo.TipHeight - ComponentBodyHeight - ComponentLeadHeight;

				Err = MoveZUp(strZAxis, ratioComp.z, TimeOut, PickupWithComponentZ, InposZUp, MsZUp, true);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("FuseTurnUnit Pocket Z Up Err"));
					return Err;
				}

				if (bManualRecog == false) {
					lastPick.Enable = true;
					lastPick.Exist = true;
				}
				else {
					lastPick.Enable = false;
					lastPick.Exist = true;
				}
				gcLastPickFront->SetHeadData(HeadNo[PickOrd], lastPick);
				continue;
			}
		}
		else if (infoTurnUnit.Type == TurnUnitType::PushAndTurn) {
			Point_XY ptTray;
			ptTray.x = infoTurnUnit.PtTray.x;
			ptTray.y = infoTurnUnit.PtTray.y;
			Ratio_XYRZ ratioComp = CompRatio[PickOrd];

			if (infoTurnUnit.Location == 0 && gcTurnUnitLeft->GetStep() == TurnUnitStep::READY)
				alreadyTurnUnit = true;

			if (infoTurnUnit.Location == 1 && gcTurnUnitRight->GetStep() == TurnUnitStep::READY)
				alreadyTurnUnit = true;

			if (alreadyTurnUnit == true) {
				TRACE(_T("[PWR] Pick %s Down Skip. TurnUnit Ready\n"), strZAxis);

				//long nozzleNoPick = GetGlobalNozzleNo(headNo);
				//NOZZLE nozzleInfo = GetGlobalNozzleInformation(nozzleNoPick);
				//double turnunitTrayZ = infoTurnUnit.PtTray.z - nozzleInfo.TipHeight + nozzleInfo.PusherHeight;

				if (gcStep->GetPartTorqueLimit(FdNo[PickOrd]).PickDown.Use == true || gcStep->GetPartTorqueLimit(FdNo[PickOrd]).PickDown2nd.Use == true) {
					torqueLimit = GetMaxZTorqueLimit(Gantry, HeadNo[PickOrd]);
					RemoveSetHeadTorqueLimitEvent(Gantry, HeadNo[PickOrd], torqueLimit, GetTorqueOverSafetyZ());
				}

				User_PickOrder pickInfo = gcStep->GetUserPickOrderFromIndex(PickOrd + 1);
				long nozzleNoInsert = gcStep->GetNozzleNoFromInsertNo(pickInfo.InsertCurNo);
				if (bManualRecog == true)
					nozzleNoInsert = gcStep->GetNozzleNoFromInsertNo(1);

				if (GetGlobalNozzleNo(HeadNo[PickOrd]) != nozzleNoInsert) {
					Err = gcCAutoNozzleChange->NozzleHold(Gantry, HeadNo[PickOrd], nozzleNoInsert, false);
					if (Err != NO_ERR) {
						Err = SendAlarm(Err, _T("TurnUnit Anc Err"));
						return Err;
					}
				}

				gcCAutoNozzleChange->ActBaseLock(BASE_LOCK);
				if (gcCAutoNozzleChange->IsOldMode() == true) {
					gcCAutoNozzleChange->GetBaseLockWait(BASE_LOCK, TIME1MS);
				}
				gcCAutoNozzleChange->ActBaseUpDown(BASE_DOWN);

				Point_XY ptPocket;
				ptPocket.x = infoTurnUnit.PtPocket.x;
				ptPocket.y = infoTurnUnit.PtPocket.y;

				Err = MoveR(strRAxis, 1.0, TimeOut, infoTurnUnit.PtPocket.r, InposR, MsR, false);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("TurnUnit Pocket MoveR Err"));
					return Err;
				}

				Err = MoveXy(Gantry, HeadNo[PickOrd], ptPocket, 1.0, InposXY, MsXy, TimeOut);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("TurnUnit Pocket MoveXY Err"));
					return Err;
				}

				Err = WaitR(strRAxis, infoTurnUnit.PtPocket.r, InposR, TimeOut);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("TurnUnit Pocket WaitR Err"));
					return Err;
				}

				NOZZLE nozzleInfo = GetGlobalNozzleInformation(nozzleNoInsert);
				double turnunitPocketZ = infoTurnUnit.PtPocket.z - nozzleInfo.TipHeight + nozzleInfo.PusherHeight;
				Err = MoveZDown(strZAxis, ZDownRatio, TimeOut, turnunitPocketZ, InposZDn, MsZDn, true);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("TurnUnit Pocket Pick Down Err"));
					return Err;
				}

				SuctionOne(Gantry, HeadNo[PickOrd], true);
				long PickDelay = gcStep->GetPickDelayFromFdNo(FdNo[PickOrd]);

				ThreadSleep(PickDelay);

				PickupWithComponentZ = GetInsertByZ(Gantry) - GetMaxComponentHeight() - nozzleInfo.TipHeight - ComponentBodyHeight - ComponentLeadHeight;

				Err = MoveZUp(strZAxis, ratioComp.z, TimeOut, PickupWithComponentZ, InposZUp, MsZUp, true);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("TurnUnit Pocket Z Up Err"));
					return Err;
				}

				if (infoTurnUnit.Location == 0)
					gcTurnUnitLeft->SetStep(TurnUnitStep::PICK_END);
				else
					gcTurnUnitRight->SetStep(TurnUnitStep::PICK_END);

				if (bManualRecog == false)
				{
					lastPick.Enable = true;
					lastPick.Exist = true;		
				}
				else
				{
					lastPick.Enable = false;
					lastPick.Exist = true;
				}
				gcLastPickFront->SetHeadData(HeadNo[PickOrd], lastPick);
				continue;
			}
		}

		if (ReleaseNo[PickOrd] > 0 && this->GetProdRunMode() == REAL_RUN) {
			if (FeederReadyIOType == 1) {
				//ReleaseIO = GetReleaseIONoFromReleaseNo(ReleaseNo[PickOrd]);
				TRACE(_T("[PWR] Pick Feeder(%03d) ReadyIOType(%d) Before ReleaseNo,%d\n"), FdNo[PickOrd], FeederReadyIOType, ReleaseNo[PickOrd]);
				OutputOne(ReleaseIO, OUTON);
			}
		}

		if (TwoStepPick.Use == 1) {
			Err = MoveZDown(strPickZAxis, ZDownRatio, TimeOut, (PickOffset[PickOrd].z - TwoStepPick.Dist), InposZDn, MsZDn, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("Pick ZDn1st Err"));
				TRACE(_T("[PWR] Pick(%s) ZDn1st Err,%d\n"), strPickZAxis, Err);
				return Err;
			}


			if (IsLabelTypeFeeder(FeederType) == true && pickNozzle.Type == 0 && PickLevelInfo.Use == true) {
				while (_time_elapsed(GetTimeSuction) < TIME500MS)
					ThreadSleep(TIME1MS);

				LevelBefore = GetAnalogLevel(FRONT_GANTRY, headNo);
			}

			if (gcStep->GetPartTorqueLimit(FdNo[PickOrd]).PickDown2nd.Use == true) {
				torqueLimit = gcStep->GetPartTorqueLimit(FdNo[PickOrd]).PickDown2nd.TorqueLimit;
				RemoveSetHeadTorqueLimitEvent(Gantry, headNo, torqueLimit, GetTorqueOverSafetyZ());
			}

			Err = MoveZDown(strPickZAxis, TwoStepPick.Ratio, TimeOut, PickOffset[PickOrd].z, InposZDn, MsZDn, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("Pick ZDn2nd Err"));
				TRACE(_T("[PWR] Pick(%s) ZDn2nd Err,%d\n"), strPickZAxis, Err);
				return Err;
			}
		}
		else {
			if (IsLabelTypeFeeder(FeederType) == true && pickNozzle.Type == 0 && PickLevelInfo.Use == true) {
				while (_time_elapsed(GetTimeSuction) < TIME500MS)
					ThreadSleep(TIME1MS);

				LevelBefore = GetAnalogLevel(FRONT_GANTRY, headNo);
			}

			Err = MoveZDown(strPickZAxis, ZDownRatio, TimeOut, PickOffset[PickOrd].z, InposZDn, MsZDn, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("Pick ZDn Err"));
				TRACE(_T("[PWR] Pick(%s) ZDn Err,%d\n"), strPickZAxis, Err);
				return Err;
			}
		}

		if (gcStep->GetPartTorqueLimit(FdNo[PickOrd]).PickDown.Use == true || gcStep->GetPartTorqueLimit(FdNo[PickOrd]).PickDown2nd.Use == true) {
			torqueLimit = GetMaxZTorqueLimit(Gantry, headNo);
			RemoveSetHeadTorqueLimitEvent(Gantry, headNo, torqueLimit, GetTorqueOverSafetyZ());
		}

		//StopMonitor(strZAxis);
		//strFileName = GetTorqueMonitorFileName(strZAxis);
		//SendToZTorqueMonitorFile(strFileName);
		if (gcPowerLog->IsShowElapsedLog() == true) {
			Elapsed = _time_elapsed(GetTime);
			TRACE(_T("[PWR] Pick(%s) Dist:%.1f ZDn Elapsed,%d\n"), strPickZAxis, PickOffset[PickOrd].z - CurPos, Elapsed);
		}
		if (GetProdRunMode() == RUN_REAL) {
			if (pickNozzleType == 1) // Gripper
			{
				Err = SuctionOne(Gantry, headNo, true);
				if (Err != NO_ERR) {
					TRACE(_T("[PWR] Pick NozzleType(%d) SuctionOne Err,%d\n"), pickNozzleType, Err);
					return Err;
				}
			}
		}
		ThreadSleep(JobPickDelay[PickOrd]);
		//ReleaseIO = GetReleaseIONoFromReleaseNo(ReleaseNo[PickOrd]);
		//if (GetProdRunMode() == RUN_REAL)
		//{
		//	if (ReleaseNo[PickOrd] > 0)
		//	{
		//		if (FeederReadyIOType == 1)
		//		{
		//			TRACE(_T("[PWR] Pick Feeder(%03d) ReadyIOType(%d) No ReleaseNo,%d\n"), FdNo[PickOrd], FeederReadyIOType, ReleaseNo[PickOrd]);
		//		}
		//		else
		//		{
		//			TRACE(_T("[PWR] Pick ReleaseNo:%d OUTON\n"), ReleaseNo[PickOrd]);
		//			OutputOne(ReleaseIO, OUTON);
		//			//ThreadSleep(ReadyWaitDelay[PickOrd]);
		//		}
		//	}
		//}
		PickupWithComponentZ = GetInsertByZ(Gantry) - GetMaxComponentHeight() - pickNozzle.TipHeight + pickNozzle.PusherHeight - ComponentBodyHeight - ComponentLeadHeight;
		//if (gcPowerLog->IsShowRunLog() == true)
		{
			TRACE(_T("[PWR] Pick Pickup(%s) Target,%.3f MaxCompT,%.3f Tip,%.3f Pusher,%.3f Body,%.3f LeadHeight,%.3f\n"), strPickZAxis,
				PickupWithComponentZ, GetMaxComponentHeight(), pickNozzle.TipHeight, pickNozzle.PusherHeight, ComponentBodyHeight, ComponentLeadHeight);
		}
		if (PickupWithComponentZ > SAFTY_ZHEIGHT) {
			PickupWithComponentZ = PickupZStandBy;
			TRACE(_T("[PWR] Pick Pickup(%s) Safty Pickup,%.3f\n"), strPickZAxis, PickupWithComponentZ);
		}
		if (GetProdRunMode() == RUN_DRY)
			PickupWithComponentZ -= GetDryRunZHeightOffset();

		Limit limit = GetLimit(GetAxisIndexFromAliasName(strPickZAxis));
		if (limit.minus > PickupWithComponentZ) {
			TRACE(_T("[PWR] Pick ZUp Target position,%.3f is under minus limit,%.3f\n"), PickupWithComponentZ, limit.minus);
			PickupWithComponentZ = limit.minus + 1.0;
		}
		if (gcPowerLog->IsShowElapsedLog() == true)
			CurPos = ReadPosition(strPickZAxis);
		GetTime = _time_get();


		if (GetProdRunMode() == RUN_REAL) {
			if (ReleaseNo[PickOrd] > 0 && FeederReadyIOType == 0 && ReadOutputOne(ReleaseIO) == OUTOFF) {
				TRACE(_T("[PWR] Pick Fd:%d ReleaseNo:%d OUTON\n"), FdNo[PickOrd], ReleaseNo[PickOrd]);
				OutputOne(ReleaseIO, OUTON);

				bool readyOff = false;

				for (long waitCnt = 0; waitCnt < 1000; waitCnt++) {
					if (pFeeder[PickOrd]->GetStep() == FeederStep::NOTREADY) {
						TRACE(_T("[PWR] Pick Fd:%d FeederStep::NOTREADY OK\n"), FdNo[PickOrd]);
						readyOff = true;
						break;
					}
					ThreadSleep(TIME1MS);
				}

				if (readyOff == false) {
					TRACE(_T("[PWR] Pick Fd:%d FeederStep::NOTREADY Error\n"), FdNo[PickOrd]);
				}
			}
		}

		if (bManualRecog == true) {
			if (GetDivideInspect(FdNo[PickOrd]).Use == true) {
				TRACE(_T("[PWR] Manual Pick Divid ZUp %.3f\n"), PickupWithComponentZ);

				Err = MoveZUp(strPickZAxis, CompRatio[PickOrd].z, TimeOut, PickupWithComponentZ, InposZUp, MsZUp, true);
			}
			else {
				//리얼런과 동일하게 픽업.
				Err = MoveZUp(strPickZAxis, CompRatio[PickOrd].z, TimeOut, PickupWithComponentZ, InposZUp, MsZUp, true);
				//Err = ManualRecognitionMoveAllZUp(Gantry, GetStandByZ(Gantry), CompRatio[PickOrd].z, TIME5000MS);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("Pick ManualRecognitionMoveAllZUp Err"));
					TRACE(_T("[PWR] Pick ManualRecognitionMoveAllZUp Err,%d\n"), Err);
					return Err;
				}
			}

			LevelAfter = GetAnalogLevel(FRONT_GANTRY, headNo);
			MeasureDifferntLevel = (static_cast<double>(LevelAfter) - LevelBefore) * DifferntLevelMargin;
			SendSuctionDifferentLevel(FdNo[PickOrd], (long)MeasureDifferntLevel);
			TRACE(_T("[PWR] PickLabel %s Feeder:%d MeasureLevel Before:%d After:%d Result:%d\n"), (LPCTSTR)strPickZAxis, FdNo[PickOrd], LevelBefore, LevelAfter, (long)MeasureDifferntLevel);
		}
		else {
			Err = MoveZUp(strPickZAxis, CompRatio[PickOrd].z, TimeOut, PickupWithComponentZ, InposZUp, MsZUp, true);

			if (IsLabelTypeFeeder(FeederType) == true && GetProdRunMode() != RUN_DRY) {
				NowPocket++;
				SetTrayNowPocket(FdNo[PickOrd], NowPocket);
				SendTrayLastPocket(FdNo[PickOrd], NowPocket);
				double DiffEmpty = PickLevelInfo.DifferentLevel * EmptyLevelMargin;
				if (PickLevelInfo.Use == true && pickNozzleType == 0) {
					LevelAfter = GetAnalogLevel(FRONT_GANTRY, headNo);

					if (LevelAfter > LevelBefore + PickLevelInfo.DifferentLevel) {
						PickLevelInfo.FirstPocketFind = true;
						gcStep->SetPickLevelCheck(FdNo[PickOrd], PickLevelInfo);
						TRACE(_T("[PWR] PickLabel %s Feeder:%d PickOK Before:%d After:%d\n"), (LPCTSTR)strPickZAxis, FdNo[PickOrd], LevelBefore, LevelAfter);

						//if (MaxPocket <= NowPocket)
						//{
						//	pFeeder[PickOrd]->SetStep(FeederStep::WAIT_READYOFF);
						//}

					}
					else if (PickLevelInfo.FirstPocketFind == false && NowPocket < MaxPocket && LevelAfter < (LevelBefore + (long)DiffEmpty)) {
						TRACE(_T("[PWR] PickLabel %s Feeder:%d TryNext Before:%d After:%d Empty:%d\n"), (LPCTSTR)strPickZAxis, FdNo[PickOrd], LevelBefore, LevelAfter, (long)DiffEmpty);

						// 정말 픽업 실패 && 다음꺼 픽업해보자
						PickOrd--;
						continue;
					}
					else {
						TRACE(_T("[PWR] PickLabel %s Feeder:%d PickUp NG Before:%d After:%d\n"), (LPCTSTR)strPickZAxis, FdNo[PickOrd], LevelBefore, LevelAfter);

						CString strMsg;
						strMsg.Format(_T("%s Feeder%d Suction Level Error"), (LPCTSTR)strPickZAxis, FdNo[PickOrd]);
						Err = PICK_DIFFERENT_LEVEL_ERROR(FdNo[PickOrd]);
						Err = SendAlarm(Err, strMsg);
						return Err;
					}
				}
			}
			else if (IsTrayTypeFeeder(FeederType) == true && GetProdRunMode() != RUN_DRY) {
				NowPocket++;
				SetTrayNowPocket(FdNo[PickOrd], NowPocket);

				if (bManualRecog == false)
					SendTrayLastPocket(FdNo[PickOrd], NowPocket);

				if (IsPTFSS24DL(FeederType) == true) {
					MaxPocket = GetTrayMaxPocket(FdNo[PickOrd]);
					if (MaxPocket <= NowPocket) {
						TRACE(_T("[PWR] Pick After Tray FeederNo(%03d) Pocket Max:%d Now:%d\n"), FdNo[PickOrd], MaxPocket, NowPocket);
						long palletNo = gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]);
						gcPTFSS24DL->RunSetEmptyOnePallet(palletNo);

						SendEmpty(FdNo[PickOrd], EMPTY_READY_TIMEOUT, _T("Tray Pocket is out of range"));
						gcStep->SetSendEmpty(FdNo[PickOrd], true);
					}
				}

				if (FeederType == TYPE_SINGLE_TRAY_FEEDER) {
					MaxPocket = GetTrayMaxPocket(FdNo[PickOrd]);
					if (MaxPocket <= NowPocket) {
						TRACE(_T("[PWR] Pick After Tray FeederNo(%03d) Pocket Max:%d Now:%d\n"), FdNo[PickOrd], MaxPocket, NowPocket);
						const long palletNo = gcStep->GetPalletNoFromFeederNo(FdNo[PickOrd]);
						SingleTrayFeeder::GetInstance().TreatMessage(STFCommand::AUTO_SET_PALLET_EMPTY, palletNo - 1);
						SendEmpty(FdNo[PickOrd], EMPTY_READY_TIMEOUT, _T("Tray Pocket is out of range"));
						gcStep->SetSendEmpty(FdNo[PickOrd], true);
					}
				}

				if (IsTwinTrayFeeder(FeederType) == true) {
					MaxPocket = GetTrayMaxPocket(FdNo[PickOrd]);
					if (MaxPocket <= NowPocket) {
						TRACE(_T("[PWR][NEW TTF] Pick After Tray FeederNo(%03d) Pocket Max:%d Now:%d\n"), FdNo[PickOrd], MaxPocket, NowPocket);

						SendEmpty(FdNo[PickOrd], EMPTY_READY_TIMEOUT, _T("Tray Pocket is out of range"));
						gcStep->SetSendEmpty(FdNo[PickOrd], true);
					}
				}
			}
		}

		//ReleaseIO = GetReleaseIONoFromReleaseNo(ReleaseNo[PickOrd]);
		if (GetProdRunMode() == RUN_REAL && ReleaseNo[PickOrd] > 0 && ReadOutputOne(ReleaseIO) == OUTON) {
			if (FeederReadyIOType == 1) {
				TRACE(_T("[PWR] Pick Fd:%d ReleaseNo:%d OUTOFF\n"), FdNo[PickOrd], ReleaseNo[PickOrd]);
				OutputOne(ReleaseIO, OUTOFF);
			}
			else if (FeederReadyIOType == 0) {
				TRACE(_T("[PWR] Pick Fd:%d ReleaseNo:%d OUTOFF\n"), FdNo[PickOrd], ReleaseNo[PickOrd]);
				OutputOne(ReleaseIO, OUTOFF);
			}
		}

		if (bManualRecog == false) {
			if (infoTurnUnit.Type == TurnUnitType::None) {
				SendToPickupStatisticsComplete(FdNo[PickOrd], NozzleNo);

				lastPick.Enable = true;
				lastPick.Exist = true;
			}
			else {
				lastPick.Insert.HeadNo = headNo;
				lastPick.Enable = false;
				lastPick.Exist = true;
			}
		}
		else {
			lastPick.Enable = false;
			lastPick.Exist = true;
			lastPick.Package.Height = gcStep->GetComponentHeightFromFdNo(FdNo[PickOrd]);
			lastPick.Package.LeadHeight = gcStep->GetComponentLeadHeightFromFdNo(FdNo[PickOrd]);
		}

		gcLastPickFront->SetHeadData(headNo, lastPick);


		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Pick ZUp Err"));
			TRACE(_T("[PWR] Pick(%s) ZUp Err,%d\n"), strPickZAxis, Err);
			return Err;
		}
		if (gcPowerLog->IsShowElapsedLog() == true) {
			Elapsed = _time_elapsed(GetTime);
			TargetPos = ReadPosition(strPickZAxis);
			TRACE(_T("[PWR] Pick(%s) Dist:%.3f ZUp Elapsed,%d\n"), strPickZAxis, TargetPos - CurPos, Elapsed);
		}

		DISCARD_PICK discardToPick;
		discardToPick.FeederNo = FdNo[PickOrd];
		discardToPick.pt.x = pt.x;
		discardToPick.pt.y = pt.y;
		discardToPick.pt.r = PickOffset[PickOrd].r;
		discardToPick.pt.z = PickOffset[PickOrd].z;
		discardToPick.FeederType = FeederType;
		discardToPick.PackagaName = gcStep->GetPackageName(FdNo[PickOrd]);
		discardToPick.DiscardMethod = gcStep->GetDiscardMethod(FdNo[PickOrd]);
		gcStep->SetDiscardToPick(headNo, discardToPick);
		gcStep->SetDiscardToPick(HeadNo[PickOrd], discardToPick);

		if ((IsPTFSS24DL(FeederType) == true || FeederType == TYPE_SINGLE_TRAY_FEEDER) && bManualRecog == false) {
			long NextPickTTFFeeder = GetNextPickFeederNoTF(FeederType, PickOrd);

			if (NextPickTTFFeeder != 0) {
				long palletNo = gcStep->GetPalletNoFromFeederNo(NextPickTTFFeeder);
				if (IsPTFSS24DL(FeederType) == true) {
					gcPTFSS24DL->RunPalletPull(palletNo, false, TIME1000MS);
				}
				else// FeederType == SingleTrayFeeder::FEEDER_TYPE_SINGLE_TRAY_FEEDER
				{
					SingleTrayFeeder::GetInstance().PullPallet(palletNo, false, false);
				}
			}
			else if (GetMaxPickOrder() == PickOrd + 1) {
				long maxInsertCurNo = 0;
				User_PickOrder pickInfo;
				for (long i = 0; i < GetMaxPickOrder(); i++) {
					pickInfo = gcStep->GetUserPickOrderFromIndex(PickOrd + 1);
					if (pickInfo.InsertCurNo > maxInsertCurNo) {
						maxInsertCurNo = pickInfo.InsertCurNo;
					}
				}

				long ptfFeederNo = GetPTFSS24DLNextStepPalletNo(FeederType, maxInsertCurNo + 1, true, FeederType == TYPE_SINGLE_TRAY_FEEDER);
				if (ptfFeederNo == 0) {
					ptfFeederNo = GetPTFSS24DLNextStepPalletNo(FeederType, 1, false, FeederType == TYPE_SINGLE_TRAY_FEEDER);
				}

				if (ptfFeederNo != 0) {
					if (IsPTFSS24DL(FeederType) == true) {
						long PalletNo = gcStep->GetPalletNoFromFeederNo(ptfFeederNo);
						TRACE(_T("[PWR] PTFSS24DL Request Feeder:%d After Last Pick"), ptfFeederNo);
						gcPTFSS24DL->RunPalletPull(PalletNo, false, TIME1000MS);
					}
					else //FeederType == SingleTrayFeeder::FEEDER_TYPE_SINGLE_TRAY_FEEDER
					{
						const int palletNo = gcStep->GetPalletNoFromFeederNo(ptfFeederNo);
						TRACE(_T("[PWR] SingleTrayFeeder Request Feeder:%d After Last Pick"), ptfFeederNo);
						SingleTrayFeeder::GetInstance().PullPallet(palletNo, false, false);
					}
				}
			}
		}
		if (IsTwinTrayFeeder(FeederType) == true && bManualRecog == false) {
			long NextPickTTFFeeder = GetNextPickFeederNoTF(FeederType, PickOrd);
			if (NextPickTTFFeeder != 0) {
				long palletNo = gcStep->GetPalletNoFromFeederNo(NextPickTTFFeeder);
				TTFCurrMsg = CTTF->requestTTFPallet(FeederType, NextPickTTFFeeder, palletNo);
			}
			else if (GetMaxPickOrder() == PickOrd + 1) {
				long maxInsertCurNo = 0;
				User_PickOrder pickInfo;
				for (long i = 0; i < GetMaxPickOrder(); i++) {
					pickInfo = gcStep->GetUserPickOrderFromIndex(PickOrd + 1);
					if (pickInfo.InsertCurNo > maxInsertCurNo) {
						maxInsertCurNo = pickInfo.InsertCurNo;
					}
				}

				long ttfFeederNo = CTTF->getTTFNextStepFeederNo(FeederType, maxInsertCurNo + 1, true);
				if (ttfFeederNo == 0) {
					ttfFeederNo = CTTF->getTTFNextStepFeederNo(FeederType, 1, false);
				}
				if (ttfFeederNo != 0) {
					long PalletNo = gcStep->GetPalletNoFromFeederNo(ttfFeederNo);
					TRACE(_T("[PWR][NEW TTF] TTF Request Feeder:%d After Last Pick"), ttfFeederNo);
					TTFCurrMsg = CTTF->requestTTFPallet(FeederType, ttfFeederNo, PalletNo);
				}
			}
		}

		if (infoTurnUnit.Type == TurnUnitType::FuseTurn) {
			Point_XY ptTray;
			ptTray.x = infoTurnUnit.PtTray.x;
			ptTray.y = infoTurnUnit.PtTray.y;
			Ratio_XYRZ ratioComp = CompRatio[PickOrd];

			Err = MoveR(strPickRAxis, ratioComp.r, TimeOut, infoTurnUnit.PtTray.r, InposR, MsR, false);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit MoveR Err"));
				return Err;
			}

			Err = MoveXy(Gantry, headNo, ptTray, MoveRatio.xy, InposXY, MsXy, TimeOut);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit MoveXy Err"));
				return Err;
			}

			Err = WaitR(strPickRAxis, infoTurnUnit.PtTray.r, InposR, TimeOut);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit WaitR Err"));
				return Err;
			}

			Err = gcFuseTurnUnit->CheckPrepare(TIME3000MS);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit CheckPrepare Err"));
				return Err;
			}

			long nozzleNoPick = GetGlobalNozzleNo(headNo);
			NOZZLE nozzleInfo = GetGlobalNozzleInformation(nozzleNoPick);
			double turnunitTrayZ = infoTurnUnit.PtTray.z - nozzleInfo.TipHeight + nozzleInfo.PusherHeight;

			Err = MoveZDown(strPickZAxis, ratioComp.z, TimeOut, turnunitTrayZ, InposZDn, MsZDn, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit Tray Put Down Err"));
				return Err;
			}

			SuctionOne(Gantry, headNo, false);
			BlowOne(Gantry, headNo, true);
			long BlowDelay = gcStep->GetPickDelayFromFdNo(FdNo[PickOrd]);
			ThreadSleep(BlowDelay);

			BlowOne(Gantry, headNo, false);
			Err = MoveZUp(strPickZAxis, 1.0, TimeOut, PickupZStandBy, InposZUp, MsZUp, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit Z Up before fuse turn unit turning Err"));
				return Err;
			}

			lastPick.Enable = false;
			lastPick.Exist = false;

			gcLastPickFront->SetHeadData(headNo, lastPick);

			Sleep(TIME500MS);

			Err = gcFuseTurnUnit->ActTurning();
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit ActTurning Err"));
				return Err;
			}

			Err = MoveR(strRAxis, ratioComp.r, TimeOut, infoTurnUnit.PtPocket.r, InposR, MsR, false);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit MoveR after ActTurning Err"));
				return Err;
			}

			//const Point_XY ptPocketXY = Point_XY{ infoTurnUnit.PtPocket.x , infoTurnUnit.PtPocket.y };
			Err = MoveXy(Gantry, HeadNo[PickOrd], Point_XY{ infoTurnUnit.PtPocket.x, infoTurnUnit.PtPocket.y }, MoveRatio.xy, InposXY, MsXy, TimeOut);//
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit MoveXy after ActTurning Err"));
				return Err;
			}

			Err = WaitR(strRAxis, infoTurnUnit.PtPocket.r, InposR, TimeOut);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit WaitR after ActTurning Err"));
				return Err;
			}

			long nozzleNoInsert = GetGlobalNozzleNo(HeadNo[PickOrd]);
			nozzleInfo = GetGlobalNozzleInformation(nozzleNoInsert);
			double turnunitPocketZ = infoTurnUnit.PtPocket.z - nozzleInfo.TipHeight + nozzleInfo.PusherHeight;

			//const double turnUnitPocketZ = infoTurnUnit.PtPocket.z - nozzleInfo.TipHeight + nozzleInfo.PusherHeight;
			Err = MoveZDown(strZAxis, ratioComp.z, TimeOut, turnunitPocketZ, InposZDn, MsZDn, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit MoveZDown after ActTurning Err"));
				return Err;
			}

			SuctionOne(Gantry, HeadNo[PickOrd], true);
			long PickDelay = gcStep->GetPickDelayFromFdNo(FdNo[PickOrd]);
			ThreadSleep(PickDelay);

			//CFuseTurnUnit::ActTurning() 동작에서 HoldBackward 동작 포함시킴. 20240710.
			//gcFuseTurnUnit->ActHoldBackward();
			//if (gcFuseTurnUnit->CheckHoldBackward(3000) != NO_ERR)
			//{
			//    Err = ERR_FUSETURN_TURN_BACKWARD;
			//    Err = SendAlarm(Err, _T("FuseTurnUnit Hold Backward Failed after ActTurning from pocket."));
			//    return Err;
			//}

			Err = MoveZUp(strZAxis, ratioComp.z, TimeOut, PickupWithComponentZ, InposZUp, MsZUp, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("FuseTurnUnit Z Up Err"));
				return Err;
			}

			if (bManualRecog == false) {
				SendToPickupStatisticsComplete(FdNo[PickOrd], NozzleNo);

				lastPick.Enable = true;
				lastPick.Exist = true;
			}
			else {
				lastPick.Enable = false;
				lastPick.Exist = true;
			}
			lastPick.Insert.HeadNo = HeadNo[PickOrd];
			gcLastPickFront->SetHeadData(HeadNo[PickOrd], lastPick);
		}
		else if (infoTurnUnit.Type == TurnUnitType::PushAndTurn) {
			Point_XY ptTray;
			ptTray.x = infoTurnUnit.PtTray.x;
			ptTray.y = infoTurnUnit.PtTray.y;
			Ratio_XYRZ ratioComp = CompRatio[PickOrd];

			Err = MoveR(strPickRAxis, ratioComp.r, TimeOut, infoTurnUnit.PtTray.r, InposR, MsR, false);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("TurnUnit Tray MoveR Err"));
				return Err;
			}

			Err = MoveXy(Gantry, headNo, ptTray, MoveRatio.xy, InposXY, MsXy, TimeOut);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("TurnUnit Tray MoveXY Err"));
				return Err;
			}

			Err = WaitR(strPickRAxis, infoTurnUnit.PtTray.r, InposR, TimeOut);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("TurnUnit Tray WaitR Err"));
				return Err;
			}

			ULONGLONG waitTime = _time_get();

			while (true) {
				if (bManualRecog == true) {
					if (GetGlobalStatusError() == true) {
						TRACE(_T("[PWR] Pick Feeder(%03d) TurnUnit TimeOut FeedWait\n"), FdNo[PickOrd]);
						return STOP_NOW;
					}
				}
				else {
					if (GetGlobalStatusError() == true || GetMachineState() == STATE_STOPNOW || GetRunModeNoLog() == NORMAL_MODE) {
						TRACE(_T("[PWR] Pick Feeder(%03d) TurnUnit TimeOut FeedWait\n"), FdNo[PickOrd]);
						return STOP_NOW;
					}
				}

				if (infoTurnUnit.Location == 0 && gcTurnUnitLeft->GetStep() == TurnUnitStep::FEED_WAIT)
					break;

				if (infoTurnUnit.Location == 1 && gcTurnUnitRight->GetStep() == TurnUnitStep::FEED_WAIT)
					break;

				if (infoTurnUnit.Location == 0 && gcTurnUnitLeft->GetStep() == TurnUnitStep::STOP)
					return STOP_NOW;

				if (infoTurnUnit.Location == 1 && gcTurnUnitRight->GetStep() == TurnUnitStep::STOP)
					return STOP_NOW;

				if (_time_elapsed(waitTime) > tunrunitTimeOut) {
					Err = SendAlarm(ERR_TURNUNIT_TIMEOUT_FEEDWAIT(infoTurnUnit.Location), _T("TurnUnit TimeOut FeedWait"));
					return Err;
				}

				ThreadSleep(TIME10MS);
			}

			long nozzleNoPick = GetGlobalNozzleNo(headNo);
			NOZZLE nozzleInfo = GetGlobalNozzleInformation(nozzleNoPick);
			double turnunitTrayZ = infoTurnUnit.PtTray.z - nozzleInfo.TipHeight + nozzleInfo.PusherHeight;

			Err = MoveZDown(strPickZAxis, ratioComp.z, TimeOut, turnunitTrayZ, InposZDn, MsZDn, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("TurnUnit Tray Put Down Err"));
				return Err;
			}

			long BlowDelay = gcStep->GetBlowDelayFromFdNo(FdNo[PickOrd]);
			long ReleaseDelay = gcStep->GetReleaseDelayFromFdNo(FdNo[PickOrd]);

			SuctionOne(Gantry, headNo, false);
			if (BlowDelay > 0) {
				BlowOne(Gantry, headNo, true);
				ThreadSleep(BlowDelay);
				BlowOne(Gantry, headNo, false);
			}

			ThreadSleep(ReleaseDelay);

			User_PickOrder pickInfo = gcStep->GetUserPickOrderFromIndex(PickOrd + 1);
			long nozzleNoInsert = gcStep->GetNozzleNoFromInsertNo(pickInfo.InsertCurNo);
			if (bManualRecog == true) {
				nozzleNoInsert = gcStep->GetNozzleNoFromInsertNo(1);
			}

			if (GetGlobalNozzleNo(HeadNo[PickOrd]) != nozzleNoInsert) {
				if (gcCAutoNozzleChange->IsOldMode() == true) {
					gcCAutoNozzleChange->ActBaseLock(BASE_LOCK);
					gcCAutoNozzleChange->GetBaseLockWait(BASE_LOCK, TIME1MS);
					gcCAutoNozzleChange->ActBaseUpDown(BASE_UP);
				}
				else {
					gcCAutoNozzleChange->ActBaseUpDown(BASE_UP);
					gcCAutoNozzleChange->ActBaseLock(BASE_UNLOCK);
				}
			}

			Err = MoveZUp(strPickZAxis, 1.0, TimeOut, PickupWithComponentZ, InposZUp, MsZUp, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("TurnUnit Tray Z Up Err"));
				return Err;
			}

			lastPick.Enable = false;
			lastPick.Exist = false;

			gcLastPickFront->SetHeadData(headNo, lastPick);

			if (infoTurnUnit.Location == 0)
				gcTurnUnitLeft->SetStep(TurnUnitStep::FEED_END);
			else
				gcTurnUnitRight->SetStep(TurnUnitStep::FEED_END);

			if (GetGlobalNozzleNo(HeadNo[PickOrd]) != nozzleNoInsert) {
				Err = gcCAutoNozzleChange->NozzleHold(Gantry, HeadNo[PickOrd], nozzleNoInsert, false);
				if (Err != NO_ERR) {
					Err = SendAlarm(Err, _T("TurnUnit Anc Err"));
					return Err;
				}
			}

			gcCAutoNozzleChange->ActBaseLock(BASE_LOCK);
			if (gcCAutoNozzleChange->IsOldMode() == true) {
				gcCAutoNozzleChange->GetBaseLockWait(BASE_LOCK, TIME1MS);
			}
			gcCAutoNozzleChange->ActBaseUpDown(BASE_DOWN);

			Point_XY ptPocket;
			ptPocket.x = infoTurnUnit.PtPocket.x;
			ptPocket.y = infoTurnUnit.PtPocket.y;

			Err = MoveR(strRAxis, 1.0, TimeOut, infoTurnUnit.PtPocket.r, InposR, MsR, false);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("TurnUnit Pocket MoveR Err"));
				return Err;
			}

			Err = MoveXy(Gantry, HeadNo[PickOrd], ptPocket, 1.0, InposXY, MsXy, TimeOut);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("TurnUnit Pocket MoveXY Err"));
				return Err;
			}

			Err = WaitR(strRAxis, infoTurnUnit.PtPocket.r, InposR, TimeOut);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("TurnUnit Pocket WaitR Err"));
				return Err;
			}

			waitTime = _time_get();

			while (true) {
				if (bManualRecog == true) {
					if (GetGlobalStatusError() == true) {
						TRACE(_T("[PWR] Pick Feeder(%03d) TurnUnit TimeOut ReadyWait\n"), FdNo[PickOrd]);
						return STOP_NOW;
					}
				}
				else {
					if (GetGlobalStatusError() == true || GetMachineState() == STATE_STOPNOW || GetRunModeNoLog() == NORMAL_MODE) {
						TRACE(_T("[PWR] Pick Feeder(%03d) TurnUnit TimeOut ReadyWait\n"), FdNo[PickOrd]);
						return STOP_NOW;
					}
				}

				if (infoTurnUnit.Location == 0 && gcTurnUnitLeft->GetStep() == TurnUnitStep::READY)
					break;

				if (infoTurnUnit.Location == 1 && gcTurnUnitRight->GetStep() == TurnUnitStep::READY)
					break;

				if (infoTurnUnit.Location == 0 && gcTurnUnitLeft->GetStep() == TurnUnitStep::STOP)
					return STOP_NOW;

				if (infoTurnUnit.Location == 1 && gcTurnUnitRight->GetStep() == TurnUnitStep::STOP)
					return STOP_NOW;

				if (_time_elapsed(waitTime) > tunrunitTimeOut) {
					Err = SendAlarm(ERR_TURNUNIT_TIMEOUT_READY(infoTurnUnit.Location), _T("TurnUnit TimeOut ReadyWait"));
					return Err;
				}

				ThreadSleep(TIME10MS);
			}

			nozzleInfo = GetGlobalNozzleInformation(nozzleNoInsert);
			double turnunitPocketZ = infoTurnUnit.PtPocket.z - nozzleInfo.TipHeight + nozzleInfo.PusherHeight;
			Err = MoveZDown(strZAxis, ZDownRatio, TimeOut, turnunitPocketZ, InposZDn, MsZDn, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("TurnUnit Pocket Pick Down Err"));
				return Err;
			}

			SuctionOne(Gantry, HeadNo[PickOrd], true);
			long PickDelay = gcStep->GetPickDelayFromFdNo(FdNo[PickOrd]);

			ThreadSleep(PickDelay);

			Err = MoveZUp(strZAxis, ratioComp.z, TimeOut, PickupWithComponentZ, InposZUp, MsZUp, true);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("TurnUnit Pocket Z Up Err"));
				return Err;
			}

			if (infoTurnUnit.Location == 0)
				gcTurnUnitLeft->SetStep(TurnUnitStep::PICK_END);
			else
				gcTurnUnitRight->SetStep(TurnUnitStep::PICK_END);

			if (bManualRecog == false)
			{
				SendToPickupStatisticsComplete(FdNo[PickOrd], NozzleNo);

				lastPick.Enable = true;
				lastPick.Exist = true;
			}
			else
			{
				lastPick.Enable = false;
				lastPick.Exist = true;
			}
			lastPick.Insert.HeadNo = HeadNo[PickOrd];
			gcLastPickFront->SetHeadData(HeadNo[PickOrd], lastPick);
		}
	}

	if (gcStep->GetRecogTableBy1stInsertOrder() == FRONT_STAGE) {
		Err = gPartDropGetResult(FRONT_STAGE);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Drop object on the camera"));
			return Err;
		}
	}

	if (Err != NO_ERR) {
		for (long PickOrd = 0; PickOrd < GetMaxPickOrder(); ++PickOrd) {
			HeadNo[PickOrd] = GetPickupHeadNo(PickOrd + 1);
			FdNo[PickOrd] = GetFdNoFromPickOrder(PickOrd + 1);
			if (HeadNo[PickOrd] == 0) continue;
			if (FdNo[PickOrd] == 0) continue;
			ReadyTimeOutEmpty = GetReadyTimeOutEmpty(FdNo[PickOrd]);
			if (ReadyTimeOutEmpty > 0) {
				Err = READYTIMEOUTEMPTY(FdNo[PickOrd]);
				break;
			}
		}
	}
	return Err;
}

Ratio_XYRZ CPick::GetMinRatio() {
	Ratio_XYRZ MinRatio;
	MinRatio = gcStep->GetMinRatio();
	return MinRatio;
}


Ratio_XYRZ CPick::GetPickRatio(long PickOrder) {
	Ratio_XYRZ PickRatio;
	PickRatio = gcStep->GetPickRatio(PickOrder);
	return PickRatio;
}

long CPick::SetTrayNowPocket(long FeederNo, long NowPocket) {
	long Err = NO_ERR;
	gcStep->SetTrayNowPocket(FeederNo, NowPocket);
	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR] SetTrayNowPocket FeederNo:%d NowPocket:%d\n"), FeederNo, NowPocket);
	}
	return Err;
}

bool CPick::WaitTargetLevel(long HeadNo, long TargetLevel, long LowHigh, long WaitTime) {
	long level = 0;
	long time = 0;

	while (1) {
		level = GetAnalogLevel(FRONT_GANTRY, HeadNo);

		if (LowHigh == 0 && level < TargetLevel) // low
		{
			TRACE(_T("[PWR] WaitTargetLevel Head:%d Target:%d LowHigh:%d Result:%d Wait:%d\n"), HeadNo, TargetLevel, LowHigh, level, time);

			return true;
		}
		else if (LowHigh == 1 && level > TargetLevel) // high
		{
			TRACE(_T("[PWR] WaitTargetLevel Head:%d Target:%d LowHigh:%d Result:%d Wait:%d\n"), HeadNo, TargetLevel, LowHigh, level, time);

			return true;
		}

		time++;
		if (time > WaitTime) {
			break;
		}
		ThreadSleep(TIME1MS);

	}

	TRACE(_T("[PWR] WaitTargetLevel fail. Head:%d Target:%d LowHigh:%d Result:%d Wait:%d\n"), HeadNo, TargetLevel, LowHigh, level, time);

	return false;
}

//void CPick::PartDropLedOn(long CamTable)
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
//
//}
//
//
//void CPick::PartDropProcess(long CamTable)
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
//long CPick::PartDropGetResult(long CamTable)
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

long CPick::GetInsertNoFromInsertOrder(long insertOrd) {
	long InsertNo = 0;
	InsertNo = gcStep->GetInsertNoFromInsertOrder(insertOrd);
	return InsertNo;
}

long CPick::GetRecognitionTable(long insertNo) {
	long RecognitionTable = FRONT_GANTRY;
	RecognitionTable = gcStep->GetRecognitionTable(insertNo);
	return RecognitionTable;
}

void CPick::SetFeederEmptyDisplay(long FeederNo, bool set) {
	gcStep->SetFeederEmptyDisplay(FeederNo, set);
}

bool CPick::GetFeederEmptyDisplay(long FeederNo) {
	return gcStep->GetFeederEmptyDisplay(FeederNo);
}

DIVIDE_INSPECT CPick::GetDivideInspect(long FeederNo) {
	return gcStep->GetDivideInspect(FeederNo);
}

bool CPick::IsFeederTypeTTF(long FeederNo)
{
	long FeederType = GetFeederType(FeederNo);

	if (FeederType == TYPE_TTF1) {
		return true;
	}
	else if (FeederType == TYPE_TTF2) {
		return true;
	}
	return false;
}

long CPick::GetNextPickFeederNoTF(long TTFType, long StartPickOrd) {
	long HeadNo;
	long FeederNo;
	long MaxPocket;
	long NowPocket;

	TRACE(_T("[PWR] TF%d GetNextPickFeederNoTF Start PickOrd:%d"), TTFType == TYPE_TTF1 ? 1 : 2, StartPickOrd);

	for (long PickOrd = StartPickOrd + 1; PickOrd < GetMaxPickOrder(); ++PickOrd) {
		HeadNo = GetPickupHeadNo(PickOrd + 1);
		FeederNo = GetFdNoFromPickOrder(PickOrd + 1);
		if (HeadNo == 0) continue;
		if (FeederNo == 0) continue;
		if (gcStep->GetSendEmpty(FeederNo) == true) continue;
		if (gcStep->GetFeederType(FeederNo) != TTFType) continue;
		MaxPocket = gcStep->GetTrayMaxPocket(FeederNo);
		NowPocket = gcStep->GetTrayNowPocket(FeederNo);
		if (MaxPocket <= NowPocket) continue;
		TRACE(_T("[PWR] TF%d GetNextPickFeederNoTF Find FeederNo:%d PickOrd:%d"), TTFType == TYPE_TTF1 ? 1 : 2, FeederNo, PickOrd);
		return FeederNo;

	}

	return 0;
}

Ratio_XYRZ CPick::GetMinRatioLastPickData() {
	long Gantry = m_Gantry;
	LASTPICK data;
	long insertNo = MAXINSERTNO;
	Ratio_XYRZ MinRatio;
	Ratio_XYRZ tempRatio;

	MinRatio.xy = MinRatio.z = MinRatio.r = 1.0;

	for (long head = 1; head <= MAXUSEDHEADNO; head++) {
		data = gcLastPickFront->GetHeadData(head);

		if (data.Exist == true && data.Insert.index > 0) {
			if (gcStep->GetFeederUse(data.Insert.FeederNo) == 1) {
				tempRatio = gcStep->GetRatioFromFdNo(data.Insert.FeederNo);
			}
			else {
				tempRatio.xy = tempRatio.r = tempRatio.z = 0.3;
				TRACE(_T("[PWR] LastPickData NouseFeeder:%d\n"), data.Insert.FeederNo);
			}

			if (tempRatio.xy < MinRatio.xy) {
				MinRatio.xy = tempRatio.xy;
			}

			if (tempRatio.r < MinRatio.r) {
				MinRatio.r = tempRatio.r;
			}

			if (tempRatio.z < MinRatio.z) {
				MinRatio.z = tempRatio.z;
			}
		}
	}

	TRACE(_T("[PWR] LastPickData Pick MinRatio XY %.1f R %.1f Z %.1f\n"), MinRatio.xy * 100.0, MinRatio.r * 100.0, MinRatio.z * 100.0);
	return MinRatio;
}

long CPick::GetPTFSS24DLNextStepPalletNo(long TTFType, long StartInsertNo, bool CheckInsertEnd, const bool isSingleTrayFeeder) {
	long MaxInsertCount = gcStep->GetMaxInsertCount();
	long Conveyor = FRONT_CONV;
	long Gantry = FRONT_GANTRY;
	long Block = 0;
	long FeederNo, NextFeederNo, FeederResult = 0;
	long StepNo = 0, InsertNo = 0, StepNo2nd = 0, PickOrder = 0, PickOrder2nd = 0;
	bool FindStep = false;
	long Result = 0;
	long PrevInsertNo = 0;
	long MaxPocket;
	long NowPocket;
	bool isEmptyUpper = false;
	bool isEmptyLower = false;
	if (isSingleTrayFeeder == false && GetUsePTFSS24DL() == false) {
		return 0;
	}
	else if (isSingleTrayFeeder == true && SingleTrayFeeder::GetInstance().GetUse() == false) {
		return 0;
	}

	if (isSingleTrayFeeder == false && gcReadJobFile->GetProduction().RefillModePTFSS24DL == 1) {
		gcStep->CheckPTFSS24DLMagazineEmptyNonStopLastPick(&isEmptyUpper, &isEmptyLower);
	}
	else if (isSingleTrayFeeder == true) {
		SingleTrayFeeder::GetInstance().CheckMagazineEmpty(*gcStep, *gcReadJobFile, isEmptyUpper, isEmptyLower);
	}

	TRACE(_T("[PWR] GetPTFSS24DLNextStepPalletNo TF:%d Start InsertNo:%d"), TTFType, StartInsertNo);

	for (long InsertLoop = StartInsertNo; InsertLoop <= MAXINSERTNO; InsertLoop++) {
		FeederNo = gcStep->GetFeederNoFromLastUsed(InsertLoop);

		if (gcReadJobFile->GetPcb().UseBlockType == PCB_MAXTRIX || gcReadJobFile->GetPcb().UseBlockType == PCB_NON_MAXTRIX) {
			Block = gcReadJobFile->GetInsertInfo(InsertLoop).BlockNo;
			if (gcReadJobFile->GetBlockOrigin(Block).Use == NO_USE || gcStep->GetBlockSkipHM(Block) == BLOCK_SKIP) {
				continue;
			}
		}

		if (gcStep->GetUseFromInsertNo(InsertLoop) == 0) {
			continue;
		}

		if (CheckInsertEnd == true) {
			if (GetInsertEnd(Conveyor, Gantry, Block, InsertLoop) == INSERT_END) {
				continue;
			}
		}

		if (gcStep->GetFeederUse(FeederNo) == 0) {
			continue;
		}

		if (gcStep->GetFeederType(FeederNo) != TTFType) {
			continue;
		}

		MaxPocket = gcStep->GetTrayMaxPocket(FeederNo);
		NowPocket = gcStep->GetTrayNowPocket(FeederNo);

		bool nextFind = false;
		long PalletNo = gcStep->GetPalletNoFromFeederNo(FeederNo);

		if (isSingleTrayFeeder == false && gcPTFSS24DL->IsUpperPallet(PalletNo) == true && isEmptyUpper == true) {
			nextFind = true;
		}

		if (isSingleTrayFeeder == false && gcPTFSS24DL->IsLowerPallet(PalletNo) == true && isEmptyLower == true) {
			nextFind = true;
		}

		if (isSingleTrayFeeder == true && SingleTrayFeeder::IsUpperPallet(PalletNo - 1) == true && isEmptyUpper == true) {
			nextFind = true;
		}

		if (isSingleTrayFeeder == true && SingleTrayFeeder::IsLowerPallet(PalletNo - 1) == true && isEmptyLower == true) {
			nextFind = true;
		}

		if (gcStep->GetSendEmpty(FeederNo) == true || MaxPocket <= NowPocket || gcStep->IsEmptyAlarmPalletPTFSS24DL(FeederNo, isSingleTrayFeeder) == true || nextFind == true) {
			NextFeederNo = gcStep->SearchingNextFeederNoFromOriginalFeederNo(FeederNo);

			if (NextFeederNo == 0) {
				continue;
			}

			FeederNo = NextFeederNo;
		}

		if (FindStep == false) {
			StepNo = gcStep->GetRunStepNo(InsertLoop);
			PickOrder = gcStep->GetPickOrderFromInsertNo(InsertLoop);
			FeederResult = FeederNo;
			FindStep = true;

			TRACE(_T("[PWR] GetPTFSS24DLNextStepPalletNo TF:%d NextStep:%d Insert:%d PickOrd:%d Feeder:%d"), TTFType, StepNo, InsertLoop, PickOrder, FeederResult);
		}
		else {
			StepNo2nd = gcStep->GetRunStepNo(InsertLoop);
			PickOrder2nd = gcStep->GetPickOrderFromInsertNo(InsertLoop);

			if (StepNo != StepNo2nd) {
				break;
			}
			else {
				if (PickOrder > PickOrder2nd) {
					PickOrder = PickOrder2nd;
					FeederResult = FeederNo;
					TRACE(_T("[PWR] GetPTFSS24DLNextStepPalletNo TF:%d SameStep:%d Insert:%d PickOrd:%d Feeder:%d"), TTFType, StepNo, InsertLoop, PickOrder, FeederResult);
				}
			}
		}
	}

	TRACE(_T("[PWR] GetPTFSS24DLNextStepPalletNo TF:%d Complete FeederNo:%d"), TTFType, FeederResult);
	return FeederResult;
}

long CPick::ClinchingPrepare() {
	if (GetClinchingUse() == false) {
		return 0;
	}

	long insertNo = GetInsertNoFromInsertOrder(1);
	std::deque<ClinchingData> cliList = gcReadJobFile->GetClinchingListUsed(insertNo);

	if (cliList.size() > 0) {
		ClinchingData cliData = cliList.at(0);
		cliData.CompenFiducial = false;
		cliData.pt.z = gcReadJobFile->GetClinchingStandby().z;
		gcClinching->AddClinchingMessage(cliData);
	}

	return 0;
}

//void CPick::CheckPTFSS24DLMagazineEmptyNonStopLastPick(bool* EmptyUpper, bool* EmptyLower)
//{
//	CString strFunc(__func__);
//
//	long Conveyor = FRONT_CONV;
//	long Gantry = FRONT_GANTRY;
//	long Block = 0;
//	long FeederNo;
//	long FeederType;
//
//	long TrayMaxPocket;
//	long TrayNowPocket;
//
//	bool OpenUpper = false;
//	bool OpenLower = false;
//
//	long PalletNo;
//
//	if (GetUsePTFSS24DL() == false)
//	{
//		return;
//	}
//
//	for (long insertNo = 1; insertNo <= MAXINSERTNO; insertNo++)
//	{
//		if (gcStep->GetUseFromInsertNo(insertNo) == 0)
//		{
//			continue;
//		}
//
//		FeederNo = gcStep->GetFeederNoFromInsertNo(insertNo);
//		FeederType = gcStep->GetFeederType(FeederNo);
//
//		if (IsPTFSS24DL(FeederType) == false)
//		{
//			continue;
//		}
//
//		if (gcStep->GetFeederUse(FeederNo) == 0)
//		{
//			continue;
//		}
//
//		std::deque<long> NextFeederList = gcReadJobFile->GetNextFeederList(FeederNo);
//
//		long RemainCntUpper = 0;
//		long RemainCntLower = 0;
//		long EmptyCntUpper = 0;
//		long EmptyCntLower = 0;
//
//		for (long cnt = 0; cnt < NextFeederList.size(); cnt++)
//		{
//			TrayMaxPocket = gcStep->GetTrayMaxPocket(NextFeederList.at(cnt));
//			TrayNowPocket = gcStep->GetTrayNowPocket(NextFeederList.at(cnt));
//
//			PalletNo = gcStep->GetPalletNoFromFeederNo(NextFeederList.at(cnt));
//
//			if (gcPTFSS24DL->IsUpperPallet(PalletNo) == true)
//			{
//				//if (TrayMaxPocket <= TrayNowPocket)
//				if (gcStep->GetSendEmpty(NextFeederList.at(cnt)) == true || TrayMaxPocket <= TrayNowPocket)
//				{
//					EmptyCntUpper++;
//				}
//				else
//				{
//					RemainCntUpper++;
//				}
//			}
//			else
//			{
//				//if (TrayMaxPocket <= TrayNowPocket)
//				if (gcStep->GetSendEmpty(NextFeederList.at(cnt)) == true || TrayMaxPocket <= TrayNowPocket)
//				{
//					EmptyCntLower++;
//				}
//				else
//				{
//					RemainCntLower++;
//				}
//			}
//		}
//
//		if (OpenUpper == false && RemainCntUpper == 0 && EmptyCntUpper > 0)
//		{
//			OpenUpper = true;
//			TRACE(_T("[PWR] PTFSS24DL %s Feeder:%d Upper Empty\n"), strFunc, FeederNo);
//		}
//
//		if (OpenLower == false && RemainCntLower == 0 && EmptyCntLower > 0)
//		{
//			OpenLower = true;
//			TRACE(_T("[PWR] PTFSS24DL %s Feeder:%d Lower Empty\n"), strFunc, FeederNo);
//		}
//	}
//
//	*EmptyUpper = OpenUpper;
//	*EmptyLower = OpenLower;
//}
