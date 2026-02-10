#pragma once
#include "CPowerConveyor.h"
#include "SerialCom.h"

#include <atomic>

#define ROLLER1_CONTROL_COM				"\\\\.\\COM24"
#define ROLLER2_CONTROL_COM				"\\\\.\\COM25"
#define ROLLER3_CONTROL_COM				"\\\\.\\COM26"
#define ROLLER4_CONTROL_COM				"\\\\.\\COM27"
#define ROLLER_BAUDRATE					9600

#define ROLLER_LOAD_CELL_FILE_PATH		"C:\\Power\\i6.0\\MCS\\LoadCellData"

class CRollerConveyor : public CPowerConveyor {
	static std::atomic<bool> prevReady;					//out 단이 set , roller가 check
	static std::atomic<bool> nextReady;					//roller가 set , out 단이 check

	static std::atomic<bool> receiveMessageStopSign;	//load cell stop sign

	static std::atomic<bool> HMIMessageReceiveSign;		//HMI receiveMassage sign 

	static std::atomic<bool> pcbLodingUnLodingRunSign;	// Loding, UnLoding 할때 Run 중인지 sign
	static std::atomic<bool> rollerManualRunSign;		// Roller Manual 동작 할때 Run 중인지 sign

public:
	CRollerConveyor(bool bReverse);
	~CRollerConveyor();
	bool IsSaftyStep(ConveyorStep Step);
	static UINT StartRollerConveyor(LPVOID wParam);
	void Run(long ProdMode);

	int rollerManualAction();

	static void setLodingUnLodingRunSign(const bool& isRun);
	static bool getLodingUnLodingRunSign();
	static void setManualRunSign(const bool& isRun);
	static bool getManualRunSign();

public:
	int m_BaudRate;
	CSerialComm m_SerialComm[4];
	CString m_ReceiveBuffer[4];
	std::deque<CString> m_queReceiveMessage[4];
	double loadCellsMaxValue[4] = { 0.0, 0.0, 0.0, 0.0 };
	int HMIloadCellLimitAction = 0;

	void SetBaudRate(int BaudRate);
	int GetBaudRate();

	bool OpenPortAll();
	bool OpenPort(CString strPort, int BaudRate, int wheelNum);
	void ClosePortAll();
	static void ReadSerial(LPVOID owner, char* pBuffer, int nRead);
	static void setReceiveMessageStopSign(const bool& stop);
	bool isReceiveMessageStopSignOn();

	/*
	* 임시, Load cell value save
	*/
	void ReceiveMessageSaveToFile();

	void ReceiveMessageClear();
	void ReceiveMessageAdd(CString message, int wheelNum);
	long ReceiveMessageGetCount(int wheelNum);
	CString getDirectoryFromPath(const CString& filePath);

	void findLoadCellsMaxValue();
	bool checkLoadCellValueLimit();

	void setHMIMessageReceiveSign(const bool& on);
	void setHMIMessageData(const int& action);
	int getHMIMessageData();
	bool isHMIMessageReceiveSignOn();

	void sendLoadCellsValueToHMI();

	CString treatMessage_Roller_SetLoadCellActionType(CString strHostMsg);
	CString treatMessage_Roller_ManualAction(CString strHostMsg);

	long MoveRollerConvWidth(double Width);
	long RollerWheelControl(const bool& up, long TimeOut);
	long RollerStopperControl(const bool& up, long TimeOut);
	long RollerBackStopperControl(const bool& up, long TimeOut);
	long RollerPusherControl(const bool& up, long TimeOut);
	void SetPressDone(long PressDone);
};

extern CRollerConveyor* gcRollerConveyor;
