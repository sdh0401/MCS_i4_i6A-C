#pragma once
#include "CPowerThread.h"

class CClinching : public CPowerThread {
public:
	CClinching();
	~CClinching();

	void SetAxisNameAll(CString strX, CString strY, CString strZ, CString strR, CString strC);
	CString GetAxisNameCliX();
	CString GetAxisNameCliY();
	CString GetAxisNameCliZ();
	CString GetAxisNameCliR();
	CString GetAxisNameCliC();

	long MoveCliXY(Point_XY pt, double Ratio);
	//long WaitCliXY(Point_XY pt, double Inpos, long TimeOut);

	long MoveCliZ(double pt, double Ratio, bool wait);
	long WaitCliZ(double pt);

	long MoveCliR(double pt, double Ratio, bool wait);
	long WaitCliR(double pt);

	long MoveCliC(double pt, double Ratio, bool wait);
	long WaitCliC(double pt);

	long MoveSafetyPosition();
	long MoveSafetyZ();
	void MessageLock();
	void MessageUnlock();
	void CommandIdLock();
	void CommandIdUnlock();

	ClinchingData ReturnInitClinchingData();
	ClinchingData GetClinchingMessage();
	void AddClinchingMessage(ClinchingData message);
	void ClearClinchingMessageList();

	void SetCompleteMessage(ClinchingData message);
	ClinchingData GetCompleteMessage();

	bool IsSameMessage(ClinchingData message1, ClinchingData message2);

	CString MakeCommandId();

	void Run();

	static UINT RunThread(LPVOID wParam);
	long StartClinching();

	void SetStandbyPosition(Point_XYRZC pt);

	long StartAction(ClinchingData message, Point_XYR compenXYR);
	long EndAction(ClinchingData message, Point_XYR compenXYR);

	double GetSafetyDistanceConveyor();
	Point_XYR GetRotateOffset(double degree);
private:
	CString m_AxisNameX;
	CString m_AxisNameY;
	CString m_AxisNameZ;
	CString m_AxisNameR;
	CString m_AxisNameC;

	HANDLE m_MessageLock;
	HANDLE m_CommandIdLock;

	long m_CommandIdSalt;

	std::deque<ClinchingData> m_MessageList;
	ClinchingData m_CompleteMessage;
	Point_XYRZC m_StandbyPosition;
};

extern CClinching* gcClinching;
