#pragma once
#include "CPowerThread.h"
class CMotorPower : public CPowerThread {
public:
	CMotorPower();
	~CMotorPower();
	long WaitMotorPowerOn(long TimeOut);
	void RequesetResetButtonTwice();
	static UINT MotorPowerOn(LPVOID wParam);
	void Run();
	MotorPowerStep GetStep();
	void SetStep(MotorPowerStep MotorPowerStep);
	bool IsEmergencyClear();
	bool IsLotokeyClear();
	bool IsDoorClose();
	bool IsDoorLock();
	bool IsSafetyOn();
private:
	long m_ShowID;
	MotorPowerStep m_MotorPowerStep;
};

extern CMotorPower* gcMotorPower;