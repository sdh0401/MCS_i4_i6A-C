#pragma once
#include "GlobalDefine.h"
#include "SerialCom.h"
#include "Thread.h"

class EthernetBarcode : public CThread {
public:
	EthernetBarcode();
	~EthernetBarcode();
	SOCKET sockfd;
	int ConnectToServer();
	bool isSocketConnected(SOCKET socket);
	void SocketClose();
	bool sendCommand(SOCKET sock, const std::string& command, bool bReceive);
	bool TriggerOn();
	bool TriggerOff();
	bool SetTriggerType(long no);
	void SetDefaultKeyenceParameter();
	CString InspectBarcodeKeyence();
private:
	CString m_Barcode;
	CString m_ReceiveBuffer;
	ThreadId_t m_id;
};

extern EthernetBarcode* gEthernetBarcode;