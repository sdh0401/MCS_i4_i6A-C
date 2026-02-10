#include "pch.h"
#include "CLodingToRoller.h"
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

CLodingToRoller* gcLoadingToRoller;
CLodingToRoller::CLodingToRoller() {
}

CLodingToRoller::~CLodingToRoller() {
}

void CLodingToRoller::Run(long From) {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetRunning(true);
	SetEnd(false);
	SetFromPcb(From);
	SetThreadName(_T("thLodingToRoller"));
	lpStartAddress = (_beginthreadex_proc_type)StartLoadingToRoller;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	TRACE(_T("[PWR] CLodingToRoller Thread ID:0x%04X(%s)\n"), GetThreadID(), GetThreadName());
	strLog.Format(_T("[PWR] CLodingToRoller Thread ID:0x%04X(%s)"), GetThreadID(), (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
}

UINT CLodingToRoller::StartLoadingToRoller(LPVOID wParam) {
	bool bLoop = true;
	signed nArg[MAXSUBMSGNO] = { INITIALZE, INITIALZE, INITIALZE };
	CString strHostMsg;
	unsigned indx = 0;
	CLodingToRoller* pThis = reinterpret_cast<CLodingToRoller*>(wParam);
	ULONGLONG GetTime = 0, Elapsed = 0;
	ULONGLONG TotalGetTime = 0, TotalElapsed = 0;

	long TimeOut = gcRollerConveyor->GetPrevTimeOut(), Err = 0, SpeedTime = 0, From = pThis->GetFromPcb(), StartConvPos = 0;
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
	if (From == 0)      // in
	{
		StartConvPos = ENTRY_CONV;
		TimeOut += gcWorkConveyor->GetPrevTimeOut();
	}
	else                // work
		StartConvPos = WORK1_CONV;

	TotalGetTime = _time_get();
	do {
		if (pThis->IsTerminated(THREAD_OUTTOEXIT_READTIME) == true) {
			TRACE(_T("[PWR] StartLoadingToRoller(0x%X) Terminated\n"), pThis->GetThreadID());
			break;
		}

		if (CRollerConveyor::getManualRunSign() == true) {
			TRACE(_T("[PWR] StartLoadingToRoller Err, Roller Manual Action is Run\n"));
			break;
		}
		else {
			CRollerConveyor::setLodingUnLodingRunSign(true);
			TRACE(_T("[PWR] StartLoadingToRoller Start! \n"));
		}

		/*
		* 1. 시작위치에 PCB가 있는지 검사
		*/
		if (pThis->IsExist(StartConvPos) == true) {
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
			SetWorkPcbReady(FRONT_CONV, false);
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
					TRACE(_T("[PWR] StartLoadingToRoller(0x%X) Pusher Down Error:%d Quit\n"), pThis->GetThreadID(), Err);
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
				TRACE(_T("[PWR] StartLoadingToRoller(0x%X) Error1 Quit Err:%d\n"), pThis->GetThreadID(), Err);
				break;
			}

			/*
			* 1. PCB들어갈 준비
			*   RollerWheel up
			*   Roller BWD
			*   PusherPlate Down
			*   BackStopper Down
			*/
			GetTime = _time_get();
			while (1) {
				CRollerIo->movePushPlate(false);        // PusherPlate Down
				CRollerIo->moveRollerWheel(true, 1);    // RollerWheel up
				CRollerIo->moveRollerWheel(true, 3);    // RollerWheel up
				CRollerIo->moveRoller(false);           // Roller BWD
				CRollerIo->moveStopper(false);          // Stopper Down
				CRollerIo->moveBackStopper(false);      // BackStopper Down
				gcRollerConveyor->DownStopper();        // RailStopper Down

				if (CRollerIo->isPushPlate_SensorOn(false) == true &&
					CRollerIo->isAllRollerWheel_SensorOn(true) == true &&
					CRollerIo->isRoller_SensorOn(false) == true &&
					CRollerIo->isStopper_SensorOn(false) == true &&
					CRollerIo->isBackStopper_SensorOn(false) == true &&
					gcRollerConveyor->IsStopperDn(ROLL_CONV) == true) {
					break;
				}
				if (_time_elapsed(GetTime) > TIME5000MS) {
					Err = ROLLER_CONVEYOR_PUSH_DOWN_TIMEOUT;
					break;
				}
				ThreadSleep(THREAD_LOADINGTOWORK_READTIME);
			};
			TRACE(_T("[PWR] Roller Prepare PCB In Elapsed:%d[ms]\n"), _time_elapsed(GetTime));
			if (Err != NO_ERR) {
				SendAlarmForNormal(Err, _T("Roller PCB In Prepare IO TimeOut Error"));
				TRACE(_T("[PWR] StartLoadingToRoller(0x%X) Error1 Quit\n"), pThis->GetThreadID());
				break;
			}

			/*
			* 1. Roller Stoper Up : 알람 에러는 나중에 맞게 넣어야 함
			*/
			GetTime = _time_get();
			while (1) {
				if (currRollerData.Use == true) {
					if (CRollerIo->isWidthSafety_SensorOn() == true) {
						Err = ROLLER_CONVEYOR_NOT_SAFETY_WIDTH;
						break;
					}

					CRollerIo->moveStopper(true);
					if (CRollerIo->isStopper_SensorOn(true) == true) {
						ThreadSleep(TIME50MS);
						break;
					}
				}
				else {
					gcRollerConveyor->UpStopper();
					if (gcRollerConveyor->IsStopperUp(ROLL_CONV) == true) {
						ThreadSleep(TIME50MS);
						break;
					}
				}
				if (_time_elapsed(GetTime) > TIME5000MS) {
					Err = ROLLER_CONVEYOR_STOPPER_UP_TIMEOUT;
					break;
				}
				ThreadSleep(THREAD_LOADINGTOWORK_READTIME);
			};
			TRACE(_T("[PWR] Roller Stopper Up Elapsed:%d[ms]\n"), _time_elapsed(GetTime));
			if (Err != NO_ERR) {
				SendAlarmForNormal(Err, _T("Roller Stopper Up TimeOut"));
				TRACE(_T("[PWR] StartLoadingToRoller(0x%X) Error2 Quit\n"), pThis->GetThreadID());
				break;
			}


			/*
			* 1. 각 컨베이어, 방향?
			*/
			gcEntryConveyor->SetReverse(false);
			gcWorkConveyor->SetReverse(false);
			gcExitConveyor->SetReverse(false);
			gcRollerConveyor->SetReverse(false);


			/*
			* 1. Belt On , Roller spd는 Exit이랑 똑같이
			*/
			if (StartConvPos == ENTRY_CONV) {
				gcEntryConveyor->BeltOn(EntryNextOutBeltSpd);
			}
			gcWorkConveyor->BeltOn(WorkNextOutBeltSpd);
			gcExitConveyor->BeltOn(ExitNextOutBeltSpd);
			gcRollerConveyor->BeltOn(BELT_SPEED_LOW);

			/*
			* 1. Belt Off 기달리기
			* 2. 하지만 Roller conv는 나중에 끌꺼임
			* + Err 나중에 다시 넣기
			*/
			GetTime = _time_get();
			while (1) {
				if (currRollerData.Use == true) {
					if (gcRollerConveyor->IsExistSet(ROLL_CONV) == true) {
						gcEntryConveyor->BeltOff(EntryNextOutBeltSpd);
						gcWorkConveyor->BeltOff(WorkNextOutBeltSpd);
						gcExitConveyor->BeltOff(ExitNextOutBeltSpd);

						break;
					}
				}
				else {
					if (gcRollerConveyor->IsExistOut(ROLL_CONV) == true) {
						gcEntryConveyor->BeltOff(EntryNextOutBeltSpd);
						gcWorkConveyor->BeltOff(WorkNextOutBeltSpd);
						gcExitConveyor->BeltOff(ExitNextOutBeltSpd);
						gcRollerConveyor->BeltOff(ExitPrevInBeltSpd);

						break;
					}
				}
				Elapsed = _time_elapsed(GetTime);

				if (Elapsed > TimeOut) {
					Err = ROLLER_CONVEYOR_PCB_IN_TRANSFER_TIMEOUT;
					break;
				}

				ThreadSleep(THREAD_OUTTOEXIT_READTIME);
			}
			if (Err != NO_ERR) {
				TRACE(_T("[PWR] StartLoadingToRoller(0x%X) Error3 Quit\n"), pThis->GetThreadID());
				SendAlarmForNormal(Err, _T("Roller Conveyor Belt Off TimeOut"));
				break;
			}

			if (currRollerData.Use == true) {
				/*
				* 1. BackStoper Up, Roller Belt Off 하기
				*/
				GetTime = _time_get();
				while (1) {
					CRollerIo->moveBackStopper(true);
					if (CRollerIo->isBackStopper_SensorOn(true) == true) {
						Err = 0;
						ThreadSleep(TIME50MS);
						break;
					}
					if (_time_elapsed(GetTime) > TIME5000MS) {
						Err = ROLLER_CONVEYOR_BACKSTOPPER_UP_TIMEOUT;
						break;
					}
					ThreadSleep(THREAD_LOADINGTOWORK_READTIME);
				};
				TRACE(_T("[PWR] Roller BackStopper Up Elapsed:%d[ms]\n"), _time_elapsed(GetTime));
				gcRollerConveyor->BeltOff(ExitPrevInBeltSpd);
				if (Err != NO_ERR) {
					SendAlarmForNormal(Err, _T("Roller BackStopper Up TimeOut"));
					TRACE(_T("[PWR] StartLoadingToRoller(0x%X) Error4 Quit\n"), pThis->GetThreadID());
					break;
				}

				/*
				* 1. PushPlate Up 하기
				*/
				GetTime = _time_get();
				while (1) {
					CRollerIo->movePushPlate(true);
					if (CRollerIo->isPushPlate_SensorOn(true) == true) {
						Err = 0;
						ThreadSleep(TIME50MS);
						break;
					}
					if (_time_elapsed(GetTime) > TIME5000MS) {
						Err = ROLLER_CONVEYOR_PUSH_UP_TIMEOUT;
						break;
					}
					ThreadSleep(THREAD_LOADINGTOWORK_READTIME);
				};
				TRACE(_T("[PWR] Roller PushPlate Up Elapsed:%d[ms]\n"), _time_elapsed(GetTime));
				if (Err != NO_ERR) {
					SendAlarmForNormal(Err, _T("Roller PushPlate Up TimeOut"));
					TRACE(_T("[PWR] StartLoadingToRoller(0x%X) Error5 Quit\n"), pThis->GetThreadID());
					break;
				}
				/*====== End ====== */
			}
		}

		if (Err != NO_ERR) {
			TRACE(_T("[PWR] StartLoadingToRoller(0x%X) Error6 Quit\n"), pThis->GetThreadID());
			break;
		}
	} while (0);

	gcEntryConveyor->BeltOff(EntryNextOutBeltSpd);
	gcWorkConveyor->BeltOff(WorkNextOutBeltSpd);
	gcExitConveyor->BeltOff(ExitNextOutBeltSpd);
	gcRollerConveyor->BeltOff(ExitPrevInBeltSpd);

	CRollerConveyor::setLodingUnLodingRunSign(false);

	TRACE(_T("[PWR] StartLoadingToRoller(0x%x) Quit Elapsed:%d[ms]\n"), pThis->GetThreadID(), _time_elapsed(GetTime));
	pThis->SetRun(false);
	pThis->SetEnd(true);
	return 0;
}
