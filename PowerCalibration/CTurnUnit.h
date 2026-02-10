#pragma once
#include "GlobalDefine.h"
#include "CPowerThread.h"
#include "sqlite3.h"

typedef struct _TURNUNIT_IO {
	long IN_TRAY_EXIST;
	long IN_POCKET_DOWN;
	long IN_POCKET_UP;
	long IN_POCKET_EXIST;
	long IN_PUSHER_FORWARD;
	long IN_PUSHER_BACKWARD;

	long OUT_POCKET_DOWN;
	long OUT_POCKET_UP;
	long OUT_PUSHER_FORWARD;
} TURNUNIT_IO;


enum class TurnUnitStep {
	STOP,
	INIT_START,
	INIT_PUSHER,
	INIT_POCKET,
	INIT_CHECK_EMPTY,
	FEED_PREPARE,
	FEED_WAIT,
	FEED_END,
	FEED_CHECK,
	PUSH_TO_POCKET,
	RETURN_TO_TRAY,
	TURNING,
	READY,
	PICK_END,
	QUIT
};

class CTurnUnit : public CPowerThread {
public:
	CTurnUnit(long loc);
	~CTurnUnit();
	void Run();
	static UINT RunThread(LPVOID wParam);
	long StartTurnUnit();
	void SetStep(TurnUnitStep RunStep);
	TurnUnitStep GetStep();

	void ActionPusher(long action);
	//long CheckPusherPosition(long position, long timeFilter);
	long GetPusherPosition(ULONGLONG timeFilter);

	void ActionPocket(long action);
	//long CheckPocketPosition(long position, long timeFilter);
	long GetPocketPosition(ULONGLONG timeFilter);

	bool CheckPocketOutput(bool up);
	long GetPocketOutput();

	long GetPocketSensor(ULONGLONG timeFilter);
	long GetTraySensor(ULONGLONG timeFilter);
	CString GetStepName(TurnUnitStep RunStep);
	bool IsSafetyStep(TurnUnitStep RunStep);
	bool m_AgingMode;
	bool m_ExistSkip;
private:
	long m_Location; // 0 : left, 1 : right
	bool m_SimulationMode;
	CString m_Name;
	TURNUNIT_IO m_IO;
	TurnUnitStep m_RunStep;
	bool m_LastActionPocket;
};

extern CTurnUnit* gcTurnUnitLeft;
extern CTurnUnit* gcTurnUnitRight;

class CFuseTurnUnit {
public:
	CFuseTurnUnit(bool simulation);
	~CFuseTurnUnit();

	void SetStep(FuseTurnStep Step);

	bool UnitInitial();
	bool IsPartExist();
	void ActHoldForward();
	void ActHoldBackward();
	void ActTurnForward();
	void ActTurnBackward();

	long CheckHoldForward(ULONGLONG timeOut);
	long CheckHoldBackward(ULONGLONG timeOut);
	long CheckTurnForward(ULONGLONG timeOut);
	long CheckTurnBackward(ULONGLONG timeOut);
	long CheckPrepare(ULONGLONG timeOut);

	long ActTurning();
	long ActPrepare();
private:
	long m_In_TurnForward;
	long m_In_TurnBackward;
	long m_In_HoldForward;
	long m_In_HoldBackward;
	long m_In_Exist;

	long m_Out_TurnForward;
	long m_Out_HoldForward;

	FuseTurnStep m_Step;
	bool m_Simulation;
};
extern CFuseTurnUnit* gcFuseTurnUnit;
