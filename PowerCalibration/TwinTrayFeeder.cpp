#include "pch.h"
#include "TwinTrayFeeder.h"
#include "TwinTrayFeederDB.h"
#include "CPowerLog.h"
#include "CTokenizer.h"
#include "COriginSearch.h"
#include "CPowerIO.h"
#include "GlobalIODefine.h"
#include "GlobalDefine.h"
#include "GlobalData.h"
#include "AxisInformation.h"
#include "CStep.h"
#include "CReadJobFile.h"

#include "Trace.h"

TwinTrayFeeder* CTTF;
TwinTrayFeeder::TwinTrayFeeder() : TTFUnit{TwinTrayFeederUnit(TTF1), TwinTrayFeederUnit(TTF2)} {
	TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder start"));
	CTTF_IO = new TwinTrayFeederIOControl();
}

TwinTrayFeeder::~TwinTrayFeeder() {
}

void TwinTrayFeeder::quitMachineTTF() {
	TTFUnit[TTF1].stopToRunTTF();
	TTFUnit[TTF2].stopToRunTTF();
	CTTF_IO->doorLockControlAll(false);
	return;
}

long TwinTrayFeeder::initTTFTorqueLimitEvent() {
	long Err_1 = NO_ERR, Err_2 = NO_ERR;

	if (GetTTFUse() == true) {
		TRACE(_T("[PWR][NEW TTF] initTTFTorqueLimitEvent Start\n"));
		Err_1 = TTFUnit[TTF1].initTorqueLimit();
		Err_2 = TTFUnit[TTF2].initTorqueLimit();
	}
	if (Err_1 != NO_ERR || Err_2 != NO_ERR) {
		return STOP_NOW;
	}
	return NO_ERR;
}

TTFRunMessage TwinTrayFeeder::requestTTFPallet(long feederType, long feederNum, long palletNum) {
	TTFRunMessage Msg;
	TRACE(_T("[PWR][NEW TTF] requestTTFPallet feederType : %d, palletNum : %d !!! \n"), feederType, palletNum);

	if (feederType == TYPE_TTF1) {
		Msg = CTTF->TTFUnit[TTF1].requestTTFPallet(feederNum, palletNum);
	}
	else if (feederType == TYPE_TTF2) {
		Msg = CTTF->TTFUnit[TTF2].requestTTFPallet(feederNum, palletNum);
	}
	return Msg;
}

long TwinTrayFeeder::waitTTFPallet(long feederType, TTFRunMessage Msg) {
	long Err = NO_ERR;
	long TimeOut = TIME50000MS;
	long TTFNumber = 9999;
	ULONGLONG Time = _time_get();

	if (feederType == TYPE_TTF1) TTFNumber = TTF1;
	else if (feederType == TYPE_TTF2) TTFNumber = TTF2;
	else {
		TRACE(_T("[PWR][NEW TTF] TTF%d WaitTTFPalletSupply Wait FeederType Err(%d)\n"), TTFNumber + 1, feederType);
		Err = STOP_NOW;
		return Err;
	}

	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR][NEW TTF] TTF%d Pallet:%d Pick Wait Supply Start\n"), TTFNumber + 1, Msg.palletNum);
	}
	while (1) {
		/*
		* 작업을 완료했거나, TTF오류로 스레드가 종료되었거나
		* 장비 에러 상황이거나, 생산 종료했거나
		* 상황이면 종료
		*/
		if (TTFUnit[TTFNumber].checkTTFComplete(Msg) == true) {
			TRACE(_T("[PWR][NEW TTF] TTF%d Pallet:%d Pick Wait Supply End\n"), TTFNumber + 1, Msg.palletNum);
			return Err;
		}

		if (GetGlobalStatusError() == true) {
			TRACE(_T("[PWR][NEW TTF] TTF%d WaitTTFPalletSupply GetGlobalStatusError(%d)\n"), TTFNumber + 1, GetGlobalStatusError());
			Err = STOP_NOW;
			break;
		}

		if (GetMachineState() == STATE_STOPNOW) {
			TRACE(_T("[PWR][NEW TTF] TTF%d WaitTTFPalletSupply GetMachineState(%d)\n"), TTFNumber + 1, GetMachineState());
			Err = STOP_NOW;
			break;
		}

		if (TTFUnit[TTFNumber].IsEnd() == true) {
			ThreadSleep(TIME100MS);
			if (TTFUnit[TTFNumber].IsEnd() == true) {
				TRACE(_T("[PWR][NEW TTF] TTF%d WaitTTFPalletSupply Supply Task Shutdown!!!!\n"), TTFNumber + 1, GetMachineState());
				Err = TTF_SUPPLY_TIMEOUT(TTFNumber);
				break;
			}
		}
		ThreadSleep(TIME5MS);
	}
	return Err;
}

long TwinTrayFeeder::getTTFNextStepFeederNo(long TTFType, long StartInsertNo, bool CheckInsertEnd) {
	long MaxInsertCount = gcStep->GetMaxInsertCount();
	long Conveyor = FRONT_CONV;
	long Gantry = FRONT_GANTRY;
	long Block = 0;
	long FeederNo, NextFeederNo, FeederResult = 0;
	long StepNo = 0, InsertNo = 0, StepNo2nd = 0, PickOrder = 0, PickOrder2nd = 0;
	bool FindStep = false;
	long Result = 0;
	long PrevInsertNo = 0;

	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR][NEW TTF] TTF%d GetNextStepPalletNo Start InsertNo:%d"), TTFType == TYPE_TTF1 ? 1 : 2, StartInsertNo);
	}

	for (long InsertLoop = StartInsertNo; InsertLoop <= MAXINSERTNO; InsertLoop++) {
		FeederNo = gcStep->GetFeederNoFromLastUsed(InsertLoop);

		if (gcReadJobFile->GetPcb().UseBlockType == PCB_MAXTRIX || gcReadJobFile->GetPcb().UseBlockType == PCB_NON_MAXTRIX) {
			Block = gcReadJobFile->GetInsertInfo(InsertLoop).BlockNo;
			if (gcReadJobFile->GetBlockOrigin(Block).Use == NO_USE || gcStep->GetBlockSkipHM(Block) == BLOCK_SKIP) {
				continue;
			}
		}

		if (gcStep->GetUseFromInsertNo(InsertLoop) == 0) {
			continue;
		}

		if (CheckInsertEnd == true) {
			if (GetInsertEnd(Conveyor, Gantry, Block, InsertLoop) == INSERT_END) {
				continue;
			}
		}

		if (gcStep->GetFeederUse(FeederNo) == 0) {
			continue;
		}

		if (gcStep->GetFeederType(FeederNo) != TTFType) {
			continue;
		}

		if (gcStep->GetSendEmpty(FeederNo) == true) {
			NextFeederNo = gcStep->SearchingNextFeederNoFromOriginalFeederNo(FeederNo);
			if (NextFeederNo == 0) {
				continue;
			}

			FeederNo = NextFeederNo;
		}

		if (FindStep == false) {
			StepNo = gcStep->GetRunStepNo(InsertLoop);
			PickOrder = gcStep->GetPickOrderFromInsertNo(InsertLoop);
			FeederResult = FeederNo;
			FindStep = true;

			TRACE(_T("[PWR][NEW TTF] TTF%d NextStep:%d Insert:%d PickOrd:%d Feeder:%d"), TTFType == TYPE_TTF1 ? 1 : 2, StepNo, InsertLoop, PickOrder, FeederResult);
		}
		else {
			StepNo2nd = gcStep->GetRunStepNo(InsertLoop);
			PickOrder2nd = gcStep->GetPickOrderFromInsertNo(InsertLoop);

			if (StepNo != StepNo2nd) {
				break;
			}
			else {
				if (PickOrder > PickOrder2nd) {
					PickOrder = PickOrder2nd;
					FeederResult = FeederNo;
					TRACE(_T("[PWR][NEW TTF] TTF%d SameStep:%d Insert:%d PickOrd:%d Feeder:%d"), TTFType == TYPE_TTF1 ? 1 : 2, StepNo, InsertLoop, PickOrder, FeederResult);
				}
			}
		}
	}

	if (gcPowerLog->IsShowRunLog() == true) {
		TRACE(_T("[PWR][NEW TTF] TTF%d GetNextStepPalletNo Complete FeederNo:%d"), TTFType == TYPE_TTF1 ? 1 : 2, FeederResult);
	}
	return FeederResult;
}

void TwinTrayFeeder::checkPalletStatusBeforeRunStart() {
	CString strFunc(__func__);
	long FeederType = 0;
	long MaxPocket = 0;
	long NowPocket = 0;
	long PalletNo = 0;

	if (GetTTFUse() == false) {
		return;
	}

	for (long FeederNo = 0; FeederNo < MAXFEEDERNO; ++FeederNo) {
		if (gcStep->GetFeederUse(FeederNo) == 0) {
			continue;
		}

		FeederType = gcStep->GetFeederType(FeederNo);
		if (IsTwinTrayFeeder(FeederType) != true) {
			continue;
		}

		MaxPocket = gcStep->GetTrayMaxPocket(FeederNo);
		NowPocket = gcStep->GetTrayNowPocket(FeederNo);

		if (MaxPocket <= NowPocket) {
			gcStep->SetReadyTimeOutEmpty(FeederNo, 1);
			SendEmpty(FeederNo, EMPTY_READY_TIMEOUT, _T("Tray Pocket is out of range"));
			gcStep->SetSendEmpty(FeederNo, true);
			PalletNo = gcStep->GetPalletNoFromFeederNo(FeederNo);

			TRACE(_T("[PWR][NEW TTF] %s Empty Feeder:%d Pallet:%d Pocket Max:%d Now:%d\n"), strFunc, FeederNo, PalletNo, MaxPocket, NowPocket);
		}
	}
	return;
}

bool TwinTrayFeeder::checkTTFRefillStart(long feederType) {
	bool result = false;
	long TTFNumber = (feederType == TYPE_TTF1) ? TTF1 : TTF2;

	result = TTFUnit[TTFNumber].getRealRunRefillStartSign();
	return result;
}

CString TwinTrayFeeder::treatMessage_OffsetRequest(CString strHostMsg) {
	CString strRetMsg, strMsg = strHostMsg;
	CTokenizer* cTokenizer = new CTokenizer(strMsg, _T(","), FALSE);

	if (cTokenizer->GetCount() != 3) {
		TRACE(_T("[PWR][NEW TTF] treatMessage_OffsetRequest Err, Invalid Token Count, cTokenizer : %d "), cTokenizer->GetCount());
		strRetMsg.Format(_T("20000"));
		return strRetMsg;
	}

	long iCnt = 0, dCnt = 0, Err = NO_ERR;
	CString strValue;
	int iValue[10];
	double dValue[10];

	ZeroMemory(&iValue, sizeof(iValue));
	ZeroMemory(&dValue, sizeof(dValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		strValue = cTokenizer->GetString(i);
		if (strValue.Find(_T(".")) >= 0) {
			dValue[dCnt] = cTokenizer->GetDouble(i);
			dCnt++;
		}
		else {
			iValue[iCnt] = cTokenizer->GetInt(i);
			iCnt++;
		}
	}

	const long ttfType = (iValue[0] == 1) ? TTF1 : TTF2;
	const long target = iValue[1];
	const long teaching = iValue[2];
	CString strAxisY = _T("NON");
	CString strAxisZ = _T("NON");
	CString ttfName = _T("NON");

	if (ttfType == TTF1) {
		strAxisY = GetAxisNameByAxisIndex((unsigned)PowerAxis::TTF1_Y);
		strAxisZ = GetAxisNameByAxisIndex((unsigned)PowerAxis::TTF1_Z);
		ttfName = TTFUnit[TTF1].getTTFName();
	}
	else {
		strAxisY = GetAxisNameByAxisIndex((unsigned)PowerAxis::TTF2_Y);
		strAxisZ = GetAxisNameByAxisIndex((unsigned)PowerAxis::TTF2_Z);
		ttfName = TTFUnit[TTF2].getTTFName();
	}
	TRACE(_T("[PWR][NEW TTF] %s treatMessage_OffsetRequest, ttfType : %d, axisType : %d, requestType : %d"), ttfName, iValue[0], iValue[1], iValue[2]);

	double retDValue = 0.000;
	int retIValue = 0;
	double currPos, diffPos;
	if (teaching == 1) // only read
	{
		switch (target) {
		case 1:  // y origin
			retDValue = ReadHomePosition(strAxisY);
			break;
		case 2: // z origin
			retDValue = ReadHomePosition(strAxisZ);
			break;
		case 3: // y pull pos = 장비로 당겨놓기
			retDValue = TTFUnit[ttfType].getHookInOutPos(false);
			break;
		case 4: // y push pos = 장비에서 밀어넣기
			retDValue = TTFUnit[ttfType].getHookInOutPos(true);
			break;
		case 5: // y Stanby pos
			retDValue = TTFUnit[ttfType].getHookStanbyPos();
			break;
		case 6: // standby palletNum
			retIValue = TTFUnit[ttfType].getStanbyPalletNum();
			break;
		case 7: // Z refill pos
			retDValue = TTFUnit[ttfType].getMagazineRefillPos();
			break;
		case 8: // Y Speed
			retIValue = (int)(TTFUnit[ttfType].getHookSpeed(1) * 100);
			break;
		case 9: // Z Speed
			retIValue = (int)(TTFUnit[ttfType].getMagazineSpeed() * 100);
			break;
		default:
			break;
		}

		if (target == 6 || target == 8 || target == 9) {
			strRetMsg.Format(_T("%d,%d,%d,%d"), Err, iValue[0], target, retIValue);
		}
		else {
			strRetMsg.Format(_T("%d,%d,%d,%.3f"), Err, iValue[0], target, retDValue);
		}
	}
	else // teaching
	{
		if (GetRunMode() == NORMAL_MODE &&
			TTFUnit[ttfType].getUnitRunMode() == UnitRunMode::TTF_MANUAL_RUN)
		{
			switch (target) {
			case 1:  // y origin
				currPos = ReadPosition(strAxisY);
				diffPos = 0.000 - currPos;
				retDValue = ReadHomePosition(strAxisY) + diffPos;
				TRACE(_T("[PWR] %s New Origin Offset %.3f Old %.3f Diff %.3f\n"), strAxisY, retDValue, ReadHomePosition(strAxisY), diffPos);
				break;
			case 2: // z origin
				currPos = ReadPosition(strAxisZ);
				diffPos = 0.000 - currPos;
				retDValue = ReadHomePosition(strAxisZ) + diffPos;
				TRACE(_T("[PWR] %s New Origin Offset %.3f Old %.3f Diff %.3f\n"), strAxisZ, retDValue, ReadHomePosition(strAxisZ), diffPos);
				break;
			case 3: // y pull pos
				retDValue = ReadPosition(strAxisY);
				break;
			case 4: // y push pos
				retDValue = ReadPosition(strAxisY);
				break;
			case 5: // y Stanby pos
				retDValue = ReadPosition(strAxisY);
				break;
			case 7: // Z refill pos
				retDValue = ReadPosition(strAxisZ);
			}

			strRetMsg.Format(_T("%d,%d,%d,%.3f"), Err, iValue[0], target, retDValue);
		}
		else {
			strRetMsg.Format(_T("%d"), ISNOT_NORMALMODE);
		}
	}

	delete cTokenizer;
	return strRetMsg;
}

CString TwinTrayFeeder::treatMessage_OffsetSet(CString strHostMsg) {
	CString strRetMsg, strMsg = strHostMsg;
	CTokenizer* cTokenizer = new CTokenizer(strMsg, _T(","), FALSE);

	if (cTokenizer->GetCount() != 3) {
		TRACE(_T("[PWR][NEW TTF] treatMessage_OffsetSet Err, Invalid Token Count, cTokenizer : %d "), cTokenizer->GetCount());
		strRetMsg.Format(_T("20000"));
		return strRetMsg;
	}

	int Err = NO_ERR;
	long iCnt = 0, dCnt = 0;

	CString strValue;
	int iValue[10];
	double dValue[10];
	ZeroMemory(&iValue, sizeof(iValue));
	ZeroMemory(&dValue, sizeof(dValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		strValue = cTokenizer->GetString(i);
		if (strValue.Find(_T(".")) >= 0) {
			dValue[dCnt] = cTokenizer->GetDouble(i);
			dCnt++;
		}
		else {
			iValue[iCnt] = cTokenizer->GetInt(i);
			iCnt++;
		}
	}

	const long ttfType = (iValue[0] == 1) ? TTF1 : TTF2;
	const long target = iValue[1];
	int retIValue = iValue[2];
	double retDValue = dValue[0];
	CString strAxisY = _T("NON");
	CString strAxisZ = _T("NON");
	CString ttfName = _T("NON");
	if (ttfType == TTF1) {
		strAxisY = GetAxisNameByAxisIndex((unsigned)PowerAxis::TTF1_Y);
		strAxisZ = GetAxisNameByAxisIndex((unsigned)PowerAxis::TTF1_Z);
		ttfName = TTFUnit[TTF1].getTTFName();
	}
	else {
		strAxisY = GetAxisNameByAxisIndex((unsigned)PowerAxis::TTF2_Y);
		strAxisZ = GetAxisNameByAxisIndex((unsigned)PowerAxis::TTF2_Z);
		ttfName = TTFUnit[TTF2].getTTFName();
	}
	TRACE(_T("[PWR][NEW TTF] %s treatMessage_OffsetSet, ttfType : %d, axisType : %d, iValue : %d, dValue : %.3f"), 
		ttfName, iValue[0], iValue[1], iValue[2], dValue[0]);

	if (GetRunMode() == NORMAL_MODE &&
		TTFUnit[ttfType].getUnitRunMode() == UnitRunMode::TTF_MANUAL_RUN) {
		switch (target) {
		case 1:  // y origin
			WriteHomePosition(strAxisY, retDValue);
			break;
		case 2: // z origin
			WriteHomePosition(strAxisZ, retDValue);
			break;
		case 3: // y pull pos = 장비로 당겨놓기
			TTFUnit[ttfType].setHookInOutPos(false, retDValue);
			retDValue = TTFUnit[ttfType].getHookInOutPos(true);
			break;
		case 4: // y push pos = 장비에서 밀어넣기
			TTFUnit[ttfType].setHookInOutPos(true, retDValue);
			retDValue = TTFUnit[ttfType].getHookInOutPos(false);
			break;
		case 5: // y standby pos
			TTFUnit[ttfType].setHookStanbyPos(retDValue);
			retDValue = TTFUnit[ttfType].getHookStanbyPos();
			break;
		case 6: // standby palletNum
			TTFUnit[ttfType].setStanbyPalletNum(retIValue);
			retIValue = TTFUnit[ttfType].getStanbyPalletNum();
			break;
		case 7: // Z refill pos
			TTFUnit[ttfType].setMagazineRefillPos(retDValue);
			retDValue = TTFUnit[ttfType].getMagazineRefillPos();
			break;
		case 8: // Y Speed
			for (int i = TTF_PALLET_NUM_MIN; i <= TTF_PALLET_NUM_MAX; i++) {
				TTFUnit[ttfType].setHookSpeed(i, retIValue);
			}
			retIValue = (int)(TTFUnit[ttfType].getHookSpeed(1) * 100);
			break;
		case 9: // Z Speed
			TTFUnit[ttfType].setMagazineSpeed(retIValue);
			retIValue = (int)(TTFUnit[ttfType].getMagazineSpeed() * 100);
			break;
		default:
			break;
		}

		/*
		* DB 저장
		*/
		if (target == 3 || target == 4 || target == 5 ||
			target == 7 || target == 8 || target == 9) {
			CTTF_DB->saveTwinTrayFeederDB();
			CTTF_DB->loadTwinTrayFeederDB();
		}

		if (target == 6 || target == 8 || target == 9) {
			strRetMsg.Format(_T("%d,%d,%d,%d"), Err, iValue[0], target, retIValue);
		}
		else {
			strRetMsg.Format(_T("%d,%d,%d,%.3f"), Err, iValue[0], target, retDValue);
		}
	}
	else {
		strRetMsg.Format(_T("%d"), ISNOT_NORMALMODE);
	}

	delete cTokenizer;
	return strRetMsg;
}

CString TwinTrayFeeder::treatMessage_JogMove(CString strHostMsg) {
	CString strRetMsg, strMsg = strHostMsg;
	CTokenizer* cTokenizer = new CTokenizer(strMsg, _T(","), FALSE);

	if (cTokenizer->GetCount() != 5) {
		TRACE(_T("[PWR][NEW TTF] treatMessage_Jog Err, Invalid Token Count, cTokenizer : %d "), cTokenizer->GetCount());
		strRetMsg.Format(_T("20000"));
		return strRetMsg;
	}

	int Err = NO_ERR;
	long iCnt = 0, dCnt = 0;

	CString strValue;
	int iValue[10];
	double dValue[10];
	ZeroMemory(&iValue, sizeof(iValue));
	ZeroMemory(&dValue, sizeof(dValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		iValue[iCnt] = cTokenizer->GetInt(i);
		iCnt++;
	}

	const long ttfType = (iValue[1] == 1) ? TTF1 : TTF2;
	const bool isMoveHook = iValue[2] == 1 ? true : false;	// 1:hook, 2:magazine
	const bool isMovePlus = iValue[3] == 2 ? true : false;	// 1:-, 2:+
	int jogInterval = iValue[4];							// 0:0.001, 1:0.01, 2:0.1, 3:1.0, 4:10.0
	TRACE(_T("[PWR][NEW TTF] treatMessage_Jog, TTFType : %d, isMoveHook : %d, isMovePlus : %d, jogInterval : %d"), iValue[1], iValue[2], iValue[3], iValue[4]);

	switch (jogInterval) {
	case 0:
		jogInterval = 0;
		break;
	case 1:
		jogInterval = 1;
		break;
	case 2:
		jogInterval = 2;
		break;
	case 3:
		jogInterval = 3;
		break;
	case 4:
		jogInterval = 4;
		break;
	default:
		jogInterval = 1;
		break;
	}

	if (GetRunMode() == NORMAL_MODE &&
		TTFUnit[ttfType].getUnitRunMode() == UnitRunMode::TTF_MANUAL_RUN) {
		if (isMoveHook == true) {
			Err = TTFUnit[ttfType].hook.moveJog(isMovePlus, jogInterval);
		}
		else {
			if (CTTF_IO->isYClampPositionAll_SensorOn(ttfType) == true) {
				Err = TTFUnit[ttfType].magazine.moveJog(isMovePlus, jogInterval);
			}
			else {
				Err = TTF_Y_POSITION_WARNING(ttfType);
			}
		}
		strRetMsg.Format(_T("%d"), Err);
	}
	else 
	{
		strRetMsg.Format(_T("%d"), ISNOT_NORMALMODE);
	}

	delete cTokenizer;
	return strRetMsg;
}

CString TwinTrayFeeder::treatMessage_PalletNumRequest(CString strHostMsg) {
	CString strRetMsg, strMsg = strHostMsg;
	CTokenizer* cTokenizer = new CTokenizer(strMsg, _T(","), FALSE);

	if (cTokenizer->GetCount() != 1) {
		TRACE(_T("[PWR][NEW TTF] treatMessage_PalletNumRequest Err, Invalid Token Count, cTokenizer : %d "), cTokenizer->GetCount());
		strRetMsg.Format(_T("20000"));
		return strRetMsg;
	}

	long iCnt = 0, dCnt = 0;
	int iValue[10];
	ZeroMemory(&iValue, sizeof(iValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		iValue[iCnt] = cTokenizer->GetInt(i);
		iCnt++;
	}

	const long ttfType = (iValue[0] == 1) ? TTF1 : TTF2;
	int retPalletNo = 0;
	retPalletNo = TTFUnit[ttfType].getLastOrderPalletNum();

	strRetMsg.Format(_T("%d,%d"), ttfType+1, retPalletNo);
	delete cTokenizer;
	return strRetMsg;
}

CString TwinTrayFeeder::treatMessage_MagazineMove(CString strHostMsg) {
	CString strRetMsg, strMsg = strHostMsg;
	CTokenizer* cTokenizer = new CTokenizer(strMsg, _T(","), FALSE);

	if (cTokenizer->GetCount() != 2) {
		TRACE(_T("[PWR][NEW TTF] treatMessage_MagazineMove Err, Invalid Token Count, cTokenizer : %d "), cTokenizer->GetCount());
		strRetMsg.Format(_T("20000"));
		return strRetMsg;
	}

	int Err = NO_ERR;
	long iCnt = 0, dCnt = 0;

	CString strValue;
	int iValue[10];
	double dValue[10];
	ZeroMemory(&iValue, sizeof(iValue));
	ZeroMemory(&dValue, sizeof(dValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		iValue[iCnt] = cTokenizer->GetInt(i);
		iCnt++;
	}
	const long ttfType = (iValue[0] == 1) ? TTF1 : TTF2;
	const long palletNum = iValue[1];
	TRACE(_T("[PWR][NEW TTF] treatMessage_MagazineMove, TTFType : %d, palletNo : %d"), ttfType, palletNum);

	if (GetRunMode() == NORMAL_MODE &&
		TTFUnit[ttfType].getUnitRunMode() == UnitRunMode::TTF_MANUAL_RUN) {
		/*
		* 매뉴얼 동작전 DB에서 속도값 load
		*/
		CTTF_DB->loadTwinTrayFeederDBSpeed();

		Err = TTFUnit[ttfType].moveMagazine(palletNum, false);

		strRetMsg.Format(_T("%d"), Err);
	}
	else {
		strRetMsg.Format(_T("%d"), ISNOT_NORMALMODE);
	}

	delete cTokenizer;
	return strRetMsg;
}

CString TwinTrayFeeder::treatMessage_HookMove(CString strHostMsg) {
	CString strRetMsg, strMsg = strHostMsg;
	CTokenizer* cTokenizer = new CTokenizer(strMsg, _T(","), FALSE);

	if (cTokenizer->GetCount() != 3) {
		TRACE(_T("[PWR][NEW TTF] treatMessage_HookMove Err, Invalid Token Count, cTokenizer : %d "), cTokenizer->GetCount());
		strRetMsg.Format(_T("20000"));
		return strRetMsg;
	}

	int Err = NO_ERR;
	long iCnt = 0, dCnt = 0;

	CString strValue;
	int iValue[10];
	double dValue[10];
	ZeroMemory(&iValue, sizeof(iValue));
	ZeroMemory(&dValue, sizeof(dValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		iValue[iCnt] = cTokenizer->GetInt(i);
		iCnt++;
	}
	const long ttfType = (iValue[0] == 1) ? TTF1 : TTF2;	// 1:TTF1, 2:TTF2
	const int palletNo = iValue[1];
	const bool isPull = iValue[2] == 2 ? true : false;		// 1:Push, 2:Pull 
	TRACE(_T("[PWR][NEW TTF] treatMessage_HookMove, TTFType : %d, palletNum : %d, isPull: %d"), ttfType, palletNo, isPull);

	if (GetRunMode() == NORMAL_MODE &&
		TTFUnit[ttfType].getUnitRunMode() == UnitRunMode::TTF_MANUAL_RUN) {
		/*
		* 매뉴얼 동작전 DB에서 속도값 load
		*/
		CTTF_DB->loadTwinTrayFeederDBSpeed();

		/*
		* Pull = 장비로 당겨 놓기, Push = 장비에서 밀어 넣기
		*/
		if (isPull == true) {
			Err = TTFUnit[ttfType].movePalletOut(palletNo);
		}
		else
		{
			Err = TTFUnit[ttfType].movePalletIn();
		}

		strRetMsg.Format(_T("%d"), Err);
	}
	else {
		strRetMsg.Format(_T("%d"), ISNOT_NORMALMODE);
	}

	delete cTokenizer;
	return strRetMsg;
}

CString TwinTrayFeeder::treatMessage_AgingControl(CString strHostMsg) {
	CString strRetMsg, strMsg = strHostMsg;
	CTokenizer* cTokenizer = new CTokenizer(strMsg, _T(","), FALSE);

	if (cTokenizer->GetCount() != 2) {
		TRACE(_T("[PWR][NEW TTF] treatMessage_HookMove Err, Invalid Token Count, cTokenizer : %d "), cTokenizer->GetCount());
		strRetMsg.Format(_T("20000"));
		return strRetMsg;
	}

	int Err = NO_ERR;
	long iCnt = 0, dCnt = 0;

	CString strValue;
	int iValue[10];
	double dValue[10];
	ZeroMemory(&iValue, sizeof(iValue));
	ZeroMemory(&dValue, sizeof(dValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		iValue[iCnt] = cTokenizer->GetInt(i);
		iCnt++;
	}
	const long ttfType = (iValue[0] == 1) ? TTF1 : TTF2;	// 1:TTF1, 2:TTF2
	const bool isStart = (iValue[1] == 1) ? true : false;	// 1:start, 2:end 
	TRACE(_T("[PWR][NEW TTF] treatMessage_HookMove, TTFType : %d, isStart : %d"), iValue[0], iValue[1]);

	if (GetRunMode() == NORMAL_MODE &&
		(TTFUnit[ttfType].getUnitRunMode() == UnitRunMode::TTF_MANUAL_RUN ||
		 TTFUnit[ttfType].getUnitRunMode() == UnitRunMode::TTF_DRY_RUN)) {
		if (isStart == true) {
			/*
			* 매뉴얼 동작전 DB에서 속도값 load
			*/
			CTTF_DB->loadTwinTrayFeederDBSpeed();

			Err = TTFUnit[ttfType].startRun(UnitRunMode::TTF_DRY_RUN);
		}
		else {
			TTFUnit[ttfType].stopToRunTTF();
		}

		strRetMsg.Format(_T("%d"), Err);
	}
	else {
		strRetMsg.Format(_T("%d"), ISNOT_NORMALMODE);
	}

	delete cTokenizer;
	return strRetMsg;
}

