#pragma once

#include "TwinTrayFeederIOControl.h"
#include "UnitServoControl.h"
#include "TwinTrayFeederUnitDataHandle.h"

#include "CPowerThread.h"
#include <atomic>
#include <thread>


class TwinTrayFeederUnit : public TwinTrayFeederUnitDataHandle, public CPowerThread
{
private:
	std::atomic<bool> unitActionStopSign;

public:
	UnitServoControl hook;
	UnitServoControl magazine;
	TwinTrayFeederUnit(const long type);
	~TwinTrayFeederUnit();

	// =========== Ready ===========
	bool checkReadyToRunTTF();
	void stopToRunTTF();

	long initTorqueLimit();
	long setTorqueLimit();
	long removeTorqueLimit();

	// ========= Action Run =========
	long startRun(const UnitRunMode runType);
	void runTTFUnitControl(const UnitRunMode runType);
	static UINT realRunUnit(LPVOID wParam);
	static UINT homeUnit(LPVOID wParam);	//센서 추가 전
	static UINT homeUnit2(LPVOID wParam);	//센서 추가 후(현재 적용 버전)
	static UINT agingUnit(LPVOID wParam);
	static UINT refillUnit(LPVOID wParam);

	bool stopUnitAction();
	void setUnitActionStopSign(const bool stop);
	bool getUnitActionStopSign();

	// =========== Action ===========
	long movePalletIn();
	long movePalletOut(const int palletNum);
	long moveHook(const int palletNum, const bool in);
	long moveMagazine(const int palletNum, const bool YClampSensorCheckPass);

	// ==============================
	void setUnitRefillStatus();
	void sendToHMITTFCurrPalletNo(const int palletNum);
};

