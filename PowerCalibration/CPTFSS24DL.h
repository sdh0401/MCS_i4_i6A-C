#pragma once
#include "SerialCom.h"
#include "GlobalDefine.h"
#include "CPowerThread.h"
using namespace std;

#define PTFSS24DL_REPLY_OK			0
#define PTFSS24DL_REPLY_NORMAL		1
#define PTFSS24DL_REPLY_TIMEOUT		2
#define PTFSS24DL_REPLY_DIFFERENT	3
#define PTFSS24DL_REPLY_NOTREADY	4
#define PTFSS24DL_MAXPALLET			24

//class CSTSTrayFeeder : public CThread
class CPTFSS24DL : public CPowerThread {
public:
	CPTFSS24DL();
	~CPTFSS24DL();
	void SetBaudRate(int BaudRate);
	int GetBaudRate();
	bool OpenPort(CString strPort, int BaudRate);
	void ClosePort();
	//void SetLastPullPallet(long Pallet);
	//long GetLastPullPallet();
	//void SetLastRequestPallet(long Pallet);
	//long GetLastRequestPallet();
	bool MakeMessage(CString orgMsg, std::deque<char>* convertMessage);
	bool SendMessageToFeeder(std::deque<char> Msg);
	bool MakeSend(CString orgMsg);
	bool SendCmdCheckStatus();
	bool SendCmdPalletPull(long Pallet);
	bool SendCmdPalletPush();
	bool SendCmdMoveMagazine(long Pallet);
	bool SendCmdMagazine1Up();
	bool SendCmdMagazine1Down();
	//bool SendCmdHomingStart();
	//bool SendCmdPrepareServoOff();
	//bool SendCmdEnableServoOn();
	bool SendCmdSetEmptyOnePallet(long Pallet);
	bool SendCmdReceiveRefillPalletStart();
	bool SendCmdReceiveRefillPalletStop();
	bool SendCmdSyncEmptyPalletPrepare();
	bool SendCmdSyncEmptyPalletStart(std::deque<long> PalletNo);
	bool SendCmdSyncEmptyPalletEnd();
	bool SendCmdCheckRefilled(bool UpMagazine);
	bool SendCmdCheckReady(bool UpMagazine);
	bool SendCmdPalletMoveLock();
	bool SendCmdPalletMoveUnlock();
	bool SendCmdMagazineEmptyAlarm(bool UpMagazine);
	bool SendCmdPalletInfo(long PalletNo, long Speed);
	CSerialComm m_SerialComm;

	void ReceiveMessageClear();
	void ReceiveMessageAdd(CString message);
	long ReceiveMessageGetCount();
	bool ReceiveMessageFind(CString message);

	bool ReceiveMessageFind(CString message1, CString message2);

	std::deque<CString> ReceiveMessageFindBetween(CString message1, CString message2);

	void SendMessageSet(CString message);
	CString SendMessageGetLast();

	long CheckStatus();
	long PalletPull(long Pallet, bool wait, ULONGLONG timeOut);
	long PalletPullReplyCheck(long Pallet, ULONGLONG timeOut);
	bool HomingReplyCheck(ULONGLONG timeOut);
	bool MoveMagazine(long Pallet, bool wait, ULONGLONG timeOut);
	bool PalletPush(bool wait, ULONGLONG timeOut);
	bool Magazine1Up(bool wait, ULONGLONG timeOut);
	bool Magazine1Down(bool wait, ULONGLONG timeOut);
	//bool Homing(bool wait, ULONGLONG timeOut);
	//bool PrepareServoOff(bool wait, ULONGLONG timeOut);
	bool SetEmptyOnePallet(long Pallet, bool wait, ULONGLONG timeOut);
	std::deque<long> GetRefillPalletList(bool wait, ULONGLONG timeOut);
	void UpdateLastRefillList(std::deque<long> refilllsist);
	std::deque<long> GetLastRefillList();
	void ClearLastRefillList();
	bool SyncPalletPrepare();
	bool SyncPallet(std::deque<long> PalletNo);
	bool CheckRefilled(bool UpMagazine);
	bool CheckReady(bool UpMagazine);
	bool MagazineEmptyAlarm(bool UpMagazine, bool wait, ULONGLONG timeOut);
	bool IsUpperPallet(long PalletNo);
	bool IsLowerPallet(long PalletNo);
	long ConvertSpeed(long SpeedJobfile);
	bool GetServoEnable();
	long GetLastRequestPallet();
	void SetEmptyAlarmNowUpper(bool set);
	void SetEmptyAlarmNowLower(bool set);
	bool IsEmptyAlarmNowUpper();
	bool IsEmptyAlarmNowLower();
	bool IsEmptyAlarmNowFuture(bool UpMagazine);

	bool IsEmptyAlarmPalletNow(long PalletNo);
	long StartRuntimeControl();
	void AddCommand(TTFMessage command);
	bool GetCommand(TTFMessage* command);
	void ClearCommand();

	long GetCurrentPalletNoRunTime();
	void SetCurrentPalletNoRunTime(long no);
	void SetMoving(bool set);
	bool GetMoving();

	//std::deque<long> GetRefillPalletList();
	void SetPalletRefillMulti(std::deque<long> list);
	void SetPalletEmptyOne(long PalletNo, bool isEmpty);
	bool GetPalletEmpty(long PalletNo);
	void Run();
	static UINT RunThread(LPVOID wParam);

	long RunPalletPull(long Pallet, bool wait, ULONGLONG timeOut);
	long RunSetEmptyOnePallet(long Pallet);
	//long RunGetRefillPalletList(bool wait);
	long RunCheckReady(bool UpMagazine);
	long RunMagazineEmptyAlarm(bool UpMagazine);

	void SendAlarmState();

	void LockCommand();
	void UnlockCommand();

private:
	static void ReadSerial(LPVOID owner, char* pBuffer, int nRead);

	CString IntToCString(long Number);

	long m_messageSize;
	int m_BaudRate;
	CString m_ReceiveBuffer;
	HANDLE m_LockCommand;
	std::deque<CString> m_queReceiveMessage;
	CString m_SendMessageLast;
	bool m_ServoEnable;
	bool m_EmptyAlarmStatusUpper;
	bool m_EmptyAlarmStatusLower;
	bool m_IsMoving;
	std::deque<TTFMessage> m_Command;
	long m_ShowID;

	bool m_AutoStatus;
	long m_CurrentPalletNo;
	//std::deque<long> m_RefillPalletList;
	std::map<long, bool> m_EmptyPalletNow;
	std::deque<long> m_LastRefillList;
};

extern CPTFSS24DL* gcPTFSS24DL;
