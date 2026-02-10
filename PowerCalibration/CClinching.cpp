#include "pch.h"
#include "CClinching.h"
#include "GlobalDefine.h"
#include "DefineThreadLoopTime.h"
#include "Trace.h"
#include "GlobalData.h"
#include "GlobalIODefine.h"
#include "LockDef.h"
#include "CPowerLog.h"
#include "AxisInformation.h"
#include "CStep.h"
#include "VisionData.h"
#include "Vision.h"
#include "CReadJobFile.h"
#include "CPowerCalibrationData.h"
#include "CPowerGantry.h"

CClinching* gcClinching;
CClinching::CClinching() {
	m_MessageLock = CreateMutex(NULL, FALSE, NULL);
	m_CommandIdLock = CreateMutex(NULL, FALSE, NULL);
	m_CommandIdSalt = 0;
	m_MessageList.clear();

	CString strX = GetAxisNameByAxisIndex((unsigned)PowerAxis::CLI_X);
	CString strY = GetAxisNameByAxisIndex((unsigned)PowerAxis::CLI_Y);
	CString strZ = GetAxisNameByAxisIndex((unsigned)PowerAxis::CLI_Z);
	CString strR = GetAxisNameByAxisIndex((unsigned)PowerAxis::CLI_R);
	CString strC = GetAxisNameByAxisIndex((unsigned)PowerAxis::CLI_C);

	SetAxisNameAll(strX, strY, strZ, strR, strC);
}

CClinching::~CClinching() {
}

void CClinching::SetAxisNameAll(CString strX, CString strY, CString strZ, CString strR, CString strC) {
	m_AxisNameX = strX;
	m_AxisNameY = strY;
	m_AxisNameZ = strZ;
	m_AxisNameR = strR;
	m_AxisNameC = strC;

	TRACE(_T("[PWR] SetAxisNameAll XYZRC %s %s %s %s %s\n"), m_AxisNameX, m_AxisNameY, m_AxisNameZ, m_AxisNameR, m_AxisNameC);

}

CString CClinching::GetAxisNameCliX() {
	return m_AxisNameX;
}

CString CClinching::GetAxisNameCliY() {
	return m_AxisNameY;
}

CString CClinching::GetAxisNameCliZ() {
	return m_AxisNameZ;
}

CString CClinching::GetAxisNameCliR() {
	return m_AxisNameR;
}

CString CClinching::GetAxisNameCliC() {
	return m_AxisNameC;
}

long CClinching::MoveCliXY(Point_XY pt, double Ratio) {
	long Err = NO_ERR;
	long TimeOut = TIME10000MS;
	long Ms = TIME10MS;
	double Inpos = 0.050;

	Err = LinearIntplPosWaitDelayedPosSetCliXY(pt, Ratio, Inpos, Ms, TimeOut);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("MoveCliXY Error"));
		return Err;
	}
	return Err;
}

//long CClinching::WaitCliXY(Point_XY pt, double Inpos, long TimeOut)
//{
//	return 0;
//}

long CClinching::MoveCliZ(double pt, double Ratio, bool wait) {
	CString strAxis = GetAxisNameCliZ();
	long Err = NO_ERR;
	long TimeOut = TIME5000MS;
	long Ms = TIME10MS;
	double Inpos = 0.050;

	Err = StartPosWaitInposition(strAxis, Ratio, TimeOut, pt, Inpos, Ms, wait);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("MoveCliZ Error"));
		return Err;
	}
	return Err;
}

long CClinching::WaitCliZ(double pt) {
	CString strAxis = GetAxisNameCliZ();
	long Err = NO_ERR;
	long TimeOut = TIME5000MS;
	long Ms = TIME10MS;
	double Inpos = 0.050;

	Err = WaitOneInPos(strAxis, pt, Inpos, TimeOut);
	InitOneRatio(strAxis);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("WaitCliZ Error"));
		return Err;
	}
	return Err;
}

long CClinching::MoveCliR(double pt, double Ratio, bool wait) {
	CString strAxis = GetAxisNameCliR();
	long Err = NO_ERR;
	long TimeOut = TIME5000MS;
	long Ms = TIME10MS;
	double Inpos = 0.5;

	Err = StartPosWaitInposition(strAxis, Ratio, TimeOut, pt, Inpos, Ms, wait);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("MoveCliR Error"));
		return Err;
	}
	return Err;
}

long CClinching::WaitCliR(double pt) {
	CString strAxis = GetAxisNameCliR();
	long Err = NO_ERR;
	long TimeOut = TIME5000MS;
	long Ms = TIME10MS;
	double Inpos = 0.5;

	Err = WaitOneInPos(strAxis, pt, Inpos, TimeOut);
	InitOneRatio(strAxis);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("WaitCliR Error"));
		return Err;
	}
	return Err;
}

long CClinching::MoveCliC(double pt, double Ratio, bool wait) {
	CString strAxis = GetAxisNameCliC();
	long Err = NO_ERR;
	long TimeOut = TIME5000MS;
	long Ms = TIME10MS;
	double Inpos = 0.050;

	Err = StartPosWaitInposition(strAxis, Ratio, TimeOut, pt, Inpos, Ms, wait);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("MoveCliC Error"));
		return Err;
	}
	return Err;
}

long CClinching::WaitCliC(double pt) {
	CString strAxis = GetAxisNameCliC();
	long Err = NO_ERR;
	long TimeOut = TIME5000MS;
	long Ms = TIME10MS;
	double Inpos = 0.050;

	Err = WaitOneInPos(strAxis, pt, Inpos, TimeOut);
	InitOneRatio(strAxis);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("WaitCliC Error"));
		return Err;
	}
	return Err;
}

long CClinching::MoveSafetyPosition() {
	long Err = NO_ERR;
	double pos;
	double ratio = 0.5;
	Point_XY pt;
	double strokeX;

	pos = GetLimit((GetAxisIndexFromAliasName(GetAxisNameCliZ()))).plus - 1.0;
	Err = MoveCliZ(pos, ratio, true);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching MoveSafetyPosition MoveCliZ Error"));
		return Err;
	}

	pos = GetLimit((GetAxisIndexFromAliasName(GetAxisNameCliC()))).minus + 1.0;
	Err = MoveCliC(pos, ratio, true);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching MoveSafetyPosition MoveCliC Error"));
		return Err;
	}

	pos = 0.000;
	Err = MoveCliR(pos, ratio, true);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching MoveSafetyPosition MoveCliR Error"));
		return Err;
	}

	strokeX = std::fabs(GetLimit((GetAxisIndexFromAliasName(GetAxisNameCliX()))).minus - GetLimit((GetAxisIndexFromAliasName(GetAxisNameCliX()))).plus);

	pt.x = GetLimit((GetAxisIndexFromAliasName(GetAxisNameCliX()))).minus + (strokeX * 0.5);
	pt.y = GetLimit((GetAxisIndexFromAliasName(GetAxisNameCliY()))).minus + 1.0;
	Err = MoveCliXY(pt, ratio);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching MoveSafetyPosition MoveCliXY Error"));
		return Err;
	}

	return Err;
}

long CClinching::MoveSafetyZ() {
	long Err = NO_ERR;
	double pos;
	double ratio = 1.0;

	pos = GetLimit((GetAxisIndexFromAliasName(GetAxisNameCliZ()))).plus - 1.0;
	Err = MoveCliZ(pos, ratio, true);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching MoveSafetyZ MoveCliZ Error"));
		return Err;
	}

	return Err;
}

void CClinching::MessageLock() {
	SEM_LOCK(m_MessageLock, INFINITE);
}

void CClinching::MessageUnlock() {
	SEM_UNLOCK(m_MessageLock);
}

void CClinching::CommandIdLock() {
	SEM_LOCK(m_CommandIdLock, INFINITE);
}

void CClinching::CommandIdUnlock() {
	SEM_UNLOCK(m_CommandIdLock);
}

ClinchingData CClinching::ReturnInitClinchingData() {
	ClinchingData data;

	data.InsertNo = -1;
	data.LocationID.Empty();
	data.Order = -1;
	data.Phase = -1;;
	data.Mode = -1;
	data.pt.x = 0.00;
	data.pt.y = 0.00;
	data.pt.z = 0.00;
	data.pt.r = 0.00;
	data.pt.c = 0.00;
	data.Speed = 0.1;
	data.Use = 0;
	data.CompenFiducial = true;

	return data;
}


ClinchingData CClinching::GetClinchingMessage() {
	ClinchingData temp = ReturnInitClinchingData();

	MessageLock();
	if (m_MessageList.size() > 0) {
		temp = m_MessageList.at(0);
		m_MessageList.pop_front();
	}
	MessageUnlock();

	return temp;
}

void CClinching::AddClinchingMessage(ClinchingData message) {
	MessageLock();
	m_MessageList.push_back(message);
	TRACE(_T("[PWR] Clinching AddClinchingMessage InsertNo:%d Order:%d Phase:%d Remain:%d\n"),
		message.InsertNo, message.Order, message.Phase, m_MessageList.size());
	MessageUnlock();
}

void CClinching::ClearClinchingMessageList() {
	MessageLock();
	if (m_MessageList.size() > 0) {
		TRACE(_T("[PWR] Clinching ClearClinchingMessageList Remain:%d\n"), m_MessageList.size());
	}
	m_MessageList.clear();
	MessageUnlock();
}

void CClinching::SetCompleteMessage(ClinchingData message) {
	MessageLock();
	m_CompleteMessage = message;
	TRACE(_T("[PWR] Clinching SetCompleteMessage InsertNo:%d Order:%d Phase:%d\n"), message.InsertNo, message.Order, message.Phase);
	MessageUnlock();
}

ClinchingData CClinching::GetCompleteMessage() {
	ClinchingData temp;

	MessageLock();
	temp = m_CompleteMessage;
	MessageUnlock();

	return temp;
}

bool CClinching::IsSameMessage(ClinchingData message1, ClinchingData message2) {
	if (message1.InsertNo != message2.InsertNo) return false;
	if (message1.Order != message2.Order) return false;
	if (message1.Phase != message2.Phase) return false;
	if (message1.CompenFiducial != message2.CompenFiducial) return false;
	if (std::fabs(message1.pt.x - message2.pt.x) > EPSILON) return false;
	if (std::fabs(message1.pt.y - message2.pt.y) > EPSILON) return false;
	if (std::fabs(message1.pt.z - message2.pt.z) > EPSILON) return false;
	if (std::fabs(message1.pt.r - message2.pt.r) > EPSILON) return false;
	if (std::fabs(message1.pt.c - message2.pt.c) > EPSILON) return false;

	return true;
}

CString CClinching::MakeCommandId() {
	SYSTEMTIME cur_time;
	CString strTime;

	GetLocalTime(&cur_time);
	CommandIdLock();
	m_CommandIdSalt++;
	if (m_CommandIdSalt > 999) {
		m_CommandIdSalt = 0;
	}
	CommandIdUnlock();

	strTime.Format(_T("%02u:%02u:%02u.%03u.%03d"), cur_time.wHour, cur_time.wMinute, cur_time.wSecond, cur_time.wMilliseconds, m_CommandIdSalt);

	return strTime;
}

void CClinching::Run() {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetThreadName(_T("thClinchingRun"));
	SetRunning(true);
	SetEnd(false);
	lpStartAddress = (_beginthreadex_proc_type)RunThread;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	TRACE(_T("[PWR] thClinchingRun Thread ID:0x%04X(%s)\n"), GetThreadID(), GetThreadName());
	strLog.Format(_T("[PWR] thClinchingRun Thread ID:0x%04X(%s)"), GetThreadID(), (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
}

UINT CClinching::RunThread(LPVOID wParam) {
	CClinching* pThis = reinterpret_cast<CClinching*>(wParam);
	bool bLoop = true;
	signed nArg[MAXSUBMSGNO] = { INITIALZE, INITIALZE, INITIALZE };
	CString strHostMsg;

	TRACE(_T("[PWR] Clinching RunTime Start\n"));

	pThis->StartClinching();

	TRACE(_T("[PWR] Clinching RunTime End\n"));

	pThis->SetRun(false);
	pThis->SetEnd(true);

	return 0;
}

long CClinching::StartClinching() {
	long Err = NO_ERR;

	ClinchingData CurrentMessage, ExecuteMessage;
	CurrentMessage = ExecuteMessage = ReturnInitClinchingData();
	ORIGIN Origin;
	Point_XY goalXY, originXY, cadXY;
	Point_XYR compenXYR, cadXYR;

	Origin = gcStep->GetOrigin();
	originXY.x = Origin.pt.x;
	originXY.y = Origin.pt.y;
	PCB Pcb = gcReadJobFile->GetPcb();

	SetCompleteMessage(CurrentMessage);

	while (GetRunning() == true) {
		ThreadSleep(THREAD_FEEDER_READTIME);

		if (GetGlobalStatusError() == true) {
			return STOP_NOW;
		}

		if (GetMachineState() == STATE_STOPNOW) {
			return STOP_NOW;
		}

		CurrentMessage = GetClinchingMessage();
		ExecuteMessage = GetCompleteMessage();

		if (IsSameMessage(CurrentMessage, ReturnInitClinchingData()) == true) {
			continue;
		}

		if (IsSameMessage(CurrentMessage, ExecuteMessage) == true) {
			TRACE(_T("[PWR] Clinching Skip Message InsertNo:%d Order:%d Phase:%d\n"), CurrentMessage.InsertNo, CurrentMessage.Order, CurrentMessage.Phase);
			continue;
		}
		else {
			TRACE(_T("[PWR] Clinching Exe Message InsertNo:%d Order:%d Phase:%d\n"), CurrentMessage.InsertNo, CurrentMessage.Order, CurrentMessage.Phase);
		}
		//CurrentMessage.pt.z = CurrentMessage.pt.z + GetInsertByZ(FRONT_GANTRY);

		cadXY.x = CurrentMessage.pt.x;
		cadXY.y = CurrentMessage.pt.y;

		const long BlockNo = gcReadJobFile->GetInsertInfo(CurrentMessage.InsertNo).BlockNo;
		if (Pcb.UseBlockType == PCB_MAXTRIX || Pcb.UseBlockType == PCB_NON_MAXTRIX) {
			const Point_XYR BlockOrigin = GetOriginXYRFromJobfile(BlockNo);
			originXY = Point_XY{ BlockOrigin.x, BlockOrigin.y };
		}

		cadXY = ReadInsertFromOrigin(cadXY, originXY);

		cadXYR.x = cadXY.x;
		cadXYR.y = cadXY.y;
		cadXYR.r = CurrentMessage.pt.r;
		cadXYR.r = calculateBlockRotationOffset(cadXYR.r, BlockNo);

		if (Pcb.UseFiducial > 0 && CurrentMessage.CompenFiducial == true) {
			if (Pcb.UseFiducial == FIDUCIAL_SINGLE) {
				compenXYR = gMarkCompensation(FRONT_GANTRY, cadXYR, MK_PWB);
			}
			else if (Pcb.UseFiducial == FIDUCIAL_BLOCK) {
				compenXYR = gMarkCompensation(FRONT_GANTRY, cadXYR, BlockNo);
			}
			else {
				compenXYR = cadXYR;
			}
		}
		else {
			compenXYR = cadXYR;
		}

		goalXY.x = compenXYR.x;
		goalXY.y = compenXYR.y;

		if (CurrentMessage.Phase == 0) // start action
		{
			Err = StartAction(CurrentMessage, compenXYR);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("Clinching StartAction Error"));
				return Err;
			}
		}
		else // end action
		{

			Err = EndAction(CurrentMessage, compenXYR);
			if (Err != NO_ERR) {
				Err = SendAlarm(Err, _T("Clinching EndAction Error"));
				return Err;
			}
		}

		if (Err == NO_ERR) {
			SetCompleteMessage(CurrentMessage);
		}

	};

	return 0;
}


void CClinching::SetStandbyPosition(Point_XYRZC pt) {
	m_StandbyPosition = pt;
	TRACE(_T("[PWR] Clinching SetStandbyPosition XYZRC %.3f,%.3f,%.3f,%.3f,%.3f\n"), pt.x, pt.y, pt.z, pt.r, pt.c);
}

long CClinching::StartAction(ClinchingData message, Point_XYR compenXYR) {
	long Err = NO_ERR;
	Point_XY goalXY;
	Point_XY preXY;
	double posR = compenXYR.r;
	double standbyZ = gcReadJobFile->GetClinchingStandby().z;
	double ratio = 1.0;

	TRACE(_T("[PWR] Clinching StartAction Message Mode:%d InsertNo:%d Order:%d Phase:%d\n"), message.Mode, message.InsertNo, message.Order, message.Phase);

	Err = MoveCliZ(standbyZ, ratio, true);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching MoveCliZ Standby Error"));
		return Err;
	}

	if (posR >= 360)
		posR -= 360;
	else if (posR >= 180)
		posR -= 180;
	else if (posR < -180)
		posR += 360;
	else if (posR < 0)
		posR += 180;

	Point_XYR rotateOffset = GetRotateOffset(posR);

	goalXY.x = compenXYR.x + rotateOffset.x;
	goalXY.y = compenXYR.y + rotateOffset.y;

	TRACE(_T("[PWR] Clinching GetRotateOffset %.3f %.3f + %.3f %.3f = %.3f %.3f\n"),
		compenXYR.x, compenXYR.y, rotateOffset.x, rotateOffset.y, goalXY.x, goalXY.y);

	preXY = goalXY;
	CString strAxis = GetAxisNameCliY();
	double Read = gcPowerGantry->ReadOnePosition(strAxis);
	if (Read > goalXY.y + 10) {
		preXY.y += 10;
	}
	else if (Read < goalXY.y - 10) {
		preXY.y -= 10;
	}
	else {
		preXY.y = Read;
	}

	Err = MoveCliXY(preXY, ratio);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching MoveCliXY Error"));
		return Err;
	}

	Err = MoveCliR(posR, ratio, false);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching MoveCliR Error"));
		return Err;
	}

	Err = MoveCliC(message.pt.c, ratio, false);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching MoveCliC Error"));
		return Err;
	}

	Err = WaitCliR(posR);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching WaitCliR Error"));
		return Err;
	}

	Err = WaitCliC(message.pt.c);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinching WaitCliC Error"));
		return Err;
	}

	Err = MoveCliXY(goalXY, ratio);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("Clinch	ing MoveCliXY Error"));
		return Err;
	}

	//if (CurrentMessage.Mode == (long)ClinchingAction::SUPPORTING)
	//{
	//	Err = MoveCliZ(CurrentMessage.pt.z, 1.0, true);
	//	if (Err != NO_ERR)
	//	{
	//		Err = SendAlarm(Err, _T("Clinching MoveCliZ Error"));
	//		return Err;
	//	}
	//}
	//else
	{
		Err = MoveCliZ(message.pt.z, ratio, true);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Clinching MoveCliZ Error"));
			return Err;
		}
	}

	return Err;
}

long CClinching::EndAction(ClinchingData message, Point_XYR compenXYR) {
	long Err = NO_ERR;
	Point_XY goalXY;
	goalXY.x = compenXYR.x;
	goalXY.y = compenXYR.y;

	TRACE(_T("[PWR] Clinching EndAction Message Mode:%d InsertNo:%d Order:%d Phase:%d\n"), message.Mode, message.InsertNo, message.Order, message.Phase);

	if (message.Mode == (long)ClinchingAction::OUTWARD || message.Mode == (long)ClinchingAction::INWARD) {
		Err = MoveCliZ(message.pt.z, message.Speed, false);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Clinching MoveCliZ Error"));
			return Err;
		}

		Err = MoveCliC(message.pt.c, message.Speed, false);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Clinching MoveCliC Error"));
			return Err;
		}

		Err = WaitCliZ(message.pt.z);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Clinching WaitCliZ Error"));
			return Err;
		}

		Err = WaitCliC(message.pt.c);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Clinching WaitCliC Error"));
			return Err;
		}
	}
	else if (message.Mode == (long)ClinchingAction::PUSHING) {
		Point_XYR rotateOffset = GetRotateOffset(compenXYR.r);

		goalXY.x = compenXYR.x + rotateOffset.x;
		goalXY.y = compenXYR.y + rotateOffset.y;

		TRACE(_T("[PWR] Clinching GetRotateOffset %.3f %.3f + %.3f %.3f = %.3f %.3f\n"),
			compenXYR.x, compenXYR.y, rotateOffset.x, rotateOffset.y, goalXY.x, goalXY.y);

		Err = MoveCliXY(goalXY, message.Speed);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("Clinching MoveCliXY Error"));
			return Err;
		}
	}

	return Err;
}

double CClinching::GetSafetyDistanceConveyor() {
	return 30.0;
}

Point_XYR CClinching::GetRotateOffset(double degree) {
	long degreeInt = (long)(degree * 1000);

	while (degreeInt < 0) {
		degreeInt = degreeInt + 360000;
	}

	while (degreeInt >= 360000) {
		degreeInt = degreeInt - 360000;
	}

	double degreeFloat = (double)degreeInt * 0.001;

	std::deque<Point_XYR> rotateOffset = gcPowerCalibrationData->GetClinchingRotateOffset();
	double diffMin = 999999999.9;
	double diffCurrent = 999999999.9;
	Point_XYR minOffset;
	minOffset.x = minOffset.y = minOffset.r = 0.000;

	for (size_t i = 0; i < rotateOffset.size(); i++) {
		diffCurrent = std::abs(rotateOffset.at(i).r - degreeFloat);
		if (diffCurrent < diffMin) {
			minOffset = rotateOffset.at(i);
			diffMin = diffCurrent;
		}
	}

	return minOffset;
}
