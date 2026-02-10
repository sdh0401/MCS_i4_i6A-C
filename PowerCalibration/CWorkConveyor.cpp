#include "pch.h"
#include "CWorkConveyor.h"
#include "CPcbExist.h"
#include "CSmemaControl.h"
#include "GlobalDefine.h"
#include "GlobalIODefine.h"
#include "DefineThreadLoopTime.h"
#include "Trace.h"
#include "GlobalData.h"
#include "LockDef.h"
#include "CPowerLog.h"
#include "AxisInformation.h"
//#include "ErrorCode.h"
#include "CReadJobFile.h"
#include "SingleTrayFeeder.h"

CWorkConveyor* gcWorkConveyor;
CWorkConveyor::CWorkConveyor(bool bReverse) {
	SetInfo(FRONT_CONV, WORK1_CONV);
	SetStopperIO(OUT_FCONV_WORK1_STOP_UP, IN_FCONV_WORK1_STOP_UP, IO_NOUSE, IN_FCONV_WORK1_STOP_DOWN);
	SetPusherPlateIO(PusherZType::Cylinder, OUT_FCONV_WORK1_PUSH_UP, IN_FCONV_WORK1_PUSH_UP, OUT_FCONV_WORK1_PUSH_DN, IN_FCONV_WORK1_PUSH_DN);
	SetConveyorWidthMotorType(ConveyorMotorType::Motor);
	SetBeltMotorType(BeltControl::Motor);
	SetBeltMotor(_T("FBTWK"));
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
	//SetPusherPlateZMotor(GetPusherZName(FRONT_CONV));
	SetConveyorWidthMotor(GetConvName(FRONT_CONV));
	SetStep(ConveyorStep::STOP);
	SetHighTime(0);
	SetMiddleTime(TIME500MS);
	SetLowTime(TIME300MS);
	SetName(_T("gcWorkConveyor"));
}

CWorkConveyor::~CWorkConveyor() {
}

bool CWorkConveyor::IsSaftyStep(ConveyorStep Step, long SimulLoadType) {
	bool bSafty = false;
	switch (Step) {
		case ConveyorStep::STOP:
		case ConveyorStep::START:
		case ConveyorStep::WAIT_PREV_SMEMA:
		case ConveyorStep::PREPARE_PUSHERZ:
		case ConveyorStep::CHECK_PUSHERZ_PREPARE:
			bSafty = true;
			break;
		case ConveyorStep::SEND_PREV_SMEMA:
		case ConveyorStep::WAIT_LOW:
		case ConveyorStep::WAIT_POS:
			bSafty = false;
			break;
		case ConveyorStep::UP_PUSHERZ:
		case ConveyorStep::CHECK_PUSHERZ_UP:
		case ConveyorStep::PCB_READY:
		case ConveyorStep::DOWN_STOPPER:
		case ConveyorStep::WAIT_WORK_DONE:
		case ConveyorStep::DOWN_PUSHERZ:
		case ConveyorStep::CHECK_PUSHERZ_DOWN:
		case ConveyorStep::DOWN_STOPPER_AFTER_DONE:
			bSafty = true;
			break;
		case ConveyorStep::SEND_NEXT_SMEMA:
		case ConveyorStep::WAIT_NEXT_SMEMA:
		case ConveyorStep::WAIT_OUT_POS:
		case ConveyorStep::WAIT_PCBOUT:
		case ConveyorStep::WAIT_OUT_PCBOUT:
		case ConveyorStep::WAIT_NEXT_SMEMA_BUSY:
			bSafty = false;
			break;

		case ConveyorStep::UP_STOPPER:
			if (SimulLoadType == 0) {
				bSafty = true;
			}
			else {
				bSafty = false;
			}
			break;
	}
	return bSafty;
}

UINT CWorkConveyor::StartWorkConveyor(LPVOID wParam) {
	bool bLoop = true, bEntryPcbReady = false;
	signed nArg[MAXSUBMSGNO] = { INITIALZE, INITIALZE, INITIALZE };
	CString strHostMsg;
	CWorkConveyor* pThis = reinterpret_cast<CWorkConveyor*>(wParam);
	long Conv = pThis->GetConv();
	long TimeChk = 0, TimeOut = TIME3000MS, SpeedTime = 0, Err = NO_ERR;
	bool MsgShow = true;
	double Ratio = 0.5;
	double PusherZ = GetPusherByZ(FRONT_CONV);

	//double PcbThickness = pThis->GetPcbThickness();
	//double PcbStandByZOffset = pThis->GetPcbStandByZOffset();
	double PcbThickness = gcReadJobFile->GetPcb().Thickness;
	double PcbStandByZOffset = gcReadJobFile->GetPcb().StandByPusherZOffsetHeight;

	TRACE(_T("[PWR] PusherZ,PcbThickness,PcbStandByZOffset,%.3f,%.3f,%.3f\n"), PusherZ, PcbThickness, PcbStandByZOffset);
	ConveyorStep OldStep = ConveyorStep::STOP;
	ULONGLONG GetTime = _time_get(), Elapsed = 0;
	ULONGLONG PusherZGetTime = _time_get(), PusherZElapsed = 0;
	CString strPusherZ = pThis->GetPusherPlateZMotor();
	long PrevInBeltSpd, NextOutBeltSpd, LowBeltSpd;
	LowBeltSpd = BELT_SPEED_LOW;
	PrevInBeltSpd = NextOutBeltSpd = BELT_SPEED_MID;
	PrevInBeltSpd = pThis->GetPrevInBeltSpd();
	NextOutBeltSpd = pThis->GetNextOutBeltSpd();

	long UseSimulLoadingType = gcReadJobFile->GetPcb().SimulLoadType;
	bool LatchOutOn = false;
	bool LatchLowOn = false;
	bool LatchSetOff = false;

	long PrevLoadingTimeOut = pThis->GetPrevTimeOut();
	long NextLoadingTimeOut = pThis->GetNextTimeOut();
	long PusherUpTimeOut = TIME5000MS;
	long PusherDownTimeOut = TIME5000MS;
	long StopperUpTimeOut = TIME5000MS;
	long StopperDownTimeOut = TIME5000MS;

	ULONGLONG PrevLoadingStartTime = 0;
	ULONGLONG NextLoadingStartTime = 0;
	ULONGLONG PusherUpStartTime = 0;
	ULONGLONG PusherDownStartTime = 0;
	ULONGLONG StopperUpStartTime = 0;
	ULONGLONG StopperDownStartTime = 0;

	bool bIsWaitPrev = false;
	bool bIsWaitNext = false;

	ConveyorStep OldStepAlarm = ConveyorStep::STOP;
	ULONGLONG GetTimeAlarm = _time_get(), ElapsedAlarm = 0;

	bool agingDir = true;
	
	const bool skipStopperDownOnPcbLoad = (gcReadJobFile->GetPcb().SkipStopperDownOnPcbLoadUse == 1) ? true : false;

	if (pThis->GetProdRunMode() == RUN_BYPASS && UseSimulLoadingType > 0) {
		UseSimulLoadingType = 0;
		TRACE(_T("[PWR] SimulLoad Off (bypass)"));
	}

	if (UseSimulLoadingType > 0) {
		TRACE(_T("[PWR] SimulLoad Type(%d)"), UseSimulLoadingType);
		if (PrevInBeltSpd < NextOutBeltSpd) {
			TRACE(_T("[PWR] SimulLoad Work NextOut Speed Down(%d,%d)"), PrevInBeltSpd, NextOutBeltSpd);
			NextOutBeltSpd = PrevInBeltSpd;
		}
		else if (PrevInBeltSpd > NextOutBeltSpd) {
			TRACE(_T("[PWR] SimulLoad Work PrevIn Speed Down"), PrevInBeltSpd, NextOutBeltSpd);
			PrevInBeltSpd = NextOutBeltSpd;
		}
	}



	pThis->BeltOff(PrevInBeltSpd);
	pThis->InitSmema(Conv);
	pThis->SetReverse(false);
	while (pThis->GetRunning() == true) {
		if (pThis->IsTerminated(THREAD_WORKCONV_READTIME) == true) {
			TRACE(_T("[PWR] CWorkConveyor(0x%X) LastStep(%d) Terminated\n"), pThis->GetTaskID(), pThis->GetStep());
			if (pThis->IsSaftyStep(pThis->GetStep(), UseSimulLoadingType) == true) {
				TRACE(_T("[PWR] StartWorkConveyor(0x%X) SaftyStep(%d) Terminated\n"), pThis->GetTaskID(), pThis->GetStep());
			}

		}
		if ((OldStep != pThis->GetStep()) && (MsgShow == true)) {
			Elapsed = _time_elapsed(GetTime);
			if (gcPowerLog->IsShowConveyorLog() == true) {
				TRACE(_T("[PWR] (%d) StartWorkConveyor(%d) Step:%d Elapsed:%d[ms]\n"), pThis->GetPos(), Conv, pThis->GetStep(), Elapsed);
			}
			OldStep = pThis->GetStep();
			GetTime = _time_get();
		}

		if (GetSimulLoading() == 1) {
			pThis->Aging(agingDir);
			if (agingDir == true) {
				agingDir = false;
			}
			else {
				agingDir = true;
			}
		}


		if (OldStepAlarm != pThis->GetStep()) {
			GetTimeAlarm = _time_get();
			OldStepAlarm = pThis->GetStep();
		}
		ElapsedAlarm = _time_elapsed(GetTimeAlarm);

		if (GetGlobalSimulationMode() == false && (pThis->GetProdRunMode() == RUN_REAL || pThis->GetProdRunMode() == RUN_BYPASS)) {
			if (pThis->GetStep() == ConveyorStep::UP_STOPPER && ElapsedAlarm > StopperUpTimeOut) {
				pThis->BeltOff(PrevInBeltSpd);
				TRACE(_T("[PWR] Work Stopper Up TimeOut:%d"), ElapsedAlarm);
				SendAlarm(CONV_WORK_STOPPER_UP_TIMEOUT(pThis->GetPos()), _T("Work Stopper Up TimeOut"));
				pThis->SetStep(ConveyorStep::STOP);
			}
			else if (pThis->GetStep() == ConveyorStep::DOWN_STOPPER && ElapsedAlarm > StopperDownTimeOut) {
				pThis->BeltOff(PrevInBeltSpd);
				TRACE(_T("[PWR] Work Stopper Down TimeOut:%d"), StopperDownTimeOut);
				SendAlarm(CONV_WORK_STOPPER_DOWN_TIMEOUT(pThis->GetPos()), _T("Work Stopper Down TimeOut"));
				pThis->SetStep(ConveyorStep::STOP);
			}
			else if (pThis->GetStep() == ConveyorStep::DOWN_STOPPER_BEFORE_DOWN_PUSHERZ && ElapsedAlarm > StopperDownTimeOut) {
				pThis->BeltOff(PrevInBeltSpd);
				TRACE(_T("[PWR] Work Stopper Down TimeOut:%d"), StopperDownTimeOut);
				SendAlarm(CONV_WORK_STOPPER_DOWN_TIMEOUT(pThis->GetPos()), _T("Work Stopper Down TimeOut"));
				pThis->SetStep(ConveyorStep::STOP);
			}
			else if (pThis->GetStep() == ConveyorStep::UP_PUSHERZ && ElapsedAlarm > PusherUpTimeOut) {
				pThis->BeltOff(PrevInBeltSpd);
				TRACE(_T("[PWR] Work Pusher Up TimeOut:%d"), ElapsedAlarm);
				SendAlarm(CONV_WORK_PUSHER_UP_TIMEOUT(pThis->GetPos()), _T("Work Pusher Up TimeOut"));
				pThis->SetStep(ConveyorStep::STOP);
			}
			else if ((pThis->GetStep() == ConveyorStep::PREPARE_PUSHERZ || pThis->GetStep() == ConveyorStep::DOWN_PUSHERZ) && ElapsedAlarm > PusherDownTimeOut) {
				pThis->BeltOff(PrevInBeltSpd);
				TRACE(_T("[PWR] Work Pusher Down TimeOut:%d"), ElapsedAlarm);
				SendAlarm(CONV_WORK_PUSHER_DOWN_TIMEOUT(pThis->GetPos()), _T("Work Pusher Down TimeOut"));
				pThis->SetStep(ConveyorStep::STOP);
			}
		}


		if (GetGlobalStatusError() == true) {
			if (pThis->IsSaftyStep(pThis->GetStep(), UseSimulLoadingType) == true) {
				TRACE(_T("[PWR] StartWorkConveyor(0x%X) GetGlobalStatusError(%d) SaftyStep:%d\n"), pThis->GetTaskID(), GetGlobalStatusError(), pThis->GetStep());
				break;
			}
		}

		if (GetOnlyConveyorMode() == true) {
			long err = CheckMachineSafety();

			if (err != NO_ERR) {
				Err = SendAlarm(Err, _T("Bypass Error"));
			}
		}

		switch (pThis->GetStep()) {
			case ConveyorStep::STOP:
				break;

			case ConveyorStep::START:
				if (pThis->IsSimulationOn() == true) {
					pThis->PrevSmemaOut(Conv, SMEMA_BUSY);
					PrevLoadingStartTime = _time_get();

					if (bLoop != false) {
						pThis->SetStep(ConveyorStep::WAIT_POS);
					}
				}
				else if (pThis->IsExistEnt(Conv) == true) {
					pThis->PrevSmemaOut(Conv, SMEMA_BUSY);
					ThreadSleep(TIME20MS);
					pThis->BeltOn(PrevInBeltSpd);
					PrevLoadingStartTime = _time_get();

					if (bLoop != false) {
						pThis->SetStep(ConveyorStep::WAIT_POS);
					}
				}
				else if (pThis->IsExistSet(Conv) == true) {
					pThis->PrevSmemaOut(Conv, SMEMA_BUSY);
					ThreadSleep(TIME20MS);
					PrevLoadingStartTime = _time_get();

					if (bLoop != false) {
						pThis->SetStep(ConveyorStep::WAIT_POS);
					}
				}
				else {
					pThis->PrevSmemaOut(Conv, SMEMA_NOT_BUSY);
					pThis->NextSmemaOut(Conv, SMEMA_NOT_READY);
					ThreadSleep(TIME20MS);
					if (bLoop != false) {
						pThis->SetStep(ConveyorStep::WAIT_PREV_SMEMA);
					}
				}
				break;

			case ConveyorStep::WAIT_PREV_SMEMA:
				pThis->PrevSmemaOut(Conv, SMEMA_NOT_BUSY);
				pThis->NextSmemaOut(Conv, SMEMA_NOT_READY);
				ThreadSleep(TIME20MS);

				if (pThis->CheckPrevSmema(Conv) == SMEMA_READY) {
					SetWorkPcbReady(FRONT_CONV, false); // WORK로 PCB가 투입될 때
					SetInsertDone(0); // WORK로 PCB가 투입될 때
					SetHeightMeasureDone(0);

					if (bIsWaitPrev == true) {
						SendToChangeMachineState(TimeStatics::ENTRY_WAIT_END);
					}
					bIsWaitPrev = false;

					if (bLoop != false) {
						MsgShow = true;
						pThis->SetStep(ConveyorStep::PREPARE_PUSHERZ);
					}
				}
				else if (GetGlobalSimulationMode() == true) {
					if (bLoop != false) {
						MsgShow = false;
						pThis->SetStep(ConveyorStep::START);
					}
				}
				else {
					if (bIsWaitPrev == false) {
						bIsWaitPrev = true;
						SendToChangeMachineState(TimeStatics::ENTRY_WAIT_START);
					}
				}

				break;

			case ConveyorStep::PREPARE_PUSHERZ:
				if (pThis->GetProdRunMode() == RUN_BYPASS) {
					pThis->SetStep(ConveyorStep::UP_STOPPER);
				}
				else {
					if (pThis->IsPusherPlateDn() == true) {
						if (bLoop != false) {
							if (GetInfiniteDryRun() == 1 && pThis->GetProdRunMode() == RUN_DRY) {
								pThis->SetStep(ConveyorStep::SEND_PREV_SMEMA);
							}
							else {
								pThis->SetStep(ConveyorStep::UP_STOPPER);
							}
						}
					}
					else {
						pThis->DownPusherPlate();
						SingleTrayFeeder::GetInstance().simulatePusherPlateDown();
					}
				}
				break;

			case ConveyorStep::UP_STOPPER:
				if (pThis->IsStopperUp(Conv) == true) {
					if (bLoop != false) {
						pThis->SetStep(ConveyorStep::SEND_PREV_SMEMA);
					}
				}
				else {
					pThis->UpStopper();
					SingleTrayFeeder::GetInstance().simulateStopperUp();
				}
				break;

			case ConveyorStep::SEND_PREV_SMEMA:
				pThis->PrevSmemaOut(Conv, SMEMA_NOT_BUSY);
				ThreadSleep(TIME20MS);
				pThis->BeltOn(PrevInBeltSpd);
				PrevLoadingStartTime = _time_get();

				if (bLoop != false) {
					pThis->SetStep(ConveyorStep::WAIT_LOW);
				}
				break;

			case ConveyorStep::WAIT_LOW:
				if (pThis->IsExistLow(Conv) == true || pThis->IsExistSet(Conv) == true) {
					if (bLoop != false) {
						SpeedTime = pThis->GetMiddleTime();
						ThreadSleep(SpeedTime);
						pThis->BeltOn(BELT_SPEED_LOW);
						pThis->SetStep(ConveyorStep::WAIT_POS);
					}
				}
				else if (_time_elapsed(PrevLoadingStartTime) > PrevLoadingTimeOut) {
					pThis->BeltOff(PrevInBeltSpd);
					TRACE(_T("[PWR] Pcb Tranfer Error(Inlet To Work) TimeOut:%d"), PrevLoadingTimeOut);
					SendAlarm(CONV_ENTRY_TO_WORK_TIMEOUT(pThis->GetPos()), _T("Pcb Tranfer Error(PrevMachine To Inlet)"));
					pThis->SetStep(ConveyorStep::STOP);
				}
				break;

			case ConveyorStep::WAIT_POS:
				if (pThis->IsExistSet(Conv) == true) {
					//SetWorkPcbOut(FRONT_CONV, false);
					//SetPcbOutDone(0);
					pThis->PrevSmemaOut(Conv, SMEMA_BUSY);
					//SpeedTime = pThis->GetHighTime();
					//ThreadSleep(SpeedTime);
					SpeedTime = pThis->GetLowTime();
					ThreadSleep(SpeedTime);
					pThis->BeltOff(BELT_SPEED_LOW);
					if (GetMaxBoardCount() == 1)
						SetLoadable(false);
					pThis->Lock();
					(void)CPowerConveyor::sendPcbLoadingUnloadingStartEnd(true, false);
					pThis->Unlock();
					if (bLoop != false) {
						if (pThis->GetProdRunMode() == RUN_BYPASS) {
							pThis->SetStep(ConveyorStep::DOWN_STOPPER);
						}
						else {
							pThis->SetStep(ConveyorStep::UP_PUSHERZ);
						}
					}
				}
				else if (_time_elapsed(PrevLoadingStartTime) > PrevLoadingTimeOut) {
					pThis->BeltOff(PrevInBeltSpd);
					TRACE(_T("[PWR] Pcb Tranfer Error(Inlet To Work) TimeOut:%d"), PrevLoadingTimeOut);
					SendAlarm(CONV_ENTRY_TO_WORK_TIMEOUT(pThis->GetPos()), _T("Pcb Tranfer Error(PrevMachine To Inlet)"));
					pThis->SetStep(ConveyorStep::STOP);
				}
				break;

			case ConveyorStep::UP_PUSHERZ:
				//if (pThis->IsPusherPlateUp(TIME200MS) == true || GetWorkExistSkip() == 1)
				if (pThis->IsPusherPlateUp(TIME200MS) == true || pThis->GetProdRunMode() == RUN_DRY) {
					pThis->UpPusherPlate();
					if (bLoop != false) {
						//if (GetInfiniteDryRun() == 1 && pThis->GetProdRunMode() == RUN_DRY)
						//{
						//	ThreadSleep(TIME1000MS);
						//}
						pThis->SetStep(ConveyorStep::PCB_READY);
					}
				}
				else {
					pThis->UpPusherPlate();
				}
				break;

			case ConveyorStep::PCB_READY:
				if (bLoop != false) {
					pThis->WorkLoadingElapsed();
					SetWorkPcbReady(FRONT_CONV, true);
					pThis->SetStep(ConveyorStep::DOWN_STOPPER);
				}
				break;

			case ConveyorStep::DOWN_STOPPER:
				if (pThis->IsStopperDn(Conv) == true || skipStopperDownOnPcbLoad == true) {
					if (bLoop != false) {
						if (GetGlobalSimulationMode() == true) {

						}
						else if (GetInfiniteDryRun() == 1 && pThis->GetProdRunMode() == RUN_DRY) {
							//pThis->SetStep(ConveyorStep::DOWN_PUSHERZ);
						}
						else if (pThis->GetProdRunMode() == RUN_BYPASS) {
							pThis->SetStep(ConveyorStep::DOWN_STOPPER_AFTER_DONE);
						}
						else {
							pThis->SetStep(ConveyorStep::WAIT_WORK_DONE);
						}
					}
				}
				else {
					pThis->DownStopper();
				}

				if (GetGlobalSimulationMode() == true) {
					pThis->SetStep(ConveyorStep::WAIT_WORK_DONE);
				}

				break;

			case ConveyorStep::WAIT_WORK_DONE:
				if (GetInsertDone(FRONT_CONV) == 1) {
					if (GetConveyorRunMode() == LOCATION_STAY_WORK) {
						//SendAlarm(BOARD_STOP, _T("Stop by PCB location:Stop"));
						SendPopupMessage(_T("Stop by PCB location:Stop"));
						pThis->SetStep(ConveyorStep::STOP);
						break;
					}
					else if (GetStopMode() == HMI_RUN_CONTROL_STOPCYCLE || GetStopMode() == HMI_RUN_CONTROL_STOPBOARD) {

					}
					else if (bLoop != false) {
						//if (pThis->CheckNextSmema(Conv) == SMEMA_NOT_BUSY)
						//{
						//	pThis->BeltOn(NextOutBeltSpd);
						//}
						if (skipStopperDownOnPcbLoad == true) {
							pThis->SetStep(ConveyorStep::DOWN_STOPPER_BEFORE_DOWN_PUSHERZ);
						}
						else {
							pThis->SetStep(ConveyorStep::DOWN_PUSHERZ);
						}
					}
				}
				break;

			case ConveyorStep::DOWN_STOPPER_BEFORE_DOWN_PUSHERZ:
				TRACE(_T("[PWR] Skip Stopper Down On PcbLoad:%d, DOWN_STOPPER before DOWN_PUSHERZ"), skipStopperDownOnPcbLoad);
				if (pThis->IsStopperDn(Conv) == true) {
					if (bLoop != false) {
						pThis->SetStep(ConveyorStep::DOWN_PUSHERZ);
					}
				}
				else {
					pThis->DownStopper();
				}
				break;

			case ConveyorStep::DOWN_PUSHERZ:
				if (pThis->IsPusherPlateDn() == true) {
					if (bLoop != false) {
						if (GetInfiniteDryRun() == 1 && pThis->GetProdRunMode() == RUN_DRY) {
							ThreadSleep(TIME1000MS);

							pThis->SetStep(ConveyorStep::UP_PUSHERZ);
						}
						else {
							pThis->SetStep(ConveyorStep::DOWN_STOPPER_AFTER_DONE);
						}
					}
				}
				else {
					pThis->DownPusherPlate();
				}
				break;

			case ConveyorStep::DOWN_STOPPER_AFTER_DONE:
				if (pThis->IsStopperDn(Conv) == true) {
					if (bLoop != false) {
						pThis->SetStep(ConveyorStep::SEND_NEXT_SMEMA);
					}
				}
				else {
					pThis->DownStopper();
					SingleTrayFeeder::GetInstance().simulateStopperDown();
				}
				break;

			case ConveyorStep::SEND_NEXT_SMEMA:
				pThis->NextSmemaOut(Conv, SMEMA_READY);
				ThreadSleep(TIME20MS);
				if (bLoop != false) {
					pThis->SetStep(ConveyorStep::WAIT_NEXT_SMEMA);
				}
				break;

			case ConveyorStep::WAIT_NEXT_SMEMA:
				if (pThis->CheckNextSmema(Conv) == SMEMA_NOT_BUSY) {
					SetWorkPcbReady(FRONT_CONV, false);
					pThis->BeltOn(NextOutBeltSpd);
					NextLoadingStartTime = _time_get();
					pThis->Lock();
					(void)CPowerConveyor::sendPcbLoadingUnloadingStartEnd(false, true);
					pThis->Unlock();
					if (bIsWaitNext == true) {
						SendToChangeMachineState(TimeStatics::EXIT_WAIT_END);
					}
					bIsWaitNext = false;

					if (UseSimulLoadingType > 0 && pThis->CheckPrevSmema(Conv) == SMEMA_READY) {
						if (UseSimulLoadingType == SIMULLOAD_SAMETIME) {
							pThis->PrevSmemaOut(Conv, SMEMA_NOT_BUSY);
						}

						LatchOutOn = false;
						LatchLowOn = false;
						LatchSetOff = false;

						pThis->SetStep(ConveyorStep::WAIT_PCBOUT);
					}
					else {
						if (bLoop != false) {
							pThis->SetStep(ConveyorStep::WAIT_OUT_POS);
						}
					}
				}
				else {
					if (bIsWaitNext == false) {
						bIsWaitNext = true;
						SendToChangeMachineState(TimeStatics::EXIT_WAIT_START);
					}
				}
				break;

			case ConveyorStep::WAIT_OUT_POS:
				SingleTrayFeeder::GetInstance().simulateWorkToExit();//순수 테스트용.
				if (pThis->IsExistSet(Conv) == false) {
					pThis->NextSmemaOut(Conv, SMEMA_NOT_READY);
					ThreadSleep(TIME20MS);
					if (bLoop != false) {
						ThreadSleep(TIME100MS);

						//   pThis->BeltOff(NextOutBeltSpd);

						pThis->SetStep(ConveyorStep::WAIT_NEXT_SMEMA_BUSY);
						SetPcbOutDone(1);
						//pThis->SetStep(ConveyorStep::START);
					}
				}
				else if (_time_elapsed(NextLoadingStartTime) > NextLoadingTimeOut) {
					pThis->BeltOff(PrevInBeltSpd);
					TRACE(_T("[PWR] Pcb Tranfer Error(Work To Outlet) TimeOut:%d"), NextLoadingTimeOut);
					SendAlarm(CONV_WORK_TO_EXIT_TIMEOUT(pThis->GetPos()), _T("Pcb Tranfer Error(Work To Outlet)"));
					pThis->SetStep(ConveyorStep::STOP);
				}
				break;

			case ConveyorStep::WAIT_PCBOUT:

				if (LatchOutOn == false && pThis->IsExistOut(Conv) == true) {
					LatchOutOn = true;
					if (UseSimulLoadingType == SIMULLOAD_OUTON) {
						pThis->PrevSmemaOut(Conv, SMEMA_NOT_BUSY);
					}
					TRACE(_T("[PWR] WorkConveyor LatchOutOn true"));

				}

				if (LatchSetOff == false && pThis->GetStateSet(Conv, INOFF) == true) {
					TRACE(_T("[PWR] WorkConveyor LatchSetOff true"));

					LatchSetOff = true;
				}

				if (LatchSetOff == true) // 워크에서 나간거 확실히.
				{
					pThis->SetStep(ConveyorStep::WAIT_OUT_PCBOUT);
				}
				else if (_time_elapsed(NextLoadingStartTime) > NextLoadingTimeOut) {
					pThis->BeltOff(PrevInBeltSpd);
					TRACE(_T("[PWR] Pcb Tranfer Error(Work To Outlet) TimeOut:%d"), NextLoadingTimeOut);
					SendAlarm(CONV_WORK_TO_EXIT_TIMEOUT(pThis->GetPos()), _T("Pcb Tranfer Error(Work To Outlet)"));
					pThis->SetStep(ConveyorStep::STOP);
				}
				break;

			case ConveyorStep::WAIT_OUT_PCBOUT:

				if (LatchOutOn == false && pThis->IsExistOut(Conv) == true) {
					LatchOutOn = true;
					if (UseSimulLoadingType == SIMULLOAD_OUTON) {
						pThis->PrevSmemaOut(Conv, SMEMA_NOT_BUSY);
					}
					TRACE(_T("[PWR] WorkConveyor LatchOutOn true"));

				}

				if (LatchLowOn == false && pThis->IsExistLow(Conv) == true) {
					LatchLowOn = true;
					pThis->BeltOn(BELT_SPEED_LOW);
					TRACE(_T("[PWR] WorkConveyor LatchLowOn true"));

					// 뒷놈이 벌써 온거 같은데 우선 슬로우
				}

				// 아웃 한번 켜졌고, 지금은 아웃, 워크 셋 둘다 오프라면 정상
				if (LatchOutOn == true && pThis->IsExistOut(Conv) == false && pThis->GetStateSet(Conv, INOFF) == true) {
					pThis->NextSmemaOut(Conv, SMEMA_NOT_READY);
					SetWorkPcbReady(FRONT_CONV, false); // WORK로 SIMUL PCB가 투입될 때
					SetInsertDone(0); // WORK로 SIMUL PCB가 투입될 때
					SetPcbOutDone(1);
					SetHeightMeasureDone(0);
					pThis->SetStep(ConveyorStep::UP_STOPPER);
				}
				else if (pThis->GetStateSet(Conv, INOFF) == false) {
					pThis->BeltOff(PrevInBeltSpd);
					TRACE(_T("[PWR] Pcb Tranfer Error(Simulloading Work To Outlet)"));
					SendAlarm(CONV_WORK_TO_EXIT_TIMEOUT(pThis->GetPos()), _T("Pcb Tranfer Error(Simulloading Work To Outlet))"));
					pThis->SetStep(ConveyorStep::STOP);
				}
				else if (_time_elapsed(NextLoadingStartTime) > NextLoadingTimeOut) {
					pThis->BeltOff(PrevInBeltSpd);
					TRACE(_T("[PWR] Pcb Tranfer Error(Work To Outlet) TimeOut:%d"), NextLoadingTimeOut);
					SendAlarm(CONV_WORK_TO_EXIT_TIMEOUT(pThis->GetPos()), _T("Pcb Tranfer Error(Work To Outlet)"));
					pThis->SetStep(ConveyorStep::STOP);
				}
				break;

			case ConveyorStep::WAIT_NEXT_SMEMA_BUSY:
				if (pThis->CheckNextSmema(Conv) == SMEMA_BUSY) {
					pThis->BeltOff(NextOutBeltSpd);
					if (bLoop != false) {
						//pThis->SetStep(ConveyorStep::START);
						pThis->SetStep(ConveyorStep::WAIT_PREV_SMEMA);
					}
				}
				break;

			default:
				break;
		}
		ThreadSleep(THREAD_WORKCONV_READTIME);
	};
	pThis->BeltOff(NextOutBeltSpd);

	pThis->InitSmema(Conv);

	TRACE(_T("[PWR] CWorkConveyor(0x%X) LastStep(%d) Quit\n"), pThis->GetTaskID(), pThis->GetStep());
	pThis->SetRun(false);
	pThis->SetEnd(true);
	return 0;
}

void CWorkConveyor::Run(long ProdMode) {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetProdRunMode(ProdMode);
	SetRunning(true);
	SetEnd(false);
	SetThreadName(_T("thWorkConveyor"));
	lpStartAddress = (_beginthreadex_proc_type)StartWorkConveyor;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	SetTaskID(nID);
	TRACE(_T("[PWR] Work Conveyor Thread ID:0x%04X(%s)\n"), GetTaskID(), GetThreadName());
	strLog.Format(_T("[PWR] Work Conveyor Thread ID:0x%04X(%s)"), GetTaskID(), (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
	SetStep(ConveyorStep::STOP);
}

long CWorkConveyor::Aging(bool dir) {
	bool loop = true;
	long Step = 10;
	long Err = NO_ERR;
	ULONGLONG time = 0;
	double margin = 5.0;
	Limit limitConv = GetLimit(GetAxisIndexFromAliasName(GetConvName(FRONT_CONV)));
	long pusherCnt = 0;

	//BeltOff(BELT_SPEED_MID);
	//SetReverse(dir);

	while (loop == true && Err == NO_ERR && GetRunModeNoLog() == PROD_RUN && GetGlobalStatusError() == false) {
		switch (Step) {

			case 10:
				Err = PusherPlateControl(BASE_UP, TIME5000MS);
				ThreadSleep(TIME1000MS);
				Step = 11;
				break;

			case 11:
				Err = PusherPlateControl(BASE_DOWN, TIME5000MS);
				ThreadSleep(TIME1000MS);
				pusherCnt++;

				if (pusherCnt >= 10) {
					Step = 20;
					pusherCnt = 0;
				}
				else {
					Step = 10;
				}
				break;

			case 20:
				if (dir == true) {
					Err = MoveConvWidthAgingTest(FRONT_CONV, limitConv.plus - margin);
				}
				else {
					Err = MoveConvWidthAgingTest(FRONT_CONV, limitConv.minus + margin);
				}
				loop = false;
				break;

		}

		if (Err != NO_ERR) {
			SendAlarm(Err, _T("conveyor aging error"));
			loop = false;
		}

		ThreadSleep(TIME10MS);
	}
	return Err;

}

long CWorkConveyor::StopperControl(long action, long timeOut) {
	ULONGLONG time = _time_get();

	if (action == BASE_UP) {
		UpStopper();
	}
	else {
		DownStopper();
	}

	while (true) {
		if (action == BASE_UP) {
			if (IsStopperUp(FRONT_CONV) == true) {
				break;
			}
		}
		else {
			if (IsStopperDn(FRONT_CONV) == true) {
				break;
			}
		}


		if (_time_elapsed(time) > timeOut) {
			if (action == BASE_UP) {
				return CONV_WORK_STOPPER_UP_TIMEOUT(FRONT_CONV);
			}
			else {
				return CONV_WORK_STOPPER_DOWN_TIMEOUT(FRONT_CONV);
			}
		}

		ThreadSleep(TIME10MS);
	}

	return NO_ERR;
}




