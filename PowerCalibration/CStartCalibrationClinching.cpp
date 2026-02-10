#include "pch.h"
#include "CStartCalibrationClinching.h"
#include "GlobalDefine.h"
#include "vision.h"
#include "DefineThreadLoopTime.h"
#include "Trace.h"
#include "GlobalData.h"
#include "AxisInformation.h"
#include "CPowerLog.h"
#include "VisionData.h"
#include "CPowerCalibrationData.h"
//#include "ErrorCode.h"
#include "CClinching.h"
#include <deque>

CStartCalibrationClinching* gcStartCalibrationClinching;
CStartCalibrationClinching::CStartCalibrationClinching() {
	m_JigThickness = 2.000;
}

CStartCalibrationClinching::~CStartCalibrationClinching() {
}

void CStartCalibrationClinching::SetJigThickness(double thickness) {
	m_JigThickness = thickness;

	TRACE(_T("[PWR] Clinching SetJigThickness:%.3f\n"), thickness);

}

double CStartCalibrationClinching::GetJigThickness() {
	return m_JigThickness;
}

long CStartCalibrationClinching::TeachClinchingZ() {
	long Err = NO_ERR;
	CString strAxis = gcClinching->GetAxisNameCliZ();
	HeightMeasurementControl(TRUE);

	Err = OneOriginSearch(strAxis, gGetHomePosition(GetAxisIndexFromAliasName(strAxis)));
	if (Err != NO_ERR) {
		SendAlarm(Err, _T("TeachClinchingZ Homing Error"));
		return Err;
	}





	return 0;
}

long CStartCalibrationClinching::TeachClinchingR() {
	long Err = NO_ERR;
	long RetVis = NO_ERR;
	CString strCliX = gcClinching->GetAxisNameCliX();
	CString strCliY = gcClinching->GetAxisNameCliY();
	CString strCliR = gcClinching->GetAxisNameCliR();
	Point_XY ptCliXY;
	Point_XYRE markResult;
	double ratio = 0.5;
	double jigThick = GetJigThickness();
	long inspectCamera = FHCAM;
	double targetR = 0.000;
	double specInRange = 0.05;
	bool specIn = false;
	double originOld;
	double originNew;
	long AxisNoR;
	long Gantry = FRONT_GANTRY;

	ptCliXY.x = ReadPosition(strCliX);
	ptCliXY.y = ReadPosition(strCliY);

	MoveZAllUpLimit(Gantry, ratio);
	MoveZAllUpLimitWait(Gantry, TIME10000MS);


	Err = LinearIntplPosWaitDelayedPosSet(Gantry, TBL_CAMERA, ptCliXY, ratio, 0.01, TIME50MS, TIME30000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] TeachClinchingR LinearIntplPosWaitDelayedPosSet Err:%d\n"), Err);
		return Err;
	}

	gLedOn(FHCAM, 30, 0, 0);

	Err = gcClinching->MoveCliZ(jigThick, ratio, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] TeachClinchingR MoveCliZ Err:%d\n"), Err);
		return Err;
	}

	for (long tryCount = 0; tryCount < 6; tryCount++) {
		Err = gcClinching->MoveCliR(targetR, ratio, true);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR] TeachClinchingR MoveCliR Err:%d\n"), Err);
			return Err;
		}

		ThreadSleep(TIME500MS);

		//markResult = ginspectROriginMark(inspectCamera, 0);
		markResult = ginspectMarkTypeSelect(inspectCamera, 0, 6);
		RetVis = gGetVisionCommandResult(FRONT_VISION);
		Err = gGetVisionErrorCode(FRONT_VISION);

		if (RetVis != NO_ERR) {
			TRACE(_T("[PWR] TeachClinchingR inspectROriginMark Err:%d\n"), Err);
			targetR = targetR + 30.0;
			continue;
		}

		if (std::fabs(markResult.r) < specInRange) {
			TRACE(_T("[PWR] TeachClinchingR markResult Try:%d R:%.3f SpecIn\n"), tryCount, markResult.r);

			specIn = true;
			break;
		}
		else {
			targetR = targetR - markResult.r;
			TRACE(_T("[PWR] TeachClinchingR markResult Try:%d R:%.3f Next:%.3f\n"), tryCount, markResult.r, targetR);
		}
	}

	if (specIn == false) {
		TRACE(_T("[PWR] TeachClinchingR Over Limit\n"));
		return Err;
	}

	AxisNoR = GetAxisIndexFromAliasName(strCliR);
	originOld = gGetHomePosition(AxisNoR);

	originNew = originOld + (0.000 - targetR) + 90.0;

	gSetHomePosition(AxisNoR, originNew);
	gWriteHomePosition(Gantry);

	Err = OneOriginSearch(strCliR, originNew);
	if (Err != NO_ERR) {
		SendAlarm(Err, _T("TeachClinchingR Homing Error"));
		return Err;
	}

	return Err;
}

long CStartCalibrationClinching::TeachClinchingXYHome() {
	long Err = NO_ERR;
	long RetVis = NO_ERR;
	CString strCliX = gcClinching->GetAxisNameCliX();
	CString strCliY = gcClinching->GetAxisNameCliY();
	long AxisNoCliX = GetAxisIndexFromAliasName(strCliX);
	long AxisNoCliY = GetAxisIndexFromAliasName(strCliY);
	double originOldCliX = gGetHomePosition(AxisNoCliX);
	double originOldCliY = gGetHomePosition(AxisNoCliY);
	double originNewCliX;
	double originNewCliY;
	double currentPositionCliX;
	double currentPositionCliY;

	long Gantry = FRONT_GANTRY;
	double ratio = 0.5;
	long inspectCamera = FHCAM;
	double jigThick = GetJigThickness();
	Point_XYRE markResult;
	Point_XY ptGantry;
	bool markFind = false;


	Clinching2DCompensationOff();

	//gLedOn(inspectCamera, 50, 50, 0);
	gLedOn(FHCAM, 30, 0, 0);

	Err = MoveZAllUpLimit(Gantry, ratio);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] TeachClinchingXYHome MoveZAllUpLimit Err:%d\n"), Err);
		return Err;
	}

	Err = MoveZAllUpLimitWait(Gantry, TIME10000MS);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] TeachClinchingXYHome MoveZAllUpLimitWait Err:%d\n"), Err);
		return Err;
	}

	Err = gcClinching->MoveCliR(0.000, ratio, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] TeachClinchingXYHome MoveCliR Err:%d\n"), Err);
		return Err;
	}

	jigThick = 0.000;
	Err = gcClinching->MoveCliZ(jigThick, ratio, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] TeachClinchingXYHome MoveCliR Err:%d\n"), Err);
		return Err;
	}

	Point_XY ptCliXY;
	ptCliXY.x = ReadPosition(strCliX) + 0.1;
	ptCliXY.y = ReadPosition(strCliY) + 0.1;
	Err = gcClinching->MoveCliXY(ptCliXY, ratio);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] TeachClinchingXYHome MoveCliXY Err:%d\n"), Err);
		return Err;
	}

	ptGantry = gReadGantryPosition(Gantry);

	for (long tryCount = 0; tryCount < CAL_ALIGNOFFSET_MODULE_COUNT; tryCount++) {
		Err = LinearIntplPosWaitDelayedPosSet(Gantry, TBL_CAMERA, ptGantry, ratio, 0.010, TIME50MS, TIME30000MS);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR] TeachClinchingXYHome LinearIntplPosWaitDelayedPosSet Err:%d\n"), Err);
			return 1;
		}

		ThreadSleep(TIME500MS);
		//markResult = gCatchMark(inspectCamera, NZLCENTERMARK_HEADCAM);
		//markResult = markRecognitionRepeat(inspectCamera, NZLCENTERMARK_HEADCAM, 3, TIME10MS);
		markResult = ginspectMarkTypeSelect(inspectCamera, NZLCENTERMARK_HEADCAM, 6);

		if (markResult.exe != 1) {
			Err = RECOGNITION_MARK_FAIL;
			TRACE(_T("[PWR] TeachClinchingXYHome CatchMark Err:%d\n"), Err);
			return Err;
		}

		if (std::fabs(markResult.x) < CAL_ALIGNOFFSET_MAX && std::fabs(markResult.y) < CAL_ALIGNOFFSET_MAX) {
			TRACE(_T("[PWR] TeachClinchingXYHome Find Current PositionXY %.3f,%.3f\n"), markResult.x, markResult.y);
			markFind = true;
			break;
		}

		ptGantry.x += markResult.x;
		ptGantry.y += markResult.y;
	}

	if (markFind == false) {
		Err = RECOGNITION_MARK_FAIL;
		TRACE(_T("[PWR] TeachClinchingXYHome Spec In Fail\n"));
		return Err;
	}

	currentPositionCliX = ReadPosition(strCliX);
	currentPositionCliY = ReadPosition(strCliY);

	originNewCliX = originOldCliX + (ptGantry.x - currentPositionCliX);
	originNewCliY = originOldCliY + (ptGantry.y - currentPositionCliY);

	gcPowerCalibrationData->SetHomePosition(AxisNoCliX, originNewCliX);
	gcPowerCalibrationData->SetHomePosition(AxisNoCliY, originNewCliY);
	gcPowerCalibrationData->WriteHomePosition(FRONT_GANTRY);

	WritePosition(strCliX, ptGantry.x);
	WritePosition(strCliY, ptGantry.y);

	gLedAllOff();
	return Err;
}

long CStartCalibrationClinching::ClinchingXY2DCompen() {
	long Err = NO_ERR;
	long gantry = FRONT_GANTRY;
	Point_XY startPosition;
	Point_XY endPosition;
	double pitch = CAL_2D_PITCH;
	Limit cliX = GetLimit((unsigned)PowerAxis::CLI_X);
	Limit cliY = GetLimit((unsigned)PowerAxis::CLI_Y);

	Point_XY stroke;
	double ratio = 0.5;

	stroke.x = GetLimit((unsigned)PowerAxis::CLI_X).plus - GetLimit((unsigned)PowerAxis::CLI_X).minus - pitch;
	stroke.y = GetLimit((unsigned)PowerAxis::CLI_Y).plus - GetLimit((unsigned)PowerAxis::CLI_Y).minus - pitch;

	long cntX = (long)(stroke.x / pitch) + 1;
	long cntY = (long)(stroke.y / pitch) + 1;

	startPosition.x = GetLimit((unsigned)PowerAxis::CLI_X).minus + (pitch * 0.5);
	startPosition.y = GetLimit((unsigned)PowerAxis::CLI_Y).minus + (pitch * 0.5);

	endPosition.x = startPosition.x + (pitch * (cntX - 1));
	endPosition.y = startPosition.y + (pitch * (cntY - 1));

	TRACE(_T("[PWR] ClinchingXY2DCompen StartXY %.3f %.3f, EndXY %.3f %.3f, CntXY %d %d\n"),
		startPosition.x, startPosition.y, endPosition.x, endPosition.y, cntX, cntY);

	std::deque<Point_XY> measurePositionList;
	Point_XY tempXY;
	for (long y = 0; y < cntY; y++) {
		for (long x = 0; x < cntX; x++) {
			tempXY.x = startPosition.x + pitch * x;
			tempXY.y = startPosition.y + pitch * y;
			measurePositionList.push_back(tempXY);
		}
	}


	double convWidth = GetLimit((unsigned)PowerAxis::FCONV).plus - 1.0;
	Err = MoveConvWidth(FRONT_CONV, convWidth);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("ClinchingXY2DCompen MoveConvWidth Error"));
		return Err;
	}

	Err = MoveZAllUpLimit(gantry, ratio);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("ClinchingXY2DCompen MoveZAllUpLimit Error"));
		return Err;
	}

	//Err = gcClinching->MoveCliZ(GetJigThickness(), ratio, true);
	Err = gcClinching->MoveCliZ(0.000, ratio, true);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("ClinchingXY2DCompen MoveCliZ Error"));
		return Err;
	}

	Err = gcClinching->MoveCliR(0.000, ratio, true);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("ClinchingXY2DCompen MoveCliR Error"));
		return Err;
	}

	Point_XY measurePosition;
	Point_XYRE markResult;
	std::deque<Point_XYRE> markResultList;

	gLedOn(FHCAM, 30, 0, 0);

	for (long measureCnt = 0; measureCnt < measurePositionList.size(); measureCnt++) {
		measurePosition = measurePositionList.at(measureCnt);

		Err = LinearIntplPosWaitDelayedPosSet(gantry, TBL_CAMERA, measurePosition, ratio, 0.003, TIME50MS, TIME30000MS, false);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("ClinchingXY2DCompen MoveXY Error"));
			return Err;
		}

		Err = gcClinching->MoveCliXY(measurePosition, ratio);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("ClinchingXY2DCompen MoveCliXY Error"));
			return Err;
		}

		Err = WaitDelayedPosSet(gantry, TBL_CAMERA, measurePosition, ratio, 0.003, TIME50MS, TIME30000MS);
		if (Err != NO_ERR) {
			Err = SendAlarm(Err, _T("ClinchingXY2DCompen MoveXY Wait Error"));
			return Err;
		}

		ThreadSleep(TIME100MS);

		//markResult = markRecognitionRepeat(FHCAM, CLINCHINGCENTERMARK_HEADCAM, 1, TIME10MS);
		markResult = ginspectMarkTypeSelect(FHCAM, NZLCENTERMARK_HEADCAM, 6);
		if (markResult.exe != 1) {
			gLedAllOff();
			Err = RECOGNITION_MARK_FAIL;
			Err = SendAlarm(Err, _T("ClinchingXY2DCompen markRecognitionRepeat Error"));
			return Err;
		}

		markResult.x = -1.0 * markResult.x;
		markResult.y = -1.0 * markResult.y;
		markResultList.push_back(markResult);
	}

	gLedAllOff();

	Err = gcClinching->MoveCliXY(startPosition, ratio);
	if (Err != NO_ERR) {
		Err = SendAlarm(Err, _T("ClinchingXY2DCompen MoveCliXY Error"));
		return Err;
	}

	gcPowerCalibrationData->SetClinchingXY2DCount(cntX, cntY);
	gcPowerCalibrationData->SetClinchingXY2DStart(startPosition);

	for (long i = 0; i < markResultList.size(); i++) {
		gcPowerCalibrationData->SetClinchingXY2DCompen(i, markResultList.at(i));
	}

	gcPowerCalibrationData->SaveClinchingXY2D();


	return Err;
}

long CStartCalibrationClinching::ClinchingRotateOffset() {
	long Err = NO_ERR;
	long RetVis = NO_ERR;
	CString strCliX = gcClinching->GetAxisNameCliX();
	CString strCliY = gcClinching->GetAxisNameCliY();
	CString strCliR = gcClinching->GetAxisNameCliR();
	Point_XY ptCliXY;
	Point_XYRE markResult;
	double ratio = 0.5;
	double jigThick = GetJigThickness();
	long inspectCamera = FHCAM;
	double targetR = 0.000;
	double specInRange = 0.05;
	bool specIn = false;
	long Gantry = FRONT_GANTRY;
	bool markFind = false;
	Point_XY ptGantry;
	double offsetR = 10.000;

	ptCliXY.x = ReadPosition(strCliX);
	ptCliXY.y = ReadPosition(strCliY);

	MoveZAllUpLimit(Gantry, ratio);
	MoveZAllUpLimitWait(Gantry, TIME10000MS);

	gLedOn(FHCAM, 30, 0, 0);

	jigThick = 0.000;
	Err = gcClinching->MoveCliZ(jigThick, ratio, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] ClinchingRotateOffset MoveCliZ Err:%d\n"), Err);
		return Err;
	}

	targetR = 0.000;
	Err = gcClinching->MoveCliR(targetR, ratio, true);
	if (Err != NO_ERR) {
		TRACE(_T("[PWR] ClinchingRotateOffset MoveCliR Err:%d\n"), Err);
		return Err;
	}

	ptGantry = gReadGantryPosition(Gantry);

	for (long tryCount = 0; tryCount < CAL_ALIGNOFFSET_MODULE_COUNT; tryCount++) {
		Err = LinearIntplPosWaitDelayedPosSet(Gantry, TBL_CAMERA, ptGantry, ratio, 0.010, TIME50MS, TIME30000MS);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR] ClinchingRotateOffset LinearIntplPosWaitDelayedPosSet Err:%d\n"), Err);
			return 1;
		}

		ThreadSleep(TIME500MS);
		//markResult = gCatchMark(inspectCamera, NZLCENTERMARK_HEADCAM);
		//markResult = markRecognitionRepeat(inspectCamera, NZLCENTERMARK_HEADCAM, 3, TIME10MS);
		markResult = ginspectMarkTypeSelect(inspectCamera, NZLCENTERMARK_HEADCAM, 6);

		if (markResult.exe != 1) {
			Err = RECOGNITION_MARK_FAIL;
			TRACE(_T("[PWR] ClinchingRotateOffset CatchMark Err:%d\n"), Err);
			return Err;
		}

		if (std::fabs(markResult.x) < CAL_ALIGNOFFSET_MAX && std::fabs(markResult.y) < CAL_ALIGNOFFSET_MAX) {
			TRACE(_T("[PWR] ClinchingRotateOffset Find Current PositionXY %.3f,%.3f\n"), markResult.x, markResult.y);
			markFind = true;
			break;
		}

		ptGantry.x += markResult.x;
		ptGantry.y += markResult.y;
	}

	if (markFind == false) {
		Err = RECOGNITION_MARK_FAIL;
		TRACE(_T("[PWR] ClinchingRotateOffset Spec In Fail\n"));
		return Err;
	}


	std::deque<Point_XYR> rotateOffset;
	Point_XYR calData;

	for (long cnt = 0; cnt < 36; cnt++) {
		targetR = cnt * offsetR;
		Err = gcClinching->MoveCliR(targetR, ratio, true);
		if (Err != NO_ERR) {
			TRACE(_T("[PWR] ClinchingRotateOffset MoveCliR Err:%d\n"), Err);
			return Err;
		}

		ThreadSleep(TIME100MS);
		markResult = ginspectMarkTypeSelect(inspectCamera, NZLCENTERMARK_HEADCAM, 6);

		if (markResult.exe != 1) {
			Err = RECOGNITION_MARK_FAIL;
			TRACE(_T("[PWR] ClinchingRotateOffset CatchMark Err:%d\n"), Err);
			return Err;
		}

		if (GetGlobalSimulationMode() == true) {
			markResult.x = (double)cnt * 0.001;
			markResult.y = (double)cnt * 0.01;
		}

		calData.x = markResult.x * -0.1;
		calData.y = markResult.y * -0.1;
		calData.r = targetR;

		rotateOffset.push_back(calData);
	}

	gcPowerCalibrationData->SetClinchingRotateOffset(rotateOffset);

	gLedAllOff();
	return Err;
}
