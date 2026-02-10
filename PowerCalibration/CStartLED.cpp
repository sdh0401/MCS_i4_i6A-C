#include "pch.h"
#include "CStartLED.h"
#include "GlobalDefine.h"
#include "vision.h"
#include "DefineThreadLoopTime.h"
#include "Trace.h"
#include "GlobalData.h"
#include "AxisInformation.h"
#include "CPowerLog.h"
#include "VisionData.h"
#include "CPowerCalibrationData.h"

CStartLED* gcStartLED;
CStartLED::CStartLED() {
	InitReferenceGrayTable();
}

CStartLED::~CStartLED() {
}

void CStartLED::SetCamera(int cam) {
	m_Cam = cam;
}


//void CStartLED::SetCamChannel(int channel)
//{
//    m_Channel = channel;
//}

void CStartLED::LED_ON_CHANNEL(int channel, int LEDValue) {
	if (channel == 0)
		gLedOn(m_Cam, LEDValue, 0, 0, false);
	else if (channel == 1)
		gLedOn(m_Cam, 0, LEDValue, 0, false);
	else if (channel == 2)
		gLedOn(m_Cam, 0, 0, LEDValue, false);
}

void CStartLED::InitReferenceGrayTable() {
	int m_LEDReferenceGray[CAM_TYPE_NUM][LED_CHANNEL_CNT][LED_CAL_SECTION_COUNT] = { 0, };

	for (int _camType = 0; _camType < CAM_TYPE_NUM; _camType++) {
		for (int _ch = 0; _ch < LED_CHANNEL_CNT; _ch++) {
			for (int _sect = 0; _sect < LED_CAL_SECTION_COUNT; _sect++) {
				int _gray = (int)((float)LED_VAL_MAX / (float)LED_CAL_SECTION_COUNT) * (_sect + 1);
				gcPowerCalibrationData->SetLEDReferenceGray(_camType, _ch, _sect, _gray);
			}
		}
	}

}

long CStartLED::StartLEDCalibration() {
	int Err = 0;
	long CamNo[MAXCAMNO] = { 0, };
	long Result[MAXCAMNO] = { 0, };


	long SectionLevel_Offset[LED_CHANNEL_CNT][LED_CAL_SECTION_COUNT] = { 0, };
	//long FinalOffset[LED_CAL_SECTION_COUNT] = { 0, };

	int nLEDValueMax;
	//int nSectionCount;

	nLEDValueMax = LED_VAL_MAX;


	gLedAllOff(); //조명 모두 OFF

	int nLEDUnit = nLEDValueMax / LED_CAL_SECTION_COUNT;


	int channelCnt = LED_CHANNEL_CNT;
	if (m_Cam == FHCAM || m_Cam == RHCAM) channelCnt = 2;

	for (int ch = 0; ch < channelCnt; ch++) {
		long _expTime = 10;

		_expTime = gcPowerCalibrationData->GetLEDCalCamExpTime(GetCamType(m_Cam), ch);

		//if (m_Cam == FHCAM || m_Cam == RHCAM)
		//{
		//    _expTime = 10;
		//}
		//else//Module Cam
		//{
		//    if (ch == 0) //TOP
		//    {
		//        _expTime = 5;
		//    }
		//    else if (ch == 1) //MID
		//    {
		//        _expTime = 9;
		//    }
		//    else if (ch == 2) //bottom
		//    {
		//        _expTime = 7;
		//    }
		//}
		Err = gSetExposureTime(m_Cam, _expTime);

		int nLEDOffset = 0;
		int nTryCount = 50;
		int nOffsetMax = 100;

		for (int i = 0; i < LED_CAL_SECTION_COUNT; i++) {
			//현재 Gray와 Ref 테이블 Gray 비교 후 허용수치 이상 벗어나는 경우
			//Offset 적용후 조명 ON -> 다시 비교 -> Spec In 까지 반복

			bool bFind = false;

			int nValue = (i + 1) * nLEDUnit;

			for (int n = 0; n < nTryCount; n++) {
				int _val = nValue + nLEDOffset;

				if (_val <= 0) {
					SectionLevel_Offset[ch][i] = -(nValue - 1);
					bFind = true;
					break;
				}
				if (_val > 250) //250을 넘겼으면 마지막에 찾은 옵셋으로 한다.
				{
					SectionLevel_Offset[ch][i] = 250 - nValue;
					bFind = true;
					break;
				}

				LED_ON_CHANNEL(ch, _val);
				ThreadSleep(TIME500MS);

				CamNo[0] = m_Cam;
				gRequestCurrentImageGray(CamNo, 1, Result); //Get Cur Gray from Vision
				int _curGray = Result[0];

				int _refGray = gcPowerCalibrationData->GetLEDReferenceGray(GetCamType(m_Cam), ch, i);
				if (_refGray == 0) {
					TRACE(_T("[PWR] StartLEDCalibration: Error!! Reference Gray is zero(0). Check 'LEDReferenceGray.db' File.\n"));

					Err = 2;
					return Err;
				}

				TRACE(_T("[PWR] StartLEDCalibration: Cam(%d) Channel(%d) Section(%d) Val(%d) Offset(%d) Gray Ref(%d),Cur(%d)\n"),
					m_Cam,
					ch + 1,
					i + 1,
					nValue,
					nLEDOffset,
					_refGray, _curGray);

				int _diff = _refGray - _curGray;
				if (abs(_diff) <= LED_GRAY_CAL_DIFF_TOL) //SPEC IN
				//if (abs(_diff) <= 250) //SPEC IN
				{
					SectionLevel_Offset[ch][i] = nLEDOffset;
					bFind = true;

					break;
				}
				else {
					//Ref보다 Current가 더 밝을때
					if (_diff < 0) {
						if (abs(_diff) >= 10) {
							nLEDOffset -= 3;
						}
						else {
							nLEDOffset--;
						}
					}
					else //Ref보다 Current가 어두울 때
					{
						if (abs(_diff) >= 10) {
							nLEDOffset += 3;
						}
						else {
							nLEDOffset++;
						}
					}

					if (abs(nLEDOffset) > nOffsetMax) {
						gLedAllOff();

						TRACE(_T("[PWR] StartLEDCalibration: Error!! LED Offset is over limit. (%d) \n"), nOffsetMax);

						Err = 2;
						return Err;
					}
				}
			}

			//Offset 탐색 실패시
			if (bFind == false) {
				TRACE(_T("[PWR] StartLEDCalibration : Error! Find Offset Fail!\n"));

				Err = 1;
				return Err;
			}
		}
	}


	//Offset Table 검증
	//Offset 적용하여 한번 더 Gray Data 출력
	for (int ch = 0; ch < channelCnt; ch++) {
		long _expTime = 10;
		_expTime = gcPowerCalibrationData->GetLEDCalCamExpTime(GetCamType(m_Cam), ch);

		Err = gSetExposureTime(m_Cam, _expTime);

		for (int i = 0; i < LED_CAL_SECTION_COUNT; i++) {
			int nValue = (i + 1) * nLEDUnit;

			int _val = nValue + SectionLevel_Offset[ch][i];

			LED_ON_CHANNEL(ch, _val);
			ThreadSleep(TIME500MS);

			CamNo[0] = m_Cam;
			gRequestCurrentImageGray(CamNo, 1, Result); //Get Cur Gray from Vision
			int _curGray = Result[0];

			int _refGray = gcPowerCalibrationData->GetLEDReferenceGray(GetCamType(m_Cam), ch, i);

			TRACE(_T("[PWR] StartLEDCalibration: Offset Validation Check-> Cam(%d) Channel(%d) Section(%d) Val(%d) Offset(%d) Gray Ref(%d) Cur(%d) Diff(%d)\n"),
				m_Cam,
				ch + 1,
				i + 1,
				nValue,
				SectionLevel_Offset[ch][i],
				_refGray, _curGray,
				_curGray - _refGray
			);
		}
	}
	gLedAllOff();

	for (int ch = 0; ch < channelCnt; ch++) {
		for (int i = 0; i < LED_CAL_SECTION_COUNT; i++) {
			if (gcPowerCalibrationData->SetLEDValueOffset(m_Cam, ch, i, SectionLevel_Offset[ch][i]) == false) {
				TRACE(_T("[PWR] StartLEDCalibration: SetLEDValueOffset - Invalid index error! \n"));

				Err = 3;
				return Err;
			}
		}
	}
	gcPowerCalibrationData->WriteLEDValueOffset();

	return Err;
}

int CStartLED::GetCamType(int cam) {
	int camType = CAM_TYPE_MODULE;

	if (cam == FHCAM || cam == RHCAM) {
		camType = CAM_TYPE_HEAD;
	}

	return camType;
}

void CStartLED::RunSaveRefGray() {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetRunning(true);
	SetEnd(false);
	SetThreadName(_T("thSaveLEDReferenceGray"));
	lpStartAddress = (_beginthreadex_proc_type)RunThreadSaveRefGray;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	TRACE(_T("[PWR] Save LED Reference Gray Thread ID:0x%04X(%s)\n"), GetThreadID(), GetThreadName());
	strLog.Format(_T("[PWR]  Save LED Reference Gray Thread ID:0x%04X(%s)"), GetThreadID(), (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
}


UINT CStartLED::RunThreadSaveRefGray(LPVOID wParam) {
	CStartLED* pThis = reinterpret_cast<CStartLED*>(wParam);
	long Err = NO_ERR;

	//Err = pThis->StartSaveReferenceGrayTable();

	CString strMsg;

	//strMsg.Format(_T("%d,%d"), Err, pThis->m_Gantry);
	//SendToHMI(HMI_CMD1ST_3, HMI_CMD2ND_110, HMI_CMD3RD_01, strMsg);

	pThis->SetRun(false);
	pThis->SetEnd(true);
	return Err;

}


void CStartLED::RunLEDCal() {
	CString strLog;
	HANDLE nHandle;
	DWORD nID = NULL;
	_beginthreadex_proc_type lpStartAddress;
	SetRunning(true);
	SetEnd(false);
	SetThreadName(_T("thLEDCalibration"));
	lpStartAddress = (_beginthreadex_proc_type)RunThreadLEDCalibration;
	nHandle = (HANDLE)_beginthreadex(nullptr, 0, lpStartAddress, this, 0, (unsigned*)&nID);
	if (nHandle != INVALID_HANDLE_VALUE)
		SetThreadHandle(nHandle);
	if (nID != NULL)
		SetThreadID(nID);
	TRACE(_T("[PWR] LED Calibration Thread ID:0x%04X(%s)\n"), GetThreadID(), GetThreadName());
	strLog.Format(_T("[PWR] LEDCalibration Thread ID:0x%04X(%s)"), GetThreadID(), (LPCTSTR)GetThreadName());
	gcPowerLog->Logging(strLog);
}


UINT CStartLED::RunThreadLEDCalibration(LPVOID wParam) {
	CStartLED* pThis = reinterpret_cast<CStartLED*>(wParam);
	long Err = NO_ERR;

	Err = pThis->StartLEDCalibration();

	CString strMsg;

	strMsg.Format(_T("%d"), Err);
	SendToHMI(HMI_CMD1ST_3, HMI_CMD2ND_110, HMI_CMD3RD_06, strMsg);

	pThis->SetRun(false);
	pThis->SetEnd(true);
	return Err;
}