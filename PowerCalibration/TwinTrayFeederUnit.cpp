#include "pch.h"
#include "TwinTrayFeederUnit.h"
#include "TwinTrayFeederDB.h"

#include "Trace.h"
#include "GlobalIODefine.h"
#include "GlobalDefine.h"
#include "GlobalData.h"
#include "AxisInformation.h"
#include "DefineThreadLoopTime.h"
#include "CPowerLog.h"
#include "COriginSearch.h"
#include "CPowerMain.h"
#include "CStep.h"

#include <cmath>
#include <atlstr.h>

TwinTrayFeederUnit::TwinTrayFeederUnit(const long type) :
	TwinTrayFeederUnitDataHandle(type),
	hook((type == TTF1 ? _T("TTF1_Y") : _T("TTF2_Y"))),
	magazine((type == TTF1 ? _T("TTF1_Z") : _T("TTF2_Z"))),
	unitActionStopSign(false)
{
	
}

TwinTrayFeederUnit::~TwinTrayFeederUnit() {
	stopToRunTTF();
}

long TwinTrayFeederUnit::startRun(const UnitRunMode runType) {
	TTFRunMessage temp;

	long Err = NO_ERR;
	CString strMsg = _T("");

	if (getUnitRunMode() != UnitRunMode::TTF_MANUAL_RUN) {
		TRACE(_T("[PWR][NEW TTF] %s startRun Err!, Unit is Running1"), getTTFName());

		if (getUnitRunMode() != UnitRunMode::TTF_REAL_RUN && runType == UnitRunMode::TTF_REAL_RUN) {
			Err = ISNOT_NORMALMODE;
			strMsg.Format(_T("%s startRun Err! Unit is Running"), (LPCTSTR)getTTFName());
			CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
		}
		return Err;
	}

	if (getUnitServoAction() != UnitServoAction::STOP) {
		TRACE(_T("[PWR][NEW TTF] %s startRun Err!, Unit is Running2"), getTTFName());
		return Err;
	}
	
	/*
	* 이전 스레드 종료 및 장비 동작 가능 검사
	*/
	if (runType != UnitRunMode::TTF_HOME_RUN) {
		if (checkReadyToRunTTF() != true) {
			TRACE(_T("[PWR][NEW TTF] ================================= "));
			TRACE(_T("[PWR][NEW TTF] %s startRun Err!, readyToRunTTF Failed!"), getTTFName());
			TRACE(_T("[PWR][NEW TTF] ================================= "));
			return STOP_NOW;
		}
	}
	else {
		if (stopUnitAction() != true) {
			return STOP_NOW;
		}
	}

	if (runType == UnitRunMode::TTF_HOME_RUN) {
		setRunStep(TTFUnitStep::HOME_WAIT);
	}
	else if (runType == UnitRunMode::TTF_REFILL_RUN) {
		setRunStep(TTFUnitStep::REFILL_WAIT);
	}
	else if (runType == UnitRunMode::TTF_DRY_RUN) {
		setRunStep(TTFUnitStep::AGING_WAIT);
	}
	else if (runType == UnitRunMode::TTF_REAL_RUN) {
		temp.action = UnitAction::STOP;
		temp.commandID = getCommandId();
		setNewTTFMessage(temp);
		setCompleteTTFMessage(temp);
		setRealRunRefillStartSign(false);
		setRunStep(TTFUnitStep::REALRUN_WAIT);
	}
	else {
		TRACE(_T("[PWR][NEW TTF] %s startRun Err!, Unit RunMode Invalid!"), getTTFName());
		return Err;
	}
	setUnitRunMode(runType);
	setUnitActionStopSign(false);

	runTTFUnitControl(runType);
	return Err;
}

void TwinTrayFeederUnit::runTTFUnitControl(const UnitRunMode runType) {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;

	SetRunning(true);
	SetEnd(false);

	CString strThreadName;
	strThreadName.Format(_T("thTTF%d"), (getTTFType() == 0 ? 1 : 2));
	SetThreadName(strThreadName);

	if (runType == UnitRunMode::TTF_HOME_RUN) {
		lpStartAddress = (_beginthreadex_proc_type)homeUnit2;
	}
	else if (runType == UnitRunMode::TTF_REFILL_RUN) {
		lpStartAddress = (_beginthreadex_proc_type)refillUnit;
	}
	else if (runType == UnitRunMode::TTF_DRY_RUN) {
		lpStartAddress = (_beginthreadex_proc_type)agingUnit;
	}
	else if (runType == UnitRunMode::TTF_REAL_RUN) {
		lpStartAddress = (_beginthreadex_proc_type)realRunUnit;
	}
	else {
		TRACE(_T("[PWR][NEW TTF] %s startRun Err!, Unit RunMode Invalid!"), getTTFName());
		return;
	}
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);

	setTaskId(nID);
	TRACE(_T("[PWR][NEW TTF] CTwinTrayFeeder Thread ID:0x%04X(%s)\n"), getTaskId(), GetThreadName());
	strLog.Format(_T("[PWR][NEW TTF] CTwinTrayFeeder Thread ID:0x%04X(%s)"), getTaskId(), (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
	return;
}

UINT TwinTrayFeederUnit::realRunUnit(LPVOID wParam) {
	TwinTrayFeederUnit* pThis = reinterpret_cast<TwinTrayFeederUnit*>(wParam);
	TTFRunMessage currentMessage, newMessage, lastExecuteMessage;
	TTFUnitStep oldStep = TTFUnitStep::REALRUN_WAIT;
	ULONGLONG StepGetTime = 0, StepElapsedTime = 0, ActGetTime = 0;

	long Err = NO_ERR;
	CString strMsg = _T("");

	bool bLoop = true;
	long targetPalletNo = 0;
	bool realRunRefillActionStartSign = false;
	bool realRunRefillActionRunningSign = false;
	bool refillLedOn = false;

	/*
	* Door LED는 켜주기
	*/
	CTTF_IO->doorLEDControl(pThis->getTTFType(), true);

	while (pThis->GetRunning() == true) {
		if (pThis->IsTerminated(THREAD_TWIN_TRAY_FEEDER_READTIME) == true) {
			TRACE(_T("[PWR][NEW TTF] %s Supply(%d) Terminated\n"), pThis->getTTFName(), pThis->getTTFType());
			break;
		}

		if (oldStep != pThis->getRunStep()) {
			StepElapsedTime = _time_elapsed(StepGetTime);
			TRACE(_T("[PWR][NEW TTF] %s SupplyStep:%d->%d Time:%d[ms]\n"), pThis->getTTFName(), oldStep, pThis->getRunStep(), StepElapsedTime);
			oldStep = pThis->getRunStep();
			StepGetTime = _time_get();
		}

		if (GetGlobalStatusError() == true) {
			TRACE(_T("[PWR][NEW TTF] %s SupplyStep:%d GetGlobalStatusError(%d)\n"), pThis->getTTFName(), pThis->getRunStep(), GetGlobalStatusError());
			Err = STOP_NOW;
			pThis->setRunStep(TTFUnitStep::QUIT);
		}

		if (pThis->getUnitActionStopSign() == true) {
			TRACE(_T("[PWR][NEW TTF] %s SupplyStep:%d UnitActionStopSign(%d)\n"), pThis->getTTFName(), pThis->getRunStep(), pThis->getUnitActionStopSign());
			pThis->setRunStep(TTFUnitStep::QUIT);
		}

		/*
		* Message 처리
		*/
		newMessage = pThis->getNewTTFMessage();
		/*
		* 생산중 리필 명령 처리
		*/
		if (newMessage.action == UnitAction::REFILL_RUN_INREALRUN &&
			realRunRefillActionStartSign == false) {
			/*
			* 일단 CPowerMain이 MainStep::STEP 단계가 되었을때 Unit이 리필 모드로 들어가는게 맞음
			* 그 전까지는 정상 명령 처리를 해야함
			*/
			pThis->setRealRunRefillStartSign(true);
			realRunRefillActionStartSign = true;
			realRunRefillActionRunningSign = false;
		}
		else if (realRunRefillActionStartSign == true && realRunRefillActionRunningSign == false &&
			(gcPowerMain->GetStep() == MainStep::STEP || gcPowerMain->GetStep() == MainStep::IS_EMPTY)) {
			realRunRefillActionRunningSign = true;

			if (pThis->isPalletNumValid(lastExecuteMessage.palletNum) == true) {
				SendEmpty(lastExecuteMessage.feederNum, EMPTY_READY_TIMEOUT, _T("Tray Pocket is out of range"));
				gcStep->SetSendEmpty(lastExecuteMessage.feederNum, true);
			}

			pThis->setRunStep(TTFUnitStep::REALRUN_REFILL_START);
			currentMessage = newMessage;
			ActGetTime = _time_get();
		}
		/*
		* 생산중 팔레트 Out 명령 처리
		*/
		if (realRunRefillActionRunningSign == false && 
			newMessage.action == UnitAction::PALLET_OUT) {
			if (newMessage.palletNum == currentMessage.palletNum && newMessage.commandID != currentMessage.commandID) {
				TRACE(_T("[PWR][NEW TTF] %s MessageId(%d -> %d)\n"), pThis->getTTFName(), currentMessage.commandID, newMessage.commandID);
				currentMessage = newMessage;
			}
			else if (newMessage.palletNum != currentMessage.palletNum) {
				TRACE(_T("[PWR][NEW TTF] %s Act(%d -> %d), Pallet(%d -> %d) Step(%d -> %d)\n"),
					pThis->getTTFName(),
					currentMessage.action, newMessage.action, currentMessage.palletNum, newMessage.palletNum,
					pThis->getRunStep(), TTFUnitStep::REALRUN_START);

				pThis->setRunStep(TTFUnitStep::REALRUN_START);
				currentMessage = newMessage;
				ActGetTime = _time_get();
			}
		}

		switch (pThis->getRunStep()) {
		case TTFUnitStep::REALRUN_WAIT:
			break;

		case TTFUnitStep::REALRUN_START:
			if (currentMessage.action == UnitAction::PALLET_OUT && pThis->isPalletNumValid(currentMessage.palletNum) == true) {
				if (currentMessage.palletNum != pThis->getCurrPalletNum() &&
					CTTF_IO->isYClampPositionAll_SensorOn(pThis->getTTFType()) == false) {
					pThis->setRunStep(TTFUnitStep::REALRUN_PALLET_IN);
				}
				else if (currentMessage.palletNum != pThis->getCurrPalletNum() &&
					CTTF_IO->isYClampPositionAll_SensorOn(pThis->getTTFType()) == true) {
					pThis->setRunStep(TTFUnitStep::REALRUN_Z_MOVE);
				}
				else {
					pThis->setRunStep(TTFUnitStep::REALRUN_PALLET_OUT);
				}
			}

			break;

		case TTFUnitStep::REALRUN_PALLET_IN:
			Err = pThis->movePalletIn();

			if (Err == NO_ERR) {
				pThis->setRunStep(TTFUnitStep::REALRUN_Z_MOVE);
			}
			else {
				pThis->setRunStep(TTFUnitStep::QUIT);
			}
			break;

		case TTFUnitStep::REALRUN_Z_MOVE:
			Err = pThis->moveMagazine(currentMessage.palletNum, false);

			if (Err == NO_ERR) {
				pThis->setRunStep(TTFUnitStep::REALRUN_PALLET_OUT);
			}
			else {
				pThis->setRunStep(TTFUnitStep::QUIT);
			}
			break;

		case TTFUnitStep::REALRUN_PALLET_OUT:
			Err = pThis->movePalletOut(currentMessage.palletNum);

			if (Err == NO_ERR) {
				pThis->setRunStep(TTFUnitStep::REALRUN_COMPLETE);
			}
			else {
				pThis->setRunStep(TTFUnitStep::QUIT);
			}
			break;

		case TTFUnitStep::REALRUN_COMPLETE:
			if (lastExecuteMessage.action != currentMessage.action || lastExecuteMessage.palletNum != currentMessage.palletNum ||
				lastExecuteMessage.commandID != currentMessage.commandID) {
				if (gcPowerLog->IsShowRunLog() == true) {
					TRACE(_T("[PWR][NEW TTF] ===================================================\n"));
					TRACE(_T("[PWR][NEW TTF] %s Supply Complete Act:%d Pallet:%d Id:%d Time:%dms\n"),
						pThis->getTTFName(), currentMessage.action, currentMessage.palletNum, currentMessage.commandID, _time_elapsed(ActGetTime));
					TRACE(_T("[PWR][NEW TTF] ===================================================\n"));
				}
				pThis->setCompleteTTFMessage(currentMessage);
				lastExecuteMessage = currentMessage;
			}

			break;

		case TTFUnitStep::REALRUN_REFILL_START:
			TRACE(_T("[PWR][NEW TTF] %s REALRUN REFILL START\n"), pThis->getTTFName());
			CTTF_IO->doorLEDControl(pThis->getTTFType(), false);

			Err = pThis->movePalletIn();
			if (Err != NO_ERR) {
				TRACE(_T("[PWR][NEW TTF] %s REALRUN_REFILL_START Err, movePalletIn Err\n"), pThis->getTTFName());
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			Err = pThis->moveMagazine(TTF_PALLET_NUM_STANBY, false);
			if (Err != NO_ERR) {
				TRACE(_T("[PWR][NEW TTF] %s REALRUN_REFILL_START Err, moveMagazine Err\n"), pThis->getTTFName());
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			if (CTTF_IO->doorLockControl(pThis->getTTFType(), false) == true) {
				pThis->setRunStep(TTFUnitStep::REALRUN_REFILL_WAIT);
			}
			else {
				TRACE(_T("[PWR][NEW TTF] %s REALRUN_REFILL_START Err, Door UnLock Err\n"), pThis->getTTFName());
				Err = TTF_DOOR_UNLOCK_TIMEOUT(pThis->getTTFType());
				strMsg.Format(_T("%s REALRUN_REFILL_START Err, Door UnLock TIMEOUT"), (LPCTSTR)pThis->getTTFName());
				CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}
			break;

		case TTFUnitStep::REALRUN_REFILL_WAIT:
			/*
			* 문 닫고, 서보 온 대기
			* Tower Lamp, Door LED 깜박이기
			*/
			if (CTTF_IO->isdoorLock(pThis->getTTFType()) == true &&
				pThis->hook.isServoOn() == true && pThis->magazine.isServoOn() == true) {

				refillLedOn = false;
				CTTF_IO->doorLEDControl(pThis->getTTFType(), false);
				CTTF_IO->towerLampControl(pThis->getTTFType(), false);

				pThis->setRunStep(TTFUnitStep::REALRUN_REFILL_FEEDER_HANDLE);
			}
			else {
				TRACE(_T("[PWR][NEW TTF] =========================================== \n"));
				TRACE(_T("[PWR][NEW TTF] %s REALRUN_REFILL_WAIT, Waiting Now\n"), pThis->getTTFName());
				TRACE(_T("[PWR][NEW TTF] =========================================== \n"));
				if (refillLedOn == true) {
					refillLedOn = false;
					CTTF_IO->doorLEDControl(pThis->getTTFType(), false);
					CTTF_IO->towerLampControl(pThis->getTTFType(), false);
				}
				else {
					refillLedOn = true;
					CTTF_IO->doorLEDControl(pThis->getTTFType(), true);
					CTTF_IO->towerLampControl(pThis->getTTFType(), true);
				}
				ThreadSleep(TIME500MS);
			}
			break;

		case TTFUnitStep::REALRUN_REFILL_FEEDER_HANDLE:
			pThis->setUnitRefillStatus();

			pThis->setRunStep(TTFUnitStep::REALRUN_REFILL_END);
			break;

		case TTFUnitStep::REALRUN_REFILL_END:
			TRACE(_T("[PWR][NEW TTF] %s REALRUN REFILL END\n"), pThis->getTTFName());
			{
				TTFRunMessage temp;
				currentMessage = newMessage = lastExecuteMessage = temp;
				pThis->setNewTTFMessage(temp);
				pThis->setCompleteTTFMessage(temp);
			}
			realRunRefillActionStartSign = false;
			realRunRefillActionRunningSign = false;
			pThis->setRealRunRefillStartSign(false);
			CTTF_IO->doorLEDControl(pThis->getTTFType(), true);

			pThis->setRunStep(TTFUnitStep::REALRUN_WAIT);
			break;

		case TTFUnitStep::QUIT:
			{
				TTFRunMessage temp;
				pThis->setNewTTFMessage(temp);
				pThis->setCompleteTTFMessage(temp);
			}
			bLoop = false;
			break;

		default:
			break;
		}

		if (bLoop == false) {
			break;
		}

		ThreadSleep(THREAD_TWIN_TRAY_FEEDER_READTIME);
	}

	TRACE(_T("[PWR][NEW TTF] TTFUnitControl%d task(0x%X) LastStep(%d) Quit\n"), pThis->getTTFType(), pThis->getTaskId(), pThis->getRunStep());
	pThis->setUnitRunMode(UnitRunMode::TTF_MANUAL_RUN);
	pThis->setUnitActionStopSign(false);
	pThis->SetStart(false);
	pThis->SetEnd(true);
	return 0;
}

bool TwinTrayFeederUnit::stopUnitAction() {
	bool result = false;

	setUnitActionStopSign(true);
	ThreadSleep(TIME200MS);
	result = ExitThreadLoopTTF(TIME50000MS);
	ThreadSleep(TIME50MS);
	setUnitActionStopSign(false);
	
	return result;
}

void TwinTrayFeederUnit::setUnitActionStopSign(const bool stop) {
	unitActionStopSign.store(stop);
	return;
}

bool TwinTrayFeederUnit::getUnitActionStopSign() {
	bool stop = unitActionStopSign.load();
	return stop;
}

UINT TwinTrayFeederUnit::homeUnit(LPVOID wParam) {
	TwinTrayFeederUnit* pThis = reinterpret_cast<TwinTrayFeederUnit*>(wParam);
	const long ttfAxisNo = 2;
	const double findClampSensorPlusInterver = 900.0;
	const double findClampSensorJogInterver = 0.1;
	const double findClampSensorRatioY = 0.03;
	const int clampSensorOffsetCountMax = 60;
	double findClampSensorFuturePos = 0.0;

	const CString strYAxisName = (pThis->getTTFType() == TTF1) ? _T("TTF1_Y") : _T("TTF2_Y");
	const CString strZAxisName = (pThis->getTTFType() == TTF1) ? _T("TTF1_Z") : _T("TTF2_Z");
	COriginSearch* pTTF_YOriginSearch = NULL;
	COriginSearch* pTTF_ZOriginSearch = NULL;

	ULONGLONG GetTime = 0, Elapsed = 0;
	long maxWaitTime = TIME30000MS;

	long Err = NO_ERR;
	CString strMsg = _T("");
	bool unitHomeSuccess = false;


	TRACE(_T("[PWR][NEW TTF] homeUnit %s Start\n"), pThis->getTTFName());
	pThis->setRunStep(TTFUnitStep::HOME_START);
	/*
	* home 전 준비
	*/
	Err = CTTF_IO->doorLockControlAll(true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] %s homeUnit Err!, Door Lock Failed!"), pThis->getTTFName());
		strMsg.Format(_T("%s homeUnit Door Lock Failed"), (LPCTSTR)pThis->getTTFName());
	}

	Cwmx3Axis* targetYAxis = GetWmx3AxisByName(strYAxisName);
	Cwmx3Axis* targetZAxis = GetWmx3AxisByName(strZAxisName);
	pTTF_YOriginSearch = new COriginSearch(targetYAxis->GetAxisName());
	pTTF_ZOriginSearch = new COriginSearch(targetZAxis->GetAxisName());
	if (targetYAxis == NULL || targetZAxis == NULL) {
		int retindex = (targetYAxis == NULL) ? targetYAxis->GetAxisIndex() : targetZAxis->GetAxisIndex();
		Err = HOMING_FAIL(retindex);
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder homeUnit Err!, Axis is NULL, Unit : %s"), pThis->getTTFName());
		strMsg.Format(_T("%s homeUnit Axis is NULL"), (LPCTSTR)pThis->getTTFName());
	}

	if (Err != NO_ERR) {
		targetYAxis->SetInitializeFail(true);
		targetZAxis->SetInitializeFail(true);
		CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

		pThis->setUnitRunMode(UnitRunMode::TTF_MANUAL_RUN);
		pThis->setUnitActionStopSign(false);
		pThis->SetStart(false);
		pThis->SetEnd(true);
		return 0;
	}

	CTTF_IO->doorLEDControlAll(false);
	if (CTTF_IO->isAnyYPalletCheck_SensorOn(pThis->getTTFType()) == true) { //원래 true임
		/*
		* (훅 레일에 팔레트가 있음)
		* 1. Y축 호밍
		* 2. Z축 호밍
		*/
		pTTF_YOriginSearch->Run();
		while (true) {
			if (IsOneAxisHomingComplete(targetYAxis->GetAxisName()) == true) {
				break;
			}

			if (IsOneAxisHomingFail(targetYAxis->GetAxisName()) == true) {
				Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
			}

			if (Err != NO_ERR) {
				TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder Homing Err!, YAxis Homing Err, Unit : %s"), pThis->getTTFName());
				strMsg.Format(_T("%s Home TwinTrayFeeder YAxis Failed"), (LPCTSTR)pThis->getTTFName());
				break;
			}
			ThreadSleep(TIME100MS);
		}

		if (Err == NO_ERR) {
			pTTF_ZOriginSearch->Run();
			while (true) {
				if (IsOneAxisHomingComplete(targetZAxis->GetAxisName()) == true) {
					break;
				}

				if (IsOneAxisHomingFail(targetZAxis->GetAxisName()) == true) {
					Err = HOMING_FAIL(targetZAxis->GetAxisIndex());
				}

				if (Err != NO_ERR) {
					TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder Homing Err!, ZAxis Homing Err, Unit : %s"), pThis->getTTFName());
					strMsg.Format(_T("%s Home TwinTrayFeeder ZAxis Failed"), (LPCTSTR)pThis->getTTFName());
					break;
				}

				ThreadSleep(TIME100MS);
			}
		}
	}
	else {
		/*
		* (훅 레일에 팔레트가 없음)
		* 1. Y축 호밍이전 Clamp 센서 감지시 까지 이동
		* 2. Z축 호밍
		* 3. Y축 호밍
		*/

		/*
		* 센서 감지후 호밍 테스트 버전
		*/
		bool findSuccess = false;
		bool findErr = false;
		double retCurrPos = 0.0;
		if (pThis->hook.servoOn() == false) {
			findErr = true;
			findSuccess = false;
			strMsg.Format(_T("%s Home TwinTrayFeeder YAxis Servo On Failed"), (LPCTSTR)pThis->getTTFName());
		}
		else {
			/*
			* Clamp 센서 찾기가 먼저
			*/
			findClampSensorFuturePos = findClampSensorPlusInterver + pThis->hook.getServoPosition();
			Err = pThis->hook.movePosSkipHomingSkipLimit(findClampSensorFuturePos, findClampSensorRatioY, false);
			if (Err != NO_ERR) {
				strMsg.Format(_T("%s Home TwinTrayFeeder YAxis Servo On Failed"), (LPCTSTR)pThis->getTTFName());
			}
			else {
				GetTime = _time_get();
				Elapsed = _time_elapsed(GetTime);
				while (true) {
					if (CTTF_IO->isYClampPosition_SensorOn_NoDelay(pThis->getTTFType()) == true) {
						TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder Homing, YAxis Clamp Sensor On!, Unit : %s"), pThis->getTTFName());
						break;
					}

					retCurrPos = pThis->hook.getServoPosition();
					if (retCurrPos >= findClampSensorFuturePos) {
						findErr = true;
						TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder Homing, YAxis Find Clamp Sensor TimeOut!, Unit : %s, TTF_Y Position : %.2f"), pThis->getTTFName(), retCurrPos);
						break;
					}

					Elapsed = _time_elapsed(GetTime);
					if (Elapsed > maxWaitTime) {
						findErr = true;
						TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder Homing, YAxis Find Clamp Sensor TimeOut!, Unit : %s"), pThis->getTTFName());
						break;
					}
					ThreadSleep(TIME2MS);
				}
			}

			if (pThis->hook.servoStop() == false) {
				findErr = true;
				TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder Homing, YAxis Servo Stop Failed!, Unit : %s"), pThis->getTTFName());
			}

			if (findErr == false && Err == NO_ERR) {
				/*
				* jog로 움직여서 다시 찾을꺼임
				* 1. 미감지 위치까지 이동
				* 2. 감지 되자마자 정지
				* 3. Offset 값 많큼 +이동
				*/
				for (int i = 1; i <= clampSensorOffsetCountMax; i++) {
					Err = pThis->hook.moveJogSkipHomingSkipLimit(findClampSensorJogInterver * (-1.0), findClampSensorRatioY, true);

					if (Err != NO_ERR && i == clampSensorOffsetCountMax) {
						findErr = true;
						break;
					}

					if (CTTF_IO->isYClampPosition_SensorOn_NoDelay(pThis->getTTFType()) == false) {
						break;
					}
					ThreadSleep(TIME20MS);
				}

				if (findErr == false) {
					for (int i = 1; i <= clampSensorOffsetCountMax; i++) {
						Err = pThis->hook.moveJogSkipHomingSkipLimit(findClampSensorJogInterver, findClampSensorRatioY, true);

						if (Err != NO_ERR && i == clampSensorOffsetCountMax) {
							findErr = true;
							break;
						}

						if (CTTF_IO->isYClampPosition_SensorOn_NoDelay(pThis->getTTFType()) == true) {
							break;
						}
						ThreadSleep(TIME20MS);
					}
				}

				if (findErr == false) {
					/*double clampSensorOffset = pThis->getYAxisClampSensorDetectOffset();*/
					double clampSensorOffset = 1.0;

					if (clampSensorOffset >= 0 && clampSensorOffset <= clampSensorOffsetCountMax * 0.1) {
						Err = pThis->hook.moveJogSkipHomingSkipLimit(clampSensorOffset, findClampSensorRatioY, true);
					}
					else {
						findErr = true;
					}

					ThreadSleep(TIME100MS);
					if (Err == NO_ERR && CTTF_IO->isYClampPositionAll_SensorOn(pThis->getTTFType()) == true) {
						TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder Homing, YAxis clampSensorOffset Move Sucesses!, Unit : %s, clampSensorOffset : %.2f"), 
							pThis->getTTFName(), clampSensorOffset);
						findSuccess = true;
					}
					else {
						findErr = true;
					}
				}
			}

			if (Err != NO_ERR || findErr != false) {
				findSuccess = false;
			}

			pThis->hook.servoStop();
		}

		/*
		* find 실패 했다면, 호밍 실패 처리
		*/
		if (findSuccess != true) {
			Err = TTF_Y_POSITION_WARNING(pThis->getTTFType());
			TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder Homing, YAxis Find Clamp Sensor TimeOut!, Unit : %s"), pThis->getTTFName());
			strMsg.Format(_T("%s Home TwinTrayFeeder YAxis Find Clamp Sensor TimeOut"), (LPCTSTR)pThis->getTTFName());
		}

		/*
		* 각 축 호밍 시작
		*/
		if (Err == NO_ERR) {
			pTTF_ZOriginSearch->Run();
			while (true) {
				if (IsOneAxisHomingComplete(targetZAxis->GetAxisName()) == true) {
					break;
				}

				if (IsOneAxisHomingFail(targetZAxis->GetAxisName()) == true) {
					Err = HOMING_FAIL(targetZAxis->GetAxisIndex());
				}

				if (Err != NO_ERR) {
					TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder Homing Err!, ZAxis Homing Err, Unit : %s"), pThis->getTTFName());
					strMsg.Format(_T("%s Home TwinTrayFeeder ZAxis Failed"), (LPCTSTR)pThis->getTTFName());
					break;
				}

				ThreadSleep(TIME100MS);
			}
		}

		if (Err == NO_ERR) {
			pTTF_YOriginSearch->Run();
			while (true) {
				if (IsOneAxisHomingComplete(targetYAxis->GetAxisName()) == true) {
					break;
				}

				if (IsOneAxisHomingFail(targetYAxis->GetAxisName()) == true) {
					Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
				}

				if (Err != NO_ERR) {
					TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder Homing Err!, YAxis Homing Err, Unit : %s"), pThis->getTTFName());
					strMsg.Format(_T("%s Home TwinTrayFeeder YAxis Failed"), (LPCTSTR)pThis->getTTFName());
					break;
				}

				ThreadSleep(TIME100MS);
			}
		}
	}

	/*
	* home 끝
	*/
	if (Err != NO_ERR) {
		unitHomeSuccess = false;
		targetYAxis->SetInitializeFail(true);
		targetZAxis->SetInitializeFail(true);
		CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);
	}
	else {
		unitHomeSuccess = true;
		CTTF_IO->doorLEDControlAll(true);
	}

	if (unitHomeSuccess == true) {
		if (GetGlobalSimulationMode() == false) {
			if (CTTF_IO->isY1PalletCheck_SensorOn(pThis->getTTFType()) == true) {
				int currPallet = pThis->getLastOrderPalletNum();
				TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder homeTTFYAll, Pallet Exist!, Unit : %d, Pallet Num : %d"), pThis->getTTFName(), currPallet);

				if (currPallet == TTF_PALLET_NUM_DEFAULT) {
					TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder homeTTFYAll Err!, Pallet Number Err!, Unit : %s"), pThis->getTTFName());
					long retErr = TTF_PALLET_NUMBER_ERROR(pThis->getTTFType());
					/*SendAlarm(retErr, _T("TTF Pallet Number Err!"));*/
					CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, _T("TTF Pallet Number Err!"), false);
				}
				else {
					pThis->setCurrPalletNum(currPallet);
				}
			}
			else {
				pThis->setCurrPalletNum(TTF_PALLET_NUM_DEFAULT);
				pThis->setLastOrderPalletNum(TTF_PALLET_NUM_DEFAULT);
			}
		}
		else {
			pThis->setCurrPalletNum(TTF_PALLET_NUM_DEFAULT);
			pThis->setLastOrderPalletNum(TTF_PALLET_NUM_DEFAULT);
		}

		/*
		* 호밍 끝나고 팔레트가 있다면 메거진 알아서 이동하는거 필요
		*/
		if (pThis->getCurrPalletNum() != TTF_PALLET_NUM_DEFAULT &&
			CTTF_IO->isY1PalletCheck_SensorOn(pThis->getTTFType()) == true) {
			Err = pThis->moveMagazine(pThis->getCurrPalletNum(), true);

			if (Err != NO_ERR) {
				TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder homeUnit Err!, Last moveMagazine Err!, Unit : %s, palletNum : %d"), pThis->getTTFName(), pThis->getCurrPalletNum());
			}
		}
	}

	TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder homeUnit End!, Unit : %s, Success : %d"), pThis->getTTFName(), unitHomeSuccess);
	if (pTTF_YOriginSearch != NULL) {
		delete pTTF_YOriginSearch;
	}
	if (pTTF_ZOriginSearch != NULL) {
		delete pTTF_ZOriginSearch;
	}
	pThis->setUnitRunMode(UnitRunMode::TTF_MANUAL_RUN);
	pThis->setUnitActionStopSign(false);
	pThis->SetStart(false);
	pThis->SetEnd(true);
	return 0;
}

UINT TwinTrayFeederUnit::homeUnit2(LPVOID wParam)
{
	TwinTrayFeederUnit* pThis = reinterpret_cast<TwinTrayFeederUnit*>(wParam);
	TTFUnitStep oldStep = TTFUnitStep::HOME_WAIT;
	ULONGLONG StepGetTime = 0, StepElapsedTime = 0, ActGetTime = 0;
	ULONGLONG GetTime = 0, Elapsed = 0;

	const CString strYAxisName = (pThis->getTTFType() == TTF1) ? _T("TTF1_Y") : _T("TTF2_Y");
	const CString strZAxisName = (pThis->getTTFType() == TTF1) ? _T("TTF1_Z") : _T("TTF2_Z");
	COriginSearch* pTTF_YOriginSearch = NULL;
	COriginSearch* pTTF_ZOriginSearch = NULL;

	const long findClampSensorMaxWaitTime = TIME30000MS;
	const double findClampSensorPlusInterver = 900.0;
	const double findClampSensorJogInterver = 0.2;		//0.1mm > 0.2mm 수정
	const double findClampSensorRatioY = 0.03;
	const double findClampSensorFastRatioY = 0.15;
	const double findClampSensorFuturePosLimit = 10.0;	//5mm
	double findClampSensorFuturePos = 0.0;

	long Err = NO_ERR;
	CString strMsg = _T("");

	int currPalletNum = TTF_PALLET_NUM_DEFAULT;
	bool zAxisFirstHoming = true;
	bool bHomeDone = false;
	bool bLoop = true;


	Cwmx3Axis* targetYAxis = GetWmx3AxisByName(strYAxisName);
	Cwmx3Axis* targetZAxis = GetWmx3AxisByName(strZAxisName);
	pTTF_YOriginSearch = new COriginSearch(targetYAxis->GetAxisName());
	pTTF_ZOriginSearch = new COriginSearch(targetZAxis->GetAxisName());
	if (targetYAxis == NULL || targetZAxis == NULL) {
		TRACE(_T("[PWR][NEW TTF] %s homeUnit Err!, Axis is NULL"), pThis->getTTFName());
		int retindex = (targetYAxis == NULL) ? targetYAxis->GetAxisIndex() : targetZAxis->GetAxisIndex();
		Err = HOMING_FAIL(retindex);
		strMsg.Format(_T("%s homeUnit Axis is NULL"), (LPCTSTR)pThis->getTTFName());
		CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

		bHomeDone = false;
		pThis->setRunStep(TTFUnitStep::QUIT);
	}
	else {
		pThis->setRunStep(TTFUnitStep::HOME_START);
	}

	while (pThis->GetRunning() == true) {
		if (pThis->IsTerminated(THREAD_TWIN_TRAY_FEEDER_READTIME) == true) {
			TRACE(_T("[PWR][NEW TTF] %d Supply(%d) Terminated\n"), pThis->getTTFName(), pThis->getTTFType());

			pThis->setRunStep(TTFUnitStep::QUIT);
			/*break;*/
		}

		if (oldStep != pThis->getRunStep()) {
			StepElapsedTime = _time_elapsed(StepGetTime);
			TRACE(_T("[PWR][NEW TTF] %s SupplyStep:%d->%d Time:%d[ms]\n"), pThis->getTTFName(), oldStep, pThis->getRunStep(), StepElapsedTime);
			oldStep = pThis->getRunStep();
			StepGetTime = _time_get();
		}

		if (GetGlobalStatusError() == true) {
			TRACE(_T("[PWR][NEW TTF] %s SupplyStep:%d GetGlobalStatusError(%d)\n"), pThis->getTTFName(), pThis->getRunStep(), GetGlobalStatusError());
			bHomeDone = false;
			pThis->setRunStep(TTFUnitStep::QUIT);
		}

		if (pThis->getUnitActionStopSign() == true) {
			TRACE(_T("[PWR][NEW TTF] %s SupplyStep:%d UnitActionStopSign(%d)\n"), pThis->getTTFName(), pThis->getRunStep(), pThis->getUnitActionStopSign());

			bHomeDone = false;
			pThis->setRunStep(TTFUnitStep::QUIT);
		}

		switch (pThis->getRunStep()) {
		case TTFUnitStep::HOME_WAIT:
			break;

		case TTFUnitStep::HOME_START:
			CTTF_IO->doorLEDControl(pThis->getTTFType(), false);

			if (CTTF_IO->doorLockControl(pThis->getTTFType(), true) == false) {
				Err = TTF_DOOR_LOCK_TIMEOUT(pThis->getTTFType());
				strMsg.Format(_T("%s doorLock Failed!"), (LPCTSTR)pThis->getTTFName());
				CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			/*
			* Pallet Stopper 검사
			*/
			if (CTTF_IO->isPalletStopperSafety_SensorOn(pThis->getTTFType()) == true) {
				Err = TTF_PALLET_LOCK_TIMEOUT(pThis->getTTFType());
				strMsg.Format(_T("%s Pallet Stopper Safety On!"), (LPCTSTR)pThis->getTTFName());
				CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}
			
			/*
			* Clamp Sensor1 감지 여부에 따라 호밍 순서 정하기
			*/
			if (GetGlobalSimulationMode() == true) {
				pThis->setRunStep(TTFUnitStep::HOME_Y_AXIS);
				zAxisFirstHoming = false;
				break;
			}
			/*
			* 훅 레일 위에 팔레트가 감지 되지 않았다면 Z먼저(훅 먼저 메거진으로 넣어놓고), 
			* 감지 되었다면 Y 먼저
			*/
			if (CTTF_IO->isAnyYPalletCheck_SensorOn(pThis->getTTFType()) != true) {
				pThis->setRunStep(TTFUnitStep::HOME_CLAMP_SENSOR_FIND);
				zAxisFirstHoming = true;
			}
			else {
				pThis->setRunStep(TTFUnitStep::HOME_Y_AXIS);
				zAxisFirstHoming = false;
			}
			break;

		case TTFUnitStep::HOME_CLAMP_SENSOR_FIND:
			/*
			* step0 : Servo On
			*/
			if (pThis->hook.servoOn() == false) {
				TRACE(_T("[PWR][NEW TTF] %s Homing Err!, YAxis Servo On Err, HOME_CLAMP_SENSOR_FIND Step0"), pThis->getTTFName());
				Err = SERVO_ON_TIMEOUT(targetYAxis->GetAxisIndex());
				strMsg.Format(_T("%s Home YAxis Failed"), (LPCTSTR)pThis->getTTFName());
				CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			/*
			* step0.5 : Clamp1 미감지 상태 일 때 근처까지 이동
			*/
			if (CTTF_IO->isYClampPosition1_SensorOn(pThis->getTTFType()) == false) {
				/*
				* Clamp 센서 찾기가 먼저
				*/
				double retCurrPos = 0.0;
				findClampSensorFuturePos = findClampSensorPlusInterver + pThis->hook.getServoPosition();
				Err = pThis->hook.movePosSkipHomingSkipLimit(findClampSensorFuturePos, findClampSensorRatioY, false);
				if (Err != NO_ERR) {
					Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
				}
				else {
					GetTime = _time_get();
					Elapsed = _time_elapsed(GetTime);
					while (true) {
						if (CTTF_IO->isYClampPosition_SensorOn_NoDelay(pThis->getTTFType()) == true) {
							TRACE(_T("[PWR][NEW TTF] %s Homing, YAxis Clamp Sensor1 On!"), pThis->getTTFName());
							break;
						}

						if (CTTF_IO->isYClampPosition2_SensorOn(pThis->getTTFType()) == true) {
							TRACE(_T("[PWR][NEW TTF] %s Homing, YAxis Clamp Sensor2 On!"), pThis->getTTFName());
							break;
						}

						retCurrPos = pThis->hook.getServoPosition();
						if (retCurrPos >= findClampSensorFuturePos) {
							TRACE(_T("[PWR][NEW TTF] %s Homing, YAxis Find Clamp Sensor TimeOut!, TTF_Y Position : %.2f"), pThis->getTTFName(), retCurrPos);
							Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
							break;
						}

						Elapsed = _time_elapsed(GetTime);
						if (Elapsed > findClampSensorMaxWaitTime) {
							TRACE(_T("[PWR][NEW TTF] %s Homing, YAxis Find Clamp Sensor TimeOut(%d[ms])!"), pThis->getTTFName(), Elapsed);
							Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
							break;
						}
						ThreadSleep(TIME2MS);
					}
				}
				if (pThis->hook.servoStop() == false) {
					Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
					TRACE(_T("[PWR][NEW TTF] %s Homing, YAxis Servo Stop Failed"), pThis->getTTFName());
				}

				if (Err != NO_ERR) {
					TRACE(_T("[PWR][NEW TTF] %s Homing Err!, YAxis Find Clamp Sensor Err, CurrPos(%.2f), Elapsed(%d[ms])"), 
						pThis->getTTFName(), retCurrPos, Elapsed);
					strMsg.Format(_T("%s Home YAxis Failed"), (LPCTSTR)pThis->getTTFName());
					CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

					bHomeDone = false;
					pThis->setRunStep(TTFUnitStep::QUIT);
					break;
				}
			}

			/*
			* step1 : Clamp1 미감지 && Clamp2 감지 위치로 +Y 이동
			*/
			for (int i = 0; i < 50; i++) {
				if (CTTF_IO->isYClampPosition1_SensorOn(pThis->getTTFType()) == false &&
					CTTF_IO->isYClampPosition2_SensorOn(pThis->getTTFType()) == true) {
					break;
				}

				Err = pThis->hook.moveJogSkipHomingSkipLimit(findClampSensorJogInterver * (1.0), findClampSensorRatioY, true);
				ThreadSleep(TIME20MS);

				if (i == 49 || Err != NO_ERR) {
					Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
					break;
				}
			}
			if (Err != NO_ERR) {
				TRACE(_T("[PWR][NEW TTF] %s Homing Err!, YAxis Homing Err, HOME_CLAMP_SENSOR_FIND Step1, Err : %d"), pThis->getTTFName(), Err);
				strMsg.Format(_T("%s Home YAxis Failed"), (LPCTSTR)pThis->getTTFName());
				CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			/*
			* step2 : Clamp1 감지 && Clamp2 미감지 위치로 -Y 이동
			*/
			findClampSensorFuturePos = 0.0;
			for (int i = 0; i < 50; i++) {
				if (CTTF_IO->isYClampPosition1_SensorOn(pThis->getTTFType()) == true &&
					CTTF_IO->isYClampPosition2_SensorOn(pThis->getTTFType()) == false) {
					break;
				}

				Err = pThis->hook.moveJogSkipHomingSkipLimit(findClampSensorJogInterver * (-1.0), findClampSensorRatioY, true);
				ThreadSleep(TIME20MS);
				findClampSensorFuturePos += findClampSensorJogInterver;

				if (i == 49 || Err != NO_ERR) {
					Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
					break;
				}
			}
			if (Err != NO_ERR) {
				TRACE(_T("[PWR][NEW TTF] %s Homing Err!, YAxis Homing Err, HOME_CLAMP_SENSOR_FIND Step2, Err : %d"), pThis->getTTFName(), Err);
				strMsg.Format(_T("%s Home YAxis Failed"), (LPCTSTR)pThis->getTTFName());
				CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			/*
			* step3 : Step2에서 이동한 Y/2 많큼 +Y 이동
			*/
			if (findClampSensorFuturePos < findClampSensorFuturePosLimit) {
				findClampSensorFuturePos = findClampSensorFuturePos / 2 + pThis->hook.getServoPosition();
				Err = pThis->hook.movePosSkipHomingSkipLimit(findClampSensorFuturePos, findClampSensorRatioY, true);
			}
			else {
				Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
				TRACE(_T("[PWR][NEW TTF] %s Homing Err!, YAxis Homing Err, HOME_CLAMP_SENSOR_FIND Step3, findClampSensorFuturePos : %.2f"), 
					pThis->getTTFName(), findClampSensorFuturePos);
			}
			if (Err != NO_ERR) {
				TRACE(_T("[PWR][NEW TTF] %s Homing Err!, YAxis Homing Err, HOME_CLAMP_SENSOR_FIND Step3, Err : %d"), pThis->getTTFName(), Err);
				strMsg.Format(_T("%s Home YAxis Failed"), (LPCTSTR)pThis->getTTFName());
				CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			/*
			* step4 : Clamp1 감지 && Clamp2 감지 상태 확인 후 종료
			*/
			if (CTTF_IO->isYClampPosition1_SensorOn(pThis->getTTFType()) == true &&
				CTTF_IO->isYClampPosition2_SensorOn(pThis->getTTFType()) == true) {
				pThis->setRunStep(TTFUnitStep::HOME_Z_AXIS);
			}
			else {
				TRACE(_T("[PWR][NEW TTF] %s Homing Err!, YAxis Homing Err, HOME_CLAMP_SENSOR_FIND Step4, Err : %d"), pThis->getTTFName(), Err);
				Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
				strMsg.Format(_T("%s Home YAxis Failed"), (LPCTSTR)pThis->getTTFName());
				CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
			}
			break;

		case TTFUnitStep::HOME_Y_AXIS:
			pTTF_YOriginSearch->Run();
			while (true) {
				if (IsOneAxisHomingComplete(targetYAxis->GetAxisName()) == true) {
					break;
				}

				if (IsOneAxisHomingFail(targetYAxis->GetAxisName()) == true) {
					Err = HOMING_FAIL(targetYAxis->GetAxisIndex());
				}

				if (Err != NO_ERR) {
					TRACE(_T("[PWR][NEW TTF] %s Homing Err!, YAxis Homing Err"), pThis->getTTFName());
					strMsg.Format(_T("%s Home YAxis Failed"), (LPCTSTR)pThis->getTTFName());
					break;
				}
				ThreadSleep(TIME100MS);
			}
			if (Err != NO_ERR) {
				CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			if (zAxisFirstHoming == true) {
				pThis->setRunStep(TTFUnitStep::HOME_CHECK_PALLET);
			}
			else {
				pThis->setRunStep(TTFUnitStep::HOME_Z_AXIS);
			}
			break;

		case TTFUnitStep::HOME_Z_AXIS:
			pTTF_ZOriginSearch->Run();
			while (true) {
				if (IsOneAxisHomingComplete(targetZAxis->GetAxisName()) == true)
				{
					break;
				}

				if (IsOneAxisHomingFail(targetZAxis->GetAxisName()) == true) {
					Err = HOMING_FAIL(targetZAxis->GetAxisIndex());
				}

				if (Err != NO_ERR) {
					TRACE(_T("[PWR][NEW TTF] %s Homing Err!, ZAxis Homing Err"), pThis->getTTFName());
					strMsg.Format(_T("%s Home ZAxis Failed"), (LPCTSTR)pThis->getTTFName());
					break;
				}

				ThreadSleep(TIME100MS);
			}
			if (Err != NO_ERR) {
				CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			if (zAxisFirstHoming == true) {
				pThis->setRunStep(TTFUnitStep::HOME_Y_AXIS);
			}
			else {
				pThis->setRunStep(TTFUnitStep::HOME_CHECK_PALLET);
			}
			break;

		case TTFUnitStep::HOME_CHECK_PALLET:
			if (GetGlobalSimulationMode() == true) {
				pThis->setCurrPalletNum(TTF_PALLET_NUM_DEFAULT);
				pThis->setLastOrderPalletNum(TTF_PALLET_NUM_DEFAULT);
				pThis->setRunStep(TTFUnitStep::HOME_DONE);
				break;
			}

			if (CTTF_IO->isY1PalletCheck_SensorOn(pThis->getTTFType()) == true) {
				currPalletNum = pThis->getLastOrderPalletNum();
				TRACE(_T("[PWR][NEW TTF] %s Home Done, Pallet Exist, Pallet No : %d"), pThis->getTTFName(), currPalletNum);

				if (pThis->isPalletNumValid(currPalletNum) == false) {
					Err = TTF_PALLET_NUMBER_ERROR(pThis->getTTFType());
					strMsg.Format(_T("%s Pallet Number:%d Err"), (LPCTSTR)pThis->getTTFName(), currPalletNum);
					CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);

					bHomeDone = false;
					pThis->setRunStep(TTFUnitStep::QUIT);
				}
				else {
					pThis->setCurrPalletNum(currPalletNum);
					pThis->setRunStep(TTFUnitStep::HOME_RETURN_MAGAZINE);
				}
				break;
			}
			else {
				pThis->setCurrPalletNum(TTF_PALLET_NUM_DEFAULT);
				pThis->setLastOrderPalletNum(TTF_PALLET_NUM_DEFAULT);
				pThis->setRunStep(TTFUnitStep::HOME_DONE);
				break;
			}
			break;

		case TTFUnitStep::HOME_RETURN_MAGAZINE:
			/*
			* Y,Z축이 호밍 완료한 상태, 서로 간섭 없으니 메거진 이동 가능
			*/
			Err = pThis->moveMagazine(currPalletNum, true);
			if (Err != NO_ERR) { 
				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			Err = pThis->movePalletIn();
			if (Err != NO_ERR) {
				bHomeDone = false;
				pThis->setRunStep(TTFUnitStep::QUIT);
				break;
			}

			pThis->setRunStep(TTFUnitStep::HOME_DONE);
			break;

		case TTFUnitStep::HOME_DONE:
			CTTF_IO->doorLEDControl(pThis->getTTFType(), true);

			bHomeDone = true;
			pThis->setRunStep(TTFUnitStep::QUIT);
			break;

		case TTFUnitStep::QUIT:
			if (bHomeDone != true) {
				TRACE(_T("[PWR][NEW TTF] =========== %s Home Failed!!! ==========="), pThis->getTTFName());
				targetYAxis->SetInitializeFail(true);
				targetZAxis->SetInitializeFail(true);
				pThis->hook.servoOff();
				pThis->magazine.servoOff();
			}
			else {
				TRACE(_T("[PWR][NEW TTF] =========== %s Home Complete!!! ==========="), pThis->getTTFName());
			}

			bLoop = false;
			break;

		default:
			break;
		}

		if (bLoop == false) {
			break;
		}

		ThreadSleep(THREAD_TWIN_TRAY_FEEDER_READTIME);
	}

	/*
	* 종료
	*/
	TRACE(_T("[PWR][NEW TTF] homeUnit%d task(0x%X) LastStep(%d) Quit\n"), pThis->getTTFType(), pThis->getTaskId(), pThis->getRunStep());
	if (pTTF_YOriginSearch != NULL) {
		delete pTTF_YOriginSearch;
	}
	if (pTTF_ZOriginSearch != NULL) {
		delete pTTF_ZOriginSearch;
	}
	pThis->setUnitRunMode(UnitRunMode::TTF_MANUAL_RUN);
	pThis->setUnitActionStopSign(false);
	pThis->SetStart(false);
	pThis->SetEnd(true);
	return 0;
}

UINT TwinTrayFeederUnit::agingUnit(LPVOID wParam) {
	TwinTrayFeederUnit* pThis = reinterpret_cast<TwinTrayFeederUnit*>(wParam);
	const int agingPalletInterval = 1;
	int retPalletNum = agingPalletInterval;

	long Err = NO_ERR;
	CString strMsg = _T("");

	TRACE(_T("[PWR][NEW TTF] agingUnit %d Start\n"), pThis->getTTFName());
	pThis->setRunStep(TTFUnitStep::AGING_START);

	while (pThis->GetRunning() == true) {
		if (pThis->IsTerminated(THREAD_TWIN_TRAY_FEEDER_READTIME) == true) {
			TRACE(_T("[PWR][NEW TTF] agingUnit %d Supply(%d) Terminated\n"), pThis->getTTFName(), pThis->getTTFType());
			break;
		}

		if (GetGlobalStatusError() == true) {
			TRACE(_T("[PWR][NEW TTF] %s agingUnit SupplyStep:%d GetGlobalStatusError(%d)\n"), pThis->getTTFName(), pThis->getRunStep(), GetGlobalStatusError());
			break;
		}

		if (pThis->getUnitActionStopSign() == true) {
			TRACE(_T("[PWR][NEW TTF] %s agingUnit SupplyStep:%d UnitActionStopSign(%d)\n"), pThis->getTTFName(), pThis->getRunStep(), pThis->getUnitActionStopSign());
			break;
		}

		/*
		* Pallet 꺼내기
		*/
		Err = pThis->movePalletOut(retPalletNum);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR][NEW TTF] %s agingUnit Err, Pallet Out Err"), pThis->getTTFName());
			Err = TTF_SUPPLY_TIMEOUT(pThis->getTTFType());
			strMsg.Format(_T("%s agingUnit Err, Pallet Out Err"), (LPCTSTR)pThis->getTTFName());
			CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);
			break;
		}
		else {
			TRACE(_T("[PWR][NEW TTF] @@@@@@@@@@@ %s agingUnit, PalletNum : %d @@@@@@@@@@@"), pThis->getTTFName(), retPalletNum);
		}

		retPalletNum += agingPalletInterval;
		if (retPalletNum > TTF_PALLET_NUM_MAX) {
			retPalletNum = agingPalletInterval;
		}

		ThreadSleep(THREAD_TWIN_TRAY_FEEDER_READTIME);
	}

	/*
	* 종료
	*/
	TRACE(_T("[PWR][NEW TTF] agingUnit %d task(0x%X) LastStep(%d) Quit\n"), pThis->getTTFType(), pThis->getTaskId(), pThis->getRunStep());
	pThis->setUnitRunMode(UnitRunMode::TTF_MANUAL_RUN);
	pThis->setUnitActionStopSign(false);
	pThis->SetStart(false);
	pThis->SetEnd(true);
	return 0;
}

UINT TwinTrayFeederUnit::refillUnit(LPVOID wParam) {
	TwinTrayFeederUnit* pThis = reinterpret_cast<TwinTrayFeederUnit*>(wParam);
	TTFUnitStep oldStep = TTFUnitStep::REFILL_WAIT;
	ULONGLONG StepGetTime = 0, StepElapsedTime = 0, ActGetTime = 0;
	int stanbyPalletNum = TTF_PALLET_NUM_STANBY;

	bool bLoop = true;
	long Err = NO_ERR;
	CString strMsg = _T("");

	TRACE(_T("[PWR][NEW TTF] refillUnit %d Start\n"), pThis->getTTFName());
	pThis->setRunStep(TTFUnitStep::REFILL_START);

	while (pThis->GetRunning() == true) {
		if (pThis->IsTerminated(THREAD_TWIN_TRAY_FEEDER_READTIME) == true) {
			TRACE(_T("[PWR][NEW TTF] refillUnit %d Supply(%d) Terminated\n"), pThis->getTTFName(), pThis->getTTFType());
			break;
		}

		if (oldStep != pThis->getRunStep()) {
			StepElapsedTime = _time_elapsed(StepGetTime);
			TRACE(_T("[PWR][NEW TTF] refillUnit %s SupplyStep:%d->%d Time:%d[ms]\n"), pThis->getTTFName(), oldStep, pThis->getRunStep(), StepElapsedTime);
			oldStep = pThis->getRunStep();
			StepGetTime = _time_get();
		}

		if (GetGlobalStatusError() == true) {
			TRACE(_T("[PWR][NEW TTF] refillUnit %s SupplyStep:%d GetGlobalStatusError(%d)\n"), pThis->getTTFName(), pThis->getRunStep(), GetGlobalStatusError());
			Err = STOP_NOW;
			pThis->setRunStep(TTFUnitStep::QUIT);
			break;
		}

		if (pThis->getUnitActionStopSign() == true) {
			TRACE(_T("[PWR][NEW TTF] refillUnit %s SupplyStep:%d UnitActionStopSign(%d)\n"), pThis->getTTFName(), pThis->getRunStep(), pThis->getUnitActionStopSign());
			pThis->setRunStep(TTFUnitStep::QUIT);
			break;
		}

		switch (pThis->getRunStep()) {
		case TTFUnitStep::REFILL_WAIT:
			break;

		case TTFUnitStep::REFILL_START:
			if (CTTF_IO->doorLockControl(pThis->getTTFType(), true) == true &&
				pThis->hook.isServoOn() == true &&
				pThis->magazine.isServoOn() == true)
			{
				pThis->setRunStep(TTFUnitStep::REFILL_PALLET_IN);
			}
			else {
				Err = TTF_DOOR_LOCK_TIMEOUT(pThis->getTTFType());
				strMsg.Format(_T("refillUnit %s doorLock Failed!"), (LPCTSTR)pThis->getTTFName());
				pThis->setRunStep(TTFUnitStep::QUIT);
			}
			break;

		case TTFUnitStep::REFILL_PALLET_IN:
			Err = pThis->movePalletIn();
			if (Err == NO_ERR) {
				pThis->setRunStep(TTFUnitStep::REFILL_Z_MOVE);
			}
			else {
				pThis->setRunStep(TTFUnitStep::QUIT);
			}
			break;

		case TTFUnitStep::REFILL_Z_MOVE:
			Err = pThis->moveMagazine(stanbyPalletNum, false);
			if (Err == NO_ERR) {
				pThis->setRunStep(TTFUnitStep::REFILL_DOOR_OPEN);
			}
			else {
				pThis->setRunStep(TTFUnitStep::QUIT);
			}
			break;

		case TTFUnitStep::REFILL_DOOR_OPEN:
			if (CTTF_IO->doorLockControl(pThis->getTTFType(), false) == true){
				
			}
			else {
				Err = TTF_DOOR_UNLOCK_TIMEOUT(pThis->getTTFType());
				strMsg.Format(_T("refillUnit %s doorUnLock Failed!"), (LPCTSTR)pThis->getTTFName());
			}
			pThis->setRunStep(TTFUnitStep::QUIT);
			break;

		case TTFUnitStep::QUIT:
			bLoop = false;
			break;

		default:
			break;
		}

		if (bLoop == false)
		{
			break;
		}

		ThreadSleep(THREAD_TWIN_TRAY_FEEDER_READTIME);
	}

	if (Err != NO_ERR) {
		CTTF_IO->sendAlarmForTTF(pThis->getTTFType(), Err, strMsg, false);
	}

	TRACE(_T("[PWR][NEW TTF] refillUnit %d task(0x%X) LastStep(%d) Quit\n"), pThis->getTTFType(), pThis->getTaskId(), pThis->getRunStep());
	pThis->setUnitRunMode(UnitRunMode::TTF_MANUAL_RUN);
	pThis->setUnitActionStopSign(false);
	pThis->SetStart(false);
	pThis->SetEnd(true);
	return 0;
}

long TwinTrayFeederUnit::movePalletIn() {
	long Err = NO_ERR;
	CString strMsg = _T("");
	const int currPalletNum = isPalletNumValid(getCurrPalletNum()) == true ? getCurrPalletNum() : getLastOrderPalletNum();
	const double diffPosMargin = TTF_AXIS_INPOSITION;
	const double diffPosMaxMargin = 1.5;
	bool isPrevPalletExist = false;
	
	if (GetGlobalStatusError() == true) {
		TRACE(_T("[PWR] %s movePalletIn GetGlobalStatusError(%d)\n"), getTTFName(), GetGlobalStatusError());
		return STOP_NOW;
	}

	if (GetMachineState() == STATE_STOPNOW) {
		TRACE(_T("[PWR] %s movePalletIn GetMachineState(%d)\n"), getTTFName(), GetMachineState());
		return STOP_NOW;
	}

	if (CTTF_IO->isYClampPositionAll_SensorOn(getTTFType()) == true) {
		/*
		* (이미 Clamp 센서 감지 상태)
		* 위치 검사 >> 보정
		* (targetHookPos에서 약간 뒤로 뺀 Pos가 Default임)
		*/
		const double currHookPos = hook.getServoPosition();
		const double targetHookPos = getHookStanbyPos();
		const double diffPos = fabs(currHookPos - targetHookPos);
		if (diffPos > diffPosMargin) {
			Err = moveHook(currPalletNum, true);
		}
		if (Err != NO_ERR) {
			TRACE(_T("[PWR][NEW TTF] %s movePalletIn Err, YClampPosition Sensor : On, diffPos : %.2f, diffPosMargin : %.2f"), 
				getTTFName(), diffPos, diffPosMargin);
		}
		return Err;
	}

	if (gcPowerLog->IsShowMotionLog() == true) {
		TRACE(_T("[PWR][NEW TTF] %s movePalletIn Start"), getTTFName(), (LPCTSTR)getTTFName());
	}

	if (CTTF_IO->isAnyYPalletCheck_SensorOn(getTTFType()) == true) {
		/*
		* (팔레트가 레일 위에 있는 상황)
		* 1. 현재 팔레트 번호의 유효성 확인이 먼저
		* 2. 위치 검사에서 너무 큰차이가 난다면 Alarm
		* 3. 작은 차이는 보정 동작
		*/
		isPrevPalletExist = true;

		if (isPalletNumValid(currPalletNum) == false) {
			/*
			* 저장이 안된 Pallet가 hook 레일상에 존재 >> 에러 상황
			*/
			TRACE(_T("[PWR][NEW TTF] %s movePalletIn Err!, Invalid Pallet Exist!"), (LPCTSTR)getTTFName());
			Err = TTF_PALLET_EXIST(getTTFType());
			strMsg.Format(_T("%s Invalid Pallet Exist!"), (LPCTSTR)getTTFName());
			CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
			return Err;
		}
		
		const double currMagazinePos = magazine.getServoPosition();
		const double targetMagazinePos = getMagazinePalletNumPos(currPalletNum);
		const double diffPos = fabs(currMagazinePos - targetMagazinePos);
		if (diffPos > diffPosMaxMargin) {
			/*
			* 위치검사에서 너무 큰차이가남 >> 에러 상황
			*/
			TRACE(_T("[PWR][NEW TTF] %s movePalletIn Err!, Invalid Magazine Position!"), (LPCTSTR)getTTFName());
			Err = TTF_Z_POSITION_WARNING(getTTFType());
			strMsg.Format(_T("%s Invalid Magazine Position!"), (LPCTSTR)getTTFName());
			CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
			return Err;
		}
		else if (diffPosMargin < diffPos && diffPos < diffPosMaxMargin) {
			/*
			* 위치검사에서 근소한 차이가 남 >> 보정
			*/
			if (Err == NO_ERR && getUnitActionStopSign() == false) {
				Err = moveMagazine(currPalletNum, true);
				ThreadSleep(TIME100MS);

				if (Err == NO_ERR) {
					sendToHMITTFCurrPalletNo(currPalletNum);
				}
			}
		}

	}

	/*
	* 훅 양쪽에 Pallet가 있는 상황 검사
	*/
	if(CTTF_IO->isY1PalletCheck_SensorOn(getTTFType()) == true &&
		CTTF_IO->zPalletSensorCheck(getTTFType()) == true) {
		TRACE(_T("[PWR][NEW TTF] %s movePalletIn Err!, Pallet Already Exist!"), getTTFName());
		Err = TTF_PALLET_EXIST(getTTFType());
		strMsg.Format(_T("%s Pallet Already Exist!"), (LPCTSTR)getTTFName());
		CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
		return Err;
	}

	if (Err == NO_ERR) {
		Err = moveHook(currPalletNum, true);
		ThreadSleep(TIME100MS);
	}

	if (Err == NO_ERR) {
		if (isPrevPalletExist == true &&
			CTTF_IO->isYClampPositionAll_SensorOn(getTTFType()) == true &&
			CTTF_IO->zPalletSensorCheck(getTTFType()) == true) {
			setCurrPalletNum(TTF_PALLET_NUM_DEFAULT);
		}
		else if (isPrevPalletExist == false &&
			CTTF_IO->isYClampPositionAll_SensorOn(getTTFType()) == true) {
			setCurrPalletNum(TTF_PALLET_NUM_DEFAULT);
		}
		else {
			TRACE(_T("[PWR][NEW TTF] %s movePalletIn Err!, %s Sensor: Off"), getTTFName(),
				(CTTF_IO->isYClampPositionAll_SensorOn(getTTFType())) ? _T("YClampPosition") : _T("ZPalletCheck"));
			Err = TTF_Y_POSITION_WARNING(getTTFType());
			strMsg.Format(_T("%s Y Position Waring!"), (LPCTSTR)getTTFName());
			CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
			return Err;
		}
	}

	if (gcPowerLog->IsShowMotionLog() == true) {
		TRACE(_T("[PWR][NEW TTF] movePalletIn End, Unit : %s"), getTTFName());
	}
	return Err;
}

long TwinTrayFeederUnit::movePalletOut(const int palletNum) {
	long Err = NO_ERR;
	CString strMsg = _T("");
	const int targetPalletNum = palletNum;
	const int prevPalletNum = getCurrPalletNum();
	const double diffPosMargin = TTF_AXIS_INPOSITION;

	bool hookOutPass = false;
	bool magazinePalletExist = false;


	if (GetGlobalStatusError() == true) {
		TRACE(_T("[PWR][NEW TTF] %s movePalletOut GetGlobalStatusError(%d)\n"), getTTFName(), GetGlobalStatusError());
		return STOP_NOW;
	}

	if (GetMachineState() == STATE_STOPNOW) {
		TRACE(_T("[PWR][NEW TTF] %s movePalletOut GetMachineState(%d)\n"), getTTFName(), GetMachineState());
		return STOP_NOW;
	}

	if (isPalletNumValid(targetPalletNum) == false) {
		TRACE(_T("[PWR][NEW TTF] %s movePalletOut Err!, PalletNum(%d)!"), getTTFName(), targetPalletNum);
		Err = TTF_PALLET_NUMBER_ERROR(getTTFType());
		strMsg.Format(_T("%s PalletNum Err!"), (LPCTSTR)getTTFName());
		CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
		return Err;
	}
	
	if (targetPalletNum == prevPalletNum &&
		CTTF_IO->isY1PalletCheck_SensorOn(getTTFType()) == true) {
		/*
		* (목표 Pallet가 이미 나와있는 상황)
		* 검사 >> 약간이동 >> 동작완료 >> 중단
		*/
		const double currHookPos = hook.getServoPosition();
		const double targetHookPos = getHookInOutPos(false);
		const double diffPos = fabs(currHookPos - targetHookPos);
		if (diffPos > diffPosMargin) {
			Err = moveHook(targetPalletNum, false);
		}

		if (Err == NO_ERR) {
			TRACE(_T("[PWR][NEW TTF] %s movePalletOut, PalletNum : %d, Already Done!"), getTTFName(), targetPalletNum);
		}
		else {
			TRACE(_T("[PWR][NEW TTF] %s movePalletOut Err, Move Offset Pos Falied, PalletNum : %d"), getTTFName(), targetPalletNum);
		}
		return Err;
	}

	if (gcPowerLog->IsShowMotionLog() == true) {
		TRACE(_T("[PWR][NEW TTF] %s movePalletOut Start, PalletNum : %d"), getTTFName(), targetPalletNum);
	}
	
	if (getUnitActionStopSign() == false) {
		Err = movePalletIn();
		ThreadSleep(TIME100MS);
	}

	if (Err == NO_ERR && getUnitActionStopSign() == false) {
		Err = moveMagazine(targetPalletNum, false);
		ThreadSleep(TIME100MS);

		if (Err == NO_ERR) {
			sendToHMITTFCurrPalletNo(targetPalletNum);
		}
	}

	/*
	* Pallet Out 동작전 Y 위에 Pallet 검사
	*/
	if (GetGlobalSimulationMode() == false &&
		CTTF_IO->isAnyYPalletCheck_SensorOn(getTTFType()) == true) 
	{
		TRACE(_T("[PWR][NEW TTF] %s movePalletOut Err, PaleltNum : %d"), getTTFName(), targetPalletNum);
		Err = TTF_PALLET_EXIST(getTTFType());
		strMsg.Format(_T("%s Pallet Exist!"), (LPCTSTR)getTTFName());
		CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
	}

	/*
	* Aging, RealRun 일 때 팔레트가 없다면 Out 동작은 실행안함
	*/
	if (Err == NO_ERR && getUnitActionStopSign() == false) {
		if (CTTF_IO->zPalletSensorCheck(getTTFType()) == true) {
			hookOutPass = false;
			magazinePalletExist = true;
		}
		else {
			if (getUnitRunMode() == UnitRunMode::TTF_REAL_RUN) {
				/*
				* 장비 dry런일때도 없으면 알람침
				*/
				hookOutPass = true;
				TRACE(_T("[PWR][NEW TTF] %s movePalletOut Err, PaleltNum : %d"), getTTFName(), targetPalletNum);
				Err = TTF_MAGAZINE_EMPETY(getTTFType());
				strMsg.Format(_T("%s Pallet is not Exist!"), (LPCTSTR)getTTFName());
				CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
			}
			else if (getUnitRunMode() == UnitRunMode::TTF_DRY_RUN) {
				hookOutPass = true;
			}
			else { // IO 매뉴얼 일때(집기X)
				hookOutPass = false;
			}
			magazinePalletExist = false;
		}
	}

	/*
	* Hook Out
	* 1. 팔레트가 있었는데 안 빠져 나왔으면 에러 상황
	*/
	if (Err == NO_ERR && getUnitActionStopSign() == false && hookOutPass == false) {
		Err = moveHook(targetPalletNum, false);
		ThreadSleep(TIME100MS);

		if (Err == NO_ERR) {
			if (magazinePalletExist == true &&
				CTTF_IO->isY1PalletCheck_SensorOn(getTTFType()) == true) {
				setCurrPalletNum(targetPalletNum);
			}
			else if (magazinePalletExist == true && 
				CTTF_IO->isY1PalletCheck_SensorOn(getTTFType()) == false) {
				TRACE(_T("[PWR][NEW TTF] %s movePalletOut Err, PaleltNum : %d"), getTTFName(), targetPalletNum);
				Err = TTF_SUPPLY_TIMEOUT(getTTFType());
				strMsg.Format(_T("%s Pallet is not Exist!"), (LPCTSTR)getTTFName());
				CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
			}
		}
	}

	if (gcPowerLog->IsShowMotionLog() == true) {
		TRACE(_T("[PWR][NEW TTF] %s movePalletOut End, PalletNum : %d, Err(%d)"), getTTFName(), targetPalletNum, Err);
	}
	return Err;
}

long TwinTrayFeederUnit::moveHook(const int palletNum, const bool in)
{
	long Err = NO_ERR;
	CString strMsg = _T("");
	const double targetPos = getHookInOutPos(in);
	const double NonTargetPos = hook.getServoPosition();
	const double hookStanyByPos = getHookStanbyPos();
	const double ratioY = getHookSpeed(palletNum);
	const double decRatioY = 0.03;
	const double hookToStandbyPosTolerance = 10.0;
	
	const double currInterval = fabs(targetPos - NonTargetPos);
	const double hookSpringEffectInterval = TTF_HOOK_EFFECT_RANGE;
	double retTargetPos = 0.0, retRatioY = 0.0;

	const double currMagazinePos = magazine.getServoPosition();
	const double targetMagazinePos = getMagazinePalletNumPos(palletNum);
	const double diffPos = fabs(currMagazinePos - targetMagazinePos);

	/*
	* 훅 Cal 여부 Limit 걸기
	*/
	if (in == true && fabs(targetPos - hookStanyByPos) > hookSpringEffectInterval) {
		TRACE(_T("[PWR][NEW TTF] %s moveHook Cal Data Err!, targetPos : %.2f, hookStanyByPos : %.2f, hookSpringEffectInterval : %.2f"), 
			getTTFName(), targetPos, hookStanyByPos, hookToStandbyPosTolerance);
		Err = STOP_NOW;
		strMsg.Format(_T("%s Cal Data Err!"), (LPCTSTR)getTTFName());
		CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
		return Err;
	}

	/*
	* 훅 in(팔레트 존재)인 경우 + 훅 out(이미 Y_Pallet_Check1센서 감지될 정도로 레일위에 팔레트가 나와있는 상태에서 위치 재명령인 경우만 제외)인 경우 메거진 pos검사 필수
	*/
	if ((in == true && CTTF_IO->isAnyYPalletCheck_SensorOn(getTTFType()) == true) ||
		(in == false && CTTF_IO->isY1PalletCheck_SensorOn(getTTFType()) == false)) {
		if (diffPos > TTF_AXIS_INPOSITION && GetGlobalSimulationMode() == false) {
			TRACE(_T("[PWR][NEW TTF] %s movePalletIn Err!, Invalid Magazine Position!"), (LPCTSTR)getTTFName());
			Err = TTF_Z_POSITION_WARNING(getTTFType());
			strMsg.Format(_T("%s Invalid Magazine Position!"), (LPCTSTR)getTTFName());
			CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
			return Err;
		}
	}

	/*
	* 동시 명령 제한
	*/
	if (getUnitServoAction() != UnitServoAction::STOP) {
		TRACE(_T("[PWR][NEW TTF] %s moveHook Simultaneous Servo Command Limit!, UnitServoAction : %d"), getTTFName(), getUnitServoAction());
		Err = STOP_NOW;
		strMsg.Format(_T("%s Servo Command Limit!"), (LPCTSTR)getTTFName());
		CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
		return Err;
	}
	else {
		setUnitServoAction(UnitServoAction::Y_MOVE);
	}

	/*
	* 스프링 가용 범위 측정하여 2Step 기준 삼기
	*/
	if (currInterval < hookSpringEffectInterval) {
		Err = hook.movePos(targetPos, decRatioY);
	}
	else {
		retTargetPos = getHookInOutPos(true) - hookSpringEffectInterval;
		retRatioY = in ? ratioY : decRatioY;

		Err = hook.movePos(retTargetPos, retRatioY);

		if (Err == NO_ERR) {
			retRatioY = in ? decRatioY : ratioY;
			Err = hook.movePos(targetPos, retRatioY);
		}
	}

	/*
	* 훅 stanby pos(메거진 이동가능 Y pos)이동
	*/
	if (Err == NO_ERR && in == true) {
		Err = hook.movePos(hookStanyByPos, decRatioY);
	}

	setUnitServoAction(UnitServoAction::STOP);
	return Err;
}

long TwinTrayFeederUnit::moveMagazine(const int palletNum, const bool YClampSensorCheckPass) {
	long Err = NO_ERR;
	CString strMsg = _T("");
	double targetPos = TTF_MAGAZINE_POS_DEFAULT;
	double ratioZ = TTF_MAGAZINE_RATIO_DEFAULT;

	if (GetGlobalStatusError() == true) {
		TRACE(_T("[PWR][NEW TTF] %s moveMagazine GetGlobalStatusError(%d)\n"), getTTFName(), GetGlobalStatusError());
		return STOP_NOW;
	}

	if (YClampSensorCheckPass == false) {
		Err = movePalletIn();

		if (Err != NO_ERR) {
			TRACE(_T("[PWR][NEW TTF] %s moveMagazine Err!"), getTTFName());
			return Err;
		}
	}

	if (getUnitServoAction() != UnitServoAction::STOP) {
		TRACE(_T("[PWR][NEW TTF] %s moveMagazine Simultaneous Servo Command Limit!, UnitServoAction : %d"), getTTFName(), getUnitServoAction());
		Err = STOP_NOW;
		strMsg.Format(_T("%s Servo Command Limit!"), (LPCTSTR)getTTFName());
		CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
		return Err;
	}
	else {
		setUnitServoAction(UnitServoAction::Z_MOVE);
	}
	
	targetPos = getMagazinePalletNumPos(palletNum);
	ratioZ = getMagazineSpeed();
	Err = magazine.movePos(targetPos, ratioZ);

	if (Err == NO_ERR) {
		setLastOrderPalletNum(palletNum);
	}

	setUnitServoAction(UnitServoAction::STOP);
	return Err;
}

bool TwinTrayFeederUnit::checkReadyToRunTTF() {
	bool bReady = false;
	long Err = NO_ERR;
	CString strMsg = _T("");

	if (CTTF_IO->isdoorLock(getTTFType()) == false) {
		TRACE(_T("[PWR][NEW TTF] %s readyToRunTTF Err!, Door UnLock"), getTTFName());
		Err = TTF_DOOR_LOCK_TIMEOUT(getTTFType());
		strMsg.Format(_T("%s Door Lock Failed"), (LPCTSTR)getTTFName());
	}

	if (Err == NO_ERR && CTTF_IO->isPalletStopperSafety_SensorOn(getTTFType()) == true) {
		TRACE(_T("[PWR][NEW TTF] %s readyToRunTTF Err!, Pallet Stopper Safety On"), getTTFName());
		Err = TTF_PALLET_STOPPER_SAFETY_ON(getTTFType());
		strMsg.Format(_T("%s Pallet Stopper Safety On"), (LPCTSTR)getTTFName());
	}

	if (Err == NO_ERR && hook.isServoOn() == false) {
		TRACE(_T("[PWR][NEW TTF] %s readyToRunTTF Err!, Hook Servo Off"), getTTFName());
		Err = SERVO_ON_TIMEOUT(GetAxisIndexFromAliasName(hook.getServoName()));
		strMsg.Format(_T("%s Hook Servo Off"), (LPCTSTR)getTTFName());
	}

	if (Err == NO_ERR && magazine.isServoOn() == false) {
		TRACE(_T("[PWR][NEW TTF] %s readyToRunTTF Err!, Magazine Servo Off"), getTTFName());
		Err = SERVO_ON_TIMEOUT(GetAxisIndexFromAliasName(magazine.getServoName()));
		strMsg.Format(_T("%s magazine Servo Off"), (LPCTSTR)getTTFName());
	}

	if (Err == NO_ERR && stopUnitAction() == false) {
		TRACE(_T("[PWR][NEW TTF] %s readyToRunTTF Err!, Previous Action Stop TimeOut(prev:%d)"), getTTFName(), getUnitRunMode());
		Err = TTF_SUPPLY_TIMEOUT(getTTFType());
		strMsg.Format(_T("%s Previous Action Stop TimeOut"), (LPCTSTR)getTTFName());
	}

	if (Err == NO_ERR && initTorqueLimit() != NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] %s readyToRunTTF Err!, Torque Limit Set Failed"), getTTFName());
		Err = (getTTFType() == TTF1) ? MAX_TORQUE_LIMIT_TTF1_Y : MAX_TORQUE_LIMIT_TTF2_Y;
		strMsg.Format(_T("%s Torque Limit Set Failed"), (LPCTSTR)getTTFName());
	}
	
	if (Err == NO_ERR) {
		bReady = true;
		CTTF_IO->doorLEDControl(getTTFType(), false);
		CTTF_IO->towerLampControl(getTTFType(), false);
	}
	else {
		bReady = false;
		CTTF_IO->sendAlarmForTTF(getTTFType(), Err, strMsg, false);
	}
	return bReady;
}

void TwinTrayFeederUnit::stopToRunTTF() {
	CString strMsg = _T("");
	if (stopUnitAction() != true) {
		TRACE(_T("[PWR][NEW TTF] %s stopToRunTTF Err!, Previous Action Stop TimeOut(prev:%d)"), getTTFName(), getUnitRunMode());
		strMsg.Format(_T("%s Previous Action Stop TimeOut"), (LPCTSTR)getTTFName());
		CTTF_IO->sendAlarmForTTF(getTTFType(), TTF_SUPPLY_TIMEOUT(getTTFType()), strMsg, true);
	}
	else {
		CTTF_DB->saveTwinTrayFeederDBPalletNum();
		CTTF_IO->doorLEDControl(getTTFType(), true);
		CTTF_IO->towerLampControl(getTTFType(), false);
	}
	return;
}

long TwinTrayFeederUnit::initTorqueLimit()
{
	long Err = NO_ERR;
	TRACE(_T("[PWR][NEW TTF] initTorqueLimit Start\n"));

	removeTorqueLimit();
	Err = setTorqueLimit();
	if (Err != NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] initTorqueLimit Failed\n"));
		return Err;
	}
	return Err;
}

long TwinTrayFeederUnit::setTorqueLimit() {
	const long EventID_1 = (getTTFType() == TTF1) ? EVENTID_TTF1_Y_OVER_TORQUE : EVENTID_TTF2_Y_OVER_TORQUE;
	const long EventID_2 = (getTTFType() == TTF1) ? EVENTID_TTF1_Z_OVER_TORQUE : EVENTID_TTF2_Z_OVER_TORQUE;
	const double torqueLimit_1 = (getHookTorqueLimit() < 10.0) ? TTF_TORQUE_LIMIT_DEFAULT : getHookTorqueLimit();
	const double torqueLimit_2 = (getMagazineTorqueLimit() < 10.0) ? TTF_TORQUE_LIMIT_DEFAULT : getMagazineTorqueLimit();
	long Err_1 = NO_ERR, Err_2 = NO_ERR;


	if (EventID_1 < GetMaxEventControl()) {
		Err_1 = SetEventToStopByOverTorqueForTTF(EventID_1, hook.getServoName(), torqueLimit_1);
		TRACE(_T("[PWR][NEW TTF] %s Hook setTorqueLimit, EventID(%d), Torque(%.2f) \n"), getTTFName(), EventID_1, torqueLimit_1);
	}
	else {
		Err_1 = EventID_1;
	}
	if (EventID_2 < GetMaxEventControl()) {
		Err_2 = SetEventToStopByOverTorqueForTTF(EventID_2, magazine.getServoName(), torqueLimit_2);
		TRACE(_T("[PWR][NEW TTF] %s Magazine setTorqueLimit, EventID(%d), Torque(%.2f) \n"), getTTFName(), EventID_1, torqueLimit_2);
	}
	else {
		Err_2 = EventID_2;
	}

	if (Err_1 != NO_ERR || Err_2 != NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] %s setTorqueLimit Err!, EventID(%d)\n"), getTTFName(), ((Err_1 != NO_ERR) ? Err_1 : Err_2));
		return STOP_NOW;
	}
	return NO_ERR;
}

long TwinTrayFeederUnit::removeTorqueLimit() {
	const long EventID_1 = (getTTFType() == TTF1) ? EVENTID_TTF1_Y_OVER_TORQUE : EVENTID_TTF2_Y_OVER_TORQUE;
	const long EventID_2 = (getTTFType() == TTF1) ? EVENTID_TTF1_Z_OVER_TORQUE : EVENTID_TTF2_Z_OVER_TORQUE;
	long Err_1 = NO_ERR, Err_2 = NO_ERR;

	if (EventID_1 < GetMaxEventControl()) {
		Err_1 = RemoveEvent(EventID_1);
	}
	else {
		Err_1 = EventID_1;
	}
	if (EventID_2 < GetMaxEventControl()) {
		Err_2 = RemoveEvent(EventID_2);
	}
	else {
		Err_2 = EventID_2;
	}

	if (Err_1 != NO_ERR || Err_2 != NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] %s removeTorqueLimit Err!, EventID(%d)\n"), getTTFName(), ((Err_1 != NO_ERR) ? EventID_1 : EventID_2));
		return STOP_NOW;
	}
	return NO_ERR;
}

void TwinTrayFeederUnit::setUnitRefillStatus() {
	const long unitType = (getTTFType() == TTF1) ? TYPE_TTF1 : TYPE_TTF2;
	int refilled = 0;

	if (GetTTFUse() == false) {
		return;
	}

	TRACE(_T("[PWR][NEW TTF] %s setUnitRefillStatus Start\n"));
	for (long FeederNo = 1; FeederNo <= MAXFEEDERNO; ++FeederNo) {
		if (gcStep->GetFeederUse(FeederNo) == 0 || gcStep->GetSendEmpty(FeederNo) == false) {
			continue;
		}

		long FeederType = gcStep->GetFeederType(FeederNo);
		if (FeederType != unitType) {
			continue;
		}

		long PalletNo = gcStep->GetPalletNoFromFeederNo(FeederNo);
		if (isPalletNumValid(PalletNo) != true) {
			continue;
		}

		gcPowerMain->SetRefill(FeederNo, true);
		TRACE(_T("[PWR][NEW TTF] %s setUnitRefillStatus, FeederNo(%d):PalletNo(%d) refill Done\n"), getTTFName(), FeederNo, PalletNo);
		refilled++;
	}
	TRACE(_T("[PWR][NEW TTF] %s setUnitRefillStatus End, refilled Pallet Count(%d)\n"), getTTFName(), refilled);

	if (refilled > 0) {
		gcPowerMain->RefillDone();
	}
	return;
}

void TwinTrayFeederUnit::sendToHMITTFCurrPalletNo(const int palletNum) {
	CString strSendMsg;
	strSendMsg.Format(_T("%d,%d"), getTTFType() + 1, palletNum);

	SendInformation(HMI_CMD1ST_3, HMI_CMD2ND_90, HMI_CMD3RD_03, strSendMsg);

	return;
}
