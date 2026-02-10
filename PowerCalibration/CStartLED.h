#pragma once
#include "CPowerThread.h"

class CStartLED : public CPowerThread {
public:
	CStartLED();
	~CStartLED();

	void SetCamera(int cam);
	//void SetCamChannel(int channel);
	void LED_ON_CHANNEL(int channel, int LEDValue);

	void InitReferenceGrayTable();

	long StartLEDCalibration();

	void RunSaveRefGray();
	void RunLEDCal();

	static UINT RunThreadSaveRefGray(LPVOID wParam);
	static UINT RunThreadLEDCalibration(LPVOID wParam);

private:
	int GetCamType(int cam);

private:
	int m_Cam;
	//int m_Channel;


};

extern CStartLED* gcStartLED;