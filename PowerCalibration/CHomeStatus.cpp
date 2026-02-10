#include "pch.h"
#include "CHomeStatus.h"
#include "CApplicationTime.h"
#include "CThreadException.h"
#include "Cwmx3Axis.h"
#include "DefineThreadLoopTime.h"
#include "AxisInformation.h"
#include "VisionData.h"
#include "GlobalDefine.h"
#include "COriginSearch.h"

#include "Trace.h"
#include "GlobalData.h"
#include "LockDef.h"
//#include "ErrorCode.h"
#include "CPowerLog.h"
#include "CClinching.h"
#include "TwinTrayFeeder.h"
#include <thread>
#include <chrono>
#include "SingleTrayFeeder.h"
#include "SingleTrayFeederIO.h"
#include <typeinfo>
#include "CPowerIO.h"
#include "GlobalIODefine.h"

using namespace std;

#define TRACE_CLASS_AND_METHOD_AND_THIS_    TRACE("[PWR] %s::%s -> %s", typeid(CHomeStatus).name(), __func__, 

/*****************************************************************************/
/* Name Space                                                                */
/*****************************************************************************/
CHomeStatus* gcHomeStatus;
CHomeStatus::CHomeStatus() {
	m_ShowID = 0;
}

CHomeStatus::~CHomeStatus() {
}

void CHomeStatus::WaitAllAxisHomingThread() {
	INT_PTR indx;
	THREAD_STRUCT* pThreadInfo = NULL;
	bool bLoop = true;
	//long lTimeChk = 0;
	//CApplicationTime* pTime = new CApplicationTime();
	ULONGLONG GetTime = 0, Elapsed = 0;
	TRACE(_T("[PWR] ~CHomeStatus WaitAxisThread %d\n"), GetAxisThreadCount());
	for (indx = 0; indx < GetAxisThreadCount(); indx++) {
		bLoop = true;
		GetTime = _time_get();
		pThreadInfo = GetAxisThreadByIndex(indx);
		while (bLoop) {
			if (IsAliveThread(pThreadInfo) == false) {
				Elapsed = _time_elapsed(GetTime);
				TRACE(_T("[PWR] CHomeStatus Axis Thread ID:0x%04X(%s) Exit Elapsed:%d[ms]\n"), pThreadInfo->m_ID, pThreadInfo->m_StrName, Elapsed);
				ThreadSleep(THREAD_EXIT_SAFETIME);
				bLoop = false;
			}
			ThreadSleep(THREAD_ALIVE_CHECKTIME);
		}
	}
	//delete pTime;
	//pTime = NULL;
}

void CHomeStatus::Run() {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetRunning(true);
	SetEnd(false);
	SetThreadName(_T("thHomeStatus"));
	lpStartAddress = (_beginthreadex_proc_type)StartAllHoming;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	TRACE(_T("[PWR] All Homing Thread ID:0x%04X(%s)\n"), GetThreadID(), GetThreadName());
	strLog.Format(_T("[PWR] All Homing Thread ID:0x%04X(%s)"), GetThreadID(), (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
}

UINT CHomeStatus::StartAllHoming(LPVOID wParam) {
	INT_PTR indx = 0;
	signed nArg[MAXSUBMSGNO] = { INITIALZE, INITIALZE, INITIALZE };
	CString strAxis;
	Cwmx3Axis* pAxis;
	CString StrAxis;
	bool bLoop = true, bFirst = true, bHomingFail = false;
	CHomeStatus* pThis = reinterpret_cast<CHomeStatus*>(wParam);
	//CApplicationTime* pTime = new CApplicationTime();
	ULONGLONG GetTime = 0, Elapsed = 0;
	COriginSearch* pOriginSearch[MAXAXISNO] = { NULL, };
	long InCompleteCount = 0;
	for (indx = 0; indx < GetWmx3AxisCount(); indx++) {
		pAxis = GetWmx3AxisByIndex(indx);
		pAxis->SetInitializeEnd(false);
		pAxis->SetInitializeFail(false);
	}
	TRACE(_T("[PWR] ########## All Z axis(%d) Start ########## \n"), GetZAxisCount());
	GetTime = _time_get();
	for (indx = 0; indx < GetZAxisCount(); indx++) {
		StrAxis = GetZAxisByIndex(indx);
		pAxis = GetWmx3AxisByName(StrAxis);
		TRACE(_T("[PWR] %s,%d Homing Start\n"), StrAxis, pAxis->GetAxisIndex());
		pOriginSearch[pAxis->GetAxisIndex()] = new COriginSearch(StrAxis);
		pOriginSearch[pAxis->GetAxisIndex()]->Run();
		ThreadSleep(TIME10MS);
	}

	while (IsAllZAxisHomingComplete() == false) {
		bHomingFail = false;
		for (indx = 0; indx < GetZAxisCount(); indx++) {
			StrAxis = GetZAxisByIndex(indx);

			bHomingFail = IsOneAxisHomingFail(StrAxis);
			if (bHomingFail == true) {
				TRACE(_T("[PWR] %s Homing Failed\n"), StrAxis);
				pAxis = GetWmx3AxisByName(StrAxis);
				SendAlarm(HOMING_TIMOUT(pAxis->GetAxisIndex()), _T("TimeOut Origin Search"));
				return 0;
			}
		}
		if (bHomingFail == true) break;
		ThreadSleep(TIME1000MS);
	}
	
	if (bHomingFail == false && GetTTFUse() == true && CTTF) {
		long TTFHomingErr1 = NO_ERR;
		long TTFHomingErr2 = NO_ERR;
		TTFHomingErr1 = CTTF->TTFUnit[TTF1].startRun(UnitRunMode::TTF_HOME_RUN);
		TTFHomingErr2 = CTTF->TTFUnit[TTF2].startRun(UnitRunMode::TTF_HOME_RUN);

		if (TTFHomingErr1 != NO_ERR || TTFHomingErr2 != NO_ERR) {
			bHomingFail = true;
			TRACE(_T("[PWR][NEW TTF] ########## TTF axis Homing Fail! ########## \n"));
		}
	}
	if (bHomingFail == false) {
		TRACE(_T("[PWR] ########## All Z (%d) homing complete %d[ms]   ########## \n"), GetZAxisCount(), _time_elapsed(GetTime));

		bool singleTrayFeederHomingYFirst = false;//true면 y축 먼저 호밍한다는 뜻.
		if (GetUseSingleTrayFeeder() == true)//
		{
			SingleTrayFeeder& stfInstance = SingleTrayFeeder::GetInstance();
			SingleTrayFeederIO& stfIoInstance = SingleTrayFeederIO::GetInstance();
			stfIoInstance.StartMonitor();//문 열림 감시 준비

			if (stfIoInstance.GetPalletPickPositionSensorOn() == true) {
				singleTrayFeederHomingYFirst = false;//z축먼저
			}
			else {
				singleTrayFeederHomingYFirst = true;//y축먼저
			}

			Cwmx3Axis* stfYAxis = GetWmx3AxisByName(SingleTrayFeeder::getYAxisName());
			Cwmx3Axis* stfUpperZAxis = GetWmx3AxisByName(SingleTrayFeeder::getUpperZAxisName());
			Cwmx3Axis* stfLowerZAxis = GetWmx3AxisByName(SingleTrayFeeder::getLowerZAxisName());

			if (stfYAxis == NULL || stfUpperZAxis == NULL || stfLowerZAxis == NULL) {
				if (stfYAxis == NULL)
					TRACE(_T("[PWR] SingleTrayFeeder Y Axis is NULL\n"));
				if (stfUpperZAxis == NULL)
					TRACE(_T("[PWR] SingleTrayFeeder Upper Z Axis is NULL\n"));
				if (stfLowerZAxis == NULL)
					TRACE(_T("[PWR] SingleTrayFeeder Lower Z Axis is NULL\n"));
				TRACE(_T("[PWR] SingleTrayFeeder one of Axes is NULL\n"));
				SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("CHomeStatus StartAllHoming."));
				return 0;
			}

			if (stfIoInstance.GetMonitorReady() == false)//문열림감시준비완료 확인.
			{
				TRACE_CLASS_AND_METHOD_AND_THIS_"waiting monitor ready status..");
				std::this_thread::sleep_for(std::chrono::milliseconds(1000));
				if (stfIoInstance.GetMonitorReady() == false) {
					TRACE_CLASS_AND_METHOD_AND_THIS_"monitor still not ready for 1 sec. (need re-initialize MCS.) returns.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("CHomeStatus StartAllHoming."));
					return 0;
				}
			}

			bool sendPopup = false;
			unsigned long long timeBefore = _time_get();
			while (true) {
				if (stfInstance.isStfSimulation == true)//시뮬레이션일때는 문 닫힌거 안보고 지나간다. (여기서만)
				{
					TRACE_CLASS_AND_METHOD_AND_THIS_"door is open but 'bypass' for simulation. (try 'ON' these 3 IO inputs.)");
					gcPowerIO->ShowIOInfo(IN_STF_TRAY_DETECT);
					gcPowerIO->ShowIOInfo(IN_STF_UPPER_DOOR_CLOSE);
					gcPowerIO->ShowIOInfo(IN_STF_LOWER_DOOR_CLOSE);
					stfInstance.simuApi.SetInBit(6000, 1, 1);//Tray Detect Sensor
					stfInstance.simuApi.SetInBit(6001, 0, 1);//Upper Door Close
					stfInstance.simuApi.SetInBit(6001, 1, 1);//Lower Door Close
					break;
				}
				if (stfInstance.tryLockBothDoors() == true) {
					break;
				}
				SendPopupMessage(L"please close SingleTrayFeeder door to initialize/home.");
				if (stfInstance.isStfSimulation == true) {
					gcPowerIO->ShowIOInfo(IN_STF_TRAY_DETECT);
					gcPowerIO->ShowIOInfo(IN_STF_UPPER_DOOR_CLOSE);
					gcPowerIO->ShowIOInfo(IN_STF_LOWER_DOOR_CLOSE);
				}
				sendPopup = true;
				std::this_thread::sleep_for(std::chrono::milliseconds(3000));
				continue;
			}
			if (sendPopup == true) {
				SendPopupClose();
			}

			if (singleTrayFeederHomingYFirst == false)//Z축 먼저
			{
				//Z축 실시(두개 동시에)
				stfUpperZAxis;
				TRACE(_T("[PWR] %s,%d Homing Start\n"), stfUpperZAxis->GetAxisName(), stfUpperZAxis->GetAxisIndex());
				pOriginSearch[stfUpperZAxis->GetAxisIndex()] = new COriginSearch(stfUpperZAxis->GetAxisName());
				pOriginSearch[stfUpperZAxis->GetAxisIndex()]->Run();

				stfLowerZAxis;
				TRACE(_T("[PWR] %s,%d Homing Start\n"), stfLowerZAxis->GetAxisName(), stfLowerZAxis->GetAxisIndex());
				pOriginSearch[stfLowerZAxis->GetAxisIndex()] = new COriginSearch(stfLowerZAxis->GetAxisName());
				pOriginSearch[stfLowerZAxis->GetAxisIndex()]->Run();

				while (true) {
					if (IsOneAxisHomingComplete(stfUpperZAxis->GetAxisName()) == true && IsOneAxisHomingComplete(stfLowerZAxis->GetAxisName()) == true) {
						break;
					}

					if (IsOneAxisHomingFail(stfUpperZAxis->GetAxisName()) == true) {
						TRACE(_T("[PWR] %s Homing Failed\n"), stfUpperZAxis->GetAxisName());
						SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("CHomeStatus StartAllHoming."));
						return 0;
					}

					if (IsOneAxisHomingFail(stfLowerZAxis->GetAxisName()) == true) {
						TRACE(_T("[PWR] %s Homing Failed\n"), stfLowerZAxis->GetAxisName());
						SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("CHomeStatus StartAllHoming."));
						return 0;
					}

					ThreadSleep(TIME100MS);
				}
			}
			else//Y축 먼저
			{
				//Y축 실시.
				stfYAxis;
				TRACE(_T("[PWR] %s,%d Homing Start\n"), stfYAxis->GetAxisName(), stfYAxis->GetAxisIndex());
				pOriginSearch[stfYAxis->GetAxisIndex()] = new COriginSearch(stfYAxis->GetAxisName());
				pOriginSearch[stfYAxis->GetAxisIndex()]->Run();

				while (true) {
					if (IsOneAxisHomingComplete(stfYAxis->GetAxisName()) == true && pOriginSearch[stfYAxis->GetAxisIndex()]->IsEnd() == true)//y 먼저 호밍할 경우 매거진위치로 들어갈 때 까지 기다려야함. (movelastposition 단계가 끝날 때 까지)
					{
						break;
					}

					if (IsOneAxisHomingFail(stfYAxis->GetAxisName()) == true) {
						TRACE(_T("[PWR] %s Homing Failed\n"), stfYAxis->GetAxisName());
						SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("CHomeStatus StartAllHoming."));
						return 0;
					}

					ThreadSleep(TIME100MS);
				}
			}
			singleTrayFeederHomingYFirst;
			CString temp;
			temp.Format(L"SingleTrayFeeder first axis(axes) %s home done.", singleTrayFeederHomingYFirst == true ? L"STF_Y" : L"STF_UZ, STF_LZ");
			TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
		}

		if (GetClinchingUse() == true) {
			for (indx = 0; indx < GetWmx3AxisCount(); indx++) {
				TRACE(_T("[PWR] GetClinchingUse-1 %d\n"), indx);

				pAxis = GetWmx3AxisByIndex(indx);
				if (pAxis->GetAxisMap() != NON && pAxis->IsClinchingZ() == true) {
					strAxis = pAxis->GetAxisName();
					TRACE(_T("[PWR] %s,%d Homing Start\n"), strAxis, pAxis->GetAxisIndex());
					pOriginSearch[pAxis->GetAxisIndex()] = new COriginSearch(strAxis);
					pOriginSearch[pAxis->GetAxisIndex()]->Run();

					while (true) {
						if (IsOneAxisHomingComplete(strAxis) == true) {
							break;
						}
						else if (IsOneAxisHomingFail(strAxis) == true) {
							TRACE(_T("[PWR] %s Homing Failed\n"), StrAxis);
							SendAlarm(HOMING_TIMOUT(pAxis->GetAxisIndex()), _T("TimeOut Origin Search"));
							return 0;
						}

						ThreadSleep(TIME100MS);
					}
					break;
				}
			}
		}

		TRACE(_T("[PWR] ########## All axis(%d) Start ########## \n"), GetWmx3AxisCount());
		GetTime = _time_get();
		for (indx = 0; indx < GetWmx3AxisCount(); indx++) {
			pAxis = GetWmx3AxisByIndex(indx);
			if (pAxis->GetAxisMap() == NON) continue;
			if (pAxis->IsZAxis() == true) continue;
			if (pAxis->IsClinchingZ() == true) continue;
			//if (pAxis->IsSingleTrayFeeder() == true) continue;
			if (pAxis->IsSingleTrayFeeder() == true) {
				if (singleTrayFeederHomingYFirst == true)//y먼저
				{
					if (pAxis->IsStfY() == true) continue;
				}
				else//z먼저
				{
					if (pAxis->IsStfUpperZ() == true) continue;
					if (pAxis->IsStfLowerZ() == true) continue;
				}
			}
			strAxis = pAxis->GetAxisName();
			if (pAxis->IsConveyorAxis() == true) {
				pAxis->SetForceOriginOffset(0.000);
			}
            if (pAxis->IsTTFYAxis() == true || pAxis->IsTTFZAxis() == true) continue;

			TRACE(_T("[PWR] %s,%d Homing Start\n"), strAxis, pAxis->GetAxisIndex());
			pOriginSearch[pAxis->GetAxisIndex()] = new COriginSearch(strAxis);
			pOriginSearch[pAxis->GetAxisIndex()]->Run();
			ThreadSleep(TIME1MS);
		}
		while (IsAllAxisHomingComplete() == false) {
			InCompleteCount = GetAllAxisHomingInComplete();
			for (indx = 0; indx < GetWmx3AxisCount(); indx++) {
				pAxis = GetWmx3AxisByIndex(indx);
				strAxis = pAxis->GetAxisName();
				bHomingFail = IsOneAxisHomingFail(strAxis);
				if (bHomingFail == true) {
					TRACE(_T("[PWR] %s Homing Failed\n"), strAxis);
					SendAlarm(HOMING_TIMOUT(pAxis->GetAxisIndex()), _T("TimeOut Origin Search"));
					return 0;
				}
			}
			if (bHomingFail == true) break;
			ThreadSleep(TIME100MS);
		}
		if (bHomingFail == true) {
			TRACE(_T("[PWR] ########## All axis(%d) homing fail %d[ms]   ########## \n"), GetWmx3AxisCount(), _time_elapsed(GetTime));
			if (
				GetUseSingleTrayFeeder() == true
				&&
				IsOneAxisHomingFail(SingleTrayFeeder::GetInstance().getYAxisName()) == false
				&&
				IsOneAxisHomingFail(SingleTrayFeeder::GetInstance().getUpperZAxisName()) == false
				&&
				IsOneAxisHomingFail(SingleTrayFeeder::GetInstance().getLowerZAxisName()) == false
				) {
				SingleTrayFeeder::GetInstance().homeDone();
			}
		}
		else {
			TRACE(_T("[PWR] ########## All axis(%d) homing complete %d[ms]   ########## \n"), GetWmx3AxisCount(), _time_elapsed(GetTime));
			if (GetUseSingleTrayFeeder() == true) SingleTrayFeeder::GetInstance().homeDone();
		}
	}

	// Homing Fail
	if (bHomingFail == true) {
		for (indx = 0; indx < GetWmx3AxisCount(); indx++) {
			pAxis = GetWmx3AxisByIndex(indx);
			pAxis->SetInitializeEnd(false);
			pAxis->SetInitializeFail(true);
		}
	}
	else {
		//pThis->Y2ShiftAutoInit(FRONT_GANTRY);
	}

    if (GetTTFUse() == true && CTTF) {
        CTTF->TTFUnit[TTF1].stopToRunTTF();
        CTTF->TTFUnit[TTF2].stopToRunTTF();
    }

	gUpdateVisionData(FRONT_VISION, 0, 1);
	SendCameraRecognitionOffset(FRONT_GANTRY);
	//delete pTime;
	TRACE(_T("[PWR] CHomeStatus(0x%x) Quit\n"), pThis->GetThreadID());

	for (indx = 0; indx < MAXAXISNO; indx++) {
		while (true) {
			if (pOriginSearch[indx] == NULL) {
				break;
			}
			if (pOriginSearch[indx] != NULL && pOriginSearch[indx]->IsEnd() == true) {
				delete pOriginSearch[indx];
				break;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(100));
			continue;
		}
	}
	pThis->SetRun(false);
	pThis->SetEnd(true);
	return 0;
}

void CHomeStatus::AddAxisThreadID(THREAD_STRUCT* pThreadInfo) {
	m_HomingAxisIDArray.Add(pThreadInfo);
}

THREAD_STRUCT* CHomeStatus::GetAxisThreadByIndex(INT_PTR indx) {
	THREAD_STRUCT* pThreadInfo = NULL;
	ASSERT(indx < m_HomingAxisIDArray.GetCount());
	pThreadInfo = m_HomingAxisIDArray.GetAt(indx);
	return pThreadInfo;
}

INT_PTR CHomeStatus::GetAxisThreadCount() {
	return m_HomingAxisIDArray.GetCount();
}

void CHomeStatus::RemoveAxisThread(INT_PTR indx) {
	ASSERT(indx < m_HomingAxisIDArray.GetCount());
	m_HomingAxisIDArray.RemoveAt(indx);
}

int CHomeStatus::GetAxisThreadIDByIndex(INT_PTR indx) {
	THREAD_STRUCT* pThreadInfo = NULL;
	pThreadInfo = GetAxisThreadByIndex(indx);
	return pThreadInfo->m_ID;
}

long CHomeStatus::Y2ShiftAutoInit(long Gantry) {
	Y2SHIFT_AUTOINIT y2ShiftAutoInit = GetY2ShiftAutoInit();
	CString strAxis;
	Cwmx3Axis* pAxis;
	INT_PTR indx = 0;
	bool Y1HomingComplete = false;
	bool Y1HomingFail = false;

	if (y2ShiftAutoInit.Use == false) {
		TRACE(_T("[PWR] Y2ShiftAutoInit %s Nouse\n"), strAxis);
		return NO_ERR;
	}

	for (indx = 0; indx < GetWmx3AxisCount(); indx++) {
		pAxis = GetWmx3AxisByIndex(indx);
		if (pAxis->GetAxisMap() == NON) continue;
		if (pAxis->IsY1Axis(Gantry) == false) continue;
		strAxis = pAxis->GetAxisName();

		Y1HomingComplete = false;
		Y1HomingFail = false;

		while (1) {
			Y1HomingComplete = IsOneAxisHomingComplete(strAxis);
			if (Y1HomingComplete == true) {
				break;
			}

			Y1HomingFail = IsOneAxisHomingFail(strAxis);
			if (Y1HomingFail == true) {
				TRACE(_T("[PWR] Y2ShiftAutoInit %s Homing Failed\n"), strAxis);
				return HOMING_FAIL(pAxis->GetAxisIndex());
			}

			ThreadSleep(TIME10MS);
		}

		ThreadSleep(TIME100MS);

		bool torqueOver = false;
		double y1torque = 0.0;
		double y2torque = 0.0;

		for (long cnt = 0; cnt < 10; cnt++) {
			y1torque = ReadActualTorque(strAxis);
			y2torque = ReadActualTorque(pAxis->GetSlaveAxisName());
			if (y2ShiftAutoInit.TorqueLimit < abs(y1torque) || y2ShiftAutoInit.TorqueLimit < abs(y2torque)) {
				TRACE(_T("[PWR] Y2ShiftAutoInit %s Torque Over Y1:%.1f Y2:%.1f\n"), strAxis, y1torque, y2torque);
				torqueOver = true;
				break;
			}
			ThreadSleep(TIME10MS);
		}

		if (torqueOver == false) {
			TRACE(_T("[PWR] Y2ShiftAutoInit %s Torque pass\n"), strAxis, y1torque, y2torque);
			return NO_ERR;
		}

		TRACE(_T("[PWR] Y2ShiftAutoInit %s Init Shift Start Y1:%.1f Y2:%.1f\n"), strAxis, y1torque, y2torque);

		ClearY2Shift(FRONT_GANTRY);
		std::unique_ptr<COriginSearch> pOriginSearch(new COriginSearch(strAxis));
		pOriginSearch->Run();

		ThreadSleep(TIME100MS);

		Y1HomingComplete = false;
		Y1HomingFail = false;

		while (1) {
			Y1HomingComplete = IsOneAxisHomingComplete(strAxis);
			if (Y1HomingComplete == true) {
				break;
			}

			Y1HomingFail = IsOneAxisHomingFail(strAxis);
			if (Y1HomingFail == true) {
				TRACE(_T("[PWR] Y2ShiftAutoInit %s Homing Failed\n"), strAxis);
				return HOMING_FAIL(pAxis->GetAxisIndex());
			}

			ThreadSleep(TIME10MS);
		}

		ThreadSleep(TIME100MS);

	}
	TRACE(_T("[PWR] Y2ShiftAutoInit %s Complete\n"), strAxis);

	return NO_ERR;
}

void CHomeStatus::RemoveAllAxis() {
	while (GetAxisThreadCount() > 0) {
		RemoveAxisThread(0);
		ThreadSleep(TIME1MS);
	}
}
#undef TRACE_CLASS_AND_METHOD_AND_THIS_
