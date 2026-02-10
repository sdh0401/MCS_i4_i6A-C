#pragma once
#include "SingleTrayFeeder.h"
#include <set>

class SingleTrayFeederIO {
public:
	static SingleTrayFeederIO& GetInstance();
	void                        StartMonitor();
	void                        stopMonitor();

private:
	SingleTrayFeederIO();
	~SingleTrayFeederIO();
	SingleTrayFeederIO& operator=(const SingleTrayFeederIO& ref);

private:
	static UINT                 monitor(LPVOID parameter);

	SingleTrayFeeder& stfInstance;
	CWinThread* cWinThreadPointerForMonitor;
	CWinThread* cWinThreadPointerForControl;
	std::mutex                  mutex;
	bool                        monitorReady;

	bool                        stopSign;
	bool                        getStopSign();
	void                        setStopSign(const bool stopSign);

	bool                        palletSafetySensorDetected;
	bool                        trayDetectSensorDetected;
	bool                        palletDetectSensorDetected;

	bool                        upperDoorOpen;
	bool                        lowerDoorOpen;
	bool                        emergencySwitchOn;

public:
	bool                        GetMonitorReady()               const;
	bool                        GetPalletSafetySensorDetected() const;
	bool                        GetTrayDetectSensorDetected()   const;
	bool                        GetPalletDetectSensorDetected() const;
	bool                        GetUpperDoorOpened()            const;
	bool                        GetLowerDoorOpened()            const;
	bool                        GetEmergencySwitchOn()          const;
	bool                        GetPalletPickPositionSensorOn() const;

public:
	/// <summary>
	/// 
	/// </summary>
	/// <param name="start">true면 시작, false면 종료.</param>
	void                        BlinkControl(const int IONUMBER, const bool start);
	void                        ClearBlinkSet();

private:
	std::set<int>               blinkSet;
	static UINT                 control(LPVOID parameter);

public:
	/// <summary>
	/// 타워램프 어떻게 동작해야돼?
	/// 일단 임시로 생각한건.. 3개의 매개변수를 전달. (색깔별로)
	/// 각 매개변수는 3가지 값중 한가지를 저장. (켜기, 끄기, 깜박이기)
	/// 호출될 때 받은대로 동작하면 되겠네.
	/// </summary>
	void                        STFTowerLampControl(const int red, const int yellow, const int green);

public:
	void                        PrintIOAddress();

};

//end of file.