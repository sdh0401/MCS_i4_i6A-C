#include "pch.h"
#include "CSmemaControl.h"
#include "AxisInformation.h"
#include "DefineThreadLoopTime.h"
#include "LockDef.h"
#include "GlobalData.h"
#include "Trace.h"
//#include "ErrorCode.h"
#include "CPowerLog.h"
#include "CRollerConveyor.h"

CSmemaControl* gcSmemaControl;
CSmemaControl::CSmemaControl() {
	m_ShowID = 0xFFFF;
	for (unsigned indx = 0; indx < MAX_CONV; ++indx) {
		m_bSmema[indx].PrevIn.Use = false;
		m_bSmema[indx].PrevIn.IO = IO_NOUSE;
		m_bSmema[indx].PrevIn.Status = INOFF;
		m_bSmema[indx].PrevOut.Use = false;
		m_bSmema[indx].PrevOut.IO = IO_NOUSE;
		m_bSmema[indx].PrevOut.Status = OUTOFF;
		m_bSmema[indx].NextIn.Use = false;
		m_bSmema[indx].NextIn.IO = IO_NOUSE;
		m_bSmema[indx].NextIn.Status = INOFF;
		m_bSmema[indx].NextOut.Use = false;
		m_bSmema[indx].NextOut.IO = IO_NOUSE;
		m_bSmema[indx].NextOut.Status = OUTOFF;
	}
	InitSmema();
	if (GetRollerUse() == true)
		LastConv = ROLL_CONV;
}

CSmemaControl::~CSmemaControl() {
}

void CSmemaControl::InitSmema() {
	for (long Conv = ENTRY_CONV; Conv < MAX_CONV; ++Conv) {
		PrevSmemaOut(Conv, SMEMA_BUSY);
		NextSmemaOut(Conv, SMEMA_NOT_READY);
	}
}

void CSmemaControl::SetIO(long Conv, long In, long Out) {
	if (Conv == ENTRY_CONV) {
		if (In != IO_NOUSE) {
			m_bSmema[Conv].PrevIn.IO = In;
			m_bSmema[Conv].PrevIn.Use = true;
		}
		if (Out != IO_NOUSE) {
			m_bSmema[Conv].PrevOut.IO = Out;
			m_bSmema[Conv].PrevOut.Use = true;
		}
		TRACE(_T("[PWR] SetIO Conv:%d PrevIn:%d PrevOut:%d\n"), Conv, In, Out);
	}
	if (Conv == EXIT_CONV || Conv == ROLL_CONV) {
		if (In != IO_NOUSE) {
			m_bSmema[Conv].NextIn.IO = In;
			m_bSmema[Conv].NextIn.Use = true;
		}
		if (Out != IO_NOUSE) {
			m_bSmema[Conv].NextOut.IO = Out;
			m_bSmema[Conv].NextOut.Use = true;
		}
		TRACE(_T("[PWR] SetIO Conv:%d NextIn:%d NextOut:%d\n"), Conv, In, Out);
	}
}

UINT CSmemaControl::StartSmemaControl(LPVOID wParam) {
	bool bLoop = true;
	signed nArg[MAXSUBMSGNO] = { INITIALZE, INITIALZE, INITIALZE };
	CString strHostMsg;
	unsigned indx = 0;
	bool chkstatus = false;
	CSmemaControl* pThis = reinterpret_cast<CSmemaControl*>(wParam);
	SmemaControl OldSmema[MAX_CONV];
	for (int Conv = ENTRY_CONV; Conv <= pThis->LastConv; Conv++) {
		if (Conv == WORK2_CONV)
			continue;

		OldSmema[Conv].PrevIn.Status = IN_INIT;
		OldSmema[Conv].NextIn.Status = IN_INIT;
	}
	while (pThis->GetRunning() == true) {
		if (pThis->IsTerminated(THREAD_SMEMA_READTIME) == true) {
			TRACE(_T("[PWR] CSmemaControl(0x%X) Terminated\n"), pThis->m_ShowID);
			break;
		}
		chkstatus = InputTimeOne(pThis->m_bSmema[ENTRY_CONV].PrevIn.IO, INON, TIME20MS);

		pThis->m_bSmema[ENTRY_CONV].PrevIn.Status = (chkstatus == true) ? INON : INOFF;
		pThis->m_bSmema[ENTRY_CONV].NextIn.Status = pThis->m_bSmema[WORK1_CONV].PrevOut.Status;
		pThis->m_bSmema[WORK1_CONV].PrevIn.Status = pThis->m_bSmema[ENTRY_CONV].NextOut.Status;
		pThis->m_bSmema[WORK1_CONV].NextIn.Status = pThis->m_bSmema[EXIT_CONV].PrevOut.Status;
		pThis->m_bSmema[EXIT_CONV].PrevIn.Status = pThis->m_bSmema[WORK1_CONV].NextOut.Status;
		if (GetRollerUse() == true) {
			pThis->m_bSmema[EXIT_CONV].NextIn.Status = pThis->m_bSmema[ROLL_CONV].PrevOut.Status;
			pThis->m_bSmema[ROLL_CONV].PrevIn.Status = pThis->m_bSmema[EXIT_CONV].NextOut.Status;
		}
		unsigned lastConv = pThis->LastConv;
		if (lastConv < MAX_CONV) {
			chkstatus = InputTimeOne(pThis->m_bSmema[lastConv].NextIn.IO, INON, TIME20MS);
			pThis->m_bSmema[lastConv].NextIn.Status = (chkstatus == true) ? INON : INOFF;
		}
		if (gcPowerLog->IsShowConveyorLog() == true) {
			for (int Conv = ENTRY_CONV; Conv <= pThis->LastConv; Conv++) {
				if (Conv == WORK2_CONV)
					continue;

				if ((OldSmema[Conv].PrevIn.Status != pThis->m_bSmema[Conv].PrevIn.Status) || (OldSmema[Conv].NextIn.Status != pThis->m_bSmema[Conv].NextIn.Status)) {
					TRACE(_T("[PWR] %s PrevIn(Old:%d New:%d) NextIn(Old:%d New:%d)\n"),
						pThis->GetConvName(Conv),
						OldSmema[Conv].PrevIn.Status, pThis->m_bSmema[Conv].PrevIn.Status,
						OldSmema[Conv].NextIn.Status, pThis->m_bSmema[Conv].NextIn.Status);

					OldSmema[Conv].PrevIn.Status = pThis->m_bSmema[Conv].PrevIn.Status;
					OldSmema[Conv].NextIn.Status = pThis->m_bSmema[Conv].NextIn.Status;
				}
			}
		}
		ThreadSleep(THREAD_SMEMA_READTIME);
	};
	TRACE(_T("[PWR] CSmemaControl(0x%x) Quit\n"), pThis->m_ShowID);
	pThis->SetStart(false);
	pThis->SetEnd(true);
	return 0;
}

void CSmemaControl::Run() {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetRunning(true);
	SetEnd(false);
	SetThreadName(_T("thSmema"));
	lpStartAddress = (_beginthreadex_proc_type)StartSmemaControl;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	m_ShowID = nID;
	TRACE(_T("[PWR] CSmemaControl Thread ID:0x%04X(%s)\n"), m_ShowID, GetThreadName());
	strLog.Format(_T("[PWR] CSmemaControl Thread ID:0x%04X(%s)"), m_ShowID, (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
}

long CSmemaControl::CheckPrevSmema(long Conv) {
	long status = SMEMA_NOT_READY;
	status = m_bSmema[Conv].PrevIn.Status;
	return status;
}

long CSmemaControl::CheckNextSmema(long Conv) {
	long status = SMEMA_BUSY;
	status = m_bSmema[Conv].NextIn.Status;
	return status;
}

void CSmemaControl::PrevSmemaOut(long Conv, UBYTE output) {
	if (m_bSmema[Conv].PrevOut.Use == false)
		m_bSmema[Conv].PrevOut.Status = output;
	else
		OutputOne(m_bSmema[Conv].PrevOut.IO, output);
}

void CSmemaControl::NextSmemaOut(long Conv, UBYTE output) {
	if (m_bSmema[Conv].NextOut.Use == false)
		m_bSmema[Conv].NextOut.Status = output;
	else
		OutputOne(m_bSmema[Conv].NextOut.IO, output);
}

void CSmemaControl::ShowSmemaIO() {
	for (long ConvNo = ENTRY_CONV; ConvNo <= LastConv; ++ConvNo) {
		if (ConvNo == WORK2_CONV) continue;
		TRACE(_T("[PWR] Conv:%d PrevIn:%d(%d) PrevOut:%d NextIn:%d(%d) NextOut:%d\n"),
			ConvNo,
			m_bSmema[ConvNo].PrevIn.IO, InputOne(m_bSmema[ConvNo].PrevIn.IO),
			m_bSmema[ConvNo].PrevOut.IO,
			m_bSmema[ConvNo].NextIn.IO, InputOne(m_bSmema[ConvNo].NextIn.IO),
			m_bSmema[ConvNo].NextOut.IO);
	}
}

CString CSmemaControl::GetConvName(long Conv) {
	CString Name;

	switch (Conv) {
		case ENTRY_CONV:
			Name = _T("ENTRY ");
			break;
		case WORK1_CONV:
			Name = _T("WORK1 ");
			break;
		case EXIT_CONV:
			Name = _T("EXIT  ");
			break;
		case ROLL_CONV:
			Name = _T("ROLLER");
			break;
		default:
			Name = _T("NOCONV");
			break;
	}

	return Name;
}
