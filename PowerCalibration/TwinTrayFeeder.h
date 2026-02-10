#pragma once
#include "TwinTrayFeederIOControl.h"
#include "TwinTrayFeederUnit.h"

#include <WMX3Api.h>
#include <SimuApi.h>
#include "afxwin.h"

class TwinTrayFeeder
{
public:
	TwinTrayFeederUnit TTFUnit[2];

public:
	TwinTrayFeeder();
	~TwinTrayFeeder();
	void quitMachineTTF();
	
	/*
	* 토크 리밋 처리
	*/
	long initTTFTorqueLimitEvent();

	/*
	* 생산 명령 처리
	*/
	TTFRunMessage requestTTFPallet(long feederType, long feederNum, long palletNum);
	long waitTTFPallet(long feederType, TTFRunMessage Msg);
	long getTTFNextStepFeederNo(long ttfType, long startInsertNo, bool checkInsertEnd);
	void checkPalletStatusBeforeRunStart();
	bool checkTTFRefillStart(long feederType);

	/*
	* 메뉴얼 프로토콜 처리
	*/
	CString treatMessage_OffsetRequest(CString strHostMsg);
	CString treatMessage_OffsetSet(CString strHostMsg);
	CString treatMessage_JogMove(CString strHostMsg);
	CString treatMessage_PalletNumRequest(CString strHostMsg);
	CString treatMessage_MagazineMove(CString strHostMsg);
	CString treatMessage_HookMove(CString strHostMsg);
	CString treatMessage_AgingControl(CString strHostMsg);
};

extern TwinTrayFeeder* CTTF;