#include "pch.h"
#include "CTurnUnit.h"
#include "GlobalDefine.h"
#include "Trace.h"
#include "GlobalData.h"
#include "AxisInformation.h"
#include "CPowerCalibrationData.h"
#include "GlobalIODefine.h"
#include "DefineThreadLoopTime.h"
#include "CPowerIO.h"

CTurnUnit* gcTurnUnitLeft;
CTurnUnit* gcTurnUnitRight;

CTurnUnit::CTurnUnit(long loc) {
	m_Location = loc;
	m_RunStep = TurnUnitStep::STOP;
	m_AgingMode = false;

	m_SimulationMode = false;
	m_LastActionPocket = POCKET_DOWN;
	m_ExistSkip = false;

	if (m_Location == 0) {
		m_Name = _T("TurnUnitLeft");
		m_IO.IN_TRAY_EXIST = IN_TURNUNIT_LEFT_TRAY_EXIST;
		m_IO.IN_POCKET_DOWN = IN_TURNUNIT_LEFT_POCKET_DOWN;
		m_IO.IN_POCKET_UP = IN_TURNUNIT_LEFT_POCKET_UP;
		m_IO.IN_POCKET_EXIST = IN_TURNUNIT_LEFT_POCKET_EXIST;
	}
	else {
		m_Name = _T("TurnUnitRight");
		m_IO.IN_TRAY_EXIST = IN_TURNUNIT_RIGHT_TRAY_EXIST;
		m_IO.IN_POCKET_DOWN = IN_TURNUNIT_RIGHT_POCKET_DOWN;
		m_IO.IN_POCKET_UP = IN_TURNUNIT_RIGHT_POCKET_UP;
		m_IO.IN_POCKET_EXIST = IN_TURNUNIT_RIGHT_POCKET_EXIST;
	}

	m_IO.IN_PUSHER_FORWARD = IN_TURNUNIT_PUSHER_FORWARD;
	m_IO.IN_PUSHER_BACKWARD = IN_TURNUNIT_PUSHER_BACKWARD;

	m_IO.OUT_POCKET_DOWN = OUT_TURNUNIT_POCKET_DOWN;
	m_IO.OUT_POCKET_UP = OUT_TURNUNIT_POCKET_UP;
	m_IO.OUT_PUSHER_FORWARD = OUT_TURNUNIT_PUSHER_FORWARD;

	gcPowerIO->ShowIOInfo(m_IO.IN_TRAY_EXIST);
	gcPowerIO->ShowIOInfo(m_IO.IN_POCKET_DOWN);
	gcPowerIO->ShowIOInfo(m_IO.IN_POCKET_UP);
	gcPowerIO->ShowIOInfo(m_IO.IN_POCKET_EXIST);
	gcPowerIO->ShowIOInfo(m_IO.IN_PUSHER_FORWARD);
	gcPowerIO->ShowIOInfo(m_IO.IN_PUSHER_BACKWARD);
	gcPowerIO->ShowIOInfo(m_IO.OUT_POCKET_DOWN);
	gcPowerIO->ShowIOInfo(m_IO.OUT_POCKET_UP);
	gcPowerIO->ShowIOInfo(m_IO.OUT_PUSHER_FORWARD);

	SetRun(false);
	SetEnd(true);
}

CTurnUnit::~CTurnUnit() {
}

void CTurnUnit::Run() {
	CString strThName;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetRunning(true);
	SetEnd(false);
	strThName.Format(_T("th%s"), (LPCTSTR)m_Name);
	SetThreadName(strThName);
	SetStep(TurnUnitStep::INIT_START);
	m_SimulationMode = GetGlobalSimulationMode();

	//if (GetUse2StepZMotion() == 1)
	//{
	//	m_ExistSkip = true;
	//}
	//else
	{
		m_ExistSkip = false;
	}

	lpStartAddress = (_beginthreadex_proc_type)RunThread;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);

	TRACE(_T("[PWR] C90TurnUnit Thread ID:0x%04X(%s)\n"), GetThreadID(), GetThreadName());
}

UINT CTurnUnit::RunThread(LPVOID wParam) {
	CTurnUnit* pThis = reinterpret_cast<CTurnUnit*>(wParam);
	long Err = NO_ERR;

	Err = pThis->StartTurnUnit();

	pThis->SetRun(false);
	pThis->SetEnd(true);

	return Err;
}

long CTurnUnit::StartTurnUnit() {
	CString strThName = m_Name;
	CString strStepName;
	//CApplicationTime* pTime = new CApplicationTime();

	TurnUnitStep OldStep = TurnUnitStep::STOP;
	ULONGLONG GetTime = _time_get(), Elapsed = 0;
	ULONGLONG GetTimeFeedWaitStart = _time_get();

	long TimeOutPusher = TIME5000MS;
	long TimeOutPocket = TIME5000MS;

	long Err = NO_ERR;
	long PusherPosition;
	long PocketPosition;
	long OutputPocket;
	long ExistPocket;
	long ExistTray;

	bool bMaybePickFail = false;

	while (GetRunning() == true) {
		if (IsTerminated(THREAD_FEEDER_READTIME) == true) {
			TRACE(_T("[PWR] %s Terminated\n"), strThName);
			break;
		}

		if (GetGlobalStatusError() == true || Err != NO_ERR) {
			TRACE(_T("[PWR] %s GetGlobalStatusError(%d) Err:%d\n"), strThName, GetGlobalStatusError(), Err);
			break;
		}

		if (GetMachineState() == STATE_STOPNOW) {
			TRACE(_T("[PWR] %s GetMachineState(%d)\n"), strThName, GetMachineState());
			Err = STOP_NOW;
			break;
		}

		strStepName = GetStepName(GetStep());
		Elapsed = _time_elapsed(GetTime);
		if ((OldStep != GetStep())) {
			TRACE(_T("[PWR] %s Step: %s -> %s Elapsed:%d[ms]\n"), strThName, GetStepName(OldStep), strStepName, Elapsed);
			OldStep = GetStep();
			GetTime = _time_get();

			if (GetStep() == TurnUnitStep::FEED_WAIT) {
				GetTimeFeedWaitStart = _time_get();
			}
		}

		switch (GetStep()) {
			case TurnUnitStep::STOP:
				break;

			case TurnUnitStep::INIT_START:
				SetStep(TurnUnitStep::INIT_PUSHER);
				break;

			case TurnUnitStep::INIT_PUSHER:
				ActionPusher(PUSHER_BACKWARD);
				PusherPosition = GetPusherPosition(TIME100MS);
				if (PusherPosition == PUSHER_BACKWARD) {
					SetStep(TurnUnitStep::INIT_POCKET);
				}

				if (Elapsed > TimeOutPusher) {
					Err = ERR_TURNUNIT_TIMEOUT_BACKWARD(m_Location);
					TRACE(_T("[PWR] %s %S Error:%d \n"), strThName, strStepName, Err);
					SendAlarm(Err, _T("Pusher Backward Error"));
					SetStep(TurnUnitStep::STOP);
				}

				break;

			case TurnUnitStep::INIT_POCKET:

				PocketPosition = GetPocketPosition(TIME100MS);
				OutputPocket = GetPocketOutput();

				if (OutputPocket == POCKET_UNDEFINE) {
					if (PocketPosition == POCKET_UNDEFINE) {
						ActionPocket(m_LastActionPocket);
					}
					else {
						ActionPocket(PocketPosition);
					}
					ThreadSleep(TIME100MS);
				}
				else if (PocketPosition == OutputPocket) {
					SetStep(TurnUnitStep::INIT_CHECK_EMPTY);
				}

				if (Elapsed > TimeOutPocket) {
					if (OutputPocket == POCKET_DOWN) {
						Err = ERR_TURNUNIT_TIMEOUT_DOWN(m_Location);

						TRACE(_T("[PWR] %s %s Pocket Down Error:%d \n"), strThName, strStepName, Err);
						SendAlarm(Err, _T("Pocket Down Error"));
					}
					else {
						Err = ERR_TURNUNIT_TIMEOUT_UP(m_Location);

						TRACE(_T("[PWR] %s %s Pocket Up Error:%d \n"), strThName, strStepName, Err);
						SendAlarm(Err, _T("Pocket Up Error"));
					}

					SetStep(TurnUnitStep::STOP);
				}

				break;


			case TurnUnitStep::INIT_CHECK_EMPTY:

				ExistTray = GetTraySensor(TIME100MS);
				ExistPocket = GetPocketSensor(TIME100MS);

				if (ExistTray == INOFF && ExistPocket == INOFF) {
					TRACE(_T("[PWR] %s %s All Empty\n"), strThName, strStepName);
					SetStep(TurnUnitStep::FEED_PREPARE);
				}
				else if (ExistTray == INON && ExistPocket == INOFF) {
					if (GetPocketPosition(TIME100MS) == POCKET_UP) {
						ActionPocket(POCKET_DOWN);
						ThreadSleep(TIME1000MS);
					}

					TRACE(_T("[PWR] %s %s Exist Tray\n"), strThName, strStepName);
					SetStep(TurnUnitStep::PUSH_TO_POCKET);
				}
				else if (ExistTray == INOFF && ExistPocket == INON) {
					if (GetPocketPosition(TIME100MS) == POCKET_DOWN) {
						TRACE(_T("[PWR] %s %s Exist Pocket & Pocket Down\n"), strThName, strStepName);
						SetStep(TurnUnitStep::PUSH_TO_POCKET);
					}
					else {
						TRACE(_T("[PWR] %s %s Exist Pocket & Pocket Up\n"), strThName, strStepName);
						SetStep(TurnUnitStep::TURNING);
					}
				}
				else {
					Err = ERR_TURNUNIT_UNDEFINE_EXIST(m_Location);

					TRACE(_T("[PWR] %s %s Error:%d \n"), strThName, Err);
					SendAlarm(Err, _T("Tray & Pocket Sensor Error"));
					SetStep(TurnUnitStep::STOP);
				}
				break;


			case TurnUnitStep::FEED_PREPARE:
				ActionPocket(POCKET_DOWN);
				ActionPusher(PUSHER_BACKWARD);

				ExistTray = GetTraySensor(TIME10MS);
				ExistPocket = GetPocketSensor(TIME10MS);

				PocketPosition = GetPocketPosition(TIME100MS);
				PusherPosition = GetPusherPosition(TIME100MS);

				if (ExistTray == INOFF && ExistPocket == INOFF && PocketPosition == POCKET_DOWN && PusherPosition == PUSHER_BACKWARD) {
					SetStep(TurnUnitStep::FEED_WAIT);
				}

				if (Elapsed > TimeOutPocket) {
					if (ExistTray != INOFF) {
						Err = ERR_TURNUNIT_NOT_EMPTY_TRAY(m_Location);

						TRACE(_T("[PWR] %s %s Tray Not Empty Error:%d \n"), strThName, strStepName, Err);
						SendAlarm(Err, _T("Tray Not Empty Error"));
					}
					else if (ExistPocket != INOFF) {
						Err = ERR_TURNUNIT_NOT_EMPTY_POCKET(m_Location);

						TRACE(_T("[PWR] %s %s Pocket Not Empty Error:%d \n"), strThName, strStepName, Err);
						SendAlarm(Err, _T("Pocket Not Empty Error"));
					}
					else if (PocketPosition != POCKET_DOWN) {
						Err = ERR_TURNUNIT_TIMEOUT_DOWN(m_Location);

						TRACE(_T("[PWR] %s %s Pocket Down Error:%d \n"), strThName, strStepName, Err);
						SendAlarm(Err, _T("Pocket Down Error"));
					}
					else {
						Err = ERR_TURNUNIT_TIMEOUT_BACKWARD(m_Location);

						TRACE(_T("[PWR] %s %s Pusher Backward Error:%d \n"), strThName, strStepName, Err);
						SendAlarm(Err, _T("Pusher Backward Error"));
					}

					SetStep(TurnUnitStep::STOP);
				}

				break;

			case TurnUnitStep::FEED_WAIT:

				if (m_AgingMode == true) {
					ThreadSleep(TIME1000MS);
					SetStep(TurnUnitStep::FEED_CHECK);
				}

				break;

			case TurnUnitStep::FEED_END:
				SetStep(TurnUnitStep::FEED_CHECK);
				break;

			case TurnUnitStep::FEED_CHECK:

				bMaybePickFail = false;
				ExistTray = GetTraySensor(TIME10MS);

				if (ExistTray == INOFF) {
					ULONGLONG totalwaittime = _time_elapsed(GetTimeFeedWaitStart);
					totalwaittime = totalwaittime / 10;
					totalwaittime = totalwaittime * 9;

					if (GetTraySensor(totalwaittime) == INOFF) {
						TRACE(_T("[PWR] %s %s May Pick Fail. EmptyTime:%d\n"), strThName, strStepName, totalwaittime);

						bMaybePickFail = true;
					}
				}

				if (m_AgingMode == true || m_SimulationMode == true || m_ExistSkip == true || bMaybePickFail == true) {
					ExistTray = INON;
				}

				if (ExistTray == INON) {
					SetStep(TurnUnitStep::PUSH_TO_POCKET);
				}

				if (Elapsed > TimeOutPocket) {
					Err = ERR_TURNUNIT_NOT_EXIST_TRAY(m_Location);

					TRACE(_T("[PWR] %s %s Tray Exist Error:%d \n"), strThName, strStepName, Err);
					SendAlarm(Err, _T("Tray Exist Error"));
					SetStep(TurnUnitStep::STOP);

				}
				break;

			case TurnUnitStep::PUSH_TO_POCKET:

				ActionPocket(POCKET_DOWN);
				PocketPosition = GetPocketPosition(TIME100MS);
				PusherPosition = GetPusherPosition(TIME100MS);

				if (PocketPosition == POCKET_DOWN) {
					ActionPusher(PUSHER_FORWARD);

					if (PusherPosition == PUSHER_FORWARD) {
						if (m_SimulationMode) {
							ThreadSleep(TIME500MS);
						}

						SetStep(TurnUnitStep::RETURN_TO_TRAY);
					}
				}

				if (Elapsed > TimeOutPusher) {
					if (PocketPosition != POCKET_DOWN) {
						Err = ERR_TURNUNIT_TIMEOUT_DOWN(m_Location);
						TRACE(_T("[PWR] %s %s Error:%d\n"), strThName, strStepName, Err);
						SendAlarm(Err, _T("Pocket Down Error"));
						SetStep(TurnUnitStep::STOP);
					}
					else {
						Err = ERR_TURNUNIT_TIMEOUT_FORWARD(m_Location);
						TRACE(_T("[PWR] %s %s Error:%d\n"), strThName, strStepName, Err);
						SendAlarm(Err, _T("Pusher Forward Error"));
						SetStep(TurnUnitStep::STOP);
					}
				}

				break;

			case TurnUnitStep::RETURN_TO_TRAY:

				ActionPusher(PUSHER_BACKWARD);
				PusherPosition = GetPusherPosition(TIME10MS);

				if (PusherPosition == PUSHER_BACKWARD) {
					if (m_SimulationMode) {
						ThreadSleep(TIME500MS);
					}

					SetStep(TurnUnitStep::TURNING);
				}

				if (Elapsed > TimeOutPusher) {
					Err = ERR_TURNUNIT_TIMEOUT_BACKWARD(m_Location);
					TRACE(_T("[PWR] %s %s Error:%d \n"), strThName, strStepName, Err);
					SendAlarm(Err, _T("Pusher Forward Error"));
					SetStep(TurnUnitStep::STOP);
				}
				break;

			case TurnUnitStep::TURNING:

				ActionPocket(POCKET_UP);
				PocketPosition = GetPocketPosition(TIME100MS);
				ExistPocket = GetPocketSensor(TIME100MS);

				if (m_AgingMode == true || m_SimulationMode == true || m_ExistSkip == true || bMaybePickFail == true) {
					ExistPocket = INON;
				}

				if (PocketPosition == POCKET_UP && ExistPocket == INON) {
					if (m_SimulationMode) {
						ThreadSleep(TIME1000MS);
					}

					bMaybePickFail = false;
					SetStep(TurnUnitStep::READY);
				}

				if (Elapsed > TimeOutPocket) {
					if (PocketPosition != POCKET_UP) {
						Err = ERR_TURNUNIT_TIMEOUT_UP(m_Location);
						TRACE(_T("[PWR] %s %s Error:%d \n"), strThName, strStepName, Err);
						SendAlarm(Err, _T("Pocket Up Error"));
						SetStep(TurnUnitStep::STOP);
					}
					else {
						Err = ERR_TURNUNIT_NOT_EXIST_POCKET(m_Location);
						TRACE(_T("[PWR] %s %s Error:%d \n"), strThName, strStepName, Err);
						SendAlarm(Err, _T("Pocket Exist Error"));
						SetStep(TurnUnitStep::STOP);
					}
				}
				break;

			case TurnUnitStep::READY:

				if (m_AgingMode == true) {
					ThreadSleep(TIME1000MS);
					SetStep(TurnUnitStep::PICK_END);
				}

				break;

			case TurnUnitStep::PICK_END:
				SetStep(TurnUnitStep::FEED_PREPARE);
				break;

			case TurnUnitStep::QUIT:
				break;

			default:
				break;
		}
	}

	ActionPusher(PUSHER_BACKWARD);

	return Err;
}

void CTurnUnit::SetStep(TurnUnitStep RunStep) {
	Lock();
	m_RunStep = RunStep;
	Unlock();
}

TurnUnitStep CTurnUnit::GetStep() {
	TurnUnitStep step;

	Lock();
	step = m_RunStep;
	Unlock();

	return step;
}

void CTurnUnit::ActionPusher(long action) {
	if (action == PUSHER_FORWARD) {
		OutputOne(m_IO.OUT_PUSHER_FORWARD, OUTON);
	}
	else {
		OutputOne(m_IO.OUT_PUSHER_FORWARD, OUTOFF);
	}
}

//long CTurnUnit::CheckPusherPosition(long position, long timeFilter)
//{
//	long Err = NO_ERR;
//
//	long inForward = INON;
//	long inBackward = INOFF;
//
//	if (m_SimulationMode == true)
//	{
//		if (position == PUSHER_FORWARD)
//		{
//			if (ReadOutputOne(m_IO.OUT_PUSHER_FORWARD) == OUTON)
//			{
//				Err = NO_ERR;
//			}
//			else
//			{
//				Err = ERR_TURNUNIT_TIMEOUT_FORWARD(m_Location);
//			}
//		}
//		else
//		{
//			if (ReadOutputOne(m_IO.OUT_PUSHER_FORWARD) == OUTOFF)
//			{
//				Err = NO_ERR;
//			}
//			else
//			{
//				Err = ERR_TURNUNIT_TIMEOUT_BACKWARD(m_Location);
//			}
//		}
//
//		return Err;
//	}
//
//	if (InputElapsedTimeOne(m_IO.IN_PUSHER_FORWARD, INON, timeFilter) == true
//		&& InputElapsedTimeOne(m_IO.IN_PUSHER_BACKWARD, INON, timeFilter) == true)
//	{
//		Err = ERR_TURNUNIT_UNDEFINE_PUSHER(m_Location);
//	}
//	else if (position == PUSHER_FORWARD)
//	{
//		if (InputElapsedTimeOne(m_IO.IN_PUSHER_FORWARD, INON, timeFilter) == true
//			&& InputElapsedTimeOne(m_IO.IN_PUSHER_BACKWARD, INOFF, timeFilter) == true)
//		{
//			Err = NO_ERR;
//		}
//		else
//		{
//			Err = ERR_TURNUNIT_TIMEOUT_FORWARD(m_Location);
//		}
//	}
//	else
//	{
//		if (InputElapsedTimeOne(m_IO.IN_PUSHER_FORWARD, INOFF, timeFilter) == true
//			&& InputElapsedTimeOne(m_IO.IN_PUSHER_BACKWARD, INON, timeFilter) == true)
//		{
//			Err = NO_ERR;
//		}
//		else
//		{
//			Err = ERR_TURNUNIT_TIMEOUT_BACKWARD(m_Location);
//		}
//	}
//
//	return Err;
//}

long CTurnUnit::GetPusherPosition(ULONGLONG timeFilter) {
	long position = PUSHER_UNDEFINE;

	if (m_SimulationMode == true) {
		if (ReadOutputOne(m_IO.OUT_PUSHER_FORWARD) == OUTON) {
			position = PUSHER_FORWARD;
		}
		else {
			position = PUSHER_BACKWARD;
		}

		return position;
	}

	//if (position == PUSHER_FORWARD)
	{
		if (InputElapsedTimeOne(m_IO.IN_PUSHER_FORWARD, INON, timeFilter) == true
			&& InputElapsedTimeOne(m_IO.IN_PUSHER_BACKWARD, INOFF, timeFilter) == true) {
			position = PUSHER_FORWARD;
		}
	}
	//else
	{
		if (InputElapsedTimeOne(m_IO.IN_PUSHER_FORWARD, INOFF, timeFilter) == true
			&& InputElapsedTimeOne(m_IO.IN_PUSHER_BACKWARD, INON, timeFilter) == true) {
			position = PUSHER_BACKWARD;
		}
	}

	return position;
}

void CTurnUnit::ActionPocket(long action) {
	if (action == POCKET_DOWN) {
		OutputOne(m_IO.OUT_POCKET_DOWN, OUTON);
		OutputOne(m_IO.OUT_POCKET_UP, OUTOFF);
		m_LastActionPocket = action;
	}

	else if (action == POCKET_UP) {
		OutputOne(m_IO.OUT_POCKET_DOWN, OUTOFF);
		OutputOne(m_IO.OUT_POCKET_UP, OUTON);
		m_LastActionPocket = action;
	}
}

//long C90TurnUnit::CheckPocketPosition(long position, long timeFilter)
//{
//	long Err = NO_ERR;
//
//	if (InputElapsedTimeOne(m_IO.IN_POCKET_DOWN, INON, timeFilter) == true
//		&& InputElapsedTimeOne(m_IO.IN_POCKET_UP, INON, timeFilter) == true)
//	{
//		Err = ERR_TURNUNIT_UNDEFINE_POCKET(m_Location);
//	}
//	else if (position == POCKET_UP)
//	{
//		if (InputElapsedTimeOne(m_IO.IN_POCKET_DOWN, INOFF, timeFilter) == true
//			&& InputElapsedTimeOne(m_IO.IN_POCKET_UP, INON, timeFilter) == true)
//		{
//			Err = NO_ERR;
//		}
//		else
//		{
//			Err = ERR_TURNUNIT_TIMEOUT_UP(m_Location);
//		}
//	}
//	else
//	{
//		if (InputElapsedTimeOne(m_IO.IN_POCKET_DOWN, INON, timeFilter) == true
//			&& InputElapsedTimeOne(m_IO.IN_POCKET_UP, INOFF, timeFilter) == true)
//		{
//			Err = NO_ERR;
//		}
//		else
//		{
//			Err = ERR_TURNUNIT_TIMEOUT_DOWN(m_Location);
//		}
//	}
//
//	return Err;
//}

long CTurnUnit::GetPocketPosition(ULONGLONG timeFilter) {
	long position = POCKET_UNDEFINE;

	if (m_SimulationMode == true) {
		if (ReadOutputOne(m_IO.OUT_POCKET_DOWN) == OUTON && ReadOutputOne(m_IO.OUT_POCKET_UP) == OUTOFF) {
			position = POCKET_DOWN;
		}
		else if (ReadOutputOne(m_IO.OUT_POCKET_DOWN) == OUTOFF && ReadOutputOne(m_IO.OUT_POCKET_UP) == OUTON) {
			position = POCKET_UP;
		}

		return position;
	}

	if (InputElapsedTimeOne(m_IO.IN_POCKET_DOWN, INON, timeFilter) == true && InputElapsedTimeOne(m_IO.IN_POCKET_UP, INOFF, timeFilter) == true) {
		position = POCKET_DOWN;
	}
	else if (InputElapsedTimeOne(m_IO.IN_POCKET_DOWN, INOFF, timeFilter) == true && InputElapsedTimeOne(m_IO.IN_POCKET_UP, INON, timeFilter) == true) {
		position = POCKET_UP;
	}

	return position;
}

bool CTurnUnit::CheckPocketOutput(bool up) {
	if (up == true) {
		if (ReadOutputOne(m_IO.OUT_POCKET_DOWN) == OUTOFF && ReadOutputOne(m_IO.OUT_POCKET_UP) == OUTON) {
			return true;
		}
	}
	else {
		if (ReadOutputOne(m_IO.OUT_POCKET_DOWN) == OUTON && ReadOutputOne(m_IO.OUT_POCKET_UP) == OUTOFF) {
			return true;
		}
	}

	return false;
}

long CTurnUnit::GetPocketOutput() {
	long output = POCKET_UNDEFINE;

	if (ReadOutputOne(m_IO.OUT_POCKET_DOWN) == OUTON && ReadOutputOne(m_IO.OUT_POCKET_UP) == OUTOFF) {
		output = POCKET_DOWN;
	}
	else if (ReadOutputOne(m_IO.OUT_POCKET_DOWN) == OUTOFF && ReadOutputOne(m_IO.OUT_POCKET_UP) == OUTON) {
		output = POCKET_UP;
	}

	return output;
}

long CTurnUnit::GetPocketSensor(ULONGLONG timeFilter) {
	if (InputElapsedTimeOne(m_IO.IN_POCKET_EXIST, INON, timeFilter) == true) {
		return INON;
	}

	if (InputElapsedTimeOne(m_IO.IN_POCKET_EXIST, INOFF, timeFilter) == true) {
		return INOFF;
	}


	return IN_INIT;
}

long CTurnUnit::GetTraySensor(ULONGLONG timeFilter) {
	if (m_SimulationMode == true) {
		return INOFF;
	}

	if (InputElapsedTimeOne(m_IO.IN_TRAY_EXIST, INON, timeFilter) == true) {
		return INOFF;
	}

	if (InputElapsedTimeOne(m_IO.IN_TRAY_EXIST, INOFF, timeFilter) == true) {
		return INON;
	}

	return IN_INIT;
}

CString CTurnUnit::GetStepName(TurnUnitStep RunStep) {
	CString name;

	switch (RunStep) {
		case TurnUnitStep::STOP:
			name.Format(_T("STOP[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::INIT_START:
			name.Format(_T("INIT_START[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::INIT_PUSHER:
			name.Format(_T("INIT_PUSHER[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::INIT_POCKET:
			name.Format(_T("INIT_POCKET[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::INIT_CHECK_EMPTY:
			name.Format(_T("INIT_CHECK_EMPTY[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::FEED_PREPARE:
			name.Format(_T("FEED_PREPARE[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::FEED_WAIT:
			name.Format(_T("FEED_WAIT[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::FEED_END:
			name.Format(_T("FEED_END[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::FEED_CHECK:
			name.Format(_T("FEED_CHECK[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::PUSH_TO_POCKET:
			name.Format(_T("PUSH_TO_POCKET[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::RETURN_TO_TRAY:
			name.Format(_T("RETURN_TO_TRAY[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::TURNING:
			name.Format(_T("TURNING[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::READY:
			name.Format(_T("READY[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::PICK_END:
			name.Format(_T("PICK_END[%d]"), (long)RunStep);
			break;

		case TurnUnitStep::QUIT:
			name.Format(_T("QUIT[%d]"), (long)RunStep);
			break;

		default:
			name.Format(_T("STEP[%d]"), (long)RunStep);
			break;
	}

	return name;
}

bool CTurnUnit::IsSafetyStep(TurnUnitStep RunStep) {
	if (RunStep == TurnUnitStep::STOP) return true;
	if (RunStep == TurnUnitStep::FEED_WAIT) return true;
	if (RunStep == TurnUnitStep::READY) return true;
	if (RunStep == TurnUnitStep::QUIT) return true;

	return false;
}

CFuseTurnUnit* gcFuseTurnUnit;
CFuseTurnUnit::CFuseTurnUnit(bool simulation) {
	m_In_TurnForward = IN_FUSE_TURNUNIT_TURN_FORWARD;
	m_In_TurnBackward = IN_FUSE_TURNUNIT_TURN_BACKWARD;
	m_In_HoldForward = IN_FUSE_TURNUNIT_PUSHER_FORWARD;
	m_In_HoldBackward = IN_FUSE_TURNUNIT_PUSHER_BACKWARD;
	m_In_Exist = IN_FUSE_TURNUNIT_EXIST;

	m_Out_TurnForward = OUT_FUSE_TURNUNIT_TURN_FORWARD;
	m_Out_HoldForward = OUT_FUSE_TURNUNIT_HOLD_FORWARD;

	m_Step = FuseTurnStep::None;
	m_Simulation = simulation;
}

CFuseTurnUnit::~CFuseTurnUnit() {
}

void CFuseTurnUnit::SetStep(FuseTurnStep Step) {
	if (m_Step != Step) {
		TRACE(_T("[PWR] FuseTurnUnit Step %d -> %d"), (long)m_Step, (long)Step);
	}
	m_Step = Step;
}

bool CFuseTurnUnit::UnitInitial() {
	if (IsPartExist() == true) {
		ActTurning();
	}
	else {
		ActPrepare();
	}

	return true;
}

bool CFuseTurnUnit::IsPartExist() {
	if (InputElapsedTimeOne(m_In_Exist, INOFF, TIME50MS) == true) {
		return false;
	}

	return true;
}

void CFuseTurnUnit::ActHoldForward() {
	OutputOne(m_Out_HoldForward, OUTON);
}

void CFuseTurnUnit::ActHoldBackward() {
	OutputOne(m_Out_HoldForward, OUTOFF);
}

void CFuseTurnUnit::ActTurnForward() {
	OutputOne(m_Out_TurnForward, OUTON);

}

void CFuseTurnUnit::ActTurnBackward() {
	OutputOne(m_Out_TurnForward, OUTOFF);
}

long CFuseTurnUnit::CheckHoldForward(ULONGLONG timeOut) {
	ULONGLONG time = _time_get();
	long Err = NO_ERR;

	if (m_Simulation == true) {
		return Err;
	}

	while (true) {
		if (InputElapsedTimeOne(m_In_HoldForward, INON, TIME1MS) == true
			&& InputElapsedTimeOne(m_In_HoldBackward, INOFF, TIME1MS) == true) {
			break;
		}

		if (_time_elapsed(time) > timeOut) {
			Err = ERR_FUSETURN_HOLD_FORWARD;
			break;
		}

		ThreadSleep(TIME1MS);
	}
	return Err;
}

long CFuseTurnUnit::CheckHoldBackward(ULONGLONG timeOut) {
	ULONGLONG time = _time_get();
	long Err = NO_ERR;

	if (m_Simulation == true) {
		return Err;
	}

	while (true) {
		if (InputElapsedTimeOne(m_In_HoldForward, INOFF, TIME1MS) == true
			&& InputElapsedTimeOne(m_In_HoldBackward, INON, TIME1MS) == true) {
			break;
		}

		if (_time_elapsed(time) > timeOut) {
			Err = ERR_FUSETURN_HOLD_BACKWARD;
			break;
		}

		ThreadSleep(TIME1MS);
	}
	return Err;
}

long CFuseTurnUnit::CheckTurnForward(ULONGLONG timeOut) {
	ULONGLONG time = _time_get();
	long Err = NO_ERR;

	if (m_Simulation == true) {
		return Err;
	}

	while (true) {
		if (InputElapsedTimeOne(m_In_TurnForward, INON, TIME1MS) == true
			&& InputElapsedTimeOne(m_In_TurnBackward, INOFF, TIME1MS) == true) {
			break;
		}

		if (_time_elapsed(time) > timeOut) {
			Err = ERR_FUSETURN_TURN_FORWARD;
			break;
		}

		ThreadSleep(TIME1MS);
	}
	return Err;
}

long CFuseTurnUnit::CheckTurnBackward(ULONGLONG timeOut) {
	ULONGLONG time = _time_get();
	long Err = NO_ERR;

	if (m_Simulation == true) {
		return Err;
	}

	while (true) {
		if (InputElapsedTimeOne(m_In_TurnForward, INOFF, TIME1MS) == true
			&& InputElapsedTimeOne(m_In_TurnBackward, INON, TIME1MS) == true) {
			break;
		}

		if (_time_elapsed(time) > timeOut) {
			Err = ERR_FUSETURN_TURN_BACKWARD;
			break;
		}

		ThreadSleep(TIME1MS);
	}
	return Err;
}

long CFuseTurnUnit::CheckPrepare(ULONGLONG timeOut) {
	ULONGLONG time = _time_get();
	long Err = NO_ERR;

	Err = CheckHoldBackward(timeOut);
	if (Err != NO_ERR) {
		return Err;
	}

	Err = CheckTurnBackward(timeOut);
	if (Err != NO_ERR) {
		return Err;
	}

	if (IsPartExist() == true && m_Simulation == false) {
		return ERR_FUSETURN_EXIST;
	}

	return Err;
}

long CFuseTurnUnit::ActTurning() {
	long Err = NO_ERR;

	ActHoldForward();
	Err = CheckHoldForward(TIME3000MS);
	if (Err != NO_ERR) {
		return Err;
	}

	ActTurnForward();
	Err = CheckTurnForward(TIME3000MS);
	if (Err != NO_ERR) {
		return Err;
	}

	ThreadSleep(TIME50MS);

	ActTurnBackward();
	ActHoldBackward();

	if (IsPartExist() == false && m_Simulation == false) {
		return ERR_FUSETURN_EMPTY;
	}

	SetStep(FuseTurnStep::TurnComplete);
	return Err;
}

long CFuseTurnUnit::ActPrepare() {
	ActHoldBackward();
	ActTurnBackward();

	return NO_ERR;
}
