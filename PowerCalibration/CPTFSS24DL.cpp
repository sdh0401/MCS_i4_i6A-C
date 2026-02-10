#include "pch.h"
#include "CPTFSS24DL.h"
#include "AxisInformation.h"
#include "DefineThreadLoopTime.h"
#include "GlobalData.h"
#include "CPowerLog.h"
#include "GlobalDefine.h"
//#include "ErrorCode.h"
#include "GlobalData.h"
#include "Trace.h"
#include "LockDef.h"

using namespace std;

CPTFSS24DL* gcPTFSS24DL;
CPTFSS24DL::CPTFSS24DL() {
	m_messageSize = 7;
	m_LockCommand = CreateMutex(NULL, FALSE, NULL);
	m_ReceiveBuffer.Empty();

	//GetId(&m_id);
	SetBaudRate(PTFSS24DL_BAUDRATE);
	m_ServoEnable = false;

	m_EmptyAlarmStatusUpper = false;
	m_EmptyAlarmStatusLower = false;

	for (long i = 1; i < PTFSS24DL_MAXPALLET; i++) {
		m_EmptyPalletNow.insert({ i, false });
	}

	ClearLastRefillList();
}

CPTFSS24DL::~CPTFSS24DL() {
}

void CPTFSS24DL::SetBaudRate(int BaudRate) {
	m_BaudRate = BaudRate;
}

int CPTFSS24DL::GetBaudRate() {
	return m_BaudRate;
}

bool CPTFSS24DL::OpenPort(CString strPort, int BaudRate) {
	if (GetGlobalSimulationMode() == true) {
		return true;
	}

	if (m_SerialComm.m_bConnected == FALSE) {
		SetBaudRate(BaudRate);
		if (m_SerialComm.OpenPort(strPort, GetBaudRate(), 8, 0, 0, NULL, &CPTFSS24DL::ReadSerial) == FALSE) {
			TRACE(_T("[PWR] PTFSS24DL Fail Comm Port(%s) %dbps Open\n"), strPort, GetBaudRate());
			return false;
		}
		else {
			TRACE(_T("[PWR] PTFSS24DL Success Comm Port(%s) %dbps Open(%d)\n"), strPort, GetBaudRate(), m_SerialComm.m_bConnected);
			ThreadSleep(TIME100MS);
			return true;
		}
	}
	else {
		TRACE(_T("[PWR] PTFSS24DL Already Open.\n"));
		return true;
	}
}

void CPTFSS24DL::ClosePort() {
	m_SerialComm.ClosePort();
	TRACE(_T("[PWR] PTFSS24DL Comm Port(%s) Close\n"), m_SerialComm.m_sPortName);
}

void CPTFSS24DL::LockCommand() {
	SEM_LOCK(m_LockCommand, INFINITE);
}

void CPTFSS24DL::UnlockCommand() {
	SEM_UNLOCK(m_LockCommand);
}

void CPTFSS24DL::ReadSerial(LPVOID owner, char* pBuffer, int nRead) {
	CSerialComm* pComm = (CSerialComm*)owner;
	CString str;
	if (nRead < 999) {
		for (long Cnt = 0; Cnt < nRead; ++Cnt) {
			if (pBuffer[Cnt] == STX) {
				gcPTFSS24DL->m_ReceiveBuffer.Empty();
				str.AppendFormat(_T(" STX"));
			}
			else if (pBuffer[Cnt] == ETX) {
				if (gcPTFSS24DL->m_ReceiveBuffer.IsEmpty() == false) {
					gcPTFSS24DL->ReceiveMessageAdd(gcPTFSS24DL->m_ReceiveBuffer);
					gcPTFSS24DL->m_ReceiveBuffer.Empty();
				}

				str.AppendFormat(_T(" ETX"));

			}
			else if ('A' <= pBuffer[Cnt] && pBuffer[Cnt] <= 'Z' || '0' <= pBuffer[Cnt] && pBuffer[Cnt] <= '9') {
				gcPTFSS24DL->m_ReceiveBuffer.AppendFormat(_T("%c"), pBuffer[Cnt]);
				str.AppendFormat(_T(" %c"), pBuffer[Cnt]);
			}
		}

		//if (gcPowerLog->IsShowSerialLog() == true)
		{
			TRACE(_T("[PWR] PTFSS24DL %s ReadCount = %d(%s)\n"), pComm->m_sPortName, nRead, str);
		}
	}
}

CString CPTFSS24DL::IntToCString(long Number) {
	CString str;
	long digit100;
	long digit10;
	long digit1;

	digit100 = Number / 100;
	digit10 = (Number % 100) / 10;
	digit1 = Number % 10;

	str.Format(_T("%d%d%d"), digit100, digit10, digit1);

	return str;
}

bool CPTFSS24DL::MakeMessage(CString orgMsg, std::deque<char>* convertMessage) {
	CString strFunc(__func__);
	//if (m_messageSize != orgMsg.GetLength() + 3)
	//{
	//	TRACE(_T("[PWR] %s size error\n"), strFunc);
	//	return false;
	//}

	char* buff = new char[orgMsg.GetLength() + 1];
	memcpy(buff, (LPCSTR)CT2A(orgMsg), orgMsg.GetLength() + 1);

	long sum = 0;
	char last4 = 0;
	char last4ascii = 0;
	CString strLog;

	//for (long i = 0; i < orgMsg.GetLength(); i++)
	//{
	//	sum += buff[i];
	//}

	//last4 = 0x0000000f & sum;
	//if (last4 < 0x0A)
	//{
	//	last4ascii = last4 + 0x30;
	//}
	//else
	//{
	//	last4ascii = last4 + 0x37;
	//}

	convertMessage->clear();
	convertMessage->push_back(STX);
	for (long i = 0; i < orgMsg.GetLength(); i++) {
		convertMessage->push_back(buff[i]);
	}
	//convertMessage->push_back(last4ascii);
	convertMessage->push_back(ETX);

	if (gcPowerLog->IsShowSerialLog() == true) {
		strLog.Format(_T("[PWR] %s :"), (LPCTSTR)orgMsg);
		for (long i = 0; i <= orgMsg.GetLength() + 1; i++) {
			strLog.AppendFormat(_T(" 0x%X"), convertMessage->at(i));
		}

		TRACE(_T("%s"), strLog);
	}

	return true;
}

bool CPTFSS24DL::SendMessageToFeeder(std::deque<char> Msg) {
	char cSend[100];

	if (Msg.size() < 100) {
		for (long i = 0; i < Msg.size(); i++) {
			cSend[i] = Msg.at(i);
		}

		m_SerialComm.WriteComm(cSend, (DWORD)Msg.size());
	}
	return true;
}

bool CPTFSS24DL::MakeSend(CString orgMsg) {
	std::deque<char> convertMessage;

	if (MakeMessage(orgMsg, &convertMessage) == false) {
		return false;
	}

	if (SendMessageToFeeder(convertMessage) == false) {
		return false;
	}

	return true;
}

bool CPTFSS24DL::SendCmdCheckStatus() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();
	SendMessageSet(_T("C1000"));
	return MakeSend(_T("C1000"));
}

bool CPTFSS24DL::SendCmdPalletPull(long Pallet) {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s Pallet:%d\n"), strFunc, Pallet);

	ReceiveMessageClear();

	SendMessageSet(_T("C1001"));

	if (MakeSend(_T("C1001")) == false) {
		return false;
	}

	CString strData;
	strData.Format(_T("D1%s"), (LPCTSTR)IntToCString(Pallet));

	if (MakeSend(strData) == false) {
		return false;
	}

	return true;
}

bool CPTFSS24DL::SendCmdPalletPush() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();

	if (MakeSend(_T("C1003")) == false) {
		return false;
	}

	return true;
}

bool CPTFSS24DL::SendCmdMoveMagazine(long Pallet) {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s Pallet:%d\n"), strFunc, Pallet);

	ReceiveMessageClear();

	if (MakeSend(_T("C1002")) == false) {
		return false;
	}

	CString strData;
	strData.Format(_T("D1%s"), (LPCTSTR)IntToCString(Pallet));
	if (MakeSend(strData) == false) {
		return false;
	}

	return true;
}

bool CPTFSS24DL::SendCmdMagazine1Up() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();

	return MakeSend(_T("C1004"));
}

bool CPTFSS24DL::SendCmdMagazine1Down() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();

	return MakeSend(_T("C1005"));
}

//bool CPTFSS24DL::SendCmdHomingStart()
//{
//	if (CheckReady(true) == false || CheckReady(false) == false)
//	{
//		return false;
//	}
//
//	CString strFunc(__func__);
//	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);
//
//	ReceiveMessageClear();
//
//	return MakeSend(_T("C1006"));
//}

//bool CPTFSS24DL::SendCmdPrepareServoOff()
//{
//	return true;
//
//	CString strFunc(__func__);
//	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);
//
//	ReceiveMessageClear();
//	m_ServoEnable = false;
//
//	return MakeSend(_T("C1090"));
//}
//
//bool CPTFSS24DL::SendCmdEnableServoOn()
//{
//	return true;
//	CString strFunc(__func__);
//	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);
//
//	ReceiveMessageClear();
//	m_ServoEnable = true;
//	return MakeSend(_T("C1091"));
//}

bool CPTFSS24DL::SendCmdSetEmptyOnePallet(long Pallet) {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s Pallet:%d\n"), strFunc, Pallet);

	ReceiveMessageClear();

	if (MakeSend(_T("C1030")) == false) {
		return false;
	}

	CString strData;
	strData.Format(_T("D1%s"), (LPCTSTR)IntToCString(Pallet));
	if (MakeSend(strData) == false) {
		return false;
	}

	return true;
}

bool CPTFSS24DL::SendCmdReceiveRefillPalletStart() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();

	return MakeSend(_T("C1031"));
}

bool CPTFSS24DL::SendCmdReceiveRefillPalletStop() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();

	return MakeSend(_T("C1032"));
}

bool CPTFSS24DL::SendCmdSyncEmptyPalletPrepare() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();

	return MakeSend(_T("C1033"));
}

bool CPTFSS24DL::SendCmdSyncEmptyPalletStart(std::deque<long> PalletNo) {
	CString strFunc(__func__);
	CString strPallet;

	for (long i = 0; i < PalletNo.size(); i++) {
		strPallet.AppendFormat(_T("%d,"), PalletNo.at(i));

	}
	TRACE(_T("[PWR] PTFSS24DL Send %s Pallet:%s\n"), strFunc, strPallet);

	ReceiveMessageClear();

	if (MakeSend(_T("C1034")) == false) {
		return false;
	}

	for (long i = 0; i < PalletNo.size(); i++) {
		CString strData;
		strData.Format(_T("D1%s"), (LPCTSTR)IntToCString(PalletNo.at(i)));

		if (MakeSend(strData) == false) {
			return false;
		}
	}

	return true;
}

bool CPTFSS24DL::SendCmdSyncEmptyPalletEnd() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();

	return MakeSend(_T("C1035"));
}

bool CPTFSS24DL::SendCmdCheckRefilled(bool UpMagazine) {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();

	if (UpMagazine == true) {
		return MakeSend(_T("C1043"));
	}
	else {
		return MakeSend(_T("C1045"));
	}
}

bool CPTFSS24DL::SendCmdCheckReady(bool UpMagazine) {
	CString strFunc(__func__);

	ReceiveMessageClear();

	if (UpMagazine == true) {
		TRACE(_T("[PWR] PTFSS24DL Send %s Upper\n"), strFunc);

		return MakeSend(_T("C1049"));
	}
	else {
		TRACE(_T("[PWR] PTFSS24DL Send %s Lower\n"), strFunc);

		return MakeSend(_T("C1051"));
	}
}

bool CPTFSS24DL::SendCmdPalletMoveLock() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();

	return MakeSend(_T("C1055"));
}

bool CPTFSS24DL::SendCmdPalletMoveUnlock() {
	CString strFunc(__func__);
	TRACE(_T("[PWR] PTFSS24DL Send %s\n"), strFunc);

	ReceiveMessageClear();

	return MakeSend(_T("C1056"));
}

bool CPTFSS24DL::SendCmdMagazineEmptyAlarm(bool UpMagazine) {
	CString strFunc(__func__);

	ReceiveMessageClear();

	if (UpMagazine == true) {
		TRACE(_T("[PWR] PTFSS24DL Send %s Upper\n"), strFunc);

		return MakeSend(_T("C1041"));
	}
	else {
		TRACE(_T("[PWR] PTFSS24DL Send %s Lower\n"), strFunc);

		return MakeSend(_T("C1042"));
	}
}

bool CPTFSS24DL::SendCmdPalletInfo(long PalletNo, long Speed) {
	CString strFunc(__func__);
	ULONGLONG timeOut = TIME500MS;
	ULONGLONG time = 0;

	CString strPallet;
	CString strInfo;
	CString strName;
	long speedConvert;

	TRACE(_T("[PWR] PTFSS24DL Send %s Pallet:%d Speed:%d\n"), strFunc, PalletNo, Speed);

	if (GetGlobalSimulationMode() == true) {
		return true;
	}


	ReceiveMessageClear();

	speedConvert = ConvertSpeed(Speed);
	strPallet.Format(_T("D1%s"), (LPCTSTR)IntToCString(PalletNo + 100));

	//if (UseFloating == 1)
	//{
	//	strInfo.Format(_T("D100%d"), speedConvert); // 1단 센서 감지 시 알람
	//}
	//else
	{
		strInfo.Format(_T("D110%d"), speedConvert); // 2단 센서 감지 시 알람
	}

	strName.Format(_T("D1%s"), (LPCTSTR)IntToCString(PalletNo));

	MakeSend(_T("C1062"));
	MakeSend(strPallet);
	MakeSend(strInfo);
	MakeSend(strName);
	MakeSend(_T("C1063"));

	time = _time_get();
	while (true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(_T("S1062")) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);

				return true;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				return false;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}

void CPTFSS24DL::ReceiveMessageClear() {
	Lock();
	m_queReceiveMessage.clear();
	Unlock();
}

void CPTFSS24DL::ReceiveMessageAdd(CString message) {
	Lock();
	m_queReceiveMessage.push_back(message);
	TRACE(_T("[PWR] PTFSS24DL Comm Port(%s) Receive %s\n"), m_SerialComm.m_sPortName, message);
	Unlock();
}

long CPTFSS24DL::ReceiveMessageGetCount() {
	Lock();
	long size = (long)m_queReceiveMessage.size();
	Unlock();

	return size;
}

bool CPTFSS24DL::ReceiveMessageFind(CString message) {
	bool result = false;

	Lock();
	auto it = find(m_queReceiveMessage.begin(), m_queReceiveMessage.end(), message);
	if (it != m_queReceiveMessage.end()) {
		result = true;
	}
	Unlock();
	return result;
}

bool CPTFSS24DL::ReceiveMessageFind(CString message1, CString message2) {
	bool result = false;
	long idx1 = 0, idx2 = 0;

	Lock();

	for (idx1 = 0; idx1 < m_queReceiveMessage.size(); idx1++) {
		if (m_queReceiveMessage.at(idx1).CompareNoCase(message1) == 0) {
			idx2 = idx1 + 1;

			if (idx2 < m_queReceiveMessage.size() && m_queReceiveMessage.at(idx2).CompareNoCase(message2) == 0) {
				result = true;
				break;
			}
		}
	}

	Unlock();
	return result;
}

std::deque<CString> CPTFSS24DL::ReceiveMessageFindBetween(CString message1, CString message2) {
	bool find1 = false, find2 = false;
	std::deque<CString> betweenMessage;
	long idx1 = 0, idx2 = 0;

	Lock();

	for (idx1 = 0; idx1 < m_queReceiveMessage.size(); idx1++) {
		if (m_queReceiveMessage.at(idx1).CompareNoCase(message1) == 0) {
			find1 = true;
			break;
		}
	}

	for (idx2 = idx1 + 1; idx2 < m_queReceiveMessage.size(); idx2++) {
		if (m_queReceiveMessage.at(idx2).CompareNoCase(message2) == 0) {
			find2 = true;
			break;
		}
	}

	if (find1 == true && find2 == true) {
		for (long add = idx1 + 1; add < idx2; add++) {
			betweenMessage.push_back(m_queReceiveMessage.at(add));
		}
	}

	Unlock();
	return betweenMessage;
}

void CPTFSS24DL::SendMessageSet(CString message) {
	Lock();
	m_SendMessageLast = message;
	//TRACE(_T("[PWR] Comm Port(%s) SendMessageSet %s\n"), m_SerialComm.m_sPortName, message);
	Unlock();
}

CString CPTFSS24DL::SendMessageGetLast() {
	return m_SendMessageLast;
}

long CPTFSS24DL::CheckStatus() {
	CString strFunc(__func__);
	ULONGLONG timeOut = TIME500MS;
	ULONGLONG time = 0;
	long result = PTFSS24DL_REPLY_TIMEOUT;
	SendCmdCheckStatus();

	if (GetGlobalSimulationMode() == true) {
		return PTFSS24DL_REPLY_OK;
	}

	time = _time_get();
	while (true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(_T("S1000")) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);
				result = PTFSS24DL_REPLY_OK;
				break;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				result = PTFSS24DL_REPLY_NORMAL;
				break;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);
			result = PTFSS24DL_REPLY_TIMEOUT;
			break;
		}
		ThreadSleep(TIME1MS);
	}

	return result;
}

long CPTFSS24DL::PalletPull(long Pallet, bool wait, ULONGLONG timeOut) {
	CString strFunc(__func__);
	ULONGLONG time = 0;
	long result = PTFSS24DL_REPLY_OK;

	if (IsUpperPallet(Pallet) == true && IsEmptyAlarmNowFuture(true) == true) {
		TRACE(_T("[PWR] PTFSS24DL %s Error. Pallet:%d EmptyAlarm Upper\n"), strFunc, Pallet);

		return PTFSS24DL_REPLY_NOTREADY;
	}

	if (IsLowerPallet(Pallet) == true && IsEmptyAlarmNowFuture(false) == true) {
		TRACE(_T("[PWR] PTFSS24DL %s Error. Pallet:%d EmptyAlarm Lower\n"), strFunc, Pallet);

		return PTFSS24DL_REPLY_NOTREADY;
	}

	CString strData;
	strData.Format(_T("D1%s"), (LPCTSTR)IntToCString(Pallet));

	SendCmdPalletPull(Pallet);

	if (GetGlobalSimulationMode() == true) {
		return PTFSS24DL_REPLY_OK;
	}

	if (wait == true) {
		result = PalletPullReplyCheck(Pallet, timeOut);

		//if (result == PTFSS24DL_REPLY_DIFFERENT)
		//{
		//	SendCmdPalletPull(Pallet);
		//	result = PalletPullReplyCheck(Pallet, timeOut);
		//}
	}

	return result;
}

long CPTFSS24DL::PalletPullReplyCheck(long Pallet, ULONGLONG timeOut) {
	if (GetGlobalSimulationMode() == true) {
		return PTFSS24DL_REPLY_OK;
	}

	CString strFunc(__func__);
	CString strData;
	CString strDataTemp;
	strData.Format(_T("D1%s"), (LPCTSTR)IntToCString(Pallet));
	ULONGLONG time = _time_get();
	long result = PTFSS24DL_REPLY_TIMEOUT;
	bool findDiff = false;

	while (true) {
		if (ReceiveMessageGetCount() >= 2) {
			if (ReceiveMessageFind(_T("S1002"), strData) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);
				result = PTFSS24DL_REPLY_OK;
				break;
			}
			else {
				for (long palletTemp = 1; palletTemp <= 24; palletTemp++) {
					strDataTemp.Format(_T("D1%s"), (LPCTSTR)IntToCString(palletTemp));

					if (ReceiveMessageFind(_T("S1002"), strDataTemp) == true) {
						TRACE(_T("[PWR] PTFSS24DL %s Reply Different Pallet:%d\n"), strFunc, palletTemp);
						findDiff = true;
						break;
					}
				}

				if (findDiff == true) {
					result = PTFSS24DL_REPLY_DIFFERENT;
					break;
				}
				else {
					TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
					result = PTFSS24DL_REPLY_TIMEOUT;
					break;
				}
			}
		}

		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(_T("S1004")) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NormalMode\n"), strFunc);
				result = PTFSS24DL_REPLY_NORMAL;
				break;
			}

			if (ReceiveMessageFind(_T("S1051")) == true || ReceiveMessageFind(_T("S1052")) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NotReady\n"), strFunc);
				result = PTFSS24DL_REPLY_NORMAL;
				break;
			}
		}

		if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			result = PTFSS24DL_REPLY_TIMEOUT;
			break;
		}
		ThreadSleep(TIME1MS);
	}

	return result;
}

bool CPTFSS24DL::HomingReplyCheck(ULONGLONG timeOut) {
	if (GetGlobalSimulationMode() == true) {
		return true;
	}

	CString strFunc(__func__);
	ULONGLONG time = _time_get();
	while (true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(_T("S1005")) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);

				return true;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				return false;
			}
		}

		if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}
	return true;
}

bool CPTFSS24DL::MoveMagazine(long Pallet, bool wait, ULONGLONG timeOut) {
	CString strFunc(__func__);
	ULONGLONG time = 0;
	CString strData;
	strData.Format(_T("D1%s"), (LPCTSTR)IntToCString(Pallet));

	//if (m_ServoEnable == false)
	//{
	//	SendCmdEnableServoOn();
	//}

	if (gcPTFSS24DL->CheckStatus() != PTFSS24DL_REPLY_OK) {
		TRACE(_T("[PWR] PTFSS24DL %s CheckStatus NG\n"), strFunc);
		return false;
	}

	SendCmdMoveMagazine(Pallet);
	time = _time_get();
	while (wait == true) {
		if (ReceiveMessageGetCount() >= 2) {
			if (ReceiveMessageFind(_T("S1000"), strData) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);

				return true;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				return false;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}

bool CPTFSS24DL::PalletPush(bool wait, ULONGLONG timeOut) {
	CString strFunc(__func__);
	ULONGLONG time = 0;

	if (gcPTFSS24DL->CheckStatus() != PTFSS24DL_REPLY_OK) {
		TRACE(_T("[PWR] PTFSS24DL %s CheckStatus NG\n"), strFunc);
		return false;
	}


	//if (m_ServoEnable == false)
	//{
	//	SendCmdEnableServoOn();
	//}

	SendCmdPalletPush();

	if (GetGlobalSimulationMode() == true) {
		return true;
	}

	time = _time_get();
	while (wait == true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(_T("S1005")) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);

				return true;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				return false;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}


bool CPTFSS24DL::Magazine1Up(bool wait, ULONGLONG timeOut) {
	CString strFunc(__func__);
	ULONGLONG time = 0;

	//if (m_ServoEnable == false)
	//{
	//	SendCmdEnableServoOn();
	//}

	if (gcPTFSS24DL->CheckStatus() != PTFSS24DL_REPLY_OK) {
		TRACE(_T("[PWR] PTFSS24DL %s CheckStatus NG\n"), strFunc);
		return false;
	}

	SendCmdMagazine1Up();
	time = _time_get();
	while (wait == true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(_T("S1005")) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);

				return true;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				return false;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}

bool CPTFSS24DL::Magazine1Down(bool wait, ULONGLONG timeOut) {
	CString strFunc(__func__);
	ULONGLONG time = 0;

	//if (m_ServoEnable == false)
	//{
	//	SendCmdEnableServoOn();
	//}

	if (gcPTFSS24DL->CheckStatus() != PTFSS24DL_REPLY_OK) {
		TRACE(_T("[PWR] PTFSS24DL %s CheckStatus NG\n"), strFunc);
		return false;
	}

	SendCmdMagazine1Down();
	time = _time_get();
	while (wait == true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(_T("S1005")) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);

				return true;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				return false;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}

//bool CPTFSS24DL::Homing(bool wait, ULONGLONG timeOut)
//{
//	CString strFunc(__func__);
//	ULONGLONG time = 0;
//
//	//if (m_ServoEnable == false)
//	//{
//	//	SendCmdEnableServoOn();
//	//}
//
//	if (gcPTFSS24DL->CheckStatus() != PTFSS24DL_REPLY_OK)
//	{
//		TRACE(_T("[PWR] PTFSS24DL %s CheckStatus NG\n"), strFunc);
//		return false;
//	}
//
//	SendCmdHomingStart();
//	time = _time_get();
//	while (wait == true)
//	{
//		if (ReceiveMessageGetCount() >= 1)
//		{
//			if (ReceiveMessageFind(_T("S1005")) == true)
//			{
//				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);
//
//				return true;
//			}
//			else
//			{
//				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
//				return false;
//			}
//		}
//		else if (_time_elapsed(time) > timeOut)
//		{
//			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);
//
//			return false;
//		}
//		ThreadSleep(TIME1MS);
//	}
//
//	return true;
//}

//bool CPTFSS24DL::PrepareServoOff(bool wait, ULONGLONG timeOut)
//{
//	CString strFunc(__func__);
//	ULONGLONG time = 0;
//
//	time = _time_get();
//	while (wait == true)
//	{
//		if (ReceiveMessageGetCount() >= 1)
//		{
//			if (ReceiveMessageFind(_T("S1090")) == true)
//			{
//				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);
//
//				return true;
//			}			
//			else if (ReceiveMessageFind(_T("S1091")) == true)
//			{
//				TRACE(_T("[PWR] PTFSS24DL %s Reply Not Ready\n"), strFunc);
//
//				ThreadSleep(TIME1000MS);
//			}
//			else
//			{
//				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
//				return false;
//			}
//		}
//		else if (_time_elapsed(time) > timeOut)
//		{
//			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);
//
//			return false;
//		}
//		ThreadSleep(TIME1MS);
//	}
//
//	return true;
//}

bool CPTFSS24DL::SetEmptyOnePallet(long Pallet, bool wait, ULONGLONG timeOut) {
	CString strFunc(__func__);
	ULONGLONG time = 0;
	CString strData;
	strData.Format(_T("D1%s"), (LPCTSTR)IntToCString(Pallet));

	SendCmdSetEmptyOnePallet(Pallet);
	time = _time_get();
	while (wait == true) {
		if (ReceiveMessageGetCount() >= 2) {
			if (ReceiveMessageFind(_T("S1030"), strData) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);
				SetPalletEmptyOne(Pallet, true);
				return true;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				return false;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}


std::deque<long> CPTFSS24DL::GetRefillPalletList(bool wait, ULONGLONG timeOut) {
	CString strFunc(__func__);
	ULONGLONG time = 0;
	std::deque<CString> palletList;
	CString strPallet;
	std::deque<long> palletListNo;
	long nPallet;
	bool result = false;

	SendCmdReceiveRefillPalletStart();

	//if (GetGlobalSimulationMode() == true && GetFirstPickup() == 1)
	//{
	//	palletListNo.push_back(1);
	//	palletListNo.push_back(2);
	//	palletListNo.push_back(3);
	//	palletListNo.push_back(4);

	//	return palletListNo;

	//}

	time = _time_get();
	while (wait == true) {
		if (ReceiveMessageGetCount() >= 2 && ReceiveMessageFind(_T("S1031")) == true && ReceiveMessageFind(_T("S1032")) == true) {
			palletList = ReceiveMessageFindBetween(_T("S1031"), _T("S1032"));
			if (palletList.size() > 0) {
				result = true;

				for (long i = 0; i < palletList.size(); i++) {
					strPallet = palletList.at(i);
					strPallet.Delete(0, 2);
					nPallet = _ttoi(strPallet);
					palletListNo.push_back(nPallet);

					TRACE(_T("[PWR] PTFSS24DL %s Reply OK PalletNo:%d (%s)\n"), strFunc, palletListNo.at(i), palletList.at(i));

				}
				break;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				result = false;
				break;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);
			result = false;
			break;
		}
		ThreadSleep(TIME1MS);
	}
	SendCmdReceiveRefillPalletStop();

	return palletListNo;
}

void CPTFSS24DL::UpdateLastRefillList(std::deque<long> refilllsist) {
	CString strFunc(__func__);

	Lock();
	if (m_LastRefillList.size() == 0 && refilllsist.size() > 0) {
		m_LastRefillList = refilllsist;
		CString strMsg;

		strMsg.Empty();
		for (size_t i = 0; i < m_LastRefillList.size(); i++) {
			strMsg.AppendFormat(_T(" %d"), m_LastRefillList.at(i));
		}

		TRACE(_T("[PWR] PTFSS24DL %s Update.(%s)\n"), strFunc, strMsg);
	}
	else {
		TRACE(_T("[PWR] PTFSS24DL %s Cancel. Prev Size:%d NowSize:%d \n"), strFunc, m_LastRefillList.size(), refilllsist.size());
	}
	Unlock();
}

std::deque<long> CPTFSS24DL::GetLastRefillList() {
	std::deque<long> data;
	CString strFunc(__func__);

	Lock();
	data = m_LastRefillList;
	Unlock();

	if (data.size() > 0) {
		CString strMsg;

		strMsg.Empty();
		for (size_t i = 0; i < data.size(); i++) {
			strMsg.AppendFormat(_T(" %d"), data.at(i));
		}

		TRACE(_T("[PWR] PTFSS24DL %s Get.(%s)\n"), strFunc, strMsg);
	}

	return data;
}

void CPTFSS24DL::ClearLastRefillList() {
	CString strFunc(__func__);

	Lock();
	m_LastRefillList.clear();
	TRACE(_T("[PWR] PTFSS24DL %s \n"), strFunc);
	Unlock();
}


bool CPTFSS24DL::SyncPalletPrepare() {
	CString strFunc(__func__);
	ULONGLONG timeOut = TIME500MS;
	ULONGLONG time = 0;

	SendCmdSyncEmptyPalletPrepare();

	time = _time_get();
	while (true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(_T("S1033")) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);

				return true;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				return false;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}


bool CPTFSS24DL::SyncPallet(std::deque<long> PalletNo) {
	CString strFunc(__func__);
	ULONGLONG timeOut = TIME500MS;
	ULONGLONG time = 0;

	if (SyncPalletPrepare() == false) {
		TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
		return false;
	}

	SendCmdSyncEmptyPalletStart(PalletNo);
	gcPTFSS24DL->SendCmdSyncEmptyPalletEnd();

	time = _time_get();
	while (true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(_T("S1034")) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Reply OK\n"), strFunc);

				for (long idx = 1; idx <= PTFSS24DL_MAXPALLET; idx++) {
					SetPalletEmptyOne(idx, false);
				}

				for (size_t idx = 0; idx < PalletNo.size(); idx++) {
					SetPalletEmptyOne(PalletNo.at(idx), true);
				}

				return true;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				return false;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}

bool CPTFSS24DL::CheckRefilled(bool UpMagazine) {
	CString strFunc(__func__);
	ULONGLONG timeOut = TIME500MS;
	ULONGLONG time = 0;

	CString strRefilled;
	CString strNotRefilled;

	if (UpMagazine) {
		strRefilled = _T("S1043");
		strNotRefilled = _T("S1044");
	}
	else {
		strRefilled = _T("S1045");
		strNotRefilled = _T("S1046");
	}

	SendCmdCheckRefilled(UpMagazine);

	time = _time_get();
	while (true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(strRefilled) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Refilled\n"), strFunc);
				return true;
			}
			else if (ReceiveMessageFind(strNotRefilled) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s None Refilled\n"), strFunc);
				return false;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				return false;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}

bool CPTFSS24DL::CheckReady(bool UpMagazine) {
	CString strFunc(__func__);
	ULONGLONG timeOut = TIME500MS;
	ULONGLONG time = 0;

	CString strReady;
	CString strNotReady;

	bool isReady = false;

	if (GetGlobalSimulationMode() == true) {
		return true;
	}

	if (UpMagazine == true) {
		strReady = _T("S1049");
		strNotReady = _T("S1050");
	}
	else {
		strReady = _T("S1051");
		strNotReady = _T("S1052");
	}

	SendCmdCheckReady(UpMagazine);

	time = _time_get();
	while (true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(strReady) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Ready\n"), strFunc);
				isReady = true;
				break;
			}
			else if (ReceiveMessageFind(strNotReady) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s Not Ready\n"), strFunc);
				break;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s Reply NG\n"), strFunc);
				break;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);
			break;
		}
		ThreadSleep(TIME1MS);
	}

	if (UpMagazine == true) {
		if (isReady == true) {
			SetEmptyAlarmNowUpper(false);
		}
		else {
			SetEmptyAlarmNowUpper(true);
		}
	}
	else {
		if (isReady == true) {
			SetEmptyAlarmNowLower(false);
		}
		else {
			SetEmptyAlarmNowLower(true);
		}
	}

	return isReady;
}

bool CPTFSS24DL::MagazineEmptyAlarm(bool UpMagazine, bool wait, ULONGLONG timeOut) {
	CString strFunc(__func__);
	ULONGLONG time = 0;
	CString strReplyOK;

	if (CheckReady(UpMagazine) == false) {
		TRACE(_T("[PWR] PTFSS24DL %s Skip Not Ready\n"), strFunc);
		return true;
	}

	SendCmdMagazineEmptyAlarm(UpMagazine);
	if (UpMagazine == true) {
		strReplyOK = _T("S1041");
	}
	else {
		strReplyOK = _T("S1042");
	}

	if (GetGlobalSimulationMode() == true) {
		if (UpMagazine == true) {
			SetEmptyAlarmNowUpper(true);
		}
		else {
			SetEmptyAlarmNowLower(true);
		}

		return true;
	}

	time = _time_get();
	while (true) {
		if (ReceiveMessageGetCount() >= 1) {
			if (ReceiveMessageFind(strReplyOK) == true) {
				TRACE(_T("[PWR] PTFSS24DL %s OK\n"), strFunc);
				if (UpMagazine == true) {
					SetEmptyAlarmNowUpper(true);
				}
				else {
					SetEmptyAlarmNowLower(true);
				}
				return true;
			}
			else {
				TRACE(_T("[PWR] PTFSS24DL %s NG\n"), strFunc);
				return false;
			}
		}
		else if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut.\n"), strFunc);

			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}

bool CPTFSS24DL::IsUpperPallet(long PalletNo) {
	if (PalletNo >= 1 && PalletNo <= 12) {
		return true;
	}

	return false;
}

bool CPTFSS24DL::IsLowerPallet(long PalletNo) {
	if (PalletNo >= 13 && PalletNo <= 24) {
		return true;
	}

	return false;
}

long CPTFSS24DL::ConvertSpeed(long SpeedJobfile) {
	if (SpeedJobfile == 100) {
		return 1;
	}

	if (SpeedJobfile == 80) {
		return 2;
	}

	if (SpeedJobfile == 60) {
		return 3;
	}

	if (SpeedJobfile == 40) {
		return 4;
	}

	if (SpeedJobfile == 30) {
		return 5;
	}

	return 0;
}

bool CPTFSS24DL::GetServoEnable() {
	return m_ServoEnable;
}

long CPTFSS24DL::GetLastRequestPallet() {
	return m_CurrentPalletNo;
}

void CPTFSS24DL::SetEmptyAlarmNowUpper(bool set) {
	CString strFunc(__func__);

	if (m_EmptyAlarmStatusUpper != set) {
		if (set == true) {
			TRACE(_T("[PWR] PTFSS24DL %s Set\n"), strFunc);
		}
		else {
			TRACE(_T("[PWR] PTFSS24DL %s Clear\n"), strFunc);
		}
	}
	m_EmptyAlarmStatusUpper = set;
	SendAlarmState();
}

void CPTFSS24DL::SetEmptyAlarmNowLower(bool set) {
	CString strFunc(__func__);

	if (m_EmptyAlarmStatusLower != set) {
		if (set == true) {
			TRACE(_T("[PWR] PTFSS24DL %s Set\n"), strFunc);
		}
		else {
			TRACE(_T("[PWR] PTFSS24DL %s Clear\n"), strFunc);
		}
	}
	m_EmptyAlarmStatusLower = set;
	SendAlarmState();
}

void CPTFSS24DL::SendAlarmState() {
	const CString OK = _T("1");//전부다 정상.
	CString NOT_READY = _T("2,");//EMPTY 확인됨.

	if (m_EmptyAlarmStatusUpper) {
		if (m_EmptyAlarmStatusLower) {
			NOT_READY.Append(L"3");
			SendToHMI(2, 0, 20, NOT_READY);
		}
		else {
			NOT_READY.Append(L"1");
			SendToHMI(2, 0, 20, NOT_READY);
		}
	}
	else if (m_EmptyAlarmStatusLower) {
		NOT_READY.Append(L"2");
		SendToHMI(2, 0, 20, NOT_READY);
	}
	else {
		SendToHMI(2, 0, 20, OK);
	}
}

bool CPTFSS24DL::IsEmptyAlarmNowUpper() {
	return m_EmptyAlarmStatusUpper;
}

bool CPTFSS24DL::IsEmptyAlarmNowLower() {
	return m_EmptyAlarmStatusLower;
}

bool CPTFSS24DL::IsEmptyAlarmNowFuture(bool UpMagazine) {
	TTFMessage data;
	bool result = false;

	Lock();

	if (UpMagazine == true) {
		if (IsEmptyAlarmNowUpper() == true) {
			result = true;
		}
		else {
			for (size_t i = 0; i < m_Command.size(); i++) {
				if (m_Command.at(i).Action == TTFAction::EMPTY_UPPER) {
					result = true;
					break;
				}
			}
		}
	}
	else {
		if (IsEmptyAlarmNowLower() == true) {
			result = true;
		}
		else {
			for (size_t i = 0; i < m_Command.size(); i++) {
				if (m_Command.at(i).Action == TTFAction::EMPTY_LOWER) {
					result = true;
					break;
				}
			}
		}
	}

	Unlock();

	return result;
}

bool CPTFSS24DL::IsEmptyAlarmPalletNow(long PalletNo) {
	if (IsUpperPallet(PalletNo) == true && IsEmptyAlarmNowUpper() == true) {
		return true;
	}

	if (IsLowerPallet(PalletNo) == true && IsEmptyAlarmNowLower() == true) {
		return true;
	}

	return false;
}

long CPTFSS24DL::StartRuntimeControl() {
	CString strFunc(__func__);
	long Err = NO_ERR;
	long pullErr = PTFSS24DL_REPLY_OK;

	TTFMessage MessageCurrent, MessageAutoCheck;
	ULONGLONG timeAutoCheck = _time_get();

	SendCmdPalletMoveLock();

	while (GetRunning() == true) {
		ThreadSleep(TIME1MS);

		if (IsTerminated(THREAD_TWIN_TRAY_FEEDER_READTIME) == true) {
			TRACE(_T("[PWR] PTFSS24DL %s Terminated\n"), strFunc);
			break;
		}

		if (GetGlobalStatusError() == true || GetMachineState() == STATE_STOPNOW || GetRunModeNoLog() == NORMAL_MODE) {
			TRACE(_T("[PWR] PTFSS24DL %s Terminated-2\n"), strFunc);
			break;
		}

		if (_time_elapsed(timeAutoCheck) > TIME5000MS) {
			timeAutoCheck = _time_get();

			for (long pallet = 1; pallet <= PTFSS24DL_MAXPALLET; pallet++) {
				//if (GetPalletEmpty(pallet) == true && IsEmptyAlarmPalletNow(pallet) == true && GetLastRefillList().size() == 0)
				if (IsEmptyAlarmPalletNow(pallet) == true && GetLastRefillList().size() == 0) {
					MessageAutoCheck.Action = TTFAction::GET_REFILL_LIST;
					MessageAutoCheck.PalletNo = 0;
					AddCommand(MessageAutoCheck);
					break;
				}
			}
		}

		if (GetCommand(&MessageCurrent) == false) {
			continue;
		}

		switch (MessageCurrent.Action) {
			case TTFAction::PULL:

				TRACE(_T("[PWR] PTFSS24DL %s Command Action:PULL PalletNo:%d \n"), strFunc, MessageCurrent.PalletNo);

				SetCurrentPalletNoRunTime(0);

				pullErr = PalletPull(MessageCurrent.PalletNo, true, TIME30000MS);
				if (pullErr == PTFSS24DL_REPLY_TIMEOUT || pullErr == PTFSS24DL_REPLY_DIFFERENT) {
					TRACE(_T("[PWR] PTFSS24DL %s Command Action:PULL PalletNo:%d (2)\n"), strFunc, MessageCurrent.PalletNo);
					pullErr = PalletPull(MessageCurrent.PalletNo, true, TIME30000MS) == PTFSS24DL_REPLY_OK;
				}

				if (pullErr == PTFSS24DL_REPLY_OK) {
					SetCurrentPalletNoRunTime(MessageCurrent.PalletNo);
					break;
				}
				else {
					CString strMsg;
					strMsg.Format(_T("PTF-SS24DL Pallet(%d) Pull Error"), MessageCurrent.PalletNo);
					Err = SendAlarm(PTFSS24DL_ERR_SUPPLY, strMsg);
					return Err;
				}

				break;

			case TTFAction::PUSH:
				TRACE(_T("[PWR] PTFSS24DL %s Command Action:PUSH \n"), strFunc);

				SetCurrentPalletNoRunTime(0);

				if (PalletPush(true, TIME10000MS) == false) {
					CString strMsg;
					strMsg.Format(_T("PTF-SS24DL Push Error"));
					Err = SendAlarm(PTFSS24DL_ERR_SUPPLY, strMsg);
					return Err;
				}

				break;

			case TTFAction::EMPTY_UPPER:
				TRACE(_T("[PWR] PTFSS24DL %s Command Action:EMPTY_UPPER \n"), strFunc);
				MagazineEmptyAlarm(true, true, TIME1000MS);
				break;

			case TTFAction::EMPTY_LOWER:
				TRACE(_T("[PWR] PTFSS24DL %s Command Action:EMPTY_LOWER \n"), strFunc);
				MagazineEmptyAlarm(false, true, TIME1000MS);
				break;

			case TTFAction::SET_EMPTY_ONE:
				TRACE(_T("[PWR] PTFSS24DL %s Command Action:SET_EMPTY_ONE \n"), strFunc);
				SetEmptyOnePallet(MessageCurrent.PalletNo, true, TIME1000MS);
				break;

			case TTFAction::GET_REFILL_LIST:
			{
				TRACE(_T("[PWR] PTFSS24DL %s Command Action:GET_REFILL_LIST \n"), strFunc);

				std::deque<long> listRefill = GetRefillPalletList(true, TIME1000MS);
				SetPalletRefillMulti(listRefill);
				if (listRefill.size() > 0) {
					UpdateLastRefillList(listRefill);
				}

				for (size_t listCnt = 0; listCnt < listRefill.size(); listCnt++) {
					long PalletNo = listRefill.at(listCnt);
					if (IsUpperPallet(PalletNo) == true) {
						CheckReady(true);
						//if (IsEmptyAlarmUpper() == true && CheckReady(true) == true)
						//{
						//	SetEmptyAlarmUpper(false);
						//}
					}
					else {
						CheckReady(false);
						//if (IsEmptyAlarmLower() == true && CheckReady(false) == true)
						//{
						//	SetEmptyAlarmLower(false);
						//}
					}
				}

				break;
			}
			default:
				break;
		}
	}

	SendCmdPalletMoveUnlock();
	TRACE(_T("[PWR] PTFSS24DL %s Quit\n"), strFunc);

	return 0;
}

void CPTFSS24DL::AddCommand(TTFMessage command) {
	Lock();
	m_Command.push_back(command);
	Unlock();
}

bool CPTFSS24DL::GetCommand(TTFMessage* command) {
	TTFMessage data;
	bool result = false;
	Lock();
	if (m_Command.size() > 0) {
		data = m_Command.at(0);
		*command = data;
		result = true;
		m_Command.pop_front();
	}
	Unlock();

	return result;
}

void CPTFSS24DL::ClearCommand() {
	Lock();
	m_Command.clear();
	Unlock();
}

long CPTFSS24DL::GetCurrentPalletNoRunTime() {
	long no = 0;

	Lock();
	no = m_CurrentPalletNo;
	Unlock();

	return no;
}

void CPTFSS24DL::SetCurrentPalletNoRunTime(long no) {
	Lock();
	if (m_CurrentPalletNo != no) {
		TRACE(_T("[PWR] PTFSS24DL SetCurrentPalletNoRunTime %d -> %d\n"), m_CurrentPalletNo, no);
	}
	m_CurrentPalletNo = no;
	Unlock();
}

void CPTFSS24DL::SetMoving(bool set) {
	if (m_IsMoving != set) {
		TRACE(_T("[PWR] PTFSS24DL SetMoving %d -> %d\n"), m_IsMoving, set);
	}
	m_IsMoving = set;

}

bool CPTFSS24DL::GetMoving() {
	return m_IsMoving;
}

//std::deque<long> CPTFSS24DL::GetRefillPalletList()
//{
//	std::deque<long> data;
//	Lock();
//	data = m_RefillPalletList;
//	Unlock();
//
//	return data;
//}

void CPTFSS24DL::SetPalletRefillMulti(std::deque<long> listRefill) {
	Lock();

	for (size_t idx = 0; idx < listRefill.size(); idx++) {
		long PalletNo = listRefill.at(idx);
		if (m_EmptyPalletNow.find(PalletNo) != m_EmptyPalletNow.end()) {
			if (m_EmptyPalletNow[PalletNo] == true) {
				TRACE(_T("[PWR] SetPalletRefillMulti Pallet(%d) Refilled\n"), PalletNo);
			}

			m_EmptyPalletNow[PalletNo] = false;
		}
	}

	Unlock();
}

void CPTFSS24DL::SetPalletEmptyOne(long PalletNo, bool isEmpty) {
	Lock();

	if (m_EmptyPalletNow.find(PalletNo) != m_EmptyPalletNow.end()) {
		if (m_EmptyPalletNow[PalletNo] != isEmpty) {
			TRACE(_T("[PWR] SetPalletEmptyOne Pallet(%d) %d -> %d\n"), PalletNo, m_EmptyPalletNow[PalletNo], isEmpty);
		}
		m_EmptyPalletNow[PalletNo] = isEmpty;
	}

	Unlock();
}

bool CPTFSS24DL::GetPalletEmpty(long PalletNo) {
	bool isEmpty = false;

	Lock();
	if (m_EmptyPalletNow.find(PalletNo) != m_EmptyPalletNow.end()) {
		isEmpty = m_EmptyPalletNow[PalletNo];
	}
	Unlock();

	return isEmpty;
}

void CPTFSS24DL::Run() {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetRunning(true);
	SetEnd(false);
	ClearCommand();
	SetThreadName(_T("thPTFSS24DL"));
	lpStartAddress = (_beginthreadex_proc_type)RunThread;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	m_ShowID = nID;
	TRACE(_T("[PWR] PTFSS24DL Thread ID:0x%04X(%s)\n"), m_ShowID, GetThreadName());
}

UINT CPTFSS24DL::RunThread(LPVOID wParam) {
	CPTFSS24DL* pThis = reinterpret_cast<CPTFSS24DL*>(wParam);
	long Err = NO_ERR;

	Err = pThis->StartRuntimeControl();

	pThis->SetRun(false);
	pThis->SetEnd(true);
	return Err;
}

long CPTFSS24DL::RunPalletPull(long Pallet, bool wait, ULONGLONG timeOut) {
	CString strFunc(__func__);
	TTFMessage msg;
	msg.Action = TTFAction::PULL;
	msg.PalletNo = Pallet;
	ULONGLONG time = _time_get();

	SetCurrentPalletNoRunTime(0);
	AddCommand(msg);

	long PalletResult = 0;

	while (wait == true) {
		PalletResult = GetCurrentPalletNoRunTime();
		if (PalletResult == Pallet) {
			return PalletResult;
		}

		if (_time_elapsed(time) > timeOut) {
			TRACE(_T("[PWR] PTFSS24DL %s TimeOut. Req:%d Result:%d\n"), strFunc, Pallet, PalletResult);
			return PalletResult;
		}
		ThreadSleep(TIME1MS);
	}

	return 0;
}

long CPTFSS24DL::RunSetEmptyOnePallet(long Pallet) {
	TTFMessage msg;

	msg.Action = TTFAction::SET_EMPTY_ONE;
	msg.PalletNo = Pallet;
	//SetPalletEmptyOne(Pallet, true);

	AddCommand(msg);
	return 0;
}

//long CPTFSS24DL::RunGetRefillPalletList(bool wait)
//{
//	TTFMessage msg;
//	ULONGLONG time = _time_get();
//	std::deque<long> data;
//
//	msg.Action = TTFAction::GET_REFILL_LIST;
//	msg.PalletNo = 0;
//
//	AddCommand(msg);
//
//	while (wait == true)
//	{
//		data = GetRefillPalletList();
//		if (data.size() > 0)
//		{
//			return data;
//		}
//
//		if (_time_elapsed(time) > TIME30000MS)
//		{
//			TRACE(_T("[PWR] PTFSS24DL %s TimeOut. Req:%d Result:%d\n"), strFunc, Pallet, PalletResult);
//			return PalletResult;
//		}
//		ThreadSleep(TIME1MS);
//	}
//
//	return 0;
//}

long CPTFSS24DL::RunCheckReady(bool UpMagazine) {
	TTFMessage msg;

	if (UpMagazine == true) {
		msg.Action = TTFAction::READY_UPPER;
	}
	else {
		msg.Action = TTFAction::READY_LOWER;
	}
	msg.PalletNo = 0;

	AddCommand(msg);
	return 0;
}

long CPTFSS24DL::RunMagazineEmptyAlarm(bool UpMagazine) {
	TTFMessage msg;

	if (UpMagazine == true) {
		msg.Action = TTFAction::EMPTY_UPPER;
	}
	else {
		msg.Action = TTFAction::EMPTY_LOWER;
	}
	msg.PalletNo = 0;

	AddCommand(msg);

	return 0;
}
