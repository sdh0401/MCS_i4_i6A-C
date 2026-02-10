#pragma once

class UnitServoControl
{
private:
	CString strAxisName;

public:
	UnitServoControl(CString _strAxis);
	~UnitServoControl();

	long movePos(const double targetPos, const double ratio);
	long movePosSkipHomingSkipLimit(const double offsetPos, const double ratio, const bool wait);

	long moveJog(const bool isPlusValue, const int speed);
	long moveJogSkipHomingSkipLimit(const double offsetPos, const double ratio, const bool wait);

	long waitServoMotion(const double targetPos);

	bool servoOn();
	bool servoOff();
	bool servoStop();

	CString getServoName();
	double getServoPosition();
	bool isTorqueLimitEventOccurred(const long eventId);
	bool isServoOn();

	void setHomeDone(const bool done);
};

