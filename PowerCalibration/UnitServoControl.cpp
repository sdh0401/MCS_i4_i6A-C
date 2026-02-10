#include "pch.h"
#include "UnitServoControl.h"

#include "Trace.h"
#include "GlobalIODefine.h"
#include "GlobalDefine.h"
#include "GlobalData.h"
#include "CPowerGantry.h"
#include "AxisInformation.h"
#include "CPowerLog.h"
#include "Cwmx3Axis.h"

#include "TwinTrayFeederIOControl.h"


UnitServoControl::UnitServoControl(CString _strAxis) : strAxisName(_strAxis)
{
}

UnitServoControl::~UnitServoControl()
{
}

long UnitServoControl::movePos(const double targetPos, const double ratio) {
	long Err = NO_ERR;
	CString strMsg = _T("");
	const long TTFType = (strAxisName == _T("TTF1_Y") || strAxisName == _T("TTF1_Z")) ? TTF1 : TTF2;
	const bool isAxisZ = (strAxisName == _T("TTF1_Z") || strAxisName == _T("TTF2_Z")) ? true : false;
	long TTFBuzzerTime = 10;

	long torqueLimitEventID = 0;
	if (TTFType == TTF1) torqueLimitEventID = (isAxisZ == false) ? EVENTID_TTF1_Y_OVER_TORQUE : EVENTID_TTF1_Z_OVER_TORQUE;
	else torqueLimitEventID = (isAxisZ == false) ? EVENTID_TTF2_Y_OVER_TORQUE : EVENTID_TTF2_Z_OVER_TORQUE;

	if (gcPowerLog->IsShowMotionLog() == true) {
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder movePos start, srtAxis : %s, targetPos : %.2f, ratio : %.2f"), strAxisName, targetPos, ratio);
	}

	if (CTTF_IO->doorLockControl(TTFType, true) == false) {
		Err = TTF_DOOR_LOCK_TIMEOUT(TTFType);
		strMsg.Format(_T("%s doorLock Failed!"), (LPCTSTR)strAxisName);
	}

	if (CheckServoOn(strAxisName) == false) {
		Err = SERVO_ON_TIMEOUT(GetAxisIndexFromAliasName(strAxisName));
		strMsg.Format(_T("%s Servo Off"), (LPCTSTR)strAxisName);
	}

	if (isAxisZ == true && CTTF_IO->isPalletStopperSafety_SensorOn(TTFType) == true) {
		Err = TTF_Z_SAFETY_ON(TTFType);
		strMsg.Format(_T("%s Pallet Stopper Safety SensorOn!"), (LPCTSTR)strAxisName);
	}

	if (isAxisZ == true && CTTF_IO->isZSafety_SensorOn(TTFType) == true) {
		Err = TTF_Z_SAFETY_ON(TTFType);
		strMsg.Format(_T("%s Z Safety SensorOn!"), (LPCTSTR)strAxisName);
	}
	/*
	* 0813
	* 안전을 위한 재확인
	*/
	if (isAxisZ == true) {
		ThreadSleep(TIME50MS);
		if (CTTF_IO->isZSafety_SensorOn(TTFType) == true) {
			Err = TTF_Z_SAFETY_ON(TTFType);
			strMsg.Format(_T("%s Z Safety SensorOn!"), (LPCTSTR)strAxisName);
		}
	}

	if (Err != NO_ERR) {
		CTTF_IO->sendAlarmForTTF(TTFType, Err, strMsg, true);
		return Err;
	}

	const double inPos = TTF_AXIS_INPOSITION;
	const long timeOut = isAxisZ ? TIME30000MS : TIME20000MS;
	const long time = TTF_AXIS_INPOSITION_TIME;
	Err = StartPosWaitDelayedInposition(strAxisName, ratio, timeOut, targetPos, inPos, time, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder movePos Err!, srtAxis : %s, targetPos : %.2f, ratio : %.2f"), strAxisName, targetPos, ratio);

		if (isTorqueLimitEventOccurred(torqueLimitEventID) == true) {
			servoOff();
			TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder movePos Err!, Torque Limit Err, Servo Off, Axis : %s, Err : %d"), strAxisName, Err);
		}
	}

	return Err;
}

long UnitServoControl::moveJog(const bool isPlusValue, const int speed) {
	// TTF 용 jog임, 0.001, 0.01, 0.1, 1.0, 10.0 총 4종류의 간격이 있음
	long Err = NO_ERR;
	CString strMsg = _T("");
	double dblPosition = 0.0, dblDir = -1, Inpos = TTF_AXIS_INPOSITION, Ratio = 0.5;
	const long TimeOut = TIME5000MS, Ms = TIME100MS;
	const long TTFType = (strAxisName == _T("TTF1_Y") || strAxisName == _T("TTF1_Z")) ? TTF1 : TTF2;
	const bool isAxisZ = (strAxisName == _T("TTF1_Z") || strAxisName == _T("TTF2_Z")) ? true : false;

	long torqueLimitEventID = 0;
	if (TTFType == TTF1) torqueLimitEventID = (isAxisZ == false) ? EVENTID_TTF1_Y_OVER_TORQUE : EVENTID_TTF1_Z_OVER_TORQUE;
	else torqueLimitEventID = (isAxisZ == false) ? EVENTID_TTF2_Y_OVER_TORQUE : EVENTID_TTF2_Z_OVER_TORQUE;

	if (gcPowerLog->IsShowMotionLog() == true) {
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder moveJog start, srtAxis : %s, speed : %d, isPlus : %d"), strAxisName, speed, isPlusValue);
	}

	if (CTTF_IO->doorLockControl(TTFType, true) == false) {
		Err = TTF_DOOR_LOCK_TIMEOUT(TTFType);
		strMsg.Format(_T("%s doorLock Failed!"), (LPCTSTR)strAxisName);
	}

	if (CheckServoOn(strAxisName) == false) {
		Err = SERVO_ON_TIMEOUT(GetAxisIndexFromAliasName(strAxisName));
		strMsg.Format(_T("%s Servo Off"), (LPCTSTR)strAxisName);
	}

	if (isAxisZ == true && CTTF_IO->isPalletStopperSafety_SensorOn(TTFType) == true) {
		Err = TTF_Z_SAFETY_ON(TTFType);
		strMsg.Format(_T("%s Pallet Stopper Safety SensorOn!"), (LPCTSTR)strAxisName);
	}

	if (isAxisZ == true && CTTF_IO->isZSafety_SensorOn(TTFType) == true) {
		Err = TTF_Z_SAFETY_ON(TTFType);
		strMsg.Format(_T("%s Z Safety SensorOn!"), (LPCTSTR)strAxisName);
	}

	if (isAxisZ == true && CTTF_IO->isYClampPositionAll_SensorOn(TTFType) == false) {
		Err = TTF_Y_POSITION_WARNING(TTFType);
		strMsg.Format(_T("%s Y Position Waring!"), (LPCTSTR)strAxisName);
	}

	if (Err != NO_ERR) {
		CTTF_IO->sendAlarmForTTF(TTFType, Err, strMsg, true);
		return Err;
	}

	if (isPlusValue == true) // Plus
	{
		dblDir = 1;
	}
	if (speed == 4)			// 10.0
	{
		dblPosition = 10.0 * dblDir;
	}
	else if (speed == 3)	// 1.0
	{
		dblPosition = 1.0 * dblDir;
	}
	else if (speed == 2)	// 0.1
	{
		dblPosition = 0.1 * dblDir;
	}
	else if (speed == 1)	// 0.01
	{
		dblPosition = 0.01 * dblDir;
	}
	else {					// 0.001
		dblPosition = 0.001 * dblDir;
	}

	Err = StartTeachMoveWaitDelayedInposition(strAxisName, Ratio, TimeOut, dblPosition, Inpos, Ms, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder moveJog Err!, srtAxis : %s, dblPosition : %.2f"), strAxisName, dblPosition);

		if (isTorqueLimitEventOccurred(torqueLimitEventID) == true) {
			servoOff();
			TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder moveJog Err!, Torque Limit Err, Servo Off, Axis : %s, Err : %d"), strAxisName, Err);
		}
	}
	return Err;
}

long UnitServoControl::moveJogSkipHomingSkipLimit(const double offsetPos, const double ratio, const bool wait) {
	long Err = NO_ERR;
	CString strMsg = _T("");
	const long TimeOut = TIME1000MS;
	const long TTFType = (strAxisName == _T("TTF1_Y") || strAxisName == _T("TTF1_Z")) ? TTF1 : TTF2;
	const bool isAxisZ = (strAxisName == _T("TTF1_Z") || strAxisName == _T("TTF2_Z")) ? true : false;

	long torqueLimitEventID = 0;
	if (TTFType == TTF1) torqueLimitEventID = (isAxisZ == false) ? EVENTID_TTF1_Y_OVER_TORQUE : EVENTID_TTF1_Z_OVER_TORQUE;
	else torqueLimitEventID = (isAxisZ == false) ? EVENTID_TTF2_Y_OVER_TORQUE : EVENTID_TTF2_Z_OVER_TORQUE;

	TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder moveJogSkipHomingSkipLimit start, srtAxis : %s, offsetPos : %.2f, ratio : %.2f"), strAxisName, offsetPos, ratio);
	if (isAxisZ == true) {
		/*
		* Z축은 이거 쓰면 안됨
		*/
		return Err;
	}

	if (CTTF_IO->doorLockControl(TTFType, true) == false) {
		Err = TTF_DOOR_LOCK_TIMEOUT(TTFType);
		strMsg.Format(_T("%s doorLock Failed!"), (LPCTSTR)strAxisName);
	}

	if (CheckServoOn(strAxisName) == false) {
		Err = SERVO_ON_TIMEOUT(GetAxisIndexFromAliasName(strAxisName));
		strMsg.Format(_T("%s Servo Off"), (LPCTSTR)strAxisName);
	}

	if (Err != NO_ERR) {
		CTTF_IO->sendAlarmForTTF(TTFType, Err, strMsg, true);
		return Err;
	}

	Err = StartTeachMoveWaitMotionSkipLimitCheckSkipHoming(strAxisName, ratio, TimeOut, offsetPos, wait);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder moveJogSkipHomingSkipLimit Err!, srtAxis : %s, offsetPos : %.2f"), strAxisName, offsetPos);

		if (isTorqueLimitEventOccurred(torqueLimitEventID) == true) {
			servoOff();
			TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder moveJogSkipHomingSkipLimit Err!, Torque Limit Err, Servo Off, Axis : %s, Err : %d"), strAxisName, Err);
		}
	}
	return Err;
}

long UnitServoControl::movePosSkipHomingSkipLimit(const double offsetPos, const double ratio, const bool wait) {
	long Err = NO_ERR;
	CString strMsg = _T("");
	const long TTFType = (strAxisName == _T("TTF1_Y") || strAxisName == _T("TTF1_Z")) ? TTF1 : TTF2;
	const bool isAxisZ = (strAxisName == _T("TTF1_Z") || strAxisName == _T("TTF2_Z")) ? true : false;

	long torqueLimitEventID = 0;
	if (TTFType == TTF1) torqueLimitEventID = (isAxisZ == false) ? EVENTID_TTF1_Y_OVER_TORQUE : EVENTID_TTF1_Z_OVER_TORQUE;
	else torqueLimitEventID = (isAxisZ == false) ? EVENTID_TTF2_Y_OVER_TORQUE : EVENTID_TTF2_Z_OVER_TORQUE;

	TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder movePosSkipHomingSkipLimit start, srtAxis : %s, targetPos : %.2f, ratio : %.2f"), strAxisName, offsetPos, ratio);

	if (CTTF_IO->doorLockControl(TTFType, true) == false) {
		Err = TTF_DOOR_LOCK_TIMEOUT(TTFType);
		strMsg.Format(_T("%s doorLock Failed!"), (LPCTSTR)strAxisName);
	}

	if (CheckServoOn(strAxisName) == false) {
		Err = SERVO_ON_TIMEOUT(GetAxisIndexFromAliasName(strAxisName));
		strMsg.Format(_T("%s Servo Off"), (LPCTSTR)strAxisName);
	}

	if (isAxisZ == true && CTTF_IO->isPalletStopperSafety_SensorOn(TTFType) == true) {
		Err = TTF_Z_SAFETY_ON(TTFType);
		strMsg.Format(_T("%s Pallet Stopper Safety SensorOn!"), (LPCTSTR)strAxisName);
	}

	if (isAxisZ == true && CTTF_IO->isZSafety_SensorOn(TTFType) == true) {
		Err = TTF_Z_SAFETY_ON(TTFType);
		strMsg.Format(_T("%s Z Safety SensorOn!"), (LPCTSTR)strAxisName);
	}
	/*
	* 0813
	* 안전을 위한 재확인
	*/
	if (isAxisZ == true) {
		ThreadSleep(TIME50MS);
		if (CTTF_IO->isZSafety_SensorOn(TTFType) == true) {
			Err = TTF_Z_SAFETY_ON(TTFType);
			strMsg.Format(_T("%s Z Safety SensorOn!"), (LPCTSTR)strAxisName);
		}
	}

	if (Err != NO_ERR) {
		CTTF_IO->sendAlarmForTTF(TTFType, Err, strMsg, true);
		return Err;
	}

	/*
	* homing Pass, Limit check Pass
	*/
	const double inPos = TTF_AXIS_INPOSITION;
	const long timeOut = isAxisZ ? TIME30000MS : TIME20000MS;

	SetInitializeEnd(strAxisName, true);
	Err = StartPosWaitMotionSkipLimitCheck(strAxisName, ratio, timeOut, offsetPos, wait);
	SetInitializeEnd(strAxisName, false);

	if (Err != NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder movePosSkipHomingSkipLimit Err!, srtAxis : %s, offsetPos : %.2f"), strAxisName, offsetPos);

		if (isTorqueLimitEventOccurred(torqueLimitEventID) == true) {
			servoOff();
			TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder movePosSkipHomingSkipLimit Err!, Torque Limit Err, Servo Off, Axis : %s, Err : %d"), strAxisName, Err);
		}
	}

	return Err;
}

long UnitServoControl::waitServoMotion(const double targetPos) {
	const long TTFType = (strAxisName == _T("TTF1_Y") || strAxisName == _T("TTF1_Z")) ? TTF1 : TTF2;
	const bool isAxisZ = (strAxisName == _T("TTF1_Z") || strAxisName == _T("TTF2_Z")) ? true : false;
	const double inPos = TTF_AXIS_INPOSITION;
	const long timeOut = isAxisZ ? TIME30000MS : TIME20000MS;

	long Err = NO_ERR;
	Err = WaitOneMotion(strAxisName, targetPos, inPos, timeOut);
	return Err;
}

bool UnitServoControl::servoOn() {
	long Err = NO_ERR;
	bool result = false;

	Err = gServoOnWithAlarmClear(strAxisName);
	if (Err == NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] %s Servo On success!"), strAxisName);
		result = true;
	}
	else {
		TRACE(_T("[PWR][NEW TTF] %s Servo On Failed!"), strAxisName);
	}

	return result;
}

bool UnitServoControl::servoOff() {
	bool result = false;

	result = ServoOff(strAxisName);
	if (result) {
		TRACE(_T("[PWR][NEW TTF] %s Servo Z Off success!"), strAxisName);
	}
	else {
		TRACE(_T("[PWR][NEW TTF] %s Servo Z Off Failed!"), strAxisName);
	}
	return result;
}

bool UnitServoControl::servoStop() {
	long Err = NO_ERR;
	bool result = false;

	Err = StopOne(strAxisName);
	if (Err == NO_ERR) {
		TRACE(_T("[PWR][NEW TTF] %s Servo Stop Success!"), strAxisName);
		result = true;
	}
	else {
		TRACE(_T("[PWR][NEW TTF] %s Servo Stop Failed!"), strAxisName);
	}
	return result;
}

CString UnitServoControl::getServoName() {
	return strAxisName;
}

double UnitServoControl::getServoPosition() {
	double pos = ReadPosition(strAxisName);
	return pos;
}

void UnitServoControl::setHomeDone(const bool done) {
	SetInitializeEnd(strAxisName, done);
	return;
}

bool UnitServoControl::isTorqueLimitEventOccurred(const long eventId) {
	bool result = false;

	result = gcPowerGantry->GetEventAvailable(eventId);

	return result;
}

bool UnitServoControl::isServoOn() {
	bool result = false;

	result = CheckServoOn(strAxisName);
	
	return result;
}
