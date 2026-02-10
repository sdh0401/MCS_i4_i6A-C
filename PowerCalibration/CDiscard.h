#pragma once
#include "GlobalDefine.h"
class CDiscard {
public:
	CDiscard(long Gantry);
	~CDiscard();
	void SetProdRunMode(long ProdRunMode);
	long GetProdRunMode();
	double GetPickupZStandBy();
	long SetSendEmpty(long FeederNo, bool bSendEmpty);
	long GetMaxInsertOrder();
	long GetHeadNoFromInsertOrder(long insertOrd);
	long GetFdNoFromInsertOrder(long insertOrd);
	long GetVisionErrorEmpty(long FeederNo);
	long GetReadyTimeOutEmpty(long FeederNo);
	long GetReadyTimeOutEmptyByHeadNo(long HeadNo);
	long DiscardOneBeforePicking(long HeadNo, Ratio_XYRZ ratio);
	long DiscardAllBeforePicking(Ratio_XYRZ ratio);
	long DiscardOneBeforeAlignChecking(long FeederNo, long HeadNo);
	long DiscardAllBeforeAlignChecking();
	//long DiscardOneAfterAlignChecking(long FeederNo, long HeadNo);
	//long DiscardAllAfterAlignChecking();
	long DiscardOneAfterInserting(long FeederNo, long HeadNo);
	long DiscardAllAfterInserting();
	long GetVisionError(long insertOrd);
	//void PartDropLedOn(long CamTable);
	//void PartDropProcess(long CamTable);
	//long PartDropGetResult(long CamTable);
	//long PartDropCheckRear();
	void SetFeederEmptyDisplay(long FeederNo, bool set);
	bool GetFeederEmptyDisplay(long FeederNo);
	void SendDiscardStatics(long FeederNo, long HeadNo);
	long DiscardAllNormalMode(Ratio_XYRZ ratio);

private:
	long m_Gantry;
	long m_ProdRunMode;
};

extern CDiscard* gcDiscard;


class CTrayDumpBox {
public:
	CTrayDumpBox();
	~CTrayDumpBox();
	bool IsInvalidDumpNo(long DumpNo);
	bool IsInvalidPocketNo(long PocketNo);
	void SetBoxInfo(long DumpNo, DUMP_TRAY Data);
	bool GetUseDump();
	bool GetDumpNoFromZAxis(CString strZAxis, long* DumpNo);
	void SetDumpNowPocket(long DumpNo, long PocketNo);
	long GetDumpNowPocket(long DumpNo);
	long GetDumpMaxPocket(long DumpNo);
	Point_XYRZ GetDumpPosition(long DumpNo, long PocketNo);
	bool CheckDumpBoxSensor(long DumpNo, long OnOff, long time);
	void SetRefilled(long DumpNo, bool set);
	bool GetRefilled(long DumpNo);
	void ExeRefill(long DumpNo);
	void Lock();
	void Unlock();
	long CheckDumpBoxReady(CString strZAxis, Point_XYRZ* DiscardXYRZ);
	void IncreaseNowPocket(long DumpNo);

private:
	DUMP_TRAY m_dumpbox[2];
	//long m_DumpNoFromHeadFront[MAXUSEDHEADNO];
	//long m_DumpNoFromHeadRear[MAXUSEDHEADNO];
	HANDLE m_Lock;
};
extern CTrayDumpBox* gcTrayDumpBox;
