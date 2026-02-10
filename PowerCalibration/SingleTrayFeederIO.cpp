#include "pch.h"
#include "SingleTrayFeederIO.h"
#include "Trace.h"
#include <typeinfo>
#include "SingleTrayFeeder.h"
#include "CPowerIO.h"
#include "GlobalIODefine.h"
#include "GlobalDefine.h"
#include "GlobalData.h"
#include "CMachineConfig.h"
#include "AxisInformation.h"

#define CLASSNAME                           SingleTrayFeederIO
#define TRACE_CLASS_AND_METHOD              TRACE("[PWR] %s::%s", typeid(CLASSNAME).name(), __func__)
#define TRACE_CLASS_AND_METHOD_AND_THIS_    TRACE("[PWR] %s::%s -> %s", typeid(CLASSNAME).name(), __func__, 

//-------------------------------------------------------------------------------------------------------------

SingleTrayFeederIO& SingleTrayFeederIO::GetInstance() {
	static CLASSNAME pThis;
	return pThis;
}

void SingleTrayFeederIO::StartMonitor() {
	TRACE_CLASS_AND_METHOD;

	if (cWinThreadPointerForMonitor == NULL) {
		cWinThreadPointerForMonitor = AfxBeginThread(SingleTrayFeederIO::monitor, (LPVOID)0);

		if (cWinThreadPointerForMonitor == NULL) {
			TRACE_CLASS_AND_METHOD_AND_THIS_"thread run failed.. returns.");
			SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeederIO StartMonitor."));
			return;
		}

		cWinThreadPointerForMonitor->m_bAutoDelete = TRUE;
	}
	else {
		TRACE_CLASS_AND_METHOD_AND_THIS_"already monitoring..");
	}

	return;
}

void SingleTrayFeederIO::stopMonitor() {
	TRACE_CLASS_AND_METHOD;

	if (cWinThreadPointerForMonitor == NULL) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"not monitoring at the moment. returns.");
		return;
	}

	setStopSign(true);
	return;
}

//-------------------------------------------------------------------------------------------------------------

SingleTrayFeederIO::SingleTrayFeederIO()
	: stfInstance(SingleTrayFeeder::GetInstance())
	, cWinThreadPointerForMonitor(NULL)
	, cWinThreadPointerForControl(NULL)
	, mutex(std::mutex())
	, monitorReady(false)
	, stopSign(false)
	, palletSafetySensorDetected(false)
	, trayDetectSensorDetected(false)
	, palletDetectSensorDetected(false)
	, upperDoorOpen(false)
	, lowerDoorOpen(false)
	, emergencySwitchOn(false)
	, blinkSet(std::set<int>()) {
	TRACE_CLASS_AND_METHOD;
}

SingleTrayFeederIO::~SingleTrayFeederIO() {
	TRACE_CLASS_AND_METHOD;
}

SingleTrayFeederIO& SingleTrayFeederIO::operator=(const SingleTrayFeederIO& ref) {
	TRACE_CLASS_AND_METHOD;
	return *this;
}

//-------------------------------------------------------------------------------------------------------------

UINT SingleTrayFeederIO::monitor(LPVOID parameter) {
	TRACE_CLASS_AND_METHOD_AND_THIS_"starts.");

	if (gcPowerIO == nullptr) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"gcPowerIO == nullptr.");
	}

	while (true) {
		if (SingleTrayFeederIO::GetInstance().getStopSign() == true) {
			TRACE_CLASS_AND_METHOD_AND_THIS_"stopSign detected while gcPowerIO == nullptr.");
			break;
		}
		if (gcPowerIO != nullptr) {
			break;
		}
		TRACE_CLASS_AND_METHOD_AND_THIS_"gcPowerIO == nullptr.");
		std::this_thread::sleep_for(std::chrono::milliseconds(1000));
	}

	long type = 0;
	long TrayDetectSensorOnOff = INON;
	if (gCMachineConfig->GetHWOptionSTFType(&type) == NO_ERR) {
		if (type == 1)
			TrayDetectSensorOnOff = INOFF;  //원래 개발장비에서는 감지시 OFF 였는데 영재 트레이피더는 안그래서 바꿈.
	}

	SingleTrayFeederIO& instance = SingleTrayFeederIO::GetInstance();
	SingleTrayFeeder& stfInstance = SingleTrayFeeder::GetInstance();

	std::this_thread::sleep_for(std::chrono::milliseconds(150));//필요한 부분.

	bool palletSafetySensorDetectedOld = gcPowerIO->di1ElapsedTime(IN_STF_PALLET_SAFETY, INOFF) < 100;
	bool trayDetectSensorDetectedOld = gcPowerIO->di1ElapsedTime(IN_STF_TRAY_DETECT, TrayDetectSensorOnOff) < 100;
	bool palletDetectSensorDetectedOld = gcPowerIO->di1ElapsedTime(IN_STF_PALLET_DETECT, INOFF) < 100;

	bool upperRefillSwitchOffOld = gcPowerIO->di1ElapsedTime(IN_STF_UPPER_REFILL, INON) < 100;
	bool standBySwitchOffOld = gcPowerIO->di1ElapsedTime(IN_STF_STANDBY, INON) < 100;
	bool lowerRefillSwitchOffOld = gcPowerIO->di1ElapsedTime(IN_STF_LOWER_REFILL, INON) < 100;

	bool upperDoorOpenOld = gcPowerIO->di1ElapsedTime(IN_STF_UPPER_DOOR_CLOSE, INON) < 100;
	bool lowerDoorOpenOld = gcPowerIO->di1ElapsedTime(IN_STF_LOWER_DOOR_CLOSE, INON) < 100;
	bool emergencySwitchOnOld = gcPowerIO->di1ElapsedTime(IN_STF_EMERGENCY, INOFF) < 100;

	instance.palletSafetySensorDetected = palletSafetySensorDetectedOld;
	instance.trayDetectSensorDetected = trayDetectSensorDetectedOld;
	instance.palletDetectSensorDetected = palletDetectSensorDetectedOld;

	instance.upperDoorOpen = upperDoorOpenOld;
	instance.lowerDoorOpen = lowerDoorOpenOld;
	instance.emergencySwitchOn = emergencySwitchOnOld;

	unsigned long long emergencyRepeatTime = 5000;//기본값 5000.
	while (true) {
		std::this_thread::sleep_for(std::chrono::milliseconds(10));

		if (SingleTrayFeederIO::GetInstance().getStopSign() == true) {
			TRACE_CLASS_AND_METHOD_AND_THIS_"stopSign detected.");
			break;
		}

		//di1ElapsedTime 함수는 NO_USE일때 0을 리턴한다. 두번째 매개변수의 상태가 아닐경우 0을 리턴한다.

		//두번째 매개변수 상태(정상상태)가 오른쪽의 milliseconds 이상 지속되어야 감지되지 않았다고(=정상이라고) 판단. false는 어렵고, true는 쉽다.

		const bool palletSafetySensorDetected = gcPowerIO->di1ElapsedTime(IN_STF_PALLET_SAFETY, INOFF) < 100;
		const bool trayDetectSensorDetected = gcPowerIO->di1ElapsedTime(IN_STF_TRAY_DETECT, TrayDetectSensorOnOff) < 100;
		const bool palletDetectSensorDetected = gcPowerIO->di1ElapsedTime(IN_STF_PALLET_DETECT, INOFF) < 100;
		const bool upperRefillSwitchOff = gcPowerIO->di1ElapsedTime(IN_STF_UPPER_REFILL, INON) < 100;
		const bool standBySwitchOff = gcPowerIO->di1ElapsedTime(IN_STF_STANDBY, INON) < 100;
		const bool lowerRefillSwitchOff = gcPowerIO->di1ElapsedTime(IN_STF_LOWER_REFILL, INON) < 100;
		const bool emergencySwitchOn = gcPowerIO->di1ElapsedTime(IN_STF_EMERGENCY, INOFF) < 100;
		const bool upperDoorOpen = gcPowerIO->di1ElapsedTime(IN_STF_UPPER_DOOR_CLOSE, INON) < 100;
		const bool lowerDoorOpen = gcPowerIO->di1ElapsedTime(IN_STF_LOWER_DOOR_CLOSE, INON) < 100;

		if (palletSafetySensorDetectedOld != palletSafetySensorDetected) {
			palletSafetySensorDetectedOld = palletSafetySensorDetected;
			instance.palletSafetySensorDetected = palletSafetySensorDetected;
		}
		if (trayDetectSensorDetectedOld != trayDetectSensorDetected) {
			trayDetectSensorDetectedOld = trayDetectSensorDetected;
			instance.trayDetectSensorDetected = trayDetectSensorDetected;
		}
		if (palletDetectSensorDetectedOld != palletDetectSensorDetected) {
			palletDetectSensorDetectedOld = palletDetectSensorDetected;
			instance.palletDetectSensorDetected = palletDetectSensorDetected;
		}
		if (upperRefillSwitchOffOld != upperRefillSwitchOff) {
			upperRefillSwitchOffOld = upperRefillSwitchOff;
			stfInstance.InputAction(IN_STF_UPPER_REFILL, upperRefillSwitchOff == false);
		}
		if (standBySwitchOffOld != standBySwitchOff) {
			standBySwitchOffOld = standBySwitchOff;
			stfInstance.InputAction(IN_STF_STANDBY, standBySwitchOff == false);
		}
		if (lowerRefillSwitchOffOld != lowerRefillSwitchOff) {
			lowerRefillSwitchOffOld = lowerRefillSwitchOff;
			stfInstance.InputAction(IN_STF_LOWER_REFILL, lowerRefillSwitchOff == false);
		}
		if (emergencySwitchOnOld != emergencySwitchOn) {
			emergencySwitchOnOld = emergencySwitchOn;
			instance.emergencySwitchOn = emergencySwitchOn;
			stfInstance.InputAction(IN_STF_EMERGENCY, emergencySwitchOn);
			if (emergencySwitchOn == false && emergencyRepeatTime != 5000) {
				emergencyRepeatTime = 5000;//카운트 초기화.
			}
		}
		else//emergencySwitchOnOld == emergencySwitchOn
		{
			//이머전시가 계속 눌려있으면 안되니깐 반복적으로 눌렸다고 알려줄 예정.
			if (emergencySwitchOn == true) {
				if (emergencyRepeatTime < gcPowerIO->di1ElapsedTime(IN_STF_EMERGENCY, INON)) {
					stfInstance.InputAction(IN_STF_EMERGENCY, emergencySwitchOn);
					emergencyRepeatTime += 5000;//5초뒤에 또 보낼거야.
				}
			}
		}
		if (upperDoorOpenOld != upperDoorOpen) {
			upperDoorOpenOld = upperDoorOpen;
			instance.upperDoorOpen = upperDoorOpen;
			if (upperDoorOpen == true && gcPowerIO->Getdo1(OUT_STF_UPPER_DOOR_LOCK) == OUTON)//이거 꼭 필요한가?
			{
				SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeederIO monitor."));
				gcPowerIO->do1(OUT_STF_UPPER_DOOR_LOCK, OUTOFF);
			}
			stfInstance.InputAction(IN_STF_UPPER_DOOR_CLOSE, upperDoorOpen == false);
		}
		if (lowerDoorOpenOld != lowerDoorOpen) {
			lowerDoorOpenOld = lowerDoorOpen;
			instance.lowerDoorOpen = lowerDoorOpen;
			if (lowerDoorOpen == true && gcPowerIO->Getdo1(OUT_STF_LOWER_DOOR_LOCK) == OUTON)//이거 꼭 필요한가?
			{
				SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeederIO monitor."));
				gcPowerIO->do1(OUT_STF_LOWER_DOOR_LOCK, OUTOFF);
			}
			stfInstance.InputAction(IN_STF_LOWER_DOOR_CLOSE, lowerDoorOpen == false);
		}

		if (instance.monitorReady == false) {
			instance.monitorReady = true;
		}
		continue;
	}
	instance.monitorReady = false;
	TRACE_CLASS_AND_METHOD_AND_THIS_"returns.");
	instance.setStopSign(false);
	instance.cWinThreadPointerForMonitor = NULL;
	return 0;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeederIO::getStopSign() {
	mutex.lock();
	const bool stopSign = this->stopSign;
	mutex.unlock();
	return stopSign;
}

void SingleTrayFeederIO::setStopSign(const bool stopSign) {
	mutex.lock();
	this->stopSign = stopSign;
	mutex.unlock();
	return;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeederIO::GetMonitorReady() const {
	return monitorReady;
}

bool SingleTrayFeederIO::GetPalletSafetySensorDetected() const {
	return palletSafetySensorDetected;
}

bool SingleTrayFeederIO::GetTrayDetectSensorDetected() const {
	return trayDetectSensorDetected;
}

bool SingleTrayFeederIO::GetPalletDetectSensorDetected() const {
	return palletDetectSensorDetected;
}

bool SingleTrayFeederIO::GetUpperDoorOpened() const {
	return upperDoorOpen;
}

bool SingleTrayFeederIO::GetLowerDoorOpened() const {
	return lowerDoorOpen;
}

bool SingleTrayFeederIO::GetEmergencySwitchOn() const {
	return emergencySwitchOn;
}

bool SingleTrayFeederIO::GetPalletPickPositionSensorOn() const {
	return gcPowerIO->di1(IN_STF_CLAMP_OPEN) == INON;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeederIO::BlinkControl(const int IONUMBER, const bool start) {
	if (start == true && cWinThreadPointerForControl == NULL) {
		cWinThreadPointerForControl = AfxBeginThread(SingleTrayFeederIO::control, (LPVOID)0);

		if (cWinThreadPointerForControl == NULL) {
			TRACE_CLASS_AND_METHOD_AND_THIS_"thread run failed.. return false.");
			SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeederIO BlinkControl."));
			return;
		}

		cWinThreadPointerForControl->m_bAutoDelete = TRUE;
	}

	mutex.lock();
	if (start == true) {
		blinkSet.insert(IONUMBER);//추가하기
	}
	else//start == false
	{
		std::set<int>::iterator findResult = blinkSet.find(IONUMBER);

		if (findResult != blinkSet.end())//찾았으면
		{
			blinkSet.erase(findResult);//지우기
		}
	}
	mutex.unlock();
	return;
}

void SingleTrayFeederIO::ClearBlinkSet() {
	mutex.lock();
	blinkSet.clear();
	mutex.unlock();
}

//-------------------------------------------------------------------------------------------------------------

UINT SingleTrayFeederIO::control(LPVOID parameter) {
	SingleTrayFeederIO& ioInstance = SingleTrayFeederIO::GetInstance();

	unsigned long long timeBefore = _time_get();
	//blink 하는 친구들의 현재상태 저장.
	bool isOn = false;

	while (true) {
		if (ioInstance.cWinThreadPointerForMonitor == NULL)//종료조건.
		{
			break;
		}

		if (_time_elapsed(timeBefore) < 500)//500ms 마다 동작.
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(90));
			continue;
		}

		timeBefore = _time_get();//갱신.

		ioInstance.mutex.lock();
		if (isOn == false)//켤차례
		{
			isOn = true;

			for (std::set<int>::iterator i = ioInstance.blinkSet.begin(); i != ioInstance.blinkSet.end(); i++) {
				gcPowerIO->do1(*i, OUTON);
			}
		}
		else//끌차례
		{
			isOn = false;
			for (std::set<int>::iterator i = ioInstance.blinkSet.begin(); i != ioInstance.blinkSet.end(); i++) {
				gcPowerIO->do1(*i, OUTOFF);
			}
		}
		ioInstance.mutex.unlock();
		continue;
	}

	ioInstance.cWinThreadPointerForControl = NULL;
	return 0;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeederIO::STFTowerLampControl(const int red, const int yellow, const int green)
/*
* Normal일떄는 노랑 항상 켜져있기.
* 생산중에는 리필 상태에 따라서 다음과같이..
* 모두 정상 : 초록?
* 한쪽만 정상 : 노랑?
* 양쪽다 비어있음 : 빨강?
* 알람 : 빨강색 깜박이기?
*
* + 감지센서 확인 동작은 해당 축 관련된 거에다가 중간중간 넣자................ IO클래스 호출하면 간단하잖아.
*
* 0 : 끄기, 1 : 켜기, 2 : 깜박이기
*/
{
	//how?
	if (red != 0 && red != 1 && red != 2) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"red is neither 0, 1 nor 2");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeederIO STFTowerLampControl."));
	}
	if (yellow != 0 && yellow != 1 && yellow != 2) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"yellow is neither 0, 1 nor 2");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeederIO STFTowerLampControl."));
	}
	if (green != 0 && green != 1 && green != 2) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"green is neither 0, 1 nor 2");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeederIO STFTowerLampControl."));
	}

	CString temp;
	temp.Format(L"red : %d, yellow : %d, green : %d (0:off, 1:on, 2:blink)", red, yellow, green);
	TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);

	if (red == 0) {
		BlinkControl(OUT_STF_TOWER_LAMP_RED, false);
		if (gcPowerIO->Getdo1(OUT_STF_TOWER_LAMP_RED) == OUTON) {
			gcPowerIO->do1(OUT_STF_TOWER_LAMP_RED, OUTOFF);
		}
	}
	else if (red == 1) {
		BlinkControl(OUT_STF_TOWER_LAMP_RED, false);
		if (gcPowerIO->Getdo1(OUT_STF_TOWER_LAMP_RED) == OUTOFF) {
			gcPowerIO->do1(OUT_STF_TOWER_LAMP_RED, OUTON);
		}
	}
	else// red == 2
	{
		if (gcPowerIO->Getdo1(OUT_STF_TOWER_LAMP_RED) == OUTON) {
			gcPowerIO->do1(OUT_STF_TOWER_LAMP_RED, OUTOFF);
		}
		BlinkControl(OUT_STF_TOWER_LAMP_RED, true);
	}

	if (yellow == 0) {
		BlinkControl(OUT_STF_TOWER_LAMP_YELLOW, false);
		if (gcPowerIO->Getdo1(OUT_STF_TOWER_LAMP_YELLOW) == OUTON) {
			gcPowerIO->do1(OUT_STF_TOWER_LAMP_YELLOW, OUTOFF);
		}
	}
	else if (yellow == 1) {
		BlinkControl(OUT_STF_TOWER_LAMP_YELLOW, false);
		if (gcPowerIO->Getdo1(OUT_STF_TOWER_LAMP_YELLOW) == OUTOFF) {
			gcPowerIO->do1(OUT_STF_TOWER_LAMP_YELLOW, OUTON);
		}
	}
	else// yellow == 2
	{
		if (gcPowerIO->Getdo1(OUT_STF_TOWER_LAMP_YELLOW) == OUTON) {
			gcPowerIO->do1(OUT_STF_TOWER_LAMP_YELLOW, OUTOFF);
		}
		BlinkControl(OUT_STF_TOWER_LAMP_YELLOW, true);
	}

	if (green == 0) {
		BlinkControl(OUT_STF_TOWER_LAMP_GREEN, false);
		if (gcPowerIO->Getdo1(OUT_STF_TOWER_LAMP_GREEN) == OUTON) {
			gcPowerIO->do1(OUT_STF_TOWER_LAMP_GREEN, OUTOFF);
		}
	}
	else if (green == 1) {
		BlinkControl(OUT_STF_TOWER_LAMP_GREEN, false);
		if (gcPowerIO->Getdo1(OUT_STF_TOWER_LAMP_GREEN) == OUTOFF) {
			gcPowerIO->do1(OUT_STF_TOWER_LAMP_GREEN, OUTON);
		}
	}
	else// green == 2
	{
		if (gcPowerIO->Getdo1(OUT_STF_TOWER_LAMP_GREEN) == OUTON) {
			gcPowerIO->do1(OUT_STF_TOWER_LAMP_GREEN, OUTOFF);
		}
		BlinkControl(OUT_STF_TOWER_LAMP_GREEN, true);
	}

	return;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeederIO::PrintIOAddress() {
	if (gcPowerIO == nullptr) {
		return;
	}
	TRACE_CLASS_AND_METHOD;

	gcPowerIO->ShowIOInfo(IN_STF_PALLET_SAFETY);
	gcPowerIO->ShowIOInfo(IN_STF_TRAY_DETECT);
	gcPowerIO->ShowIOInfo(IN_STF_PALLET_DETECT);
	gcPowerIO->ShowIOInfo(IN_STF_UPPER_REFILL);
	gcPowerIO->ShowIOInfo(IN_STF_STANDBY);
	gcPowerIO->ShowIOInfo(IN_STF_LOWER_REFILL);
	gcPowerIO->ShowIOInfo(IN_STF_EMERGENCY);
	gcPowerIO->ShowIOInfo(IN_STF_UPPER_DOOR_CLOSE);
	gcPowerIO->ShowIOInfo(IN_STF_LOWER_DOOR_CLOSE);

	gcPowerIO->ShowIOInfo(IN_STF_CLAMP_OPEN);

	gcPowerIO->ShowIOInfo(OUT_STF_TOWER_LAMP_BUZZER);
	gcPowerIO->ShowIOInfo(OUT_STF_TOWER_LAMP_RED);
	gcPowerIO->ShowIOInfo(OUT_STF_TOWER_LAMP_YELLOW);
	gcPowerIO->ShowIOInfo(OUT_STF_TOWER_LAMP_GREEN);
	gcPowerIO->ShowIOInfo(IN_STF_UPPER_REFILL_LED);
	gcPowerIO->ShowIOInfo(IN_STF_STANDBY_LED);
	gcPowerIO->ShowIOInfo(IN_STF_LOWER_REFILL_LED);
	gcPowerIO->ShowIOInfo(OUT_STF_UPPER_DOOR_LOCK);
	gcPowerIO->ShowIOInfo(OUT_STF_LOWER_DOOR_LOCK);

	TRACE_CLASS_AND_METHOD_AND_THIS_"returns.");
}

//-------------------------------------------------------------------------------------------------------------

#undef CLASSNAME
#undef TRACE_CLASS_AND_METHOD
#undef TRACE_CLASS_AND_METHOD_AND_THIS_
//end of file.