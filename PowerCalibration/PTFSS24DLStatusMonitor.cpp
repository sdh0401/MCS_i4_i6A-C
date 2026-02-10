#include "pch.h"
#include "PTFSS24DLStatusMonitor.h"
#include "Trace.h"
#include <typeinfo>
#include "ErrorCode.h"
#include "GlobalData.h"
#include "CPTFSS24DL.h"
#include "AxisInformation.h"



#define TRACE_CLASS_AND_METHOD              TRACE("[PWR] %s::%s", typeid(PTFSS24DLStatusMonitor).name(), __func__)
#define TRACE_CLASS_AND_METHOD_AND_THIS_    TRACE("[PWR] %s::%s -> %s", typeid(PTFSS24DLStatusMonitor).name(), __func__, 
#define LOCK                                this->mutex.lock()
#define UNLOCK                              this->mutex.unlock()
#define INSTANCE                            PTFSS24DLStatusMonitor::GetInstance()
#define ISTIMEOUT                           (INSTANCE.getTimeOver() == true)

PTFSS24DLStatusMonitor& PTFSS24DLStatusMonitor::GetInstance() {
	static PTFSS24DLStatusMonitor pThis;
	return pThis;
}

PTFSS24DLStatusMonitor::PTFSS24DLStatusMonitor()
	: cWinThreadPointer(NULL)
	, mutex(std::mutex())
	, isTimeOver(false) {
	TRACE_CLASS_AND_METHOD;
}

PTFSS24DLStatusMonitor::~PTFSS24DLStatusMonitor() {
	TRACE_CLASS_AND_METHOD;
}

PTFSS24DLStatusMonitor& PTFSS24DLStatusMonitor::operator=(const PTFSS24DLStatusMonitor& ref) {
	TRACE_CLASS_AND_METHOD;
	return *this;
}

void PTFSS24DLStatusMonitor::CheckMagazine() {
	TRACE_CLASS_AND_METHOD;

	if (this->cWinThreadPointer != NULL) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"cWinThreadPointer is not NULL");
		return;
	}

	this->setTimeOver(false);//여기서 하는게 맞나 살짝 고민.

	this->cWinThreadPointer = AfxBeginThread(PTFSS24DLStatusMonitor::checkThread, NULL);

	if (this->cWinThreadPointer == NULL) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"worker thread create failed");
		return;
	}

	this->cWinThreadPointer->m_bAutoDelete = true;
}

void PTFSS24DLStatusMonitor::ResponseTimeIsOver() {
	TRACE_CLASS_AND_METHOD;
	this->setTimeOver(true);
}

UINT PTFSS24DLStatusMonitor::checkThread(const LPVOID parameter) {
	TRACE_CLASS_AND_METHOD;
	//std::this_thread::sleep_for(std::chrono::milliseconds(2000));//타임아웃 가능하게 만들기 (테스트용)

	long PtfErr = NO_ERR;
	CString NG = _T("0,");//EMPTY 확인 실패.
	const CString OK = _T("1");//전부다 정상.
	CString NOT_READY = _T("2,");//EMPTY 확인됨.

	//testing..

	//NOT_READY.Append(L"1");
	//SendToHMI(2, 0, 20, NOT_READY);
	//INSTANCE.cWinThreadPointer = NULL;
	//return 0;

	//testing..

	//중간에 break 쓰고싶어서 1회짜리 반복문 do{}while(false)를 사용함.
	do {
		if (!ISTIMEOUT && GetUsePTFSS24DL() == false) {
			SendToHMI(2, 0, 20, OK);
			PtfErr = NO_ERR;
			break;
		}

		CString strPort;
		strPort.Format(_T("COM%d"), GetComportPTFSS24DL());
		if (!ISTIMEOUT && gcPTFSS24DL->OpenPort(strPort, PTFSS24DL_BAUDRATE) == false) {
			NG.Append(L"PTF-SS24DL Serial Port Open Fail");
			SendToHMI(2, 0, 20, NG);
			break;
		}

		ThreadSleep(TIME10MS);

		long checkStatus = gcPTFSS24DL->CheckStatus();
		if (!ISTIMEOUT && checkStatus == PTFSS24DL_REPLY_TIMEOUT) {
			NG.Append(L"PTF-SS24DL Serial TimeOut");
			SendToHMI(2, 0, 20, NG);
			break;
		}

		if (!ISTIMEOUT && checkStatus != PTFSS24DL_REPLY_OK) {
			NG.Append(L"PTF-SS24DL Status Check Error");
			SendToHMI(2, 0, 20, NG);
			break;
		}

		bool upperReady = true, lowerReady = true;

		if (!ISTIMEOUT && gcPTFSS24DL->CheckReady(true) == false)//upper
		{
			upperReady = false;
		}

		if (!ISTIMEOUT && gcPTFSS24DL->CheckReady(false) == false)//lower
		{
			lowerReady = false;
		}

		if (ISTIMEOUT) {
			break;
		}
		else if (upperReady == false && lowerReady == true) {
			NOT_READY.Append(L"1");
			SendToHMI(2, 0, 20, NOT_READY);
			break;
		}
		else if (upperReady == true && lowerReady == false) {
			NOT_READY.Append(L"2");
			SendToHMI(2, 0, 20, NOT_READY);
			break;
		}
		else if (upperReady == false && lowerReady == false) {
			NOT_READY.Append(L"3");
			SendToHMI(2, 0, 20, NOT_READY);
			break;
		}

		if (!ISTIMEOUT) {
			SendToHMI(2, 0, 20, OK);
			break;
		}

		break;
	} while (false);

	if (ISTIMEOUT) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"Timeout....");
	}

	INSTANCE.cWinThreadPointer = NULL;
	return 0;
}

void PTFSS24DLStatusMonitor::setTimeOver(const bool isTimeOver) {
	LOCK;
	this->isTimeOver = isTimeOver;
	UNLOCK;
}

bool PTFSS24DLStatusMonitor::getTimeOver() {
	LOCK;
	const bool isTimeOver = this->isTimeOver;
	UNLOCK;
	return isTimeOver;
}

#undef TRACE_CLASS_AND_METHOD
#undef TRACE_CLASS_AND_METHOD_AND_THIS_
#undef LOCK
#undef UNLOCK
#undef INSTANCE
#undef ISTIMEOUT
//end of file.