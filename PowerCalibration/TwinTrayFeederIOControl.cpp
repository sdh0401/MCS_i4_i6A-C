#include "pch.h"
#include "Trace.h"
#include "CPowerIO.h"
#include "GlobalIODefine.h"
#include "GlobalDefine.h"
#include "GlobalData.h"
#include "AxisInformation.h"

#include "TwinTrayFeederIOControl.h"
#include "TwinTrayFeederUnitDataHandle.h"
#include "TwinTrayFeeder.h"


TwinTrayFeederIOControl* CTTF_IO;
bool TwinTrayFeederIOControl::zPalletSensorCheck(const long TTF_Type) {
	bool bStatusOn = false;
	const long targetIoNo = (TTF_Type == TTF1) ? IN_TTF1_Z_PALLET_CHECK : IN_TTF2_Z_PALLET_CHECK;

	bStatusOn = InputElapsedTimeOne(targetIoNo, INOFF, TIME20MS) == true;
	if (GetGlobalSimulationMode() == true) {
		return true;
	}
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isdoorLock(const long TTF_Type) {
	bool bStatusOn = false;
	const long targetIoNo = (TTF_Type == TTF1) ? IN_TTF1_DOOR_UNLOCK : IN_TTF2_DOOR_UNLOCK;

	bStatusOn = InputElapsedTimeOne(targetIoNo, INOFF, TIME20MS) == true;
	if (GetGlobalSimulationMode() == true) {
		return true;
	}
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isAnyYPalletCheck_SensorOn(const long TTF_Type) {
	bool bStatusOn = false;
	
	bStatusOn = isY1PalletCheck_SensorOn(TTF_Type) == true || isY2PalletCheck_SensorOn(TTF_Type) == true;
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isY1PalletCheck_SensorOn(const long TTF_Type) {
	bool bStatusOn = false;
	const long targetIoNo = (TTF_Type == TTF1) ? IN_TTF1_Y_PALLET_CHECK : IN_TTF2_Y_PALLET_CHECK;

	bStatusOn = InputElapsedTimeOne(targetIoNo, INON, TIME20MS) == true;
	if (GetGlobalSimulationMode() == true) {
		return true;
	}
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isY2PalletCheck_SensorOn(const long TTF_Type) {
	bool bStatusOn = false;
	const long targetIoNo = (TTF_Type == TTF1) ? IN_TTF1_Y2_PALLET_CHECK : IN_TTF2_Y2_PALLET_CHECK;

	bStatusOn = InputElapsedTimeOne(targetIoNo, INON, TIME20MS) == true;
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isYClampPositionAll_SensorOn(const long TTF_Type) {
	bool bStatusOn = false;

	if (isYClampPosition1_SensorOn(TTF_Type) == true && isYClampPosition2_SensorOn(TTF_Type) == true)
		bStatusOn = true;
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isYClampPosition1_SensorOn(const long TTF_Type) {
	bool bStatusOn = false;
	const long targetIoNo = (TTF_Type == TTF1) ? IN_TTF1_FCLAMP_OPEN : IN_TTF2_FCLAMP_OPEN;

	bStatusOn = InputElapsedTimeOne(targetIoNo, INON, TIME20MS) == true;
	if (GetGlobalSimulationMode() == true) {
		return true;
	}
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isYClampPosition2_SensorOn(const long TTF_Type) {
	bool bStatusOn = false;
	const long targetIoNo = (TTF_Type == TTF1) ? IN_TTF1_FCLAMP_CLOSE : IN_TTF2_FCLAMP_CLOSE;

	bStatusOn = InputElapsedTimeOne(targetIoNo, INON, TIME20MS) == true;
	if (GetGlobalSimulationMode() == true) {
		return true;
	}
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isYClampPosition_SensorOn_NoDelay(const long TTF_Type) {
	bool bStatusOn = false;
	const long targetIoNo = (TTF_Type == TTF1) ? IN_TTF1_FCLAMP_OPEN : IN_TTF2_FCLAMP_OPEN;

	bStatusOn = InputOne(targetIoNo) == INON ? true : false;
	if (GetGlobalSimulationMode() == true) {
		return true;
	}
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isZSafety_SensorOn(const long TTF_Type) {
	bool bStatusOn = false;
	const long targetIoNo = (TTF_Type == TTF1) ? IN_TTF1_PALLET_SAFETY : IN_TTF2_PALLET_SAFETY;

	bStatusOn = InputElapsedTimeOne(targetIoNo, INON, TIME20MS) == true;
	if (GetGlobalSimulationMode() == true) {
		return false;
	}
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isPalletStopperSafety_SensorOn(const long TTF_Type) {
	bool bStatusOn = false;
	const long targetIoNo = (TTF_Type == TTF1) ? IN_TTF1_PALLET_LOCK : IN_TTF2_PALLET_LOCK;

	bStatusOn = InputElapsedTimeOne(targetIoNo, INON, TIME20MS) == true;
	if (GetGlobalSimulationMode() == true) {
		return false;
	}
	return bStatusOn;
}

bool TwinTrayFeederIOControl::isStanby_ButtonOn(const long TTF_Type) {
	bool bStatusOn = false;
	const long targetIoNo = (TTF_Type == TTF1) ? IN_TTF1_DOOR_BUTTON : IN_TTF2_DOOR_BUTTON;

	bStatusOn = InputElapsedTimeOne(targetIoNo, INON, TIME100MS) == true;
	return bStatusOn;
}

long TwinTrayFeederIOControl::doorLockControlAll(const bool lock) {
	long Err = NO_ERR;

	if (doorLockControl(TTF1, lock) == false) {
		if (lock == true) Err = TTF_DOOR_LOCK_TIMEOUT(TTF1);
		else Err = TTF_DOOR_UNLOCK_TIMEOUT(TTF1);
	}
	if (doorLockControl(TTF2, lock) == false) {
		if (lock == true) Err = TTF_DOOR_LOCK_TIMEOUT(TTF2);
		else Err = TTF_DOOR_UNLOCK_TIMEOUT(TTF2);
	}
	return Err;
}

bool TwinTrayFeederIOControl::doorLockControl(const long TTF_Type, const bool lock) {
	bool result = false;
	const long targetIoNo = (TTF_Type == TTF1) ? OUT_TTF1_DOOR_LOCK : OUT_TTF2_DOOR_LOCK;
	const long targetStatus = (lock == true) ? OUTON : OUTOFF;
	const int retry = DOOR_LOCK_RETRY_COUNT;

	for (int i = 0; i < retry; i++) {
		OutputOne(targetIoNo, targetStatus);

		if (lock == true && isdoorLock(TTF_Type) == true) break;
		if (lock == false && isdoorLock(TTF_Type) == false) break;
		ThreadSleep(TIME20MS);
	}

	if (lock == true && isdoorLock(TTF_Type) == true) result = true;
	if (lock == false && isdoorLock(TTF_Type) == false) result = true;

	if (result == false) {
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder doorLockControl, Unit : %s, Door %s : %s"),
			(TTF_Type == TTF1) ? _T("TTF1") : _T("TTF2"),
			(lock == true) ? _T("Lock") : _T("UnLock"),
			(result == true) ? _T("Success!") : _T("Failed!"));
	}
	return result;
}

void TwinTrayFeederIOControl::doorLEDControlAll(const bool on) {
	doorLEDControl(TTF1, on);
	doorLEDControl(TTF2, on);
	return;
}

void TwinTrayFeederIOControl::doorLEDControl(const long TTF_Type, const bool on) {
	const long targetIoNo = (TTF_Type == TTF1) ? OUT_TTF1_DOOR_LED : OUT_TTF2_DOOR_LED;
	const long targetStatus = (on == true) ? OUTON : OUTOFF;

	OutputOne(targetIoNo, targetStatus);
	return;
}

void TwinTrayFeederIOControl::towerLampControlAll(const bool on) {
	towerLampControl(TTF1, on);
	towerLampControl(TTF2, on);

	return;
}

void TwinTrayFeederIOControl::towerLampControl(const long TTF_Type, const bool on) {
	const long targetIoNo = (TTF_Type == TTF1) ? OUT_TTF1_TOWER_LAMP : OUT_TTF2_TOWER_LAMP;
	const long targetStatus = (on == true) ? OUTON : OUTOFF;

	OutputOne(targetIoNo, targetStatus);
	return;
}

void TwinTrayFeederIOControl::sendAlarmForTTF(const long TTF_Type, const long AlarmCode, const CString AlarmMsg, const bool buzzerOn) {
	/*
	* TTF를 위한 sendAlarm 
	* TowerLamp, Buzzer Control 진행
	*/
	UnitRunMode retMode = CTTF->TTFUnit[TTF_Type].getUnitRunMode();
	long TTFBuzzerTime = 10;

	if (retMode == UnitRunMode::TTF_REAL_RUN || buzzerOn == true) {
		towerLampControl(TTF_Type, true);
		BuzzerOn(TTFBuzzerTime);
	}

	SendAlarm(AlarmCode, AlarmMsg);
	return;
}
