#include "pch.h"
#include "CRollerConveyor.h"
#include "CPcbExist.h"
#include "CSmemaControl.h"
#include "GlobalDefine.h"
#include "DefineThreadLoopTime.h"
#include "Trace.h"
#include "GlobalData.h"
#include "GlobalIODefine.h"
#include "LockDef.h"
#include "CPowerLog.h"
#include "AxisInformation.h"
#include "CRoller_IO_Control.h"
#include "CReadJobFile.h"
#include "CPowerConveyorData.h"


std::atomic<bool> CRollerConveyor::prevReady{ false };
std::atomic<bool> CRollerConveyor::nextReady{ false };

std::atomic<bool> CRollerConveyor::receiveMessageStopSign{ false };

std::atomic<bool> CRollerConveyor::HMIMessageReceiveSign{ false };

std::atomic<bool> CRollerConveyor::pcbLodingUnLodingRunSign{ false };
std::atomic<bool> CRollerConveyor::rollerManualRunSign{ false };

CRollerConveyor* gcRollerConveyor;
CRollerConveyor::CRollerConveyor(bool bReverse) {
	SetInfo(ROLLER_CONV, ROLL_CONV);
	SetStopperIO(OUT_ROLLER_RAIL_STOP_UP, IN_ROLLER_RAIL_STOP_UP, IO_NOUSE, IO_NOUSE);
	SetPusherPlateIO(PusherZType::None, IO_NOUSE, IO_NOUSE, IO_NOUSE, IO_NOUSE);
	SetConveyorWidthMotorType(ConveyorMotorType::Motor);
	SetBeltMotorType(BeltControl::Motor);
	SetBeltMotor(_T("ROLLBT"));
	JogInfo LowSpd, MidSpd, HighSpd;
	MidSpd.MaxVel = 30000.0;
	MidSpd.Acc = 900000.0;
	MidSpd.Dec = 900000.0;
	MidSpd.JerkRatio = 0.5;
	LowSpd.MaxVel = 10000.0;
	LowSpd.Acc = 300000.0;
	LowSpd.Dec = 300000.0;
	LowSpd.JerkRatio = 0.5;
	HighSpd = MidSpd;
	SetBeltMotorSpeedLow(LowSpd);
	SetBeltMotorSpeedMid(MidSpd);
	SetBeltMotorSpeedHigh(HighSpd);
	SetConveyorWidthMotor(GetConvName(ROLLER_CONV));
	SetStep(ConveyorStep::STOP);
	SetHighTime(0);
	SetMiddleTime(0);
	SetLowTime(0);
	SetName(_T("gcRollerConveyor"));

	CRollerConveyor::setReceiveMessageStopSign(true);
	CRollerConveyor::setLodingUnLodingRunSign(false);
}

CRollerConveyor::~CRollerConveyor() {
}

bool CRollerConveyor::IsSaftyStep(ConveyorStep Step) {
	bool bSafty = false;
	switch (Step) {
		case ConveyorStep::STOP:
			bSafty = true;
			break;
		case ConveyorStep::START:
			bSafty = false;
			break;
		case ConveyorStep::WAIT_PREV_SMEMA:
			bSafty = true;
			break;
		case ConveyorStep::SEND_PREV_SMEMA:
		case ConveyorStep::WAIT_POS:
			bSafty = false;
			break;
		case ConveyorStep::SEND_NEXT_SMEMA:
			bSafty = true;
			break;
		case ConveyorStep::WAIT_NEXT_SMEMA:
			bSafty = false;
			break;
		case ConveyorStep::WAIT_OUT_POS:
		case ConveyorStep::WAIT_NEXT_SMEMA_BUSY:
			bSafty = false;
			break;
	}
	return bSafty;
}

UINT CRollerConveyor::StartRollerConveyor(LPVOID wParam) {
	bool bLoop = true;
	signed nArg[MAXSUBMSGNO] = { INITIALZE, INITIALZE, INITIALZE };
	CString strHostMsg;
	CRollerConveyor* pThis = reinterpret_cast<CRollerConveyor*>(wParam);
	long Conv = pThis->GetConv();
	long Err = NO_ERR;
	bool MsgShow = true, bFirstGetFreeTime = true;
	bool bLineOfBalance = true;
	ConveyorStep OldStep = ConveyorStep::STOP;
	long MaxFreeTime = GetGlobalTowerYellowLampTime() * TIME1000MS;
	ULONGLONG GetTime = _time_get(), Elapsed = 0;
	ULONGLONG NextMachineFreeTime = 0, NextMachineFreeElapsedTime = 0;
	long PrevInBeltSpd, NextOutBeltSpd;
	PrevInBeltSpd = NextOutBeltSpd = BELT_SPEED_LOW;

	pThis->BeltOff(PrevInBeltSpd);
	pThis->InitSmema(Conv);
	pThis->SetReverse(false);
	TRACE(_T("[PWR] StartRollerConveyor GetProdRunMode():%d\n"), pThis->GetProdRunMode());

	ULONGLONG PrevLoadingStartTime = 0;
	ULONGLONG PrevLoadingTimeOut = pThis->GetPrevTimeOut();
	ULONGLONG NextUnloadingStartTime = 0;
	ULONGLONG NextUnloadingTimeOut = pThis->GetNextTimeOut();

	RollerConveyorData currRollerData = gcReadJobFile->getRollerConveyorData();

	ConveyorStep OldStepAlarm = ConveyorStep::STOP;
	ULONGLONG GetTimeAlarm = _time_get(), ElapsedAlarm = 0;
	long rollerIOTimeOut = TIME5000MS;                     // stopper, pusher, Roller, Roller Wheel
	bool sendDoorAlarm = false;
	bool towerLampClearSign = false;
	int LoadingType = 0;

	while (pThis->GetRunning() == true) {
		if (pThis->GetProdRunMode() == RUN_DRY) // Only Dry
		{
			TRACE(_T("[PWR] StartRollerConveyor Dryrun Terminated\n"));
			break;
		}

		if (pThis->IsTerminated(THREAD_EXITCONV_READTIME) == true) {
			TRACE(_T("[PWR] CRollerConveyor(0x%X) LastStep(%d) Terminated\n"), pThis->GetTaskID(), pThis->GetStep());
			if (pThis->IsSaftyStep(pThis->GetStep()) == true) {
				TRACE(_T("[PWR] CRollerConveyor(0x%X) SaftyStep(%d) Terminated\n"), pThis->GetTaskID(), pThis->GetStep());
				break;
			}
		}
		if ((OldStep != pThis->GetStep()) && (MsgShow == true)) {
			Elapsed = _time_elapsed(GetTime);
			if (gcPowerLog->IsShowConveyorLog() == true) {
				TRACE(_T("[PWR] (%d) StartRollerConveyor(%d) Step:%d Elapsed:%d[ms]\n"), pThis->GetPos(), Conv, pThis->GetStep(), Elapsed);
			}
			OldStep = pThis->GetStep();
			GetTime = _time_get();

			/*
			* roller step 변할 때 초기화
			*/
			sendDoorAlarm = false;
			towerLampClearSign = false;
			GetTimeAlarm = _time_get();
		}
		if (GetGlobalStatusError() == true) {
			if (pThis->IsSaftyStep(pThis->GetStep()) == true) {
				TRACE(_T("[PWR] StartRollerConveyor(0x%X) GetGlobalStatusError(%d) SaftyStep:%d\n"), pThis->GetTaskID(), GetGlobalStatusError(), pThis->GetStep());
				break;
			}
		}

		/*
		* - Roller PAUSE_MODE 대기
		*/
		if (pThis->GetStep() == ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN || pThis->GetStep() == ConveyorStep::START_ROLLER_STEP2_ROLLER_FWD ||
			pThis->GetStep() == ConveyorStep::START_ROLLER_STEP3_ROLLER_BWD || pThis->GetStep() == ConveyorStep::START_ROLLER_STEP4_WHEEL_UP) {
			if (GetRunModeNoLog() == PAUSE_MODE || GetStopMode() == HMI_RUN_CONTROL_STOPCYCLE || GetStopMode() == HMI_RUN_CONTROL_STOPBOARD) {
				pThis->NextSmemaOut(Conv, SMEMA_NOT_READY); // 다음 장비한테 보낼준비 X
				GetTimeAlarm = _time_get();
				continue;
			}
		}

		/*
		* - Roller 문열림 검사
		* 각 단계 시작전 문열림 검사후 알람,
		* 알람은 각 스텝별 한번만 보냄,
		* 문열려있었으면 timeout초기화
		*/
		if (pThis->GetStep() == ConveyorStep::START ||
			pThis->GetStep() == ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN || pThis->GetStep() == ConveyorStep::START_ROLLER_STEP2_ROLLER_FWD ||
			pThis->GetStep() == ConveyorStep::START_ROLLER_STEP3_ROLLER_BWD || pThis->GetStep() == ConveyorStep::START_ROLLER_STEP4_WHEEL_UP) {
			if (CRollerIo->isDoor_SensorOn(true) == false || CRollerIo->isDoor_SensorOn(false) == false) {
				if (sendDoorAlarm == false) {
					sendDoorAlarm = true;

					TRACE(_T("[PWR] CRollerConveyor, Roller Door Open!"));
					SendAlarmOnlyBuzzer(ROLLER_CONVEYOR_DOOR_OPEN, _T("Roller Door Open!!!"));
					ThreadSleep(TIME100MS);
				}

				towerLampClearSign = true;
				GetTimeAlarm = _time_get();
				continue;
			}
			else {
				sendDoorAlarm = false;

				if (towerLampClearSign == true) {
					towerLampClearSign = false;
					TowerLampRun();
				}
			}
		}
		else {
			sendDoorAlarm = false;
		}

		/*
		* - Roller IO 동작 timeOut
		* 1. start
		* 2. selfLoding
		* 3. loding
		* 4. Rolling
		* 5. unloding
		*/
		ElapsedAlarm = _time_elapsed(GetTimeAlarm);
		if (ElapsedAlarm > rollerIOTimeOut && GetGlobalSimulationMode() == false &&
			(pThis->GetProdRunMode() == RUN_REAL || pThis->GetProdRunMode() == RUN_BYPASS)) {
			long retErrCode = NO_ERR;
			CString retErrMsg;

			if (pThis->GetStep() == ConveyorStep::START && CRollerIo->isAllRollerWheel_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_WHEEL_UP_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::START && CRollerIo->isRoller_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_UNIT_BWD_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor IO TimeOut"));
			}
			// ============== Loading ================
			else if (pThis->GetStep() == ConveyorStep::DOWN_STOPPER && CRollerIo->isStopper_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_STOPPER_DOWN_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Loding IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::DOWN_STOPPER && CRollerIo->isBackStopper_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_BACKSTOPPER_DOWN_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Loding IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::DOWN_STOPPER && pThis->IsStopperDn(Conv) == false) {
				retErrCode = ROLLER_CONVEYOR_RAILSTOPPER_DOWN_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Loding IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::DOWN_PUSHERZ && CRollerIo->isPushPlate_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_PUSH_DOWN_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Loding IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::UP_STOPPER && CRollerIo->isStopper_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_STOPPER_UP_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Loding IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::UP_BACKSTOPPER && CRollerIo->isBackStopper_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_BACKSTOPPER_UP_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Loding IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::UP_RAILSTOPPER && pThis->IsStopperUp(Conv) == false) {
				retErrCode = ROLLER_CONVEYOR_RAILSTOPPER_UP_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Loding IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::UP_PUSHERZ && CRollerIo->isPushPlate_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_PUSH_UP_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Loding IO TimeOut"));
			}
			// ============== Rolling ================
			else if (pThis->GetStep() == ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN && CRollerIo->isAllRollerWheel_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_WHEEL_DOWN_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Rolling IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::START_ROLLER_STEP2_ROLLER_FWD && CRollerIo->isRoller_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_UNIT_FWD_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Rolling IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::START_ROLLER_STEP3_ROLLER_BWD && CRollerIo->isRoller_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_UNIT_BWD_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Rolling IO TimeOut"));
			}
			else if (pThis->GetStep() == ConveyorStep::START_ROLLER_STEP4_WHEEL_UP && CRollerIo->isAllRollerWheel_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_WHEEL_UP_TIMEOUT;
				retErrMsg.Format(_T("Roller Conveyor PCB Rolling IO TimeOut"));
			}


			if (retErrCode != NO_ERR) {
				pThis->BeltOff(PrevInBeltSpd);
				pThis->SetReverse(false);

				pThis->SetStep(ConveyorStep::STOP);

				TRACE(_T("[PWR] %s:%d, ErrCode : %d"), retErrMsg, ElapsedAlarm, retErrCode);
				SendAlarm(retErrCode, retErrMsg);
			}
		}

		switch (pThis->GetStep()) {
			case ConveyorStep::STOP:
				CRollerIo->controlIonizer(false);               // Ion Off
				break;

			case ConveyorStep::START:
				/*
				* PCB 검사전, Roller Wheel Up 명령, Roller Wheel이 Down 이면 PCB가 없어도 있다고 감지
				*/
				if (CRollerIo->isAllRollerWheel_SensorOn(true) == false || CRollerIo->isRoller_SensorOn(false) == false) {
					CRollerIo->moveRollerWheel(true, 1);            // RollerWheel up
					CRollerIo->moveRollerWheel(true, 3);            // RollerWheel up
					CRollerIo->moveRoller(false);                   // Roller BWD
					break;
				}

				if (pThis->IsExistOut(Conv) == true) {
					pThis->PrevSmemaOut(Conv, SMEMA_BUSY);          // exit한테 받을 준비 x
					CRollerIo->controlIonizer(true);                // Ion On
					LoadingType = 0;

					pThis->SetStep(ConveyorStep::SEND_NEXT_SMEMA);
				}
				else if (pThis->IsExistSet(Conv) == true) {
					pThis->PrevSmemaOut(Conv, SMEMA_BUSY);          // exit한테 받을 준비 x
					CRollerIo->controlIonizer(true);                // Ion On

					if (GetInsertDone(Conv) == 1 || pThis->GetProdRunMode() == DRY_RUN || pThis->GetProdRunMode() == RUN_BYPASS || currRollerData.Use == false) {
						LoadingType = 0;
						pThis->SetStep(ConveyorStep::SEND_NEXT_SMEMA);
					}
					else {
						if (CRollerIo->isStopper_SensorOn(true) == true) {
							if (CRollerIo->isBackStopper_SensorOn(true) == true && CRollerIo->isPushPlate_SensorOn(true) == true) {
								pThis->SetStep(ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN);
							}
							else {
								LoadingType = 2;
								pThis->SetStep(ConveyorStep::SEND_PREV_SMEMA);
							}
						}
						else {
							LoadingType = 2;
							pThis->SetStep(ConveyorStep::DOWN_STOPPER); //조건부 스텝
						}
					}
				}
				else if (pThis->IsExistEnt(Conv) == true) {
					pThis->PrevSmemaOut(Conv, SMEMA_BUSY);          // exit한테 받을 준비 x
					CRollerIo->controlIonizer(true);                // Ion On
					LoadingType = 1;

					if (pThis->GetProdRunMode() == DRY_RUN || pThis->GetProdRunMode() == RUN_BYPASS || currRollerData.Use == false)
						pThis->SetStep(ConveyorStep::UP_RAILSTOPPER);
					else
						pThis->SetStep(ConveyorStep::UP_STOPPER);
				}
				else {
					pThis->NextSmemaOut(Conv, SMEMA_NOT_READY);     // 다음 장비한테 보낼준비 X
					CRollerIo->controlIonizer(false);               // Ion Off

					pThis->SetStep(ConveyorStep::WAIT_PREV_SMEMA);
				}
				break;

			case ConveyorStep::WAIT_PREV_SMEMA:
				if (pThis->CheckPrevSmema(Conv) == SMEMA_READY)            // exit가 보낼게 있는지 확인
				{
					MsgShow = true;
					LoadingType = 1;

					pThis->SetStep(ConveyorStep::DOWN_STOPPER);
				}
				break;

			case ConveyorStep::DOWN_STOPPER:
				if (CRollerIo->isStopper_SensorOn(false) == true && CRollerIo->isBackStopper_SensorOn(false) == true && pThis->IsStopperDn(Conv) == true) {
					pThis->SetStep(ConveyorStep::DOWN_PUSHERZ);
				}
				else {
					CRollerIo->moveStopper(false);              // Roller Stopper Down
					CRollerIo->moveBackStopper(false);          // Roller BackStopper Down
					pThis->DownStopper();                       // Roller RailStopper Down
				}
				break;

			case ConveyorStep::DOWN_PUSHERZ:
				if (CRollerIo->isPushPlate_SensorOn(false) == true) {
					if (LoadingType == 2) {
						PrevLoadingStartTime = _time_get();
						pThis->SetReverse(true);
						pThis->BeltOn(PrevInBeltSpd);

						pThis->SetStep(ConveyorStep::SELF_LOADING_WAIT_POS);
					}
					else if (LoadingType == 1) {
						if (pThis->GetProdRunMode() == DRY_RUN || pThis->GetProdRunMode() == RUN_BYPASS || currRollerData.Use == false)
							pThis->SetStep(ConveyorStep::UP_RAILSTOPPER);
						else
							pThis->SetStep(ConveyorStep::UP_STOPPER);
					}
					else {
						NextUnloadingStartTime = _time_get();
						pThis->BeltOn(NextOutBeltSpd);
						TowerLampOutPcb();

						pThis->SetStep(ConveyorStep::WAIT_OUT_POS);
					}
				}
				else {
					CRollerIo->movePushPlate(false);            // Roller Pusher Down
				}
				break;

			case ConveyorStep::SELF_LOADING_WAIT_POS:
				if (pThis->IsExistEnt(Conv) == true) {
					pThis->BeltOff(PrevInBeltSpd);
					pThis->SetReverse(false);

					pThis->SetStep(ConveyorStep::UP_STOPPER);
				}
				else if (_time_elapsed(PrevLoadingStartTime) > PrevLoadingTimeOut) {
					pThis->BeltOff(PrevInBeltSpd);
					pThis->SetReverse(false);

					TRACE(_T("[PWR] Pcb Tranfer Error(Out To Roller) TimeOut:%d"), PrevLoadingTimeOut);
					SendAlarm(ROLLER_CONVEYOR_PCB_IN_TRANSFER_TIMEOUT, _T("Pcb Tranfer Error(Out To Roller)"));
					pThis->SetStep(ConveyorStep::STOP);
				}
				break;

			case ConveyorStep::UP_STOPPER:
				if (CRollerIo->isStopper_SensorOn(true) == true) {
					CRollerIo->controlIonizer(true);            // Ion On

					pThis->SetStep(ConveyorStep::SEND_PREV_SMEMA);
				}
				else {
					CRollerIo->moveStopper(true);               // Stopper Up
				}
				break;

			case ConveyorStep::UP_RAILSTOPPER:
				if (pThis->IsStopperUp(Conv) == true) {
					pThis->SetStep(ConveyorStep::SEND_PREV_SMEMA);
				}
				else {
					pThis->UpStopper();                        // Rail Stopper Up
				}
				break;

			case ConveyorStep::SEND_PREV_SMEMA:
				pThis->BeltOn(PrevInBeltSpd);
				if (LoadingType == 1)
					pThis->PrevSmemaOut(Conv, SMEMA_NOT_BUSY); // exit한테 받을 준비o
				LoadingType = 0;
				ThreadSleep(TIME20MS);
				PrevLoadingStartTime = _time_get();

				pThis->SetStep(ConveyorStep::WAIT_POS);
				break;

			case ConveyorStep::WAIT_POS:
				/*
				* 1. PCB 기다림, Roller는 UP_BCKSTOPPER에서 Belt Off
				*/
				if (pThis->GetProdRunMode() == DRY_RUN || pThis->GetProdRunMode() == RUN_BYPASS || currRollerData.Use == false) {
					if (pThis->IsExistOut(Conv) == true) {
						if (bLineOfBalance == true) {
							StartLineOfBalanceConveyor();
							bLineOfBalance = false;
						}
						else {
							EndLineOfBalanceConveyor();
							StartLineOfBalanceConveyor();
						}

						pThis->PrevSmemaOut(Conv, SMEMA_BUSY); // exit한테 받을 준비x
						/*
						* 바이패스, Roller NoUse 일 때는 START_ROLLER step를 건너뜀
						*/
						pThis->BeltOff(NextOutBeltSpd);
						pThis->SetStep(ConveyorStep::SEND_NEXT_SMEMA);
						break;
					}
				}
				else {
					if (pThis->IsExistSet(Conv) == true) {
						if (bLineOfBalance == true) {
							StartLineOfBalanceConveyor();
							bLineOfBalance = false;
						}
						else {
							EndLineOfBalanceConveyor();
							StartLineOfBalanceConveyor();
						}

						pThis->PrevSmemaOut(Conv, SMEMA_BUSY); // exit한테 받을 준비x

						pThis->SetPressDone(0);
						pThis->SetStep(ConveyorStep::UP_BACKSTOPPER);
						break;
					}
				}
				if (_time_elapsed(PrevLoadingStartTime) > PrevLoadingTimeOut) {
					pThis->BeltOff(PrevInBeltSpd);
					TRACE(_T("[PWR] Pcb Tranfer Error(Out To Roller) TimeOut:%d"), PrevLoadingTimeOut);
					SendAlarm(ROLLER_CONVEYOR_PCB_IN_TRANSFER_TIMEOUT, _T("Pcb Tranfer Error(Out To Roller)"));
					pThis->SetStep(ConveyorStep::STOP);
				}
				break;

			case ConveyorStep::UP_BACKSTOPPER:
				if (CRollerIo->isBackStopper_SensorOn(true) == true) {
					pThis->BeltOff(NextOutBeltSpd);

					pThis->SetStep(ConveyorStep::UP_PUSHERZ);
				}
				else {
					CRollerIo->moveBackStopper(true);               // BckStopper 업
				}
				break;

			case ConveyorStep::UP_PUSHERZ:
				if (CRollerIo->isPushPlate_SensorOn(true) == true) {
					pThis->SetStep(ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN);
				}
				else {
					CRollerIo->movePushPlate(true);                 // PusherPlate Up
				}
				break;

			case ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN:
				if (CRollerIo->isAllRollerWheel_SensorOn(false) == true) {
					pThis->SetStep(ConveyorStep::START_ROLLER_STEP2_ROLLER_FWD);
					TRACE(_T("[PWR] Roller RollerWheel Down, Done!\n"));

					/*
					* 1. Load cell 이전 데이터 clear
					* 2. Msg Receive 시작
					*/
					pThis->ReceiveMessageClear();
					ThreadSleep(TIME20MS);

					CRollerConveyor::setReceiveMessageStopSign(false);
					ThreadSleep(TIME100MS);
				}
				else {
					CRollerIo->moveRollerWheel(false, 1);           // RollerWheel down
					CRollerIo->moveRollerWheel(false, 3);           // RollerWheel down
				}
				break;

			case ConveyorStep::START_ROLLER_STEP2_ROLLER_FWD:
				if (CRollerIo->isRoller_SensorOn(true) == true) {
					pThis->SetStep(ConveyorStep::START_ROLLER_STEP3_ROLLER_BWD);
					TRACE(_T("[PWR] Roller Roller FWD, Done!\n"));
				}
				else {
					CRollerIo->moveRoller(true);
				}
				break;

			case ConveyorStep::START_ROLLER_STEP3_ROLLER_BWD:
				if (CRollerIo->isRoller_SensorOn(false) == true) {
					pThis->SetStep(ConveyorStep::START_ROLLER_STEP4_WHEEL_UP);
					TRACE(_T("[PWR] Roller Roller BWD, Done!\n"));
				}
				else {
					CRollerIo->moveRoller(false);
				}
				break;

			case ConveyorStep::START_ROLLER_STEP4_WHEEL_UP:
				if (CRollerIo->isAllRollerWheel_SensorOn(true) == true) {
					TRACE(_T("[PWR] Roller RollerWheel UP, Done!\n"));

					/*
					* 1. Msg Receive 정지
					* 2. 받은 Load cell 값중 각 Wheel당 가장 큰값 저장
					* 3. 데이터 HMI에 송신, MessageReceiveSign 초기화
					* 4. Limit 검사, 걸렸다면 수신 대기 후 Action
					* 5. Data Buffer Clear
					*/
					CRollerConveyor::setReceiveMessageStopSign(true);
					ThreadSleep(TIME20MS);

					pThis->findLoadCellsMaxValue();
					ThreadSleep(TIME100MS);

					pThis->setHMIMessageReceiveSign(false);
					ThreadSleep(TIME20MS);
					pThis->sendLoadCellsValueToHMI();
					ThreadSleep(TIME20MS);

					if (pThis->checkLoadCellValueLimit() == true) {
						int loadCellActionType = 0;

						while (true) {
							if (pThis->isHMIMessageReceiveSignOn() == true) {
								loadCellActionType = pThis->getHMIMessageData();
								break;
							}
							if (pThis->GetRunning() == false) {
								loadCellActionType = 1; // 1 = stop
								break;
							}

							ThreadSleep(TIME20MS);
						}

						if (loadCellActionType == 0) {
							TRACE(_T("[PWR] load cell Limit Err!, Board Cycle STOP!!!"));
							SetStopMode(HMI_RUN_CONTROL_STOPCYCLE);
							pThis->SetPressDone(0);
							pThis->SetStep(ConveyorStep::ROLLER_WAIT_CYCLE_STOP_END);
						}
						else if (loadCellActionType == 1) {
							TRACE(_T("[PWR] load cell Limit Err!, Board PASS!!!"));
							pThis->SetPressDone(1);
							pThis->SetStep(ConveyorStep::SEND_NEXT_SMEMA);
						}
						else {
							TRACE(_T("[PWR] load cell Limit Err!, Board RETRY!!!"));
							pThis->SetPressDone(0);
							pThis->SetStep(ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN);
						}

						/*
						* 1. 대기 시간중 TimeOut 초기화
						* 2. HMI Receive Sign 초기화
						*/
						GetTimeAlarm = _time_get();
						pThis->setHMIMessageReceiveSign(false);
					}
					else {
						pThis->SetPressDone(1);
						pThis->SetStep(ConveyorStep::SEND_NEXT_SMEMA);
					}

					pThis->ReceiveMessageClear();
					ThreadSleep(TIME20MS);
				}
				else {
					CRollerIo->moveRollerWheel(true, 1); // RollerWheel up
					CRollerIo->moveRollerWheel(true, 3); // RollerWheel up
				}
				break;

			case ConveyorStep::ROLLER_WAIT_CYCLE_STOP_END:
				if (GetRunModeNoLog() == PAUSE_MODE || GetStopMode() == HMI_RUN_CONTROL_STOPCYCLE || GetStopMode() == HMI_RUN_CONTROL_STOPBOARD) {
					/*
					* 롤러로 인한 or powerMain으로 인한 cycle stop 일때는 work단 처럼 그냥 아무것도 안함
					* 그걸 위한 스텝
					*/
					pThis->NextSmemaOut(EXIT_CONV, SMEMA_NOT_READY); // 다음 장비한테 보낼준비 X
				}
				else {
					TRACE(_T("[PWR] ROLLER_WAIT_CYCLE_STOP End!!!"));
					pThis->SetStep(ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN);
				}
				break;

			case ConveyorStep::SEND_NEXT_SMEMA:
				pThis->NextSmemaOut(Conv, SMEMA_READY);
				ThreadSleep(TIME20MS);

				pThis->SetStep(ConveyorStep::WAIT_NEXT_SMEMA);
				break;

			case ConveyorStep::WAIT_NEXT_SMEMA:
				if (pThis->CheckNextSmema(Conv) == SMEMA_NOT_BUSY) {

					pThis->SetStep(ConveyorStep::DOWN_STOPPER);
				}
				else {
					if (pThis->IsExistSet(Conv) == false) // 다시 첨으로
					{
						pThis->SetStep(ConveyorStep::START);
					}

				}
				break;

			case ConveyorStep::WAIT_OUT_POS:
				if (pThis->GetProdRunMode() == DRY_RUN || pThis->GetProdRunMode() == RUN_BYPASS || currRollerData.Use == false) {
					if (pThis->IsExistOut(Conv) == false) {
						pThis->SetStep(ConveyorStep::WAIT_NEXT_SMEMA_BUSY);
						break;
					}
				}
				else {
					if (pThis->IsExistSet(Conv) == false) {
						pThis->SetStep(ConveyorStep::WAIT_NEXT_SMEMA_BUSY);
						break;
					}
				}
				if (_time_elapsed(NextUnloadingStartTime) > NextUnloadingTimeOut) {
					pThis->BeltOff(PrevInBeltSpd);
					TRACE(_T("[PWR] Pcb Tranfer Error(Roller To NextMachine) TimeOut:%d"), NextUnloadingTimeOut);
					SendAlarm(ROLLER_CONVEYOR_PCB_OUT_TRANSFER_TIMEOUT, _T("Pcb Tranfer Error(Work To NextMachine)"));
					pThis->SetStep(ConveyorStep::STOP);
				}
				break;

			case ConveyorStep::WAIT_NEXT_SMEMA_BUSY:
				if (pThis->CheckNextSmema(Conv) == SMEMA_BUSY) {
					pThis->BeltOff(NextOutBeltSpd);
					CRollerIo->controlIonizer(false);                   // Ion off

					pThis->SetStep(ConveyorStep::START);
				}
				else if (_time_elapsed(NextUnloadingStartTime) > NextUnloadingTimeOut) {
					pThis->BeltOff(PrevInBeltSpd);
					TRACE(_T("[PWR] Pcb Tranfer Error(Roller To NextMachine) TimeOut:%d"), NextUnloadingTimeOut);
					SendAlarm(ROLLER_CONVEYOR_PCB_OUT_TRANSFER_TIMEOUT, _T("Pcb Tranfer Error(Work To NextMachine)"));
					pThis->SetStep(ConveyorStep::STOP);
				}
				break;

			default:
				break;
		}

		ThreadSleep(THREAD_EXITCONV_READTIME);
	};
	pThis->BeltOff(NextOutBeltSpd);
	pThis->SetReverse(false);

	CRollerIo->controlIonizer(false);                   // Ion off
	CRollerIo->moveRollerWheel(true, 1);                // RollerWheel Up
	CRollerIo->moveRollerWheel(true, 3);                // RollerWheel Up
	CRollerIo->moveRoller(false);                       // Roller BWD

	CRollerConveyor::setReceiveMessageStopSign(true);   // ReceiveMessage Stop
	pThis->ReceiveMessageClear();                       // 생성된 Msg clear

	TRACE(_T("[PWR] CRollerConveyor(0x%X) LastStep(%d) Quit\n"), pThis->GetTaskID(), pThis->GetStep());
	pThis->SetRun(false);
	pThis->SetEnd(true);
	return 0;
}

void CRollerConveyor::Run(long ProdMode) {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetProdRunMode(ProdMode);
	SetRunning(true);
	SetEnd(false);
	SetThreadName(_T("thRollerConveyor"));
	lpStartAddress = (_beginthreadex_proc_type)StartRollerConveyor;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	SetTaskID(nID);
	TRACE(_T("[PWR] Roller Conveyor Thread ID:0x%04X(%s)\n"), GetTaskID(), GetThreadName());
	strLog.Format(_T("[PWR] Roller Conveyor Thread ID:0x%04X(%s)"), GetTaskID(), (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
	SetStep(ConveyorStep::STOP);
}

int CRollerConveyor::rollerManualAction() {
	int Err = NO_ERR;
	ConveyorStep OldStep = ConveyorStep::STOP;
	long Conv = gcRollerConveyor->GetConv();
	bool menualEndSign = false;
	long PrevInBeltSpd, NextOutBeltSpd;
	PrevInBeltSpd = NextOutBeltSpd = BELT_SPEED_LOW;

	ULONGLONG GetTime = 0, Elapsed = 0;
	long TimeOut = TIME5000MS;
	int LoadingType = 0;

	/*
	* 장비 RunMode 확인
	*/
	if (GetRunModeNoLog() == PROD_RUN) {
		TRACE(_T("[PWR] rollerManualAction Err, Machine is Running!"));
		Err = ROLLER_CONVEYOR_DOOR_OPEN;
		return Err;
	}

	/*
	* PCB 이동중이면 메뉴얼 동작 명령 금지
	* 에러 코드 아무거나,,, 상관없음
	*/
	if (CRollerConveyor::getLodingUnLodingRunSign() == true) {
		TRACE(_T("[PWR] rollerManualAction Err, Roller Loding or UnLoding Now!"));
		Err = ROLLER_CONVEYOR_DOOR_OPEN;
		return Err;
	}
	else {
		TRACE(_T("[PWR] rollerManualAction start!"));
		CRollerConveyor::setManualRunSign(true);
	}

	/*
	* Roller Conveyor stop
	*/
	gcRollerConveyor->BeltOff(PrevInBeltSpd);

	while (true) {
		if (CRollerIo->isDoor_SensorOn(true) == false || CRollerIo->isDoor_SensorOn(false) == false) {
			TRACE(_T("[PWR] rollerManualAction Err, Roller Door Open!"));
			SendAlarmOnlyBuzzer(ROLLER_CONVEYOR_DOOR_OPEN, _T("Roller Door Open!!!"));
			ThreadSleep(TIME500MS);

			Err = ROLLER_CONVEYOR_DOOR_OPEN;
			break;
		}
		if (gcRollerConveyor->GetStep() == ConveyorStep::START ||
			gcRollerConveyor->GetStep() == ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN || gcRollerConveyor->GetStep() == ConveyorStep::START_ROLLER_STEP2_ROLLER_FWD ||
			gcRollerConveyor->GetStep() == ConveyorStep::START_ROLLER_STEP3_ROLLER_BWD || gcRollerConveyor->GetStep() == ConveyorStep::START_ROLLER_STEP4_WHEEL_UP) {
			if (CRollerIo->isDoor_SensorOn(true) == false || CRollerIo->isDoor_SensorOn(false) == false) {
				TRACE(_T("[PWR] rollerManualAction Err, Roller Door Open!"));
				SendAlarmOnlyBuzzer(ROLLER_CONVEYOR_DOOR_OPEN, _T("Roller Door Open!!!"));
				ThreadSleep(TIME500MS);

				Err = ROLLER_CONVEYOR_DOOR_OPEN;
				break;
			}
		}

		if (OldStep != gcRollerConveyor->GetStep()) {
			if (gcPowerLog->IsShowConveyorLog() == true) {
				TRACE(_T("[PWR] rollerManualAction, step : %d done, next step : %d start"), OldStep, gcRollerConveyor->GetStep());
			}
			OldStep = gcRollerConveyor->GetStep();
			GetTime = _time_get();
		}

		Elapsed = _time_elapsed(GetTime);
		if (Elapsed > TimeOut) {
			long retErrCode = NO_ERR;

			if (gcRollerConveyor->GetStep() == ConveyorStep::START && CRollerIo->isAllRollerWheel_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_WHEEL_UP_TIMEOUT;
			}
			else if (gcRollerConveyor->GetStep() == ConveyorStep::START && CRollerIo->isRoller_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_UNIT_BWD_TIMEOUT;
			}
			// ============== Loading ================
			else if (gcRollerConveyor->GetStep() == ConveyorStep::DOWN_STOPPER && CRollerIo->isStopper_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_STOPPER_DOWN_TIMEOUT;
			}
			else if (gcRollerConveyor->GetStep() == ConveyorStep::DOWN_STOPPER && CRollerIo->isBackStopper_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_BACKSTOPPER_DOWN_TIMEOUT;
			}
			else if (gcRollerConveyor->GetStep() == ConveyorStep::DOWN_STOPPER && gcRollerConveyor->IsStopperDn(Conv) == false) {
				retErrCode = ROLLER_CONVEYOR_RAILSTOPPER_DOWN_TIMEOUT;
			}
			else if (gcRollerConveyor->GetStep() == ConveyorStep::DOWN_PUSHERZ && CRollerIo->isPushPlate_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_PUSH_DOWN_TIMEOUT;
			}
			else if (gcRollerConveyor->GetStep() == ConveyorStep::UP_STOPPER && CRollerIo->isStopper_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_STOPPER_UP_TIMEOUT;
			}
			else if (gcRollerConveyor->GetStep() == ConveyorStep::UP_BACKSTOPPER && CRollerIo->isBackStopper_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_BACKSTOPPER_UP_TIMEOUT;
			}
			else if (gcRollerConveyor->GetStep() == ConveyorStep::UP_PUSHERZ && CRollerIo->isPushPlate_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_PUSH_UP_TIMEOUT;
			}
			// ============== Rolling ================
			else if (gcRollerConveyor->GetStep() == ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN && CRollerIo->isAllRollerWheel_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_WHEEL_DOWN_TIMEOUT;
			}
			else if (gcRollerConveyor->GetStep() == ConveyorStep::START_ROLLER_STEP2_ROLLER_FWD && CRollerIo->isRoller_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_UNIT_FWD_TIMEOUT;
			}
			else if (gcRollerConveyor->GetStep() == ConveyorStep::START_ROLLER_STEP3_ROLLER_BWD && CRollerIo->isRoller_SensorOn(false) == false) {
				retErrCode = ROLLER_CONVEYOR_UNIT_BWD_TIMEOUT;
			}
			else if (gcRollerConveyor->GetStep() == ConveyorStep::START_ROLLER_STEP4_WHEEL_UP && CRollerIo->isAllRollerWheel_SensorOn(true) == false) {
				retErrCode = ROLLER_CONVEYOR_WHEEL_UP_TIMEOUT;
			}

			if (retErrCode != NO_ERR) {
				gcRollerConveyor->BeltOff(PrevInBeltSpd);
				gcRollerConveyor->SetReverse(false);

				gcRollerConveyor->SetStep(ConveyorStep::STOP);

				Err = retErrCode;
				TRACE(_T("[PWR] rollerManualAction Err, IO Time Out, step : %d!"), gcRollerConveyor->GetStep());
				SendAlarm(retErrCode, _T("rollerManualAction IO Time Out!"));
			}
		}

		switch (gcRollerConveyor->GetStep()) {
			case ConveyorStep::STOP:
				menualEndSign = true;
				break;

			case ConveyorStep::START:
				/*
				* PCB 검사전, Roller Wheel Up 명령, Roller Wheel이 Down 이면 PCB가 없어도 있다고 감지
				*/
				if (CRollerIo->isAllRollerWheel_SensorOn(true) == false || CRollerIo->isRoller_SensorOn(false) == false) {
					CRollerIo->moveRollerWheel(true, 1);            // RollerWheel up
					CRollerIo->moveRollerWheel(true, 3);            // RollerWheel up
					CRollerIo->moveRoller(false);                   // Roller BWD
					break;
				}

				if (gcRollerConveyor->IsExistOut(Conv) == true) {
					LoadingType = 2;
					gcRollerConveyor->SetStep(ConveyorStep::DOWN_STOPPER);
				}
				else if (gcRollerConveyor->IsExistSet(Conv) == true) {
					if (CRollerIo->isStopper_SensorOn(true) == true) {
						if (CRollerIo->isBackStopper_SensorOn(true) == true && CRollerIo->isPushPlate_SensorOn(true) == true) {
							gcRollerConveyor->SetStep(ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN);
						}
						else {
							gcRollerConveyor->BeltOn(PrevInBeltSpd);
							ThreadSleep(TIME20MS);

							gcRollerConveyor->SetStep(ConveyorStep::WAIT_POS);
						}
					}
					else {
						LoadingType = 2;
						gcRollerConveyor->SetStep(ConveyorStep::DOWN_STOPPER); //조건부 스텝
					}
				}
				else if (gcRollerConveyor->IsExistEnt(Conv) == true) {
					gcRollerConveyor->SetStep(ConveyorStep::UP_STOPPER);
				}
				else {
					gcRollerConveyor->SetStep(ConveyorStep::DOWN_STOPPER);
				}
				break;

			case ConveyorStep::DOWN_STOPPER:
				if (CRollerIo->isStopper_SensorOn(false) == true && CRollerIo->isBackStopper_SensorOn(false) == true && gcRollerConveyor->IsStopperDn(Conv) == true) {
					gcRollerConveyor->SetStep(ConveyorStep::DOWN_PUSHERZ);
				}
				else {
					CRollerIo->moveStopper(false);              // Roller Stopper Down
					CRollerIo->moveBackStopper(false);          // Roller BackStopper Down
					gcRollerConveyor->DownStopper();            // Roller RailStopper Down
				}
				break;

			case ConveyorStep::DOWN_PUSHERZ:
				if (CRollerIo->isPushPlate_SensorOn(false) == true) {
					if (LoadingType == 2) {
						gcRollerConveyor->SetReverse(true);
						gcRollerConveyor->BeltOn(PrevInBeltSpd);

						gcRollerConveyor->SetStep(ConveyorStep::SELF_LOADING_WAIT_POS);
					}
					else {
						gcRollerConveyor->SetStep(ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN);
					}
				}
				else {
					CRollerIo->movePushPlate(false);            // Roller Pusher Down
				}
				break;

			case ConveyorStep::SELF_LOADING_WAIT_POS:
				if (gcRollerConveyor->IsExistEnt(Conv) == true) {
					gcRollerConveyor->BeltOff(PrevInBeltSpd);
					gcRollerConveyor->SetReverse(false);

					gcRollerConveyor->SetStep(ConveyorStep::UP_STOPPER);
				}
				else if (Elapsed > TimeOut) {
					Err = ROLLER_CONVEYOR_PCB_IN_TRANSFER_TIMEOUT;
					gcRollerConveyor->BeltOff(PrevInBeltSpd);
					gcRollerConveyor->SetReverse(false);
					TRACE(_T("[PWR] rollerManualAction Err, PCB Loding TimeOut, step : %d done"), gcRollerConveyor->GetStep());
					gcRollerConveyor->SetStep(ConveyorStep::STOP);
				}
				break;

			case ConveyorStep::UP_STOPPER:
				if (CRollerIo->isStopper_SensorOn(true) == true) {
					gcRollerConveyor->BeltOn(PrevInBeltSpd);
					ThreadSleep(TIME20MS);

					gcRollerConveyor->SetStep(ConveyorStep::WAIT_POS);
				}
				else {
					CRollerIo->moveStopper(true);               // Stopper Up
				}
				break;

			case ConveyorStep::WAIT_POS:
				if (gcRollerConveyor->IsExistSet(Conv) == true) {
					gcRollerConveyor->SetStep(ConveyorStep::UP_BACKSTOPPER);
				}
				else if (Elapsed > TimeOut) {
					Err = ROLLER_CONVEYOR_PCB_IN_TRANSFER_TIMEOUT;
					gcRollerConveyor->BeltOff(PrevInBeltSpd);
					TRACE(_T("[PWR] rollerManualAction Err, PCB Loding TimeOut, step : %d done"), gcRollerConveyor->GetStep());
					gcRollerConveyor->SetStep(ConveyorStep::STOP);
				}
				break;

			case ConveyorStep::UP_BACKSTOPPER:
				if (CRollerIo->isBackStopper_SensorOn(true) == true) {
					gcRollerConveyor->BeltOff(NextOutBeltSpd);

					gcRollerConveyor->SetStep(ConveyorStep::UP_PUSHERZ);
				}
				else {
					CRollerIo->moveBackStopper(true);               // BckStopper 업
				}
				break;

			case ConveyorStep::UP_PUSHERZ:
				if (CRollerIo->isPushPlate_SensorOn(true) == true) {
					gcRollerConveyor->SetStep(ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN);
				}
				else {
					CRollerIo->movePushPlate(true);                 // PusherPlate Up
				}
				break;

			case ConveyorStep::START_ROLLER_STEP1_WHEEL_DOWN:
				if (CRollerIo->isAllRollerWheel_SensorOn(false) == true) {
					gcRollerConveyor->SetStep(ConveyorStep::START_ROLLER_STEP2_ROLLER_FWD);

					/*
					* 1. Load cell 이전 데이터 clear
					* 2. Msg Receive 시작
					*/
					gcRollerConveyor->ReceiveMessageClear();
					ThreadSleep(TIME20MS);

					CRollerConveyor::setReceiveMessageStopSign(false);
					ThreadSleep(TIME100MS);
				}
				else {
					CRollerIo->moveRollerWheel(false, 1);           // RollerWheel down
					CRollerIo->moveRollerWheel(false, 3);           // RollerWheel down
				}
				break;

			case ConveyorStep::START_ROLLER_STEP2_ROLLER_FWD:
				if (CRollerIo->isRoller_SensorOn(true) == true) {
					gcRollerConveyor->SetStep(ConveyorStep::START_ROLLER_STEP3_ROLLER_BWD);
				}
				else {
					CRollerIo->moveRoller(true);
				}
				break;

			case ConveyorStep::START_ROLLER_STEP3_ROLLER_BWD:
				if (CRollerIo->isRoller_SensorOn(false) == true) {
					gcRollerConveyor->SetStep(ConveyorStep::START_ROLLER_STEP4_WHEEL_UP);
				}
				else {
					CRollerIo->moveRoller(false);
				}
				break;

			case ConveyorStep::START_ROLLER_STEP4_WHEEL_UP:
				if (CRollerIo->isAllRollerWheel_SensorOn(true) == true) {
					gcRollerConveyor->SetStep(ConveyorStep::STOP);

					/*
					* 1. Msg Receive 정지
					* 2. 받은 Load cell 값중 각 Wheel당 가장 큰값 저장
					* 3. 데이터 HMI에 송신, MessageReceiveSign 초기화
					* 4. Limit 검사, 걸렸다면 수신 대기 후 Action
					* 5. Data Buffer Clear
					*/
					CRollerConveyor::setReceiveMessageStopSign(true);
					ThreadSleep(TIME20MS);

					gcRollerConveyor->findLoadCellsMaxValue();
					ThreadSleep(TIME100MS);

					gcRollerConveyor->ReceiveMessageClear();
					ThreadSleep(TIME20MS);
				}
				else {
					CRollerIo->moveRollerWheel(true, 1); // RollerWheel up
					CRollerIo->moveRollerWheel(true, 3); // RollerWheel up
				}
				break;
		}
		ThreadSleep(THREAD_EXITCONV_READTIME);

		if (menualEndSign == true) {
			break;
		}
	}

	gcRollerConveyor->BeltOff(PrevInBeltSpd);
	gcRollerConveyor->SetReverse(false);

	CRollerConveyor::setReceiveMessageStopSign(true);
	ReceiveMessageClear();

	CRollerConveyor::setManualRunSign(false);
	TRACE(_T("[PWR] ========= rollerManualAction, End! ========= "));

	return Err;
}

void CRollerConveyor::setLodingUnLodingRunSign(const bool& isRun) {
	CRollerConveyor::pcbLodingUnLodingRunSign.store(isRun);
	return;
}

bool CRollerConveyor::getLodingUnLodingRunSign() {
	bool result = false;
	result = CRollerConveyor::pcbLodingUnLodingRunSign.load();
	return result;
}

void CRollerConveyor::setManualRunSign(const bool& isRun) {
	CRollerConveyor::rollerManualRunSign.store(isRun);
	return;
}

bool CRollerConveyor::getManualRunSign() {
	bool result = false;
	result = CRollerConveyor::rollerManualRunSign.load();
	return result;
}

void CRollerConveyor::SetBaudRate(int BaudRate) {
	m_BaudRate = BaudRate;
}

int CRollerConveyor::GetBaudRate() {
	return m_BaudRate;
}

bool CRollerConveyor::OpenPortAll() {
	CString strPort;
	bool result = true;
	long comNo = 20;

	ClosePortAll();
	ThreadSleep(TIME100MS);

	for (int i = 0; i < 10; i++) {
		strPort.Format(L"\\\\.\\COM%d", comNo + i);
		result = OpenPort(strPort, ROLLER_BAUDRATE, 0);
		if (result == true) {
			comNo += i;
			break;
		}
	}

	if (result == false)
		return false;

	for (int i = 1; i < 4; i++) {
		strPort.Format(L"\\\\.\\COM%d", comNo + i);
		result = OpenPort(strPort, ROLLER_BAUDRATE, i);
		if (result == false)
			return false;
	}

	return result;
}

bool CRollerConveyor::OpenPort(CString strPort, int BaudRate, int wheelNum) {
	if (GetGlobalSimulationMode() == true) {
		return true;
	}

	if (m_SerialComm[wheelNum].m_bConnected == FALSE) {
		SetBaudRate(BaudRate);
		/*
		* Parity : 0 = none, 2 = Even
		*/
		if (m_SerialComm[wheelNum].OpenPort(strPort, GetBaudRate(), 8, 0, 0, NULL, &CRollerConveyor::ReadSerial) == FALSE) {
			TRACE(_T("[PWR] CRollerConveyor Fail Comm Port(%s) %dbps Open\n"), strPort, GetBaudRate());
			return false;
		}
		else {
			TRACE(_T("[PWR] CRollerConveyor Success Comm Port(%s) %dbps Open(%d)\n"), strPort, GetBaudRate(), m_SerialComm[wheelNum].m_bConnected);
			ThreadSleep(TIME100MS);
			return true;
		}
	}
	else {
		TRACE(_T("[PWR] CRollerConveyor Port Num : %d Already Open.\n"), wheelNum + 1);
		return true;
	}
}

void CRollerConveyor::ClosePortAll() {
	for (int i = 0; i < 4; i++) {
		m_SerialComm[i].ClosePort();
		TRACE(_T("[PWR] CRollerConveyor Comm Port(%s) Close\n"), m_SerialComm[i].m_sPortName);
	}
}

void CRollerConveyor::ReadSerial(LPVOID owner, char* pBuffer, int nRead) {
	CSerialComm* pComm = (CSerialComm*)owner;
	CString str;

	int wheelNum = 0;
	CString name = pComm->m_sPortName;

	if (gcRollerConveyor->isReceiveMessageStopSignOn() == true) {
		return;
	}

	if (name == _T(ROLLER1_CONTROL_COM)) {
		wheelNum = 0;
	}
	else if (name == _T(ROLLER2_CONTROL_COM)) {
		wheelNum = 1;
	}
	else if (name == _T(ROLLER3_CONTROL_COM)) {
		wheelNum = 2;
	}
	else if (name == _T(ROLLER4_CONTROL_COM)) {
		wheelNum = 3;
	}

	if (nRead < 999) {
		for (long Cnt = 0; Cnt < nRead; ++Cnt) {
			if (pBuffer[Cnt] == STX) {
				gcRollerConveyor->m_ReceiveBuffer[wheelNum].Empty();
				str.AppendFormat(_T(" STX"));
			}
			else if (pBuffer[Cnt] == ETX) {
				if (gcRollerConveyor->m_ReceiveBuffer[wheelNum].IsEmpty() == false) {
					gcRollerConveyor->ReceiveMessageAdd(gcRollerConveyor->m_ReceiveBuffer[wheelNum], wheelNum);
					gcRollerConveyor->m_ReceiveBuffer[wheelNum].Empty();
				}

				str.AppendFormat(_T(" ETX"));
			}
			else if (('0' <= pBuffer[Cnt] && pBuffer[Cnt] <= '9') ||
				pBuffer[Cnt] == '.' ||
				pBuffer[Cnt] == '+' ||
				pBuffer[Cnt] == '-') {
				gcRollerConveyor->m_ReceiveBuffer[wheelNum].AppendFormat(_T("%c"), pBuffer[Cnt]);
				str.AppendFormat(_T(" %c"), pBuffer[Cnt]);
			}
		}

		/*TRACE(_T("[PWR][NEW Roller] CRollerConveyor %s ReadCount = %d(%s)\n"), pComm->m_sPortName, nRead, str);*/
	}
}

void CRollerConveyor::setReceiveMessageStopSign(const bool& stop) {
	receiveMessageStopSign.store(stop);
	if (stop == false) {
		TRACE(_T("[PWR] CRollerConveyor load cell ReceiveMessage Start!\n"));
	}
}

bool CRollerConveyor::isReceiveMessageStopSignOn() {
	bool result = false;
	result = receiveMessageStopSign.load();
	return result;
}

void CRollerConveyor::ReceiveMessageClear() {
	Lock();
	for (int i = 0; i < 4; i++) {
		m_queReceiveMessage[i].clear();
	}
	Unlock();
}

void CRollerConveyor::ReceiveMessageAdd(CString message, int wheelNum) {
	Lock();
	m_queReceiveMessage[wheelNum].push_back(message);
	/*TRACE(_T("[PWR][NEW ROLLER] CRollerConveyor Comm Port(%s) Receive %s\n"), m_SerialComm[wheelNum].m_sPortName, message);*/
	Unlock();
}

long CRollerConveyor::ReceiveMessageGetCount(int wheelNum) {
	Lock();
	long size = (long)m_queReceiveMessage[wheelNum].size();
	Unlock();

	return size;
}

void CRollerConveyor::ReceiveMessageSaveToFile() {
	Lock();
	CString filePath = (CString)ROLLER_LOAD_CELL_FILE_PATH;

	// 현재 시간 기반 파일명 생성
	time_t now = time(nullptr);
	struct tm localTime;
#ifdef _WIN32
	localtime_s(&localTime, &now);
#else
	localtime_r(&now, &localTime);
#endif

	TCHAR timeStr[32];
	_tcsftime(timeStr, sizeof(timeStr) / sizeof(TCHAR), _T("%Y%m%d_%H%M%S.txt"), &localTime);

	// 전체 경로
	if (filePath.Right(1) != _T("\\") && filePath.Right(1) != _T("/"))
		filePath += _T("\\");
	filePath += timeStr;

	CString dir = getDirectoryFromPath(filePath);

	// 폴더가 없으면 생성
	if (!dir.IsEmpty()) {
		DWORD attr = GetFileAttributes(dir);
		if (attr == INVALID_FILE_ATTRIBUTES) {
			CreateDirectory(dir, NULL); // 상위 폴더가 없으면 실패
		}
	}

	// 파일 열기 (쓰기 모드)
	FILE* fp = nullptr;
#ifdef _WIN32
	_tfopen_s(&fp, filePath, _T("w"));
#else
	fp = _tfopen(filePath, _T("w"));
#endif
	if (!fp) {
		// 파일 열기 실패 처리
		TRACE(_T("[PWR][NEW ROLLER] CRollerConveyor Load Cell File Save Err, File Open Fail!\n"));
		Unlock();
		return;
	}

	// 각 i에 대해 저장
	for (int i = 0; i < 4; ++i) {
		_ftprintf(fp, _T("%d = "), i + 1);
		bool first = true;
		for (const CString& str : m_queReceiveMessage[i]) {
			if (!first) {
				_ftprintf(fp, _T(", "));
			}
			first = false;
			_ftprintf(fp, _T("%s"), (LPCTSTR)str);
		}
		_ftprintf(fp, _T(" ~\n"));
	}

	fclose(fp);
	Unlock();
}

CString CRollerConveyor::getDirectoryFromPath(const CString& filePath) {
	int pos = filePath.ReverseFind(_T('\\'));
	if (pos == -1) pos = filePath.ReverseFind(_T('/'));
	if (pos == -1) return _T(""); // 폴더 구분자가 없으면 빈 문자열
	return filePath.Left(pos);
}

void CRollerConveyor::findLoadCellsMaxValue() {
	Lock();
	for (int i = 0; i < 4; ++i) {
		if (m_queReceiveMessage[i].empty()) {
			loadCellsMaxValue[i] = 0.0;         // 큐가 비었을 경우 기본값
			continue;
		}

		double maxVal = 0.0;                    // 최소값으로 초기화

		for (const CString& str : m_queReceiveMessage[i]) {
			CString retStr;

			// + 또는 - 기호의 위치 찾기
			int pos = str.FindOneOf(_T("+-"));
			if (pos != -1) {
				// 부호부터 끝까지 잘라서 다시 저장
				retStr = str.Mid(pos);
			}

			// CString -> double 변환
			double current = _tstof(retStr);
			if (current > maxVal) {
				maxVal = current;
			}
		}

		loadCellsMaxValue[i] = maxVal;
		TRACE(_T("[PWR] CRollerConveyor LoadCellsMaxValue Wheel : %d , Value %f\n"), i + 1, maxVal);
	}
	Unlock();
}

bool CRollerConveyor::checkLoadCellValueLimit() {
	bool statusErr = false;
	long sendErrCode = NO_ERR;
	int statusErrIndex = 0;

	const double gravity = 9.8;
	const double minusLimit = gcReadJobFile->getRollerConveyorData().RollerForceLimit;

	Lock();
	for (int i = 0; i < 4; ++i) {
		double current = loadCellsMaxValue[i];

		if (minusLimit > current) {
			statusErr = true;
			statusErrIndex = i;
		}
	}
	Unlock();

	if (statusErr == true)
		sendErrCode = ROLLER_CONVEYOR_LOADCELL_LOWER_LIMIT(statusErrIndex);

	if (statusErr == true)
		SendAlarmOnlyBuzzer(sendErrCode, _T("Load Cell Limit!"));

	/*
	* NEW_ROLLER_DEVELOP_TEST : simu,
	*/
	/*return true;*/
	return statusErr;
}

void CRollerConveyor::sendLoadCellsValueToHMI() {
	unsigned nSubMsg[3];
	CString strSendMsg;
	const double gravity = 9.8;
	ZeroMemory(&nSubMsg, sizeof(nSubMsg));

	Lock();
	/*strSendMsg.Format(_T("%.2f,%.2f,%.2f,%.2f"), loadCellsMaxValue[0] * gravity, loadCellsMaxValue[1] * gravity,
													loadCellsMaxValue[2] * gravity, loadCellsMaxValue[3] * gravity);*/
	strSendMsg.Format(_T("%.2f,%.2f,%.2f,%.2f"), loadCellsMaxValue[0], loadCellsMaxValue[1], loadCellsMaxValue[2], loadCellsMaxValue[3]);
	Unlock();

	nSubMsg[0] = HMI_CMD1ST_3;
	nSubMsg[1] = HMI_CMD2ND_20;
	nSubMsg[2] = HMI_CMD3RD_30;

	TRACE(_T("[PWR] sendLoadCellsValueToHMI (%d,%d,%d,%s)\n"), nSubMsg[0], nSubMsg[1], nSubMsg[2], strSendMsg);
	SendToHMI(nSubMsg[0], nSubMsg[1], nSubMsg[2], strSendMsg);

	return;
}

CString CRollerConveyor::treatMessage_Roller_SetLoadCellActionType(CString strHostMsg) {
	TRACE(_T("[PWR] treatMessage "));
	CString strRetMsg, strMsg = strHostMsg;
	CTokenizer* cTokenizer = new CTokenizer(strMsg, _T(","), FALSE);

	int Err = NO_ERR;
	long iCnt = 0, dCnt = 0;
	int actionType = 0;

	if (strMsg.GetLength() <= 0) {
		TRACE(_T("[PWR] treatMessage Err, No strMsg"));
		strRetMsg.Format(_T("20000"));
		return strRetMsg;
	}

	int iValue[10];
	ZeroMemory(&iValue, sizeof(iValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		iValue[iCnt] = cTokenizer->GetInt(i);
		iCnt++;
	}
	TRACE(_T("[PWR] treatMessage_Roller_SetLoadCellActionType, actionType : %d"), iValue[0]);

	/*
	* Type 0~2 검사
	*/
	if (iValue[0] < 0 || iValue[0] > 2) {
		TRACE(_T("[PWR] treatMessage_Roller_SetLoadCellActionType, actionType Err!, actionType Err : %d"), iValue[0]);
		strRetMsg.Format(_T("20000"));
		delete cTokenizer;
		return strRetMsg;
	}
	actionType = iValue[0];

	setHMIMessageData(actionType);

	if (Err != NO_ERR) {
		TRACE(_T("[PWR] treatMessage_Roller_SetLoadCellActionType Err!"));
	}

	/*
	* 응답을 보낼 필요없음
	*/
	delete cTokenizer;
	return strRetMsg;
}

CString CRollerConveyor::treatMessage_Roller_ManualAction(CString strHostMsg) {
	CString strRetMsg, strMsg = strHostMsg;
	int Err = NO_ERR;

	TRACE(_T("[PWR] treatMessage_Roller_ManualAction START!! "));

	/*
	* Roller Menual Action
	*/
	SetStep(ConveyorStep::START);
	Err = rollerManualAction();

	TRACE(_T("[PWR] treatMessage_Roller_ManualAction END!! "));
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] treatMessage_Roller_ManualAction Err!"));
	}
	else {
		double dv[4] = { 0.0, 0.0, 0.0, 0.0 };
		const double gravity = 9.8;

		Lock();
		for (int i = 0; i < 4; i++) {
			if (loadCellsMaxValue[i] > 0.0) {
				dv[i] = loadCellsMaxValue[i];
			}
		}
		Unlock();

		/*strRetMsg.Format(_T("%.2f,%.2f,%.2f,%.2f"), dv[0] * gravity, dv[1] * gravity, dv[2] * gravity, dv[3] * gravity);*/
		strRetMsg.Format(_T("%.2f,%.2f,%.2f,%.2f"), dv[0], dv[1], dv[2], dv[3]);
	}

	return strRetMsg;
}

void CRollerConveyor::setHMIMessageReceiveSign(const bool& on) {
	CRollerConveyor::HMIMessageReceiveSign.store(on);
	TRACE(_T("[PWR] setHMIMessageReceiveSign : %d!!!"), on);
	return;
}

void CRollerConveyor::setHMIMessageData(const int& action) {
	HMIloadCellLimitAction = action;
	setHMIMessageReceiveSign(true);
	TowerLampRun();
	return;
}

int CRollerConveyor::getHMIMessageData() {
	int actionType = 0;

	actionType = HMIloadCellLimitAction;
	HMIloadCellLimitAction = 0;

	return actionType;
}

bool CRollerConveyor::isHMIMessageReceiveSignOn() {
	bool result = false;
	result = CRollerConveyor::HMIMessageReceiveSign.load();
	return result;
}

long CRollerConveyor::MoveRollerConvWidth(double Width) {
	long Err = NO_ERR;

	double Ratio = 1.0;
	long TimeOut = TIME1000MS;
	double Inpos = 0.05;
	long Ms = TIME100MS;
	CString strAxis = GetConvName(ROLLER_CONV);

	Err = RollerWheelControl(true, TIME5000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR]MoveRollerConvWidth Roller Wheel Up Err!"));
		return Err;
	}

	if (IsExistAll(ROLL_CONV) == true) {
		TRACE(_T("[PWR]MoveRollerConvWidth PCB Exist Err!"));
		return PCB_EXIST_CANNOT_CONV;
	}

	Err = RollerStopperControl(false, TIME5000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR]MoveRollerConvWidth Roller Stopper Down Err!"));
		return Err;
	}

	Err = RollerBackStopperControl(false, TIME5000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR]MoveRollerConvWidth Roller Back Stopper Down Err!"));
		return Err;
	}

	Err = RollerPusherControl(false, TIME5000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR]MoveRollerConvWidth Roller Pusher Down Err!"));
		return Err;
	}

	if (GetRollConvHomingComplete() == false) {
		Err = OneOriginSearch(strAxis, gGetHomePosition(GetAxisIndexFromAliasName(strAxis)));
		if (Err != NO_ERR) {
			SendAlarm(Err, _T("MoveRollConvWidth Homing Error"));
			return Err;
		}

		SetRollConvHomingComplete(true);
	}

	Err = StartPosWaitDelayedInposition(GetConvName(ROLLER_CONV), Ratio, TimeOut, Width, Inpos, Ms, true);
	if (Err == NO_ERR) {
		WriteWidth(ROLLER_CONV, WORK1_ROLL, Width);
	}
	else {
		StopOne(GetConvName(ROLLER_CONV));
		ThreadSleep(TIME500MS);
		double WidthCurrent = ReadPosition(GetConvName(ROLLER_CONV));
		WriteWidth(ROLLER_CONV, WORK1_ROLL, WidthCurrent);
	}

	return Err;
}

long CRollerConveyor::RollerWheelControl(const bool& up, long TimeOut) {
	ULONGLONG time = _time_get();

	if (CRollerIo->isAllRollerWheel_SensorOn(up) == false) {
		CRollerIo->moveRollerWheel(up, 1);
		CRollerIo->moveRollerWheel(up, 3);
	}

	while (true) {
		if (CRollerIo->isAllRollerWheel_SensorOn(up) == true) {
			break;
		}
		else if (_time_elapsed(time) > TimeOut) {
			if (up) {
				return ROLLER_CONVEYOR_WHEEL_UP_TIMEOUT;
			}
			else {
				return ROLLER_CONVEYOR_WHEEL_DOWN_TIMEOUT;
			}
		}

		ThreadSleep(TIME10MS);
	}

	return NO_ERR;
}

long CRollerConveyor::RollerStopperControl(const bool& up, long TimeOut) {
	ULONGLONG time = _time_get();

	if (CRollerIo->isStopper_SensorOn(up) == false) {
		CRollerIo->moveStopper(up);
	}

	while (true) {
		if (CRollerIo->isStopper_SensorOn(up) == true) {
			break;
		}
		else if (_time_elapsed(time) > TimeOut) {
			if (up) {
				return ROLLER_CONVEYOR_STOPPER_UP_TIMEOUT;
			}
			else {
				return ROLLER_CONVEYOR_STOPPER_DOWN_TIMEOUT;
			}
		}

		ThreadSleep(TIME10MS);
	}

	return NO_ERR;
}

long CRollerConveyor::RollerBackStopperControl(const bool& up, long TimeOut) {
	ULONGLONG time = _time_get();

	if (CRollerIo->isBackStopper_SensorOn(up) == false) {
		CRollerIo->moveBackStopper(up);
	}

	while (true) {
		if (CRollerIo->isBackStopper_SensorOn(up) == true) {
			break;
		}
		else if (_time_elapsed(time) > TimeOut) {
			if (up) {
				return ROLLER_CONVEYOR_BACKSTOPPER_UP_TIMEOUT;
			}
			else {
				return ROLLER_CONVEYOR_BACKSTOPPER_DOWN_TIMEOUT;
			}
		}

		ThreadSleep(TIME10MS);
	}

	return NO_ERR;
}

long CRollerConveyor::RollerPusherControl(const bool& up, long TimeOut) {
	ULONGLONG time = _time_get();

	if (CRollerIo->isPushPlate_SensorOn(up) == false) {
		CRollerIo->movePushPlate(up);
	}

	while (true) {
		if (CRollerIo->isPushPlate_SensorOn(up) == true) {
			break;
		}
		else if (_time_elapsed(time) > TimeOut) {
			if (up) {
				return ROLLER_CONVEYOR_PUSH_UP_TIMEOUT;
			}
			else {
				return ROLLER_CONVEYOR_PUSH_DOWN_TIMEOUT;
			}
		}

		ThreadSleep(TIME10MS);
	}

	return NO_ERR;
}

void CRollerConveyor::SetPressDone(long PressDone) {
	if (gcPowerConveyorData) {
		gcPowerConveyorData->SetInsertDone(ROLLER_CONV, PressDone);
		gcPowerConveyorData->WriteInsertDone(ROLLER_CONV);
	}
}