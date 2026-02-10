#pragma once
#include "GlobalDefine.h"
//#include "Thread.h"
#include "CPowerThread.h"

class CPowerBuzzer : public CPowerThread {
public:
	CPowerBuzzer();
	~CPowerBuzzer();
	//long GetThreadID();
	void Run();
	static UINT BuzzerControl(LPVOID wParam);
	long SetBuzzerOnTime(long BuzzerOnTime);
	long GetBuzzerOnTime();
	BuzzerStep GetStep();
	void SetStep(BuzzerStep BuzzerStep);
private:
	void SetBuzzerStop(bool BuzzerStop);
	bool GetBuzzerStop();
	void BuzzerOn();
	void BuzzerOff();
	//virtual BOOL OnTask();
	//virtual BOOL OnTask(LPVOID lpv);
	//ThreadId_t m_id;
	bool m_bBuzzerStop;
	long m_BuzzerOnTime;
	long m_ShowID;
	BuzzerStep m_BuzzerStep;
};

extern CPowerBuzzer* gcPowerBuzzer;