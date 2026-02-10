#include "pch.h"
#include "CReturnFromRoller.h"
#include "CEntryConveyor.h"
#include "CWorkConveyor.h"
#include "CExitConveyor.h"
#include "CRollerConveyor.h"
#include "CRoller_IO_Control.h"

#include "DefineThreadLoopTime.h"
#include "LockDef.h"
#include "GlobalData.h"
#include "Trace.h"
#include "CPowerLog.h"
#include "AxisInformation.h"
#include "CReadJobFile.h"

CReturnFromRoller* gcReturnFromRoller;
CReturnFromRoller::CReturnFromRoller() {
}

CReturnFromRoller::~CReturnFromRoller() {
}

void CReturnFromRoller::Run(long To) {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetRunning(true);
	SetEnd(false);
	SetFromPcb(To);                             // To 지만 From을 사용안하니까 상관없음
	SetThreadName(_T("thReturnFromRoller"));
	lpStartAddress = (_beginthreadex_proc_type)StartReturnFromRoller;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	TRACE(_T("[PWR] CReturnFromRoller Thread ID:0x%04X(%s)\n"), GetThreadID(), GetThreadName());
	strLog.Format(_T("[PWR] CReturnFromRoller Thread ID:0x%04X(%s)"), GetThreadID(), (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
}

UINT CReturnFromRoller::StartReturnFromRoller(LPVOID wParam) {
	bool bLoop = true;
	signed nArg[MAXSUBMSGNO] = { INITIALZE, INITIALZE, INITIALZE };
	CString strHostMsg;
	unsigned indx = 0;
	CReturnFromRoller* pThis = reinterpret_cast<CReturnFromRoller*>(wParam);
	ULONGLONG GetTime = 0, Elapsed = 0;

	long TimeOut = gcRollerConveyor->GetPrevTimeOut(), Err = 0, SpeedTime = 0, Target = pThis->GetFromPcb(), TargetConvPos = 0;
	long EntryPrevInBeltSpd, EntryNextOutBeltSpd, WorkPrevInBeltSpd, WorkNextOutBeltSpd, ExitPrevInBeltSpd, ExitNextOutBeltSpd;
	long ConvTable = FRONT_CONV;

	EntryPrevInBeltSpd = EntryNextOutBeltSpd = WorkPrevInBeltSpd = WorkNextOutBeltSpd = ExitPrevInBeltSpd = ExitNextOutBeltSpd = BELT_SPEED_MID;
	EntryPrevInBeltSpd = GetConveyorProfileSpeedPrevIn(ENTRY_CONV);
	EntryNextOutBeltSpd = GetConveyorProfileSpeedNextOut(ENTRY_CONV);
	WorkPrevInBeltSpd = GetConveyorProfileSpeedPrevIn(WORK1_CONV);
	WorkNextOutBeltSpd = GetConveyorProfileSpeedNextOut(WORK1_CONV);
	ExitPrevInBeltSpd = GetConveyorProfileSpeedPrevIn(EXIT_CONV);
	ExitNextOutBeltSpd = GetConveyorProfileSpeedNextOut(EXIT_CONV);

	RollerConveyorData currRollerData = gcReadJobFile->getRollerConveyorData();

	/*
	* 1. 시작위치
	*/
	if (Target == 0)      // in
	{
		TargetConvPos = ENTRY_CONV;
		TimeOut += gcWorkConveyor->GetPrevTimeOut();
	}
	else                // work
		TargetConvPos = WORK1_CONV;

	do {
		if (pThis->IsTerminated(THREAD_OUTTOEXIT_READTIME) == true) {
			TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Terminated\n"), pThis->GetThreadID());
			break;
		}

		if (CRollerConveyor::getManualRunSign() == true) {
			TRACE(_T("[PWR] StartReturnFromRoller Err, Roller Manual Action is Run\n"));
			break;
		}
		else {
			CRollerConveyor::setLodingUnLodingRunSign(true);
			TRACE(_T("[PWR] StartReturnFromRoller Start! \n"));
		}

		/*
		* 1. 시작위치에 PCB가 있는지 검사
		*/
		if (IsExistAll(ROLL_CONV) == true || IsExistAll(EXIT_CONV) == true) {
			/*
			* 1. 각 컨베이어 스탭 정지, 벨트 Off
			*/
			gcEntryConveyor->SetStep(ConveyorStep::STOP);
			gcWorkConveyor->SetStep(ConveyorStep::STOP);
			gcExitConveyor->SetStep(ConveyorStep::STOP);
			gcRollerConveyor->SetStep(ConveyorStep::STOP);
			gcEntryConveyor->BeltOff(BELT_SPEED_MID);
			gcWorkConveyor->BeltOff(BELT_SPEED_MID);
			gcExitConveyor->BeltOff(BELT_SPEED_MID);
			gcRollerConveyor->BeltOff(BELT_SPEED_MID);
			SetWorkPcbReady(FRONT_CONV, false); //뭔지는 모르겠음 근데 다함
			GetTime = _time_get();

			/*
			* 1. work 단 pusher down : 움직이기 위한 준비1
			*/
			if (GetOnlyConveyorMode() == true) {
				PusherPlateControl(BASE_DOWN, TIME2000MS);
			}
			else {
				Err = PusherPlateControl(BASE_DOWN, TIME5000MS);
				if (Err != NO_ERR) {
					TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Pusher Down Error:%d Quit\n"), pThis->GetThreadID(), Err);
					SendAlarmForNormal(Err, _T("Pusher Down Error"));
					break;
				}
			}
			TRACE(_T("[PWR] PusherZ Down Elapsed:%d[ms]\n"), _time_elapsed(GetTime));

			/*
			* 1. work 단 stopper down : 움직이기 위한 준비2
			*/
			GetTime = _time_get();
			while (1) {
				gcWorkConveyor->DownStopper();
				if (gcWorkConveyor->IsStopperDn(WORK1_CONV) == true) {
					ThreadSleep(TIME50MS);
					break;
				}
				if (_time_elapsed(GetTime) > TIME10000MS) {
					Err = CONV_WORK_STOPPER_DOWN_TIMEOUT(ConvTable);
					break;
				}
				ThreadSleep(THREAD_OUTTOEXIT_READTIME);
			};
			Elapsed = _time_elapsed(GetTime);
			TRACE(_T("[PWR] Stopper Dn Elapsed:%d[ms]\n"), Elapsed);
			if (Err != NO_ERR) {
				SendAlarmForNormal(Err, _T("Stopper Down Error"));
				TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error1 Quit Err:%d\n"), pThis->GetThreadID(), Err);
				break;
			}

			/*
			* 1. Roller 에서 PCB 나갈준비 1
			*   RollerWheel up
			*   Roller BWD
			*   PusherPlate Down
			*   BackStopper Down
			*/
			GetTime = _time_get();
			while (1) {
				CRollerIo->moveRollerWheel(true, 1);    // RollerWheel up
				CRollerIo->moveRollerWheel(true, 3);    // RollerWheel up
				CRollerIo->moveRoller(false);           // Roller BWD

				if (CRollerIo->isAllRollerWheel_SensorOn(true) == true &&
					CRollerIo->isRoller_SensorOn(false) == true) {
					ThreadSleep(TIME50MS);
					break;
				}
				if (_time_elapsed(GetTime) > TIME5000MS) {
					Err = ROLLER_CONVEYOR_WHEEL_UP_TIMEOUT;
					break;
				}
				ThreadSleep(THREAD_LOADINGTOWORK_READTIME);
			};
			TRACE(_T("[PWR] Roller Prepare PCB Out Elapsed:%d[ms]\n"), _time_elapsed(GetTime));
			if (Err != NO_ERR) {
				SendAlarmForNormal(Err, _T("Roller Wheel Up TimeOut"));
				TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error1 Quit\n"), pThis->GetThreadID());
				break;
			}

			/*
			* Roller 에서 PCB 나갈준비 2
			* 1. Roller Stoper Down
			*/
			GetTime = _time_get();
			while (1) {
				CRollerIo->moveStopper(false);
				if (CRollerIo->isStopper_SensorOn(false) == true) {
					ThreadSleep(TIME50MS);
					break;
				}
				if (_time_elapsed(GetTime) > TIME5000MS) {
					Err = ROLLER_CONVEYOR_STOPPER_DOWN_TIMEOUT;
					break;
				}
				ThreadSleep(THREAD_LOADINGTOWORK_READTIME);
			};
			TRACE(_T("[PWR] Roller Stopper Down Elapsed:%d[ms]\n"), _time_elapsed(GetTime));
			if (Err != NO_ERR) {
				SendAlarmForNormal(Err, _T("Roller Stopper Down TimeOut"));
				TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error2 Quit\n"), pThis->GetThreadID());
				break;
			}


			/*
			* Roller 에서 PCB 나갈준비 3
			* 1. PushPlate Down 하기
			*/
			GetTime = _time_get();
			while (1) {
				CRollerIo->movePushPlate(false);
				if (CRollerIo->isPushPlate_SensorOn(false) == true) {
					ThreadSleep(TIME50MS);
					break;
				}
				if (_time_elapsed(GetTime) > TIME5000MS) {
					Err = ROLLER_CONVEYOR_PUSH_DOWN_TIMEOUT;
					break;
				}
				ThreadSleep(THREAD_LOADINGTOWORK_READTIME);
			};
			TRACE(_T("[PWR] Roller PushPlate Down Elapsed:%d[ms]\n"), _time_elapsed(GetTime));
			if (Err != NO_ERR) {
				SendAlarmForNormal(Err, _T("Roller PushPlate Down TimeOut"));
				TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error3 Quit\n"), pThis->GetThreadID());
				break;
			}

			/*
			* Roller 에서 PCB 나갈준비 4
			* 1. Roller BackStoper Down 하기
			*/
			GetTime = _time_get();
			while (1) {
				CRollerIo->moveBackStopper(false);
				if (CRollerIo->isBackStopper_SensorOn(false) == true) {
					ThreadSleep(TIME50MS);
					break;
				}
				if (_time_elapsed(GetTime) > TIME5000MS) {
					Err = ROLLER_CONVEYOR_BACKSTOPPER_DOWN_TIMEOUT;
					break;
				}
				ThreadSleep(THREAD_LOADINGTOWORK_READTIME);
			};
			TRACE(_T("[PWR] Roller BackStopper Down Elapsed:%d[ms]\n"), _time_elapsed(GetTime));
			if (Err != NO_ERR) {
				SendAlarmForNormal(Err, _T("Roller BackStopper Down TimeOut"));
				TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error4 Quit\n"), pThis->GetThreadID());
				break;
			}

			/*
			* Roller 에서 PCB 나갈준비 5
			* 1. Roller RailStoper Down 하기
			*/
			GetTime = _time_get();
			while (1) {
				gcRollerConveyor->DownStopper();
				if (gcRollerConveyor->IsStopperDn(ROLL_CONV) == true) {
					ThreadSleep(TIME50MS);
					break;
				}
				if (_time_elapsed(GetTime) > TIME5000MS) {
					Err = ROLLER_CONVEYOR_RAILSTOPPER_DOWN_TIMEOUT;
					break;
				}
				ThreadSleep(THREAD_LOADINGTOWORK_READTIME);
			};
			TRACE(_T("[PWR] Roller RailStopper Down Elapsed:%d[ms]\n"), _time_elapsed(GetTime));
			if (Err != NO_ERR) {
				SendAlarmForNormal(Err, _T("Roller RailStopper Down TimeOut"));
				TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error4 Quit\n"), pThis->GetThreadID());
				break;
			}


			/*
			* 1. 각 컨베이어 방향
			*/
			gcEntryConveyor->SetReverse(true);
			gcWorkConveyor->SetReverse(true);
			gcExitConveyor->SetReverse(true);
			gcRollerConveyor->SetReverse(true);


			/*
			* 1. 각 Target에 따른 beltOn
			*/
			if (TargetConvPos == ENTRY_CONV)        // in
			{
				gcEntryConveyor->BeltOn(EntryPrevInBeltSpd);
			}
			gcWorkConveyor->BeltOn(WorkPrevInBeltSpd);
			gcExitConveyor->BeltOn(ExitPrevInBeltSpd);
			gcRollerConveyor->BeltOn(BELT_SPEED_LOW);

			/*
			* Belt Off 기달리기
			*/
			GetTime = _time_get();
			while (1) {
				if (TargetConvPos == ENTRY_CONV && pThis->IsExistEnt(ENTRY_CONV) == true) {
					break;
				}
				if (TargetConvPos == WORK1_CONV && pThis->IsExistSet(ENTRY_CONV) == true) {
					break;
				}

				Elapsed = _time_elapsed(GetTime);
				if (Elapsed > TimeOut) {
					Err = ROLLER_CONVEYOR_PCB_OUT_TRANSFER_TIMEOUT;
					break;
				}

				ThreadSleep(THREAD_OUTTOEXIT_READTIME);
			}
			if (Err != NO_ERR) {
				TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error5 Quit\n"), pThis->GetThreadID());
				SendAlarmForNormal(Err, _T("Roller Conveyor Belt Off TimeOut"));
				break;
			}

			gcEntryConveyor->SetReverse(false);
			gcWorkConveyor->SetReverse(false);
			gcExitConveyor->SetReverse(false);
			gcRollerConveyor->SetReverse(false);

			/*
			* 1. 만약 work 단을 가는게 목적이였다면
			*/
			if (TargetConvPos == WORK1_CONV) {
				/*
				* 1. work 단, stoper up
				*/
				GetTime = _time_get();
				while (1) {
					gcWorkConveyor->UpStopper();
					if (gcWorkConveyor->IsStopperUp(WORK1_CONV) == true) {
						ThreadSleep(TIME50MS);
						break;
					}
					if (_time_elapsed(GetTime) > TIME5000MS) {
						Err = CONV_WORK_STOPPER_UP_TIMEOUT(ConvTable);
						break;
					}
					ThreadSleep(THREAD_LOADINGTOWORK_READTIME);
				};
				TRACE(_T("[PWR] Stopper Up Elapsed:%d[ms]\n"), _time_elapsed(GetTime));
				if (Err != NO_ERR) {
					SendAlarmForNormal(Err, _T("Stopper Up Error"));
					TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error6 Quit\n"), pThis->GetThreadID());
					break;
				}

				/*
				* 1. work 단, belt on
				*/
				gcEntryConveyor->BeltOn(EntryNextOutBeltSpd);
				gcWorkConveyor->BeltOn(WorkPrevInBeltSpd);

				/*
				* 1. work 단, belt Off
				*/
				GetTime = _time_get();
				while (1) {
					if (gcWorkConveyor->IsExistLow(WORK1_CONV) == true || gcWorkConveyor->IsExistSet(WORK1_CONV) == true) {
						SpeedTime = gcWorkConveyor->GetMiddleTime();
						ThreadSleep(SpeedTime);
						WorkPrevInBeltSpd = BELT_SPEED_LOW;
						gcWorkConveyor->BeltOn(WorkPrevInBeltSpd);
						break;
					}
					if (_time_elapsed(GetTime) > gcWorkConveyor->GetPrevTimeOut()) {
						Err = CONV_MANUALLOADING_TIMEOUT(ConvTable);
						break;
					}
					ThreadSleep(THREAD_RETURN_TO_ENTRANCE_READTIME);
				};
				if (Err != NO_ERR) {
					TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error7 Quit\n"), pThis->GetThreadID());
					SendAlarmForNormal(Err, _T("Work Low On Error"));
					break;
				}

				GetTime = _time_get();
				while (1) {
					if (gcEntryConveyor->IsExistSet(WORK1_CONV) == true) {
						SpeedTime = gcWorkConveyor->GetLowTime();
						ThreadSleep(SpeedTime);
						break;
					}
					if (_time_elapsed(GetTime) > gcWorkConveyor->GetPrevTimeOut()) {
						Err = CONV_MANUALLOADING_TIMEOUT(ConvTable);
						break;
					}
					ThreadSleep(THREAD_RETURN_TO_ENTRANCE_READTIME);
				};
				if (Err != NO_ERR) {
					TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error8 Quit\n"), pThis->GetThreadID());
					SendAlarmForNormal(Err, _T("Work Set On Error"));
					break;
				}

				/*
				* 1. work 단, Pusher Up
				*/
				if (GetOnlyConveyorMode() == true) {
					SetWorkPcbReady(FRONT_CONV, true);
				}
				else {
					Err = PusherPlateControl(BASE_UP, TIME5000MS);
				}

				/*====== Target = 1일 때 End ====== */
			}

			/*======  End ====== */
		}

		if (Err != NO_ERR) {
			TRACE(_T("[PWR] StartReturnFromRoller(0x%X) Error9 Quit\n"), pThis->GetThreadID());
			break;
		}
	} while (0);

	gcEntryConveyor->BeltOff(EntryPrevInBeltSpd);
	gcWorkConveyor->BeltOff(WorkPrevInBeltSpd);
	gcExitConveyor->BeltOff(ExitPrevInBeltSpd);
	gcRollerConveyor->BeltOff(ExitPrevInBeltSpd);

	gcEntryConveyor->SetReverse(false);
	gcWorkConveyor->SetReverse(false);
	gcExitConveyor->SetReverse(false);
	gcRollerConveyor->SetReverse(false);

	CRollerConveyor::setLodingUnLodingRunSign(false);

	TRACE(_T("[PWR] StartReturnFromRoller(0x%x) Quit Elapsed:%d[ms]\n"), pThis->GetThreadID(), _time_elapsed(GetTime));
	pThis->SetRun(false);
	pThis->SetEnd(true);
	return 0;
}
