#include "pch.h"
#include "CPowerSwitchPanel.h"
#include "GlobalIODefine.h"
#include "GlobalDefine.h"
#include "DefineThreadLoopTime.h"
#include "AxisInformation.h"
#include "Trace.h"
#include "GlobalData.h"
#include "LockDef.h"
#include "CPowerLog.h"
#include "CPowerHMI.h"
#include "CPTFSS24DL.h"
#include "TwinTrayFeeder.h"

CPowerSwitchPanel* gcPowerSwitchPanel;
CPowerSwitchPanel::CPowerSwitchPanel() {
	m_ShowID = 0;
	m_SwitchPanelStep = SwitchPanelStep::INIT;
}

CPowerSwitchPanel::~CPowerSwitchPanel() {
}

SwitchPanelStep CPowerSwitchPanel::GetStep() {
	return m_SwitchPanelStep;
}

void CPowerSwitchPanel::SetStep(SwitchPanelStep SwitchPanelStep) {
	m_SwitchPanelStep = SwitchPanelStep;
}

UINT CPowerSwitchPanel::ReadSwitchPanel(LPVOID wParam) {
    int err = ErrorCode::None;
    bool bLoop = true, bStopFirst = true, bStartFirst = true, bDoorFirst = true, bResetFirst = true, TTFDoorLockFirst = true;
    long Gantry = FRONT_GANTRY;
    double Ratio = 1.0;

    CString strMessage;
    long Err = NO_ERR;

    CPowerSwitchPanel* pThis = reinterpret_cast<CPowerSwitchPanel*>(wParam);
    SwitchPanelStep OldStep = SwitchPanelStep::STOP;
    CApplicationTime* pTime = new CApplicationTime();
    CApplicationTime* pStopKeyTime = new CApplicationTime();
    CApplicationTime* pDoorKeyTime = new CApplicationTime();
    CApplicationTime* pStartKeyTime = new CApplicationTime();
    CApplicationTime* pResetKeyTime = new CApplicationTime();
    CApplicationTime* pTTF1DoorKeyTime = new CApplicationTime();
    CApplicationTime* pTTF2DoorKeyTime = new CApplicationTime();

    long StopKeyPushDnTime = 0, DoorKeyPushDnTime = 0, StartKeyPushDnTime = 0, ResetKeyPushDnTime = 0, StepTimeChk = 0;
    long TTFDoorKeyPushDnTime = 0;
    long TTFBuzzerTime = 5;
    long TTFIndex = 0;
    long TTFType = 0;

	while (pThis->GetRunning() == true) {
		if (pThis->IsTerminated(THREAD_SWITCH_PANEL_READTIME) == true) {
			bLoop = false;
			TRACE(_T("[PWR] CPowerSwitchPanel(0x%x) Terminated\n"), pThis->m_ShowID);
			break;
		}
		//if (GetGlobalSimulationMode() == true)
		//{
		//    ThreadSleep(THREAD_SWITCH_PANEL_READTIME);
		//    continue;
		//}
		if (OldStep != pThis->GetStep()) {
			StepTimeChk = pTime->TimeElapsed();
			if (gcPowerLog->IsShowRunLog() == true) {
				TRACE(_T("[PWR] CPowerSwitchPanel Step:%d Time:%d[ms]\n"), pThis->GetStep(), StepTimeChk);
			}
			OldStep = pThis->GetStep();
			pTime->TimeGet();
		}

		//if (ReadOutputOne(OUT_FDOOR_KEY_LOCK) == INOFF || ReadOutputOne(OUT_RDOOR_KEY_LOCK) == INOFF
		//	|| InputOne(IN_FDOOR_KEY_UNLOCK) == INON || InputOne(IN_RDOOR_KEY_UNLOCK) == INON)
		if (InputOne(IN_SAFETY_ON) == INOFF) {
			OutputOne(OUT_MACHINE_INSIDE_LAMP, OUTON);
		}
		else {
			OutputOne(OUT_MACHINE_INSIDE_LAMP, OUTOFF);
		}

		switch (pThis->GetStep()) {
			case SwitchPanelStep::INIT:
				break;
			case SwitchPanelStep::STOP:
				pThis->SetStep(SwitchPanelStep::START);
				break;
			case SwitchPanelStep::START:
				bStopFirst = true;
				if (InputTimeOne(IN_STOP_PANEL_KEY, INON, TIME20MS) == true) {
					pStopKeyTime->TimeGet();
					OutputOne(OUT_STOP_PANEL_LED, OUTON);
					pThis->SetStep(SwitchPanelStep::STOPKEY_PUSHDN);
				}
				else if (InputTimeOne(IN_FDOOR_LOCK_PANEL_KEY, INON, TIME20MS) == true) {
					pDoorKeyTime->TimeGet();
					OutputOne(OUT_FDOOR_LOCK_PANEL_LED, OUTON);
					pThis->SetStep(SwitchPanelStep::DOORKEY_PUSHDN);
				}
				else if (InputTimeOne(IN_RDOOR_LOCK_PANEL_KEY, INON, TIME20MS) == true) {
					pDoorKeyTime->TimeGet();
					OutputOne(OUT_RDOOR_LOCK_PANEL_LED, OUTON);
					pThis->SetStep(SwitchPanelStep::DOORKEY_PUSHDN);
				}
				else if (InputTimeOne(IN_START_PANEL_KEY, INON, TIME20MS) == true) {
					pStartKeyTime->TimeGet();
					OutputOne(OUT_START_PANEL_LED, OUTON);
					pThis->SetStep(SwitchPanelStep::STARTKEY_PUSHDN);
				}
				else if (InputTimeOne(IN_RESET_PANEL_KEY, INON, TIME20MS) == true) {
					pResetKeyTime->TimeGet();
					OutputOne(OUT_RESET_PANEL_LED, OUTON);
					pThis->SetStep(SwitchPanelStep::RESETKEY_PUSHDN);
				}
                else if (GetTTFUse() == true && CTTF && CTTF_IO->isStanby_ButtonOn(TTF1) == true) {
                    pTTF1DoorKeyTime->TimeGet();
                    if (CTTF_IO->isdoorLock(TTF1) == true) {
                        pThis->SetStep(SwitchPanelStep::TTF1DOORKEY_PUSHDN);
                    }
                    else {
                        pThis->SetStep(SwitchPanelStep::TTF1DOORKEY_PUSHDN_LOCK);
                    }
                }
                else if (GetTTFUse() == true && CTTF && CTTF_IO->isStanby_ButtonOn(TTF2) == true) {
                    pTTF2DoorKeyTime->TimeGet();
                    if (CTTF_IO->isdoorLock(TTF2) == true) {
                        pThis->SetStep(SwitchPanelStep::TTF2DOORKEY_PUSHDN);
                    }
                    else {
                        pThis->SetStep(SwitchPanelStep::TTF2DOORKEY_PUSHDN_LOCK);
                    }
                }
				break;
			case SwitchPanelStep::STOPKEY_PUSHDN:
				if (InputOne(IN_STOP_PANEL_KEY) == INON) {
					StopKeyPushDnTime = pStopKeyTime->TimeElapsed();
					if (StopKeyPushDnTime > STOPKEY_PUSHDN_RECOGNITION_TIME) {
						if (bStopFirst == true) {
							if (GetRunMode() == PROD_RUN) {
								TRACE(_T("[PWR] Machine is running but Push down stop key\n"));
								CallbackHMI_Pause();
							}
							else if (GetRunMode() == PAUSE_MODE) {
								TRACE(_T("[PWR] Machine is Pause and want to stop\n"));
								CallbackHMI_StopNow();
							}
							else {
								TRACE(_T("[PWR] Stop Key Push Down\n"));
							}
							pStopKeyTime->TimeGet();
							bStopFirst = false;
						}
					}
				}
				else {
					OutputOne(OUT_STOP_PANEL_LED, OUTOFF);
					pThis->SetStep(SwitchPanelStep::START);
					bStopFirst = true;
				}
				break;
			case SwitchPanelStep::DOORKEY_PUSHDN:
				if (InputOne(IN_FDOOR_LOCK_PANEL_KEY) == INON) {
					DoorKeyPushDnTime = pDoorKeyTime->TimeElapsed();
					if (DoorKeyPushDnTime > DOORKEY_PUSHDN_RECOGNITION_TIME) {
						if (bDoorFirst == true) {
							if (GetRunMode() == NORMAL_MODE) {
								if (g_bUserDoorPush == false) {
									TRACE(_T("[PWR] Open Door After MoveZSafty Motion\n"));
									MoveZStandySkipServoOff(Gantry, GetStandByZ(Gantry), Ratio);
									ThreadSleep(TIME200MS);
								}
								TRACE(_T("[PWR] Servo Off\n"));
								//gServoAllOff();
								gServoAllOffWithoutConv();

								TRACE(_T("[PWR] Open Door\n"));
								DoorLockingControl(false);
								g_bUserDoorPush = true;
								g_UserOpenDoorGetTime = _time_get();
							}
							else {
								TRACE(_T("[PWR] Machine is running, push Door key after Stop\n"));
							}
							pDoorKeyTime->TimeGet();
							bDoorFirst = false;
						}
					}
				}
				else {
					OutputOne(OUT_FDOOR_LOCK_PANEL_LED, OUTOFF);
					pThis->SetStep(SwitchPanelStep::START);
					bDoorFirst = true;
				}
				break;
			case SwitchPanelStep::STARTKEY_PUSHDN:
				if (InputOne(IN_START_PANEL_KEY) == INON) {
					StartKeyPushDnTime = pStartKeyTime->TimeElapsed();
					if (StartKeyPushDnTime > STARTKEY_PUSHDN_RECOGNITION_TIME) {
						if (bStartFirst == true) {
							if (GetRunMode() == PAUSE_MODE) {
								TRACE(_T("[PWR] Machine resume to run\n"));
								CallbackHMI_Resume();
							}
							else if (GetRunMode() == NORMAL_MODE) {
								TRACE(_T("[PWR] Machine is ready\n"));
								if (GetHMIReadyToRun() == 0) {
									TRACE(_T("[PWR] Machine is ready to prepare\n"));
									SendToPrepareRun();
								}
								else if (GetHMIReadyToRun() == 1) {
									TRACE(_T("[PWR] Machine is ready to run\n"));
									SendToRun();
								}
							}
							else {
								TRACE(_T("[PWR] Start Key Push Down but machine already is running\n"));
							}
							pStartKeyTime->TimeGet();
							bStartFirst = false;
						}
					}
				}
				else {
					OutputOne(OUT_START_PANEL_LED, OUTOFF);
					pThis->SetStep(SwitchPanelStep::START);
					bStartFirst = true;
				}
				break;
			case SwitchPanelStep::RESETKEY_PUSHDN:
				if (InputOne(IN_RESET_PANEL_KEY) == INON) {
					ResetKeyPushDnTime = pResetKeyTime->TimeElapsed();
					if (ResetKeyPushDnTime > RESETKEY_PUSHDN_RECOGNITION_TIME) {
						if (bResetFirst == true) {
							TRACE(_T("[PWR] Reset Key Push Down\n"));
							pResetKeyTime->TimeGet();
							bResetFirst = false;
						}
					}
				}
				else {
					OutputOne(OUT_RESET_PANEL_LED, OUTOFF);
					pThis->SetStep(SwitchPanelStep::START);
					bResetFirst = true;
				}
				break;
			case SwitchPanelStep::TTF1DOORKEY_PUSHDN:
			case SwitchPanelStep::TTF2DOORKEY_PUSHDN:
				// (TTF Door 열기)
				// Main 장비 도어가 열려있음, 생산중 에러 상황 제어X
				if (g_bUserDoorPush == true || (GetRunMode() != NORMAL_MODE && GetGlobalStatusError() == true)) {
					TRACE(_T("[PWR] %s DOORKEY_PUSHDN, Machine Not Ready, DoorOpen(%d), GlobalStatusError(%d)"),
						CTTF->TTFUnit[TTFType].getTTFName(), g_bUserDoorPush, GetGlobalStatusError());
					strMessage.Format(_T("%s Machine Not Ready"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
					SendAlarmForNormal(NO_ERR, strMessage);
					BuzzerOn(1);
					pThis->SetStep(SwitchPanelStep::START);
					break;
				}

				if (pThis->GetStep() == SwitchPanelStep::TTF1DOORKEY_PUSHDN) {
					TTFDoorKeyPushDnTime = pTTF1DoorKeyTime->TimeElapsed();
					TTFType = TTF1;
				}
				else {
					TTFDoorKeyPushDnTime = pTTF2DoorKeyTime->TimeElapsed();
					TTFType = TTF2;
				}

				if (CTTF_IO->isStanby_ButtonOn(TTFType) == true) {
					if (TTFDoorLockFirst == true) {
						TTFDoorLockFirst = false;
						strMessage.Format(_T("%s Wait Door Open...."), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());

						if (GetRunMode() == PROD_RUN &&
							CTTF->TTFUnit[TTFType].getUnitRunMode() == UnitRunMode::TTF_REAL_RUN) {
							if (CTTF->TTFUnit[TTFType].getRealRunRefillStartSign() == false) {
								CTTF->TTFUnit[TTFType].requestTTFRefillAction();
							}
							else {
								TRACE(_T("[PWR] %s Refill Wait"), CTTF->TTFUnit[TTFType].getTTFName());
								break;
							}
						}
						else if (CTTF->TTFUnit[TTFType].getUnitRunMode() == UnitRunMode::TTF_REFILL_RUN) {
							TRACE(_T("[PWR] %s Refill Running"), CTTF->TTFUnit[TTFType].getTTFName());
							break;
						}
						else if (GetRunMode() == NORMAL_MODE && CTTF->TTFUnit[TTFType].getUnitRunMode() == UnitRunMode::TTF_MANUAL_RUN) {
							Err = MoveZStandy(Gantry, GetStandByZ(Gantry), Ratio);
							if (Err != NO_ERR) {
								TRACE(_T("[PWR] %s Door Open Fail - HeadMoveZStandy error"), CTTF->TTFUnit[TTFType].getTTFName());
								strMessage.Format(_T("%s Open Fail - HeadMoveZStandy error"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
								BuzzerOn(TTFBuzzerTime);
								SendAlarmForNormal(Err, strMessage);
								break;
							}

							Err = WaitZStandy(Gantry, GetStandByZ(Gantry));
							if (Err != NO_ERR) {
								TRACE(_T("[PWR] %s Door Open Fail - HeadWaitZStandy error"), CTTF->TTFUnit[TTFType].getTTFName());
								strMessage.Format(_T("%s Open Fail - HeadWaitZStandy error"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
								BuzzerOn(TTFBuzzerTime);
								SendAlarmForNormal(Err, strMessage);
								break;
							}

							Err = CTTF->TTFUnit[TTFType].startRun(UnitRunMode::TTF_REFILL_RUN);
							if (Err != NO_ERR) {
								strMessage.Format(_T("%s Stanby Fail"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
								BuzzerOn(TTFBuzzerTime);
								SendAlarmForNormal(Err, strMessage);
								break;
							}
							else {
								SendPopupClose();
							}
						}
						else {
							TRACE(_T("[PWR] %s Not NormalMode"), CTTF->TTFUnit[TTFType].getTTFName());
							strMessage.Format(_T("%s Not NormalMode"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
							BuzzerOn(TTFBuzzerTime);
							SendAlarmForNormal(ISNOT_NORMALMODE, strMessage);
							break;
						}
					}
				}
				else {
					TTFDoorLockFirst = true;
					pThis->SetStep(SwitchPanelStep::START);
				}
				break;

			case SwitchPanelStep::TTF1DOORKEY_PUSHDN_LOCK:
			case SwitchPanelStep::TTF2DOORKEY_PUSHDN_LOCK:
				// (TTF Door 닫기)
				// Main 장비 도어가 열려있음, 생산중 에러 상황 제어X
				if (g_bUserDoorPush == true || (GetRunMode() != NORMAL_MODE && GetGlobalStatusError() == true)) {
					TRACE(_T("[PWR] %s DOORKEY_PUSHDN, Machine Not Ready, DoorOpen(%d), GlobalStatusError(%d)"),
						CTTF->TTFUnit[TTFType].getTTFName(), g_bUserDoorPush, GetGlobalStatusError());
					strMessage.Format(_T("%s Machine Not Ready"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
					SendAlarmForNormal(NO_ERR, strMessage);
					BuzzerOn(1);
					pThis->SetStep(SwitchPanelStep::START);
					break;
				}

				if (pThis->GetStep() == SwitchPanelStep::TTF1DOORKEY_PUSHDN_LOCK) {
					TTFDoorKeyPushDnTime = pTTF1DoorKeyTime->TimeElapsed();
					TTFType = TTF1;
				}
				else {
					TTFDoorKeyPushDnTime = pTTF2DoorKeyTime->TimeElapsed();
					TTFType = TTF2;
				}

				if (CTTF_IO->isStanby_ButtonOn(TTFType) == true) {
					if (InputOne(IN_FEMERGENCY) == INON || InputOne(IN_REMERGENCY) == INON) {
						TRACE(_T("[PWR] %s ServoOn Fail - Check Emergency"), CTTF->TTFUnit[TTFType].getTTFName());
						strMessage.Format(_T("%s ServoOn Fail - Emergency On"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
						SendAlarmForNormal(PUSH_EMERGENCY, strMessage);
						BuzzerOn(1);
						break;
					}
					if (InputOne(IN_LOTO_KEY_ON) == INON) {
						TRACE(_T("[PWR] %s ServoOn Fail - Check Lotokey"), CTTF->TTFUnit[TTFType].getTTFName());
						strMessage.Format(_T("%s ServoOn Fail - Lotokey On"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
						SendAlarmForNormal(OPEN_LOTOKEY, strMessage);
						BuzzerOn(1);
						break;
					}
					if (InputOne(IN_SAFETY_ON) == INOFF) {
						TRACE(_T("[PWR] %s ServoOn Fail - Safety Off"), CTTF->TTFUnit[TTFType].getTTFName());
						strMessage.Format(_T("%s ServoOn Fail - Motor Power Off"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
						SendAlarmForNormal(DISABLE_MOTOR_POWER, strMessage);
						BuzzerOn(1);
						break;
					}
					if (CTTF_IO->isPalletStopperSafety_SensorOn(TTFType) == true) {
						TRACE(_T("[PWR] %s ServoOn Fail - TTF Pallet Stopper Lock fail"), CTTF->TTFUnit[TTFType].getTTFName());
						strMessage.Format(_T("%s ServoOn Fail - TTF Pallet Stopper Lock fail"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
						SendAlarmForNormal(TTF_PALLET_STOPPER_SAFETY_ON(TTFType), strMessage);
						BuzzerOn(1);
						break;
					}
					if (CTTF_IO->doorLockControl(TTFType, true) == false) {
						TRACE(_T("[PWR] %s ServoOn Fail - TTF Door Lock fail"), CTTF->TTFUnit[TTFType].getTTFName());
						strMessage.Format(_T("%s ServoOn Fail - TTF Door Lock fail"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());
						SendAlarmForNormal(TTF_DOOR_LOCK_TIMEOUT(TTFType), strMessage);
						BuzzerOn(1);
						break;
					}
					else {
						if (CTTF->TTFUnit[TTFType].hook.servoOn() == false ||
							CTTF->TTFUnit[TTFType].magazine.servoOn() == false) {
							TRACE(_T("[PWR] %s ServoOn Fail - Servo On fail"), CTTF->TTFUnit[TTFType].getTTFName());
							strMessage.Format(_T("%s ServoOn Fail - Servo On fail"), (LPCTSTR)CTTF->TTFUnit[TTFType].getTTFName());

							CTTF_IO->doorLockControl(TTFType, false);
							SendAlarmForNormal(Err, strMessage);
							BuzzerOn(1);
							break;
						}
						else {
							if (CTTF->TTFUnit[TTFType].getUnitRunMode() != UnitRunMode::TTF_REAL_RUN) {
								CTTF->TTFUnit[TTFType].stopToRunTTF();
							}
							CTTF->initTTFTorqueLimitEvent();
						}
					}

				}
				else {
					pThis->SetStep(SwitchPanelStep::START);
				}

				break;
			case SwitchPanelStep::SELFQUIT:
				bLoop = false;
				break;
			case SwitchPanelStep::QUIT:
				break;
		}
		if (bLoop == false) {
			break;
		}
		ThreadSleep(THREAD_MOTOR_READTIME);
	}
	TRACE(_T("[PWR] CPowerSwitchPanel(0x%x) Quit\n"), pThis->m_ShowID);
	delete pTime;
	delete pStopKeyTime;
	delete pDoorKeyTime;
	delete pStartKeyTime;
	delete pResetKeyTime;

	pThis->SetRun(false);
	pThis->SetEnd(true);

	return 0;
}

void CPowerSwitchPanel::Run() {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetThreadName(_T("thSwitchPanel"));
	SetRunning(true);
	SetEnd(false);
	lpStartAddress = (_beginthreadex_proc_type)ReadSwitchPanel;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	m_ShowID = nID;
	TRACE(_T("[PWR] SwitchPanel IO Thread ID:0x%04X(%s)\n"), m_ShowID, GetThreadName());
	strLog.Format(_T("[PWR] SwitchPanel IO Thread ID:0x%04X(%s)"), m_ShowID, (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
}
