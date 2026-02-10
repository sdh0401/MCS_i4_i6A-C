#include "pch.h"
#include <iostream>
#include "CApplicationTime.h"
#include "CTokenizer.h"
#include "AxisInformation.h"
#include "EthernetBarcode.h"
#include "SerialCom.h"
#include "Trace.h"
#include "CPowerLog.h"
#include "GlobalData.h"
#include "LockDef.h"

EthernetBarcode* gEthernetBarcode;
EthernetBarcode::EthernetBarcode() {
	m_ReceiveBuffer.Empty();

	GetId(&m_id);
}

EthernetBarcode::~EthernetBarcode() {
}

int EthernetBarcode::ConnectToServer() {
	int ret = NO_ERR;
	WSADATA wsaData;
	const char* strIP = "192.168.1.250";	// SR-X100의 IP 주소
	int port = 9004;						// 기본 포트

	if (isSocketConnected(sockfd)) {
		return 0;
	}

	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
		TRACE(_T("[PWR] EthernetBarcode .WSAStartup fail\n"));
	}

	sockfd = socket(AF_INET, SOCK_STREAM, 0);//소켓 생성
	if (sockfd == INVALID_SOCKET) {
		TRACE(_T("[PWR] EthernetBarcode socket() INVALID_SOCKET\n"));
	}

	SOCKADDR_IN ServerAddr;//소켓 주소
	ZeroMemory(&ServerAddr, sizeof(ServerAddr));
	ServerAddr.sin_family = AF_INET;
	//ServerAddr.sin_addr.s_addr = inet_addr(ip);
	ServerAddr.sin_port = htons(port);
	inet_pton(AF_INET, strIP, &ServerAddr.sin_addr);

	ret = connect(sockfd, (struct sockaddr*)&ServerAddr, sizeof(ServerAddr));//연결 요청

	if (ret == NO_ERR) {
		ThreadSleep(TIME100MS);
		//SetDefaultKeyenceParameter();
		TRACE(_T("[PWR] EthernetBarcode ConnectToServer Success\n"));
	}
	else
		TRACE(_T("[PWR] EthernetBarcode ConnectToServer Fail\n"));

	return ret;
}

bool EthernetBarcode::isSocketConnected(SOCKET sock) {
	sockaddr_in addr;
	int addrLen = sizeof(addr);
	int result = getpeername(sock, (sockaddr*)&addr, &addrLen);
	return (result == 0);
}

void EthernetBarcode::SocketClose() {
	closesocket(sockfd);
	WSACleanup();
}

bool EthernetBarcode::sendCommand(SOCKET sock, const std::string& command, bool bReceive) {
	std::string fullCmd = command + "\r";
	int nSockResult;
	nSockResult = send(sock, fullCmd.c_str(), static_cast<int>(fullCmd.length()), 0);
	if (nSockResult == SOCKET_ERROR) {
		SocketClose();
		return false;
	}

	if (bReceive) {
		char buffer[1024] = { 0 };
		int bytesReceived = recv(sock, buffer, sizeof(buffer) - 1, 0);
		if (bytesReceived > 0) {
			CString strMsg(buffer, sizeof(buffer));
			CString strValue;

			CTokenizer* cTokenizer = new CTokenizer(strMsg, _T(","), FALSE);
			ASSERT(cTokenizer->GetCount() > 0);

			for (int i = 0; i < cTokenizer->GetCount(); i++) {
				strValue = cTokenizer->GetString(i);
				if (strValue == "OK") {
					TRACE(_T("[PWR] EthernetBarcode sendCommand Cmd:%s Result:%s"), fullCmd, strValue);
					break;
				}
				else {
					TRACE(_T("[PWR] EthernetBarcode sendCommand Cmd:%s Result:%s"), fullCmd, strValue);
					return false;
				}
			}
		}
		else
			return false;
	}

	return true;
}

bool EthernetBarcode::TriggerOn() {
	return sendCommand(sockfd, "LON", false);
}

bool EthernetBarcode::TriggerOff() {
	return sendCommand(sockfd, "LOFF", false);
}

bool EthernetBarcode::SetTriggerType(long n) {
	char strSend[64];

	snprintf(strSend, sizeof(strSend), "WP,200,%ld", n); // 판독모드 0 : 표준 / 1 : 연속 / 2: 버스트 / 3 : 스크립트

	std::string strMsg(strSend, sizeof(strSend));
	return sendCommand(sockfd, strMsg, true);
}

void EthernetBarcode::SetDefaultKeyenceParameter() {
	TRACE(_T("[PWR] EthernetBarcode SetDefaultKeyenceParameter\n"));
	SetTriggerType(0);
}

CString EthernetBarcode::InspectBarcodeKeyence() {
	CString strBarcodeResult = _T(STRING_NULL_BARCODE);
	ULONGLONG TimeGet = 0, ElapsedTime = 0;

	TimeGet = _time_get();
	if (!isSocketConnected(sockfd)) {
		TRACE(_T("[PWR] EthernetBarcode InspectBarcodeKeyence isSocketConnected false"));
		return strBarcodeResult;
	}

	if (TriggerOff() == false) {
		TRACE(_T("[PWR] EthernetBarcode InspectBarcodeKeyence TriggerOff false"));
		return strBarcodeResult;
	}

	if (TriggerOn() == false) {
		TRACE(_T("[PWR] EthernetBarcode InspectBarcodeKeyence TriggerOn false"));
		return strBarcodeResult;
	}
	ThreadSleep(TIME30MS);

	// 수신 대기: select 사용 (5초 타임아웃)
	fd_set readfds;
	FD_ZERO(&readfds);
	FD_SET(sockfd, &readfds);

	TIMEVAL timeout;
	timeout.tv_sec = 5;
	timeout.tv_usec = 0;

	int sel = select(0, &readfds, nullptr, nullptr, &timeout);
	if (sel > 0 && FD_ISSET(sockfd, &readfds)) {
		char buffer[1024] = { 0 };
		int bytesReceived = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
		if (bytesReceived > 0) {
			CString strMsg(buffer, sizeof(buffer));
			CString strValue;

			CTokenizer* cTokenizer = new CTokenizer(strMsg, _T(","), FALSE);
			ASSERT(cTokenizer->GetCount() > 0);

			for (int i = 0; i < cTokenizer->GetCount(); i++) {
				strValue = cTokenizer->GetString(i);
				if (i == cTokenizer->GetCount() - 1) {
					strBarcodeResult.Format(_T("%s"), (LPCTSTR)strValue);
					TRACE(_T("[PWR] EthernetBarcode InspectBarcodeKeyence Result:%s Time:%dms\n"), strBarcodeResult, _time_elapsed(TimeGet));
				}
			}
		}
		else if (bytesReceived == 0) {
			TRACE(_T("[PWR] EthernetBarcode InspectBarcodeKeyence Disconnected"));
			SocketClose();
		}
		else {
			TRACE(_T("[PWR] EthernetBarcode InspectBarcodeKeyence Barcode Receive Fail\n"));
		}
	}
	else if (sel == 0) {
		TRACE(_T("[PWR] EthernetBarcode InspectBarcodeKeyence TimeOut\n"));
	}
	else {
		TRACE(_T("[PWR] EthernetBarcode InspectBarcodeKeyence Select Fail\n"));
	}

	TriggerOff();

	return strBarcodeResult;
}
