#include "pch.h"
#include "CRoller_IO_Control.h"
#include "CPowerCalibrationData.h"
#include "CPowerLog.h"

CRoller_IO_Control* CRollerIo;
CRoller_IO_Control::CRoller_IO_Control() {
}

CRoller_IO_Control::~CRoller_IO_Control() {
}

bool CRoller_IO_Control::isStopper_SensorOn(bool up) {
	const long targetIoNo = up ? IN_ROLLER_STOP_UP : IN_ROLLER_STOP_DOWN;

	return InputElapsedTimeOne(targetIoNo, INON, TIME20MS);
}

bool CRoller_IO_Control::isPushPlate_SensorOn(bool up) {
	const long targetIoNo = up ? IN_ROLLER_PUSH_UP : IN_ROLLER_PUSH_DOWN;

	return InputElapsedTimeOne(targetIoNo, INON, TIME20MS);
}

bool CRoller_IO_Control::isBackStopper_SensorOn(bool up) {
	const long targetIoNo = up ? IN_ROLLER_BACK_STOP_UP : IN_ROLLER_BACK_STOP_DOWN;

	return InputElapsedTimeOne(targetIoNo, INON, TIME20MS);
}

bool CRoller_IO_Control::isRoller_SensorOn(bool fwd) {
	const long targetIoNo = fwd ? IN_ROLLER_FWD : IN_ROLLER_BWD;

	return InputElapsedTimeOne(targetIoNo, INON, TIME20MS);
}

bool CRoller_IO_Control::isRollerWheel_SensorOn(bool up, int wheelNum) {
	long targetIoNo;

	switch (wheelNum) {
		case 1:
			targetIoNo = up ? IN_ROLLER1_UP : IN_ROLLER1_DOWN;
			break;
		case 2:
			targetIoNo = up ? IN_ROLLER2_UP : IN_ROLLER2_DOWN;
			break;
		case 3:
			targetIoNo = up ? IN_ROLLER3_UP : IN_ROLLER3_DOWN;
			break;
		case 4:
			targetIoNo = up ? IN_ROLLER4_UP : IN_ROLLER4_DOWN;
			break;
		default:
			return false;
	}

	return InputElapsedTimeOne(targetIoNo, INON, TIME20MS);
}

bool CRoller_IO_Control::isAllRollerWheel_SensorOn(bool up) {
	return isRollerWheel_SensorOn(up, 1) && isRollerWheel_SensorOn(up, 2) &&
		isRollerWheel_SensorOn(up, 3) && isRollerWheel_SensorOn(up, 4);
}

bool CRoller_IO_Control::isIonizer_SensorOn() {
	const long targetIoNo = IN_ROLLER_IONIZER_ON;

	return InputElapsedTimeOne(targetIoNo, INON, TIME20MS);
}

bool CRoller_IO_Control::isDoor_SensorOn(bool front) {
	const long targetIoNo = front ? IN_ROLLER_FRONT_DOOR : IN_ROLLER_REAR_DOOR;

	return InputElapsedTimeOne(targetIoNo, INON, TIME20MS);
}

bool CRoller_IO_Control::isWidthSafety_SensorOn() {
	const long targetIoNo = IN_ROLLER_WIDTH_SAFETY_ON;

	return InputElapsedTimeOne(targetIoNo, INON, TIME100MS);
}

void CRoller_IO_Control::moveStopper(bool up) {
	const long targetIoNo = up ? OUT_ROLLER_STOP_UP : OUT_ROLLER_STOP_DOWN;
	const long nonTargetIoNo = up ? OUT_ROLLER_STOP_DOWN : OUT_ROLLER_STOP_UP;
	const long targetStatus = OUTON, nonTargetStatus = OUTOFF;

	if (up == false || InputElapsedTimeOne(IN_ROLLER_WIDTH_SAFETY_ON, INON, TIME100MS) == false) {
		OutputOne(targetIoNo, targetStatus);
		OutputOne(nonTargetIoNo, nonTargetStatus);
	}
}

void CRoller_IO_Control::movePushPlate(bool up) {
	const long targetIoNo = up ? OUT_ROLLER_PUSH_UP : OUT_ROLLER_PUSH_DOWN;
	const long nonTargetIoNo = up ? OUT_ROLLER_PUSH_DOWN : OUT_ROLLER_PUSH_UP;
	const long targetStatus = OUTON, nonTargetStatus = OUTOFF;

	if (up == false || InputElapsedTimeOne(IN_ROLLER_WIDTH_SAFETY_ON, INON, TIME100MS) == false) {
		OutputOne(targetIoNo, targetStatus);
		OutputOne(nonTargetIoNo, nonTargetStatus);
	}
}

void CRoller_IO_Control::moveBackStopper(bool up) {
	const long targetIoNo = up ? OUT_ROLLER_BACK_STOP_UP : OUT_ROLLER_BACK_STOP_DOWN;
	const long nonTargetIoNo = up ? OUT_ROLLER_BACK_STOP_DOWN : OUT_ROLLER_BACK_STOP_UP;
	const long targetStatus = OUTON, nonTargetStatus = OUTOFF;

	if (up == false || InputElapsedTimeOne(IN_ROLLER_WIDTH_SAFETY_ON, INON, TIME100MS) == false) {
		OutputOne(targetIoNo, targetStatus);
		OutputOne(nonTargetIoNo, nonTargetStatus);
	}
}

void CRoller_IO_Control::moveRoller(bool fwd) {
	const long targetIoNo = fwd ? OUT_ROLLER_FWD : OUT_ROLLER_BWD;
	const long nonTargetIoNo = fwd ? OUT_ROLLER_BWD : OUT_ROLLER_FWD;
	const long targetStatus = OUTON, nonTargetStatus = OUTOFF;

	OutputOne(targetIoNo, targetStatus);
	OutputOne(nonTargetIoNo, nonTargetStatus);
}

void CRoller_IO_Control::moveRollerWheel(bool up, int wheelNum) {
	const long targetIoNo = wheelNum == 1 || wheelNum == 2 ? OUT_ROLLER1_2_DOWN : OUT_ROLLER3_4_DOWN;
	const long targetStatus = up ? OUTOFF : OUTON;

	if (up == true || InputElapsedTimeOne(IN_ROLLER_WIDTH_SAFETY_ON, INON, TIME100MS) == false) {
		OutputOne(targetIoNo, targetStatus);
	}
}

void CRoller_IO_Control::controlIonizer(bool on) {
	const long targetIoNo_Ionizer = OUT_ROLLER_IONIZER_ON;	// air
	const long targetStatus = on ? OUTON : OUTOFF;

	OutputOne(targetIoNo_Ionizer, targetStatus);
}

void CRoller_IO_Control::rollerAxisSetUp() {
	while (true) {
		if (gcPowerCalibrationData != nullptr) {
			break;
		}
		TRACE(_T("[PWR] gcPowerCalibrationData == nullptr."));
		ThreadSleep(TIME1MS);
	}
	double torqueLimit = 200.0;
	CString strAxisName = _T("ROLLCONV");
	SetTorqueLimit(strAxisName, torqueLimit);
	strAxisName = _T("ROLLBT");
	SetTorqueLimit(strAxisName, torqueLimit);
}
