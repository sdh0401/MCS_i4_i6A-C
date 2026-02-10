#pragma once

#define TTF_DEFAULT_RATIO					0.1
#define TTF_AXIS_INPOSITION					0.010					//밀리미터
#define TTF_AXIS_INPOSITION_TIME			1000					//밀리초

#define DOOR_LOCK_RETRY_COUNT				3

#define TTF_PALLET_NUM_DEFAULT				0
#define TTF_PALLET_NUM_STANBY				0
#define TTF_PALLET_NUM_MAX					50
#define TTF_PALLET_NUM_MIN					1

#define TTF_MAGAZINE_POS_DEFAULT			1.0
#define TTF_HOOK_IN_POS_DEFAULT				700.0
#define TTF_HOOK_OUT_POS_DEFAULT			10.0
#define TTF_MAGAZINE_RATIO_DEFAULT			0.2
#define TTF_HOOK_RATIO_DEFAULT				0.2

#define TTF_TORQUE_LIMIT_DEFAULT			100.0

#define TTF_PALLET_STEP						10.0

#define TTF_CLAMP_SENSOR_DETECT_OFFSET		0.1
#define TTF_HOOK_BACKWARD_OFFSET			1.0
#define TTF_HOOK_EFFECT_RANGE				60.0					//스프링 장력으로 뒤로 밀리는 거리, 천천히 뽑아야 하는 거리

class TwinTrayFeederIOControl
{
public:
	bool zPalletSensorCheck(const long TTF_Type);					//센서 기본상태가 반대
	bool isdoorLock(const long TTF_Type);							//센서 기본상태가 반대
	bool isAnyYPalletCheck_SensorOn(const long TTF_Type);
	bool isY1PalletCheck_SensorOn(const long TTF_Type);
	bool isY2PalletCheck_SensorOn(const long TTF_Type);
	bool isYClampPositionAll_SensorOn(const long TTF_Type);
	bool isYClampPosition1_SensorOn(const long TTF_Type);
	bool isYClampPosition2_SensorOn(const long TTF_Type);
	bool isYClampPosition_SensorOn_NoDelay(const long TTF_Type);
	bool isZSafety_SensorOn(const long TTF_Type);
	bool isPalletStopperSafety_SensorOn(const long TTF_Type);
	bool isStanby_ButtonOn(const long TTF_Type);

	long doorLockControlAll(const bool lock);
	bool doorLockControl(const long TTF_Type, const bool lock);

	void doorLEDControlAll(const bool on);
	void doorLEDControl(const long TTF_Type, const bool on);

	void towerLampControlAll(const bool on);
	void towerLampControl(const long TTF_Type, const bool on);

	void sendAlarmForTTF(const long TTF_Type, const long AlarmCode, const CString AlarmMsg, const bool buzzerOn);
};

extern TwinTrayFeederIOControl* CTTF_IO;