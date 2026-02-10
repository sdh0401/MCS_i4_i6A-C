#pragma once
#include "CPowerIO.h"
#include "GlobalIODefine.h"
#include "GlobalDefine.h"
#include "GlobalData.h"
#include "AxisInformation.h"
#include "DefineThreadLoopTime.h"
#include "CPowerConveyor.h"

#include <WMX3Api.h>
#include <SimuApi.h>

#include "CTokenizer.h"
#include "Trace.h"


class CRoller_IO_Control {
private:

public:
	CRoller_IO_Control();
	~CRoller_IO_Control();

	bool isStopper_SensorOn(bool up);
	bool isPushPlate_SensorOn(bool up);
	bool isBackStopper_SensorOn(bool up);
	bool isRoller_SensorOn(bool fwd);
	bool isRollerWheel_SensorOn(bool up, int wheelNum);
	bool isAllRollerWheel_SensorOn(bool up);
	bool isIonizer_SensorOn();
	bool isDoor_SensorOn(bool front);
	bool isWidthSafety_SensorOn();

	void moveStopper(bool up);
	void movePushPlate(bool up);
	void moveBackStopper(bool up);
	void moveRoller(bool fwd);
	void moveRollerWheel(bool up, int wheelNum);
	void controlIonizer(bool on);

	void rollerAxisSetUp();
};

extern CRoller_IO_Control* CRollerIo;