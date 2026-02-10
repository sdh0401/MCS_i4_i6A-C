#include "pch.h"
#include "SingleTrayFeeder.h"
#include "Trace.h"
#include <typeinfo>
#include "GlobalData.h"
#include "AxisInformation.h"
#include "CPowerIO.h"
#include "CTokenizer.h"
#include <limits.h>
#include "SingleTrayFeederDB.h"
#include "CStep.h"
#include "CReadJobFile.h"
#include "CPowerMain.h"
#include "SingleTrayFeederIO.h"
#include "GlobalIODefine.h"
#include "CPowerLog.h"//
#include "CMachineInit.h"//
#include "CPowerGantry.h"//
#include "CPowerBuzzer.h"//
#include "Cwmx3Axis.h"
#include "CPowerCalibrationData.h"
#include "COriginSearch.h"
#include "AxisInformation.h"
#include "CDecoding2.h"

#define CLASSNAME                           SingleTrayFeeder
#define TRACE_CLASS_AND_METHOD              TRACE("[PWR] %s::%s", typeid(CLASSNAME).name(), __func__)

//-------------------------------------------------------------------------------------------------------------

SingleTrayFeeder& SingleTrayFeeder::GetInstance() {
	static SingleTrayFeeder pThis = SingleTrayFeeder();
	return pThis;
}

CString SingleTrayFeeder::STFCommandToString(const STFCommand stfCommand) {
	switch (stfCommand) {
		case STFCommand::INITIALIZE:                            //-1
			return CString(L"INITIALIZE");
		case STFCommand::HOME:                                  //0
			return CString(L"HOME");
		case STFCommand::MOVE_STANDBY:
			return CString(L"MOVE_STANDBY");
		case STFCommand::MANUAL_PULL_PALLET:
			return CString(L"MANUAL_PULL_PALLET");
		case STFCommand::START_AUTO_RUN:
			return CString(L"START_AUTO_RUN");
		case STFCommand::AUTO_PULL_PALLET:
			return CString(L"AUTO_PULL_PALLET");
		case STFCommand::AUTO_SET_PALLET_EMPTY:
			return CString(L"AUTO_SET_PALLET_EMPTY");
		case STFCommand::AUTO_PALLET_REFILLED:
			return CString(L"AUTO_PALLET_REFILLED");
		case STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_UPPER:
			return CString(L"AUTO_MAGAZINE_EMPTY_ALARM_UPPER");
		case STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_LOWER:
			return CString(L"AUTO_MAGAZINE_EMPTY_ALARM_LOWER");
		case STFCommand::STOP_AUTO_RUN:
			return CString(L"STOP_AUTO_RUN");
		case STFCommand::START_AGING_RUN:
			return CString(L"START_AGING_RUN");
		case STFCommand::STOP_AGING_RUN:
			return CString(L"STOP_AGING_RUN");
		case STFCommand::STOP_ALL:
			return CString(L"STOP_ALL");
		case STFCommand::TEACH:
			return CString(L"TEACH");
		case STFCommand::MANUAL_MOVE_Z_TO_PALLET:
			return CString(L"MANUAL_MOVE_Z_TO_PALLET");
		case STFCommand::MANUAL_MOVE_Y_TO_MAGAZINE:
			return CString(L"MANUAL_MOVE_Y_TO_MAGAZINE");
		case STFCommand::MANUAL_MOVE_Y_TO_ENDPOINT:
			return CString(L"MANUAL_MOVE_Y_TO_ENDPOINT");
		case STFCommand::JOG_Y:
			return CString(L"JOG_Y");
		case STFCommand::JOG_UZ:
			return CString(L"JOG_UZ");
		case STFCommand::JOG_LZ:
			return CString(L"JOG_LZ");
		case STFCommand::SET_Y_TORQUE_LIMIT:
			return CString(L"SET_Y_TORQUE_LIMIT");
		case STFCommand::SET_Z_TORQUE_LIMIT:
			return CString(L"SET_Z_TORQUE_LIMIT");
		case STFCommand::SET_PALLET_OFFSET:
			return CString(L"SET_PALLET_OFFSET");
		default:
			return CString(L"*UNDEFINED");
	}
	return CString(L"*UNDEFINED");
}

CString SingleTrayFeeder::STFRunModeToString(const STFRunMode stfRunMode) {
	switch (stfRunMode) {
		case STFRunMode::STF_INIT:
			return CString(L"STF_INIT");
		case STFRunMode::STF_AGING_RUN:
			return CString(L"STF_AGING_RUN");
		case STFRunMode::STF_PROD_RUN:
			return CString(L"STF_PROD_RUN");
		case STFRunMode::STF_NORMAL_MODE:
			return CString(L"STF_NORMAL_MODE");
		default:
			return CString(L"*UNDEFINED");
	}
	return CString(L"*UNDEFINED");
}

CString SingleTrayFeeder::STFStatusToString(const STFStatus stfStatus) {
	switch (stfStatus) {
		case STFStatus::INIT:
			return CString(L"INIT");
		case STFStatus::HOMING:
			return CString(L"HOMING");
		case STFStatus::Y_TO_MAGAZINE:
			return CString(L"Y_TO_MAGAZINE");
		case STFStatus::Y_TO_ENDPOINT:
			return CString(L"Y_TO_ENDPOINT");
		case STFStatus::Z1_TO_WORK:
			return CString(L"Z1_TO_WORK");
		case STFStatus::Z1_TO_REFILL:
			return CString(L"Z1_TO_REFILL");
		case STFStatus::Z2_TO_WORK:
			return CString(L"Z2_TO_WORK");
		case STFStatus::Z2_TO_REFILL:
			return CString(L"Z2_TO_REFILL");
		case STFStatus::IDLE:
			return CString(L"IDLE");
		case STFStatus::STOPPED:
			return CString(L"STOPPED");
		default:
			return CString(L"*UNDEFINED");
	}
	return CString("*UNDEFINED");
}

//-------------------------------------------------------------------------------------------------------------

SingleTrayFeeder::SingleTrayFeeder()
	: torqueCheckStopSign(true)
	, torqueCheckMagazineType(STFMagazineType::UPPER)
	, torqueCheck(NULL)
	, torqueCheckResult(DBL_MAX)

	, SLIGHT_UP_DOWN_DISTANCE(0.0)

	, use(false)

	, simulMagazineMove(true)

	, yManualMoving(false)
	, zManualMoving(false)

	, simuApi(wmx3Api::simuApi::Simu(GetDevice()))

	, upperMagazine(STFMagazine(STFMagazineType::UPPER))
	, lowerMagazine(STFMagazine(STFMagazineType::LOWER))

	, cWinThreadPointer(NULL)

	, generalMutex(std::mutex())

	, commandMutex(std::mutex())
	, commandQueue(std::queue<STFCommandData>())

	, currentPulledPalletNumber(-1)

	, stopSign(false)

	, isStfSimulation(GetGlobalSimulationMode() == true)

	, stfStatus(STFStatus::INIT)

	, stfRunMode(STFRunMode::STF_INIT)

	, yPalletSpeed({
	100, 100, 100, 100, 100,
	100, 100, 100, 100, 100,
	100, 100, 100, 100, 100,
	100, 100, 100, 100, 100,
	100, 100, 100, 100, 100,
	100, 100, 100, 100, 100,
	100, 100, 100, 100, 100,
	100, 100, 100, 100, 100,
		})

		, upperMagazineEmptyAlarm(false)
	, lowerMagazineEmptyAlarm(false)

	, upperMagazinePosition(SingleTrayFeeder::MAGAZINE_POSITION::NONE)
	, lowerMagazinePosition(SingleTrayFeeder::MAGAZINE_POSITION::NONE) {
	//시뮬레이션과 리얼런의 차이는?? -> 호밍할때 말고는 동일. + 기타 센서 등등..
	if (isStfSimulation == true) {
		TRACE_FILE_FUNC_LINE_"■■■■■ SIMULATION RUN ■■■■■");
		return;
	}

	TRACE_FILE_FUNC_LINE_"■■■■■ REAL RUN ■■■■■");
	return;
}

SingleTrayFeeder::~SingleTrayFeeder() {
	TRACE_CLASS_AND_METHOD;
	if (cWinThreadPointer != NULL) {
		shutDown();
		const unsigned long long timeBefore = _time_get();
		while (true) {
			if (cWinThreadPointer == NULL) {
				break;
			}
			if (1000 < _time_elapsed(timeBefore)) {
				TRACE_FILE_FUNC_LINE_"timeout");
				break;
			}
			ThreadSleep(TIME10MS);
		}
	}
}

SingleTrayFeeder& SingleTrayFeeder::operator=(const SingleTrayFeeder& ref) {
	TRACE_CLASS_AND_METHOD;
	return *this;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeeder::startTorqueCheck(const STFMagazineType torqueCheckMagazineType) {
	if (torqueCheck != NULL) {
		TRACE_FILE_FUNC_LINE_"already running.. returns false.");
		return false;
	}

	this->torqueCheckResult = DBL_MAX;
	this->torqueCheckMagazineType = torqueCheckMagazineType;
	this->torqueCheckStopSign = false;

	torqueCheck = AfxBeginThread(SingleTrayFeeder::checkTorque, (LPVOID)0);
	if (torqueCheck == NULL) {
		return false;
	}

	torqueCheck->m_bAutoDelete = TRUE;
	return true;
}

double SingleTrayFeeder::stopTorqueCheck() {
	this->torqueCheckStopSign = true;
	while (true) {
		if (torqueCheck == NULL) {
			break;
		}
		ThreadSleep(TIME100MS);
	}
	return this->torqueCheckResult;
}

UINT SingleTrayFeeder::checkTorque(LPVOID param) {
	SingleTrayFeeder& stfInstance = SingleTrayFeeder::GetInstance();
	const STFMagazineType torqueCheckMagazineType = stfInstance.torqueCheckMagazineType;

	Cwmx3Axis* axis = GetWmx3AxisByName(torqueCheckMagazineType == STFMagazineType::UPPER ? SingleTrayFeeder::getUpperZAxisName() : SingleTrayFeeder::getLowerZAxisName());
	if (axis == NULL) {
		TRACE_FILE_FUNC_LINE_"axis == NULL. early returns.");
		stfInstance.torqueCheck = NULL;
		return 0;
	}

	wmx3Api::CoreMotionAxisStatus coreMotionAxisStatus = wmx3Api::CoreMotionAxisStatus();
	double maxTorque = 0.0;//절댓값으로(양수) 저장.

	while (true) {
		if (stfInstance.torqueCheckStopSign == true) {
			break;
		}

		if (axis->GetCoreMotionAxisStatus(&coreMotionAxisStatus) == false) {
			TRACE_FILE_FUNC_LINE_"GetCoreMotionAxisStatus == false. early returns.");
			stfInstance.torqueCheck = NULL;
			return 0;
		}

		const double currentTorque = coreMotionAxisStatus.actualTorque;

		if (0 < currentTorque && maxTorque < currentTorque) {
			maxTorque = currentTorque;
		}
		if (currentTorque < 0 && maxTorque < currentTorque * (-1)) {
			maxTorque = currentTorque * (-1);
		}

		ThreadSleep(TIME10MS);
	}

	stfInstance.torqueCheckResult = maxTorque;
	stfInstance.torqueCheck = NULL;
	TRACE_FILE_FUNC_LINE_"returns.");
	return 0;
}

bool SingleTrayFeeder::startAutoCollisionCheck(const int torqueTolerance) {
	//불필요한코드
	//if (this->yManualMoving == true || this->zManualMoving == true)
	//{
	//    TRACE_FILE_FUNC_LINE_"y or z ManualMoving == true. returns true.");
	//    return true;
	//}

	constexpr double checkRatio = 0.5;

	//#0. 유효성확인.
	if (this->tryLockBothDoors() == false) {
		CString temp;
		temp.Format(L"tryLockBothDoors() == false. returns true.");
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		return true;
	}
	if (torqueTolerance < 0) {
		CString temp;
		temp.Format(L"torqueTolerance should be at least 0. (current : %d). returns true.", torqueTolerance);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		return true;
	}
	if (100 < torqueTolerance) {
		CString temp;
		temp.Format(L"torqueTolerance should be equal or less than 100. (current : %d). returns true.", torqueTolerance);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		return true;
	}
	if (getSTFRunMode() != STFRunMode::STF_NORMAL_MODE) {
		TRACE_FILE_FUNC_LINE_"getSTFRunMode() != STFRunMode::STF_NORMAL_MODE. returns true.");
		return true;
	}
	if (SingleTrayFeederDB::GetInstance().getRunnable() == false) {
		TRACE_FILE_FUNC_LINE_"dbInstance.getRunnable() == false. returns true.");
		return true;
	}

	//#0. 일단 스탠바이 실시.
	if (this->pullPallet(-1, true) == false) {
		TRACE_FILE_FUNC_LINE_"pullPallet(-1, true) == false. returns true.");
		return true;
	}

	//#0. 변수 준비.
	std::deque<double> torqueReference = std::deque<double>();//결과 저장.
	std::deque<int> torqueReferenceCheckOrder = std::deque<int>();//이동 순서 저장.
	for (int i = 19; 0 <= i; i--)//i = 19, 18, .. , 0       (20개)
	{
		torqueReferenceCheckOrder.push_back(i);
	}
	for (int i = 1; i <= 19; i++)//i = 1, 2, .. , 19        (19개)
	{
		torqueReferenceCheckOrder.push_back(i);
	}
	torqueReferenceCheckOrder.push_back(-1);//              (1개)
	for (int i = 20; i <= 39; i++)//i = 20, 21, .. , 39     (20개)
	{
		torqueReferenceCheckOrder.push_back(i);
	}
	for (int i = 38; 20 <= i; i--)// i = 38, 37, .. , 20    (19개)
	{
		torqueReferenceCheckOrder.push_back(i);
	}
	torqueReferenceCheckOrder.push_back(-1);//              (1개) : 총 80개!

	for (size_t i = 0; i < torqueReferenceCheckOrder.size(); i++)//휴먼에러 방지.
	{
		if (torqueReferenceCheckOrder.at(i) < -1 || (STFMagazine::PALLET_COUNT * 2) <= torqueReferenceCheckOrder.at(i))//범위 바깥의 번호가 있는지 검사
		{
			TRACE_FILE_FUNC_LINE_"wrong pallet number found in torqueReferenceCheckOrder(out of range). returns true.");//있으면 로그 출력하고 조기종료.
			return true;
		}
	}

	/*
	* #0. y 빼기전에 데이터 임시 저장 및 DB 날리기 작업. (여기부터는 중간에 꺼버리면 나중에 home 잡기가 매우 까다롭기 때문에.) -> db값을 DBL_MIN으로 날려버리고 잠깐동안. 껐다가 켜도 home 하면서 박을 일 없게. 대신에 정상적으로 끝나면 값 되돌려놓을 수 있다.
	* gcPowerCalibrationData 에서 가지고있는 데이터와 DB는 별개이기 때문에 gcPowerCalibrationData에다가 Set만 하고 SingleTrayFeederIO::GetInstance().UpdatdDB()를 안하면 DB는 안바꾸고 Data만 쓰도록 할 수 있다.
	* 여기부터는 return 하려면 맨 밑에 EXIT에서 하자.
	*/
	const double yMagazinePositionBackup = gcPowerCalibrationData->GetSTFYMagazinePos();
	{
		CString temp;
		temp.Format(L"old Y_MAGAZINE_POS is %lf -> is temporarily set to DBL_MIN.", yMagazinePositionBackup);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);//이전 값을 출력해주는 중요한 로그.
	}
	gcPowerCalibrationData->SetSTFYMagazinePos(DBL_MIN);//DB값 날려버리기. -> 여기서는 DBL_MIN 인데 밑에 UpdateDB 할때는 0.000으로 들어가서 껐다가 킬때는 runnable 하게 된다. (버그)
	if (SingleTrayFeederDB::GetInstance().UpdateDB() == false)//db 파일도 같이 날리기. (여기에서 DBL_MIN 때문에 SetRunnable(false)로 변한다.)
	{
		TRACE_FILE_FUNC_LINE_"SingleTrayFeederDB::GetInstance().UpdateDB() == false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder startAutoCollisionCheck"));
		//return true;?
		goto EXIT;
	}
	gcPowerCalibrationData->SetSTFYMagazinePos(yMagazinePositionBackup);//날린 DB값 CalibrationData객체에만 되돌려놓기 (DB는 Z축 안전한 위치로 이동하고 나서 할 예정.)

	//#3. y 빼기.
	if (this->pullPalletFromWorkPosition(-1) == false) {
		TRACE_FILE_FUNC_LINE_"pullPalletFromWorkPosition failed.");
		goto EXIT;
	}

	//#3. z 움직이면서 토크 기준 잡기 (매우 천천히).
	for (size_t i = 0; i < torqueReferenceCheckOrder.size(); i++) {
		STFMagazineType movingMagazine;
		if (torqueReferenceCheckOrder.at(i) == -1)//두번의 -1이 있는데. (중간과 맨 마지막)
		{
			if (i == torqueReferenceCheckOrder.size() - 1)//맨 마지막 -1만 아래 매거진이 움직이고 중간 거는 위쪽 매거진이 움직이는 경우이다.
			{
				movingMagazine = STFMagazineType::LOWER;
			}
			else {
				movingMagazine = STFMagazineType::UPPER;
			}
		}
		else if (torqueReferenceCheckOrder.at(i) < STFMagazine::PALLET_COUNT) {
			movingMagazine = STFMagazineType::UPPER;
		}
		else// STFMagazine::PALLET_COUNT <= torqueReferenceCheckOrder.at(i)
		{
			movingMagazine = STFMagazineType::LOWER;
		}

		if (this->startTorqueCheck(movingMagazine) == false) {
			goto EXIT;
		}
		if (this->takeThisPalletToWorkPosition(torqueReferenceCheckOrder.at(i), checkRatio) == false) {
			CString temp1;
			temp1.Format(L"takeThisPalletToWorkPosition == false.");
			TRACE_FILE_FUNC_LINE_(CStringA)temp1);
			goto EXIT;
		}
		const double maxTorque = this->stopTorqueCheck();
		torqueReference.push_back(maxTorque);//최대 토크값 저장..
	}
	if (this->takeThisPalletToWorkPosition(-1) == false)//휴먼에러로 인한 충돌 방지.
	{
		TRACE_FILE_FUNC_LINE_"takeThisPalletToWorkPosition(-1) after saving torque References is failed.");
		goto EXIT;
	}
	if (torqueReference.size() != torqueReferenceCheckOrder.size())//휴먼에러로 인한 런타임에러 방지.
	{
		TRACE_FILE_FUNC_LINE_"torqueReference.size() != torqueReferenceCheckOrder.size().. human error.");
		goto EXIT;
	}

	//#3. y 집어넣기
	this->pushPalletIntoMagazine(-1);

	//#3. z 움직이면서 토크 검사하기 (동일 속도로). 중간에 걸리면 바로 복귀하고 알리기. -> 현재는 실질적으로 -1일때는 토크 검사 안하게된다.. 그냥 이대로 할래.
	for (size_t i = 0; i < torqueReferenceCheckOrder.size(); i++) {
		CString temp;
		temp.Format(L"torqueReference : %lf , torqueTolerence : %d -> max torque : %lf", torqueReference.at(i), torqueTolerance, torqueReference.at(i) + torqueTolerance);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		if (this->takeThisPalletToWorkPosition(torqueReferenceCheckOrder.at(i), checkRatio, torqueReference.at(i) + torqueTolerance) == false) {
			CString temp1;
			temp1.Format(L"takeThisPalletToWorkPosition == false.");
			TRACE_FILE_FUNC_LINE_(CStringA)temp1);
			goto EXIT;
		}
	}
	if (this->takeThisPalletToWorkPosition(-1) == false) {
		TRACE_FILE_FUNC_LINE_"takeThisPalletToWorkPosition(-1) after monitoring collision is failed.");
		goto EXIT;
	}

	//데이터 db 원복 후 종료하기
	gcPowerCalibrationData->SetSTFYMagazinePos(yMagazinePositionBackup);//데이터 원복
	if (SingleTrayFeederDB::GetInstance().UpdateDB() == false)//db 원복
	{
		TRACE_FILE_FUNC_LINE_"SingleTrayFeederDB::GetInstance().UpdateDB() == false. last step db restoration failed.");
	}
	return true;


EXIT:
	//Y가 안에 있을 수도 있고 팔레트 없이 밖에 있을 수 도 있다.
	if (this->takeThisPalletToWorkPosition(-1) == false)//Z축 원위치 시도
	{
		TRACE_FILE_FUNC_LINE_"this->takeThisPalletToWorkPosition(-1) == false. return false.");
		return false;
	}
	this->yManualMoving = true;//y 집어넣도록 유도하기.
	gcPowerCalibrationData->SetSTFYMagazinePos(yMagazinePositionBackup);//데이터 원복
	if (SingleTrayFeederDB::GetInstance().UpdateDB() == false)//db 원복 try
	{
		TRACE_FILE_FUNC_LINE_"SingleTrayFeederDB::GetInstance().UpdateDB() == false. db restoration failed. return false.");
		return false;
	}
	if (this->pushPalletIntoMagazine(-1) == false)//y 넣기.
	{
		TRACE_FILE_FUNC_LINE_"this->pushPalletIntoMagazine(-1) == false. return false.");
		return false;
	}
	this->yManualMoving = false;//y 넣었으면 다시 풀기.
	return true;//?
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::TreatMessage(const CString Message) {
	constexpr int MAX_TOKEN_COUNT = 3;

	CTokenizer* cTokenizer = new CTokenizer(Message, _T(","), FALSE);

	if (cTokenizer->GetCount() == 1 && cTokenizer->GetString(0).Compare(L"testSwitch") == 0) {
		this->testSwitch = !this->testSwitch;
		CString temp; temp.Format(L"testSwitch is [%s]", this->testSwitch ? L"ON" : L"OFF"); TRACE_FILE_FUNC_LINE_(CStringA)temp);
		delete cTokenizer;
		return;
	}

	if (
		cTokenizer->GetCount() == 2
		&&
		cTokenizer->GetString(0).Compare(L"simulMagazineMove") == 0
		&&
		cTokenizer->IsNumber(1) == TRUE
		) {
		if (cTokenizer->GetInt(1) == 0) {
			TRACE_FILE_FUNC_LINE_"this->simulMagazineMove = false;");
			this->simulMagazineMove = false;
		}
		else {
			TRACE_FILE_FUNC_LINE_"this->simulMagazineMove = true;");
			this->simulMagazineMove = true;
		}
		delete cTokenizer;
		return;
	}

	if (
		cTokenizer->GetCount() == 3
		&&
		cTokenizer->GetString(0).Compare(L"setPalletOffset") == 0
		&&
		cTokenizer->IsNumber(1) == TRUE
		&&
		cTokenizer->IsNumber(2) == TRUE
		) {
		if (gcPowerCalibrationData->SetSTFPalletOffset(cTokenizer->GetInt(1) - 1, cTokenizer->GetDouble(2)) == true) {
			if (SingleTrayFeederDB::GetInstance().UpdateDB() == false) {
				TRACE_FILE_FUNC_LINE_"SingleTrayFeederDB::GetInstance().UpdateDB() == false.");
			}
			else {
				TRACE_FILE_FUNC_LINE_"pallet offset set result is good.");
			}
		}
		delete cTokenizer;
		return;
	}

	if (
		cTokenizer->GetCount() == 2
		&&
		cTokenizer->GetString(0).Compare(L"setSlightUpDownDistance") == 0
		&&
		cTokenizer->IsNumber(1) == TRUE
		) {
		const double setValue = cTokenizer->GetDouble(1);
		if (0 <= setValue && setValue <= 1) {
			CString temp;
			temp.Format(L"SLIGHT_UP_DOWN_DISTANCE set to %lf", setValue);
			TRACE_FILE_FUNC_LINE_(CStringA)temp);
			this->SLIGHT_UP_DOWN_DISTANCE = cTokenizer->GetDouble(1);
		}
		else {
			CString temp;
			temp.Format(L"%lf is invalid. should be at least 0, and equal or less than 1", setValue);
			TRACE_FILE_FUNC_LINE_(CStringA)temp);
		}
		delete cTokenizer;
		return;
	}

	if (MAX_TOKEN_COUNT < cTokenizer->GetCount()) {
		CString temp;
		temp.Format(L"tokenCount is over MAX_TOKEN_COUNT (%d). returns.", MAX_TOKEN_COUNT);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder TreatMessage."));
		//this->printCommands();
		delete cTokenizer;
		return;
	}

	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		if (cTokenizer->IsNumber(i) == FALSE) {
			TRACE_FILE_FUNC_LINE_"only number is accepted.");
			SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder TreatMessage."));
			//this->printCommands();
			delete cTokenizer;
			return;
		}
	}

	const int commandCode = cTokenizer->GetInt(0);
	const int commandNumber = (2 <= cTokenizer->GetCount()) ? (cTokenizer->GetInt(1)) : (0);
	const int commandNumberTwo = (3 <= cTokenizer->GetCount()) ? (cTokenizer->GetInt(2)) : (0);

	TreatMessage(static_cast<STFCommand>(commandCode), commandNumber, commandNumberTwo, false);
	delete cTokenizer;
	return;
}

void SingleTrayFeeder::TreatMessage(const STFCommand stfCommand, const bool isWait) {
	TreatMessage(stfCommand, 0, 0, isWait);
}

void SingleTrayFeeder::TreatMessage(const STFCommand stfCommand, const long commandNumber) {
	TreatMessage(stfCommand, static_cast<int>(commandNumber), 0, false);
}

void SingleTrayFeeder::TreatMessage(const STFCommand stfCommand, const int commandNumber, const int commandNumberTwo, const bool isWait) {
	if (commandNumber == INT_MAX) {
		CString temp = CString();
		temp.Format(L"commandNumber can't be INT_MAX(%d). returns.", INT_MAX);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder TreatMessage."));
		return;
	}

	if (stfCommand != STFCommand::INITIALIZE && this->cWinThreadPointer == NULL)//아예 스레드가 안 돌고 있을 때.
	{
		TRACE_FILE_FUNC_LINE_"thread is not running.");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeeder TreatMessage."));
		return;
	}

	switch (stfCommand) {
		case STFCommand::INITIALIZE:
		{
			this->initialize();
			break;
		}
		case STFCommand::HOME://0
		{
			this->pushCommand({ STFCommand::HOME, 0 });
			break;
		}
		case STFCommand::MOVE_STANDBY:
		{
			this->pushCommand({ STFCommand::MOVE_STANDBY, 0 });
			break;
		}
		case STFCommand::MANUAL_PULL_PALLET:
		{
			this->pullPalletCommand(commandNumber, true);
			break;
		}
		case STFCommand::START_AUTO_RUN:
		{
			this->pushCommand({ STFCommand::START_AUTO_RUN, 0 });
			break;
		}
		case STFCommand::AUTO_PULL_PALLET:
		{
			this->pullPalletCommand(commandNumber, false);
			break;
		}
		case STFCommand::AUTO_SET_PALLET_EMPTY:
		{
			this->pushCommand({ STFCommand::AUTO_SET_PALLET_EMPTY, commandNumber });
			break;
		}
		case STFCommand::AUTO_PALLET_REFILLED:
		{
			this->pushCommand({ STFCommand::AUTO_PALLET_REFILLED, commandNumber });
			break;
		}
		case STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_UPPER:
		{
			this->pushCommand({ STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_UPPER, 0 });
			break;
		}
		case STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_LOWER:
		{
			this->pushCommand({ STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_LOWER, 0 });
			break;
		}
		case STFCommand::STOP_AUTO_RUN:
		{
			this->pushCommand({ STFCommand::STOP_AUTO_RUN, 0 });
			break;
		}
		case STFCommand::START_AGING_RUN:
		{
			this->pushCommand({ STFCommand::START_AGING_RUN, 0 });
			break;
		}
		case STFCommand::STOP_AGING_RUN:
		{
			this->pushCommand({ STFCommand::STOP_AGING_RUN, 0 });
			break;
		}
		case STFCommand::STOP_ALL:
		{
			this->shutDown();
			break;
		}
		case STFCommand::TEACH:
		{
			this->pushCommand({ STFCommand::TEACH, commandNumber });
			break;
		}
		case STFCommand::MANUAL_MOVE_Z_TO_PALLET:
		{
			this->pushCommand({ STFCommand::MANUAL_MOVE_Z_TO_PALLET, commandNumber - 1 });//얘는 여기서 빼야되겠다. 뺄 곳이 없음.
			break;
		}
		case STFCommand::MANUAL_MOVE_Y_TO_MAGAZINE:
		{
			this->pushCommand({ STFCommand::MANUAL_MOVE_Y_TO_MAGAZINE, 0 });
			break;
		}
		case STFCommand::MANUAL_MOVE_Y_TO_ENDPOINT:
		{
			this->pushCommand({ STFCommand::MANUAL_MOVE_Y_TO_ENDPOINT, 0 });
			break;
		}
		case STFCommand::JOG_Y:
		{
			this->pushCommand({ STFCommand::JOG_Y, commandNumber });
			break;
		}
		case STFCommand::JOG_UZ:
		{
			this->pushCommand({ STFCommand::JOG_UZ, commandNumber });
			break;
		}
		case STFCommand::JOG_LZ:
		{
			this->pushCommand({ STFCommand::JOG_LZ, commandNumber });
			break;
		}
		case STFCommand::SET_Y_TORQUE_LIMIT:
		{
			if (commandNumber < UNDER_TORQUE_LIMIT || OVER_TORQUE_LIMIT < commandNumber) {
				CString temp = CString();
				temp.Format(L"set value is out of range(%d ~ %d).", UNDER_TORQUE_LIMIT, OVER_TORQUE_LIMIT);
				TRACE_FILE_FUNC_LINE_(CStringA)temp);
				SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder TreatMessage."));
				break;
			}
			else {
				gcPowerCalibrationData->SetSTFYTorqueLimit(static_cast<double>(commandNumber));
				SingleTrayFeederDB::GetInstance().UpdateDB();
			}
			break;
		}
		case STFCommand::SET_Z_TORQUE_LIMIT:
		{
			if (commandNumber < UNDER_TORQUE_LIMIT || OVER_TORQUE_LIMIT < commandNumber) {
				CString temp = CString();
				temp.Format(L"set value is out of range(%d ~ %d).", UNDER_TORQUE_LIMIT, OVER_TORQUE_LIMIT);
				TRACE_FILE_FUNC_LINE_(CStringA)temp);
				SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder TreatMessage."));
				break;
			}
			else {
				gcPowerCalibrationData->SetSTFZTorqueLimit(static_cast<double>(commandNumber));
				SingleTrayFeederDB::GetInstance().UpdateDB();
			}
			break;
		}
		case STFCommand::SET_PALLET_OFFSET:
		{
			if (gcPowerCalibrationData->SetSTFPalletOffset(commandNumber - 1, (commandNumberTwo / 1000.0)) == true) {
				SingleTrayFeederDB::GetInstance().UpdateDB();
			}
			else {
				TRACE_FILE_FUNC_LINE_"index(pallet number) is out of range.");
				SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder TreatMessage."));
			}
			break;
		}
		default:
		{
			TRACE_FILE_FUNC_LINE_"undefined commandCode(%2d).", static_cast<int>(stfCommand));
			SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder TreatMessage."));
			//this->printCommands();
		}
	}//end of switch(stfCommand).

	if (isWait == true) //START_AUTO_RUN 시에만 대기
	{
		const unsigned long long timeBefore = _time_get();
		while (true) {
			if (getRemaningCommandCount() == 0) {
				break;
			}
			if (GLOBAL_WAIT_TIME_IN_MILLI < _time_elapsed(timeBefore)) {
				TRACE_FILE_FUNC_LINE_"wait timeout.");
				SendAlarm(ERR_TRAY_FEEDER_ACTION_FAILED, _T("SingleTrayFeeder TreatMessage."));
				break;
			}
			ThreadSleep(TIME100MS);
		}
	}

	return;
}

void SingleTrayFeeder::PullPallet(const int palletNumber, const bool isManual, const bool isWait) {
	int errorCode;
	this->PullPallet(errorCode, palletNumber, isManual, isWait);
}

void SingleTrayFeeder::PullPallet(int& errorCode, const int palletNumber, const bool isManual, const bool isWait) {
	STFCommand command = isManual == true ? STFCommand::MANUAL_PULL_PALLET : STFCommand::AUTO_PULL_PALLET;
	TreatMessage(command, palletNumber);

	if (isWait == false) {
		errorCode = 0;//NO_ERR
		return;
	}

	const unsigned long long timeBeforeCommandCountIsZero = _time_get();
	while (true) {
		if (GetRunModeNoLog() == PAUSE_MODE && GetMachineState() == STATE_STOPNOW)//어떻게보면 비정상 종료.?
		{
			errorCode = 1;
			return;
			break;
		}
		if (getRemaningCommandCount() == 0) {
			break;
		}
		if (SingleTrayFeeder::GLOBAL_WAIT_TIME_IN_MILLI < _time_elapsed(timeBeforeCommandCountIsZero)) {
			TRACE_FILE_FUNC_LINE_"timeout until getRemaningCommandCount() == 0..");
			SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder PullPallet."));
			errorCode = 1;//NG
			return;
			break;
		}
		ThreadSleep(TIME100MS);
		continue;
	}

	const unsigned long long timeBeforePalletNumberIsMatched = _time_get();
	while (true) {
		if (GetRunModeNoLog() == PAUSE_MODE && GetMachineState() == STATE_STOPNOW) {
			errorCode = 1;//NG
			return;
			break;
		}
		if (getCurrentPulledPalletNumber() == palletNumber - 1)//특별한 경우이므로 여기서는 이렇게 하자.
		{
			break;
		}
		if (SingleTrayFeeder::GLOBAL_WAIT_TIME_IN_MILLI < _time_elapsed(timeBeforePalletNumberIsMatched)) {
			TRACE_FILE_FUNC_LINE_"timeout until getCurrentPulledPalletNumber == (palletNumber - 1)..");
			SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder PullPallet."));
			errorCode = 1;//NG
			return;
			break;
		}
		ThreadSleep(TIME100MS);
		continue;
	}
	errorCode = 0;//OK
	return;
}

void SingleTrayFeeder::Prepare(CStep& cStep, CReadJobFile& cReadJobFile) {
	TRACE_CLASS_AND_METHOD;

	if (&cStep == nullptr || &cReadJobFile == nullptr) {
		TRACE_FILE_FUNC_LINE_"cStep or cReadJobFile is nullptr.");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeeder Prepare."));
		return;
	}

	std::deque<int> palletList = std::deque<int>();
	for (long feederNo = 0; feederNo < MAXFEEDERNO; ++feederNo) {
		if (cStep.GetFeederUse(feederNo) == 0 || cStep.GetFeederType(feederNo) != TYPE_SINGLE_TRAY_FEEDER) {
			continue;
		}

		const int maxPocket = cStep.GetTrayMaxPocket(feederNo);
		const int nowPocket = cStep.GetTrayNowPocket(feederNo);

		if (maxPocket <= nowPocket) {
			cStep.SetReadyTimeOutEmpty(feederNo, 1);
			SendEmpty(feederNo, EMPTY_READY_TIMEOUT, _T("Tray Pocket is out of range"));
			cStep.SetSendEmpty(feederNo, true);
			const int palletNo = cStep.GetPalletNoFromFeederNo(feederNo);
			palletList.push_back(palletNo);
			CString temp = CString();
			temp.Format(L"Empty feederNo:%d palletNo:%d maxPocket:%d nowPocket:%d", feederNo, palletNo, maxPocket, nowPocket);
			TRACE_FILE_FUNC_LINE_(CStringA)temp);
		}
	}

	for (size_t i = 0; i < palletList.size(); i++) {
		const int palletNumber = palletList.at(i) - 1;
		this->TreatMessage(STFCommand::AUTO_SET_PALLET_EMPTY, palletNumber);
	}

	for (int feederNo = 0; feederNo < MAXFEEDERNO; feederNo++) {
		if (cStep.GetFeederUse(feederNo) == 0 || cStep.GetFeederType(feederNo) != TYPE_SINGLE_TRAY_FEEDER) {
			continue;
		}

		SetYPalletSpeed(cStep.GetPalletNoFromFeederNo(feederNo), cReadJobFile.GetFeeder(feederNo).SpeedPTFSS24DL);
	}

	TRACE_FILE_FUNC_LINE_"returns.");
	return;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::printCommands() {
	TRACE_FILE_FUNC_LINE_"starts.");

	for (int i = static_cast<int>(STFCommand::INITIALIZE); i <= static_cast<int>(STFCommand::SET_PALLET_OFFSET); i++) {
		CString temp = SingleTrayFeeder::STFCommandToString(static_cast<STFCommand>(i));
		CString temp2 = CString();
		temp2.Format(L"%2d : %s", i, (LPCTSTR)temp);
		TRACE_FILE_FUNC_LINE_(CStringA)temp2);
	}

	TRACE_FILE_FUNC_LINE_" * TEACH CODE *                ");
	TRACE_FILE_FUNC_LINE_" * 0 : Y_END                   ");
	TRACE_FILE_FUNC_LINE_" * 1 : Y_MAGAZINE              ");
	TRACE_FILE_FUNC_LINE_" * 2 : UZ_REFILL               ");
	TRACE_FILE_FUNC_LINE_" * 3 : UZ_TOP_PALLET_WORK_POS  ");
	TRACE_FILE_FUNC_LINE_" * 4 : LZ_REFILL               ");
	TRACE_FILE_FUNC_LINE_" * 5 : LZ_TOP_PALLET_WORK_POS  ");
	TRACE_FILE_FUNC_LINE_" * 6 : UZ_BOTTOM_PALLET_WORK_POS");
	TRACE_FILE_FUNC_LINE_" * 7 : LZ_BOTTOM_PALLET_WORK_POS");
	TRACE_FILE_FUNC_LINE_" * END OF TEACH CODE *         ");

	SingleTrayFeederIO::GetInstance().PrintIOAddress();

	TRACE_FILE_FUNC_LINE_"returns.");
	return;
}

bool SingleTrayFeeder::homeAll() {
	if (SingleTrayFeederIO::GetInstance().GetEmergencySwitchOn() == true) {
		TRACE_FILE_FUNC_LINE_"emergency switch is on.");
		SendAlarm(ERR_TRAY_FEEDER_PUSH_EMERGENCY, _T("SingleTrayFeeder homeAll."));
		return false;
	}

	//실질적으로 전체 home 할때 하는 UINT CHomeStatus::StartAllHoming(LPVOID wParam) 함수의 싱글 트레이 피더와 같은데 몇가지 변수 때문에 어쩔 수 없이 코드 중복 발생............

	if (MoveZStandy(FRONT_GANTRY, GetStandByZ(FRONT_GANTRY), gcPowerMain->GetMinRatioLastPickData().z) != NO_ERR && WaitZStandy(FRONT_GANTRY, GetStandByZ(FRONT_GANTRY)) != NO_ERR) {
		TRACE_FILE_FUNC_LINE_"MoveZStandy & WaitZStandy failed.");
		return false;
	}

	SingleTrayFeeder& stfInstance = SingleTrayFeeder::GetInstance();
	SingleTrayFeederIO& stfIoInstance = SingleTrayFeederIO::GetInstance();

	bool singleTrayFeederHomingYFirst = false;//true면 y축 먼저 호밍한다는 뜻.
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
		TRACE(_T("[PWR] SingleTrayFeeder one of Axes is NULL\n"));
		SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeeder homeAll."));
		return false;
	}

	bool sendPopup = false;
	unsigned long long timeBefore = _time_get();
	while (true) {
		if (30000 < _time_elapsed(timeBefore)) {
			TRACE_FILE_FUNC_LINE_"door close wait timeout..");
			SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("SingleTrayFeeder homeAll."));
			return false;
		}
		if (stfInstance.isStfSimulation == true && false)//시뮬레이션일때는 문 닫힌거 안보고 지나간다. (여기서만)
		{
			TRACE_FILE_FUNC_LINE_"door is open but 'bypass' for simulation.");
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
		ThreadSleep(TIME3000MS);
		continue;
	}
	if (sendPopup == true) {
		SendPopupClose();
	}

	setSTFStatus(STFStatus::HOMING);

	COriginSearch* yOriginSearch = nullptr;
	COriginSearch* upperZOriginSearch = nullptr;
	COriginSearch* lowerZOriginSearch = nullptr;

	if (singleTrayFeederHomingYFirst == false)//Z축 먼저
	{
		//Z축 실시(두개 동시에)
		stfUpperZAxis;
		stfUpperZAxis->SetInitializeEnd(false);
		stfUpperZAxis->SetInitializeFail(false);
		TRACE(_T("[PWR] %s,%d Homing Start\n"), stfUpperZAxis->GetAxisName(), stfUpperZAxis->GetAxisIndex());
		upperZOriginSearch = new COriginSearch(stfUpperZAxis->GetAxisName());
		upperZOriginSearch->Run();

		stfLowerZAxis;
		stfLowerZAxis->SetInitializeEnd(false);
		stfLowerZAxis->SetInitializeFail(false);
		TRACE(_T("[PWR] %s,%d Homing Start\n"), stfLowerZAxis->GetAxisName(), stfLowerZAxis->GetAxisIndex());
		lowerZOriginSearch = new COriginSearch(stfLowerZAxis->GetAxisName());
		lowerZOriginSearch->Run();

		while (true) {
			if (IsOneAxisHomingComplete(stfUpperZAxis->GetAxisName()) == true && IsOneAxisHomingComplete(stfLowerZAxis->GetAxisName()) == true) {
				break;
			}

			if (IsOneAxisHomingFail(stfUpperZAxis->GetAxisName()) == true) {
				TRACE(_T("[PWR] %s Homing Failed\n"), stfUpperZAxis->GetAxisName());
				SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("SingleTrayFeeder homeAll."));
				delete yOriginSearch;
				delete upperZOriginSearch;
				delete lowerZOriginSearch;
				setSTFStatus(STFStatus::INIT);
				return false;
			}

			if (IsOneAxisHomingFail(stfLowerZAxis->GetAxisName()) == true) {
				TRACE(_T("[PWR] %s Homing Failed\n"), stfLowerZAxis->GetAxisName());
				SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("SingleTrayFeeder homeAll."));
				delete yOriginSearch;
				delete upperZOriginSearch;
				delete lowerZOriginSearch;
				setSTFStatus(STFStatus::INIT);
				return false;
			}

			ThreadSleep(TIME100MS);
		}

		//Y축 실시.
		stfYAxis;
		stfYAxis->SetInitializeEnd(false);
		stfYAxis->SetInitializeFail(false);
		TRACE(_T("[PWR] %s,%d Homing Start\n"), stfYAxis->GetAxisName(), stfYAxis->GetAxisIndex());
		yOriginSearch = new COriginSearch(stfYAxis->GetAxisName());
		yOriginSearch->Run();

		while (true) {
			if (IsOneAxisHomingComplete(stfYAxis->GetAxisName()) == true) {
				break;
			}

			if (IsOneAxisHomingFail(stfYAxis->GetAxisName()) == true) {
				TRACE(_T("[PWR] %s Homing Failed\n"), stfYAxis->GetAxisName());
				SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("SingleTrayFeeder homeAll."));
				delete yOriginSearch;
				delete upperZOriginSearch;
				delete lowerZOriginSearch;
				setSTFStatus(STFStatus::INIT);
				return false;
			}

			ThreadSleep(TIME100MS);
		}
	}
	else//Y축 먼저
	{
		//Y축 실시.
		stfYAxis;
		stfYAxis->SetInitializeEnd(false);
		stfYAxis->SetInitializeFail(false);
		TRACE(_T("[PWR] %s,%d Homing Start\n"), stfYAxis->GetAxisName(), stfYAxis->GetAxisIndex());
		yOriginSearch = new COriginSearch(stfYAxis->GetAxisName());
		yOriginSearch->Run();

		while (true) {
			if (IsOneAxisHomingComplete(stfYAxis->GetAxisName()) == true && yOriginSearch->IsEnd() == true) {
				break;
			}

			if (IsOneAxisHomingFail(stfYAxis->GetAxisName()) == true) {
				TRACE(_T("[PWR] %s Homing Failed\n"), stfYAxis->GetAxisName());
				SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("SingleTrayFeeder homeAll."));
				delete yOriginSearch;
				delete upperZOriginSearch;
				delete lowerZOriginSearch;
				setSTFStatus(STFStatus::INIT);
				return false;
			}

			ThreadSleep(TIME100MS);
		}

		//Z축 실시(두개 동시에)
		stfUpperZAxis;
		stfUpperZAxis->SetInitializeEnd(false);
		stfUpperZAxis->SetInitializeFail(false);
		TRACE(_T("[PWR] %s,%d Homing Start\n"), stfUpperZAxis->GetAxisName(), stfUpperZAxis->GetAxisIndex());
		upperZOriginSearch = new COriginSearch(stfUpperZAxis->GetAxisName());
		upperZOriginSearch->Run();

		stfLowerZAxis;
		stfLowerZAxis->SetInitializeEnd(false);
		stfLowerZAxis->SetInitializeFail(false);
		TRACE(_T("[PWR] %s,%d Homing Start\n"), stfLowerZAxis->GetAxisName(), stfLowerZAxis->GetAxisIndex());
		lowerZOriginSearch = new COriginSearch(stfLowerZAxis->GetAxisName());
		lowerZOriginSearch->Run();

		while (true) {
			if (IsOneAxisHomingComplete(stfUpperZAxis->GetAxisName()) == true && IsOneAxisHomingComplete(stfLowerZAxis->GetAxisName()) == true) {
				break;
			}

			if (IsOneAxisHomingFail(stfUpperZAxis->GetAxisName()) == true) {
				TRACE(_T("[PWR] %s Homing Failed\n"), stfUpperZAxis->GetAxisName());
				SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("SingleTrayFeeder homeAll."));
				delete yOriginSearch;
				delete upperZOriginSearch;
				delete lowerZOriginSearch;
				setSTFStatus(STFStatus::INIT);
				return false;
			}

			if (IsOneAxisHomingFail(stfLowerZAxis->GetAxisName()) == true) {
				TRACE(_T("[PWR] %s Homing Failed\n"), stfLowerZAxis->GetAxisName());
				SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("SingleTrayFeeder homeAll."));
				delete yOriginSearch;
				delete upperZOriginSearch;
				delete lowerZOriginSearch;
				setSTFStatus(STFStatus::INIT);
				return false;
			}

			ThreadSleep(TIME100MS);
		}
	}
	while (true) {
		if (yOriginSearch->IsEnd() == true && upperZOriginSearch->IsEnd() == true && lowerZOriginSearch->IsEnd() == true) {
			break;
		}
		ThreadSleep(TIME200MS);
	}
	delete yOriginSearch;
	delete upperZOriginSearch;
	delete lowerZOriginSearch;
	TRACE("[PWR] SingleTrayFeeder All Home Done.");
	homeDone();
	return true;
}

void SingleTrayFeeder::homeDone() {
	setSTFStatus(STFStatus::IDLE);
	setSTFRunMode(STFRunMode::STF_NORMAL_MODE);
	setCurrentPulledPalletNumber(-1);
	yManualMoving = false;
	zManualMoving = false;
	if (SingleTrayFeederDB::GetInstance().getRunnable() == true) {
		this->upperMagazinePosition = MAGAZINE_POSITION::REFILL_POSITION;
		TRACE_FILE_FUNC_LINE_"this->upperMagazinePosition = MAGAZINE_POSITION::REFILL_POSITION;");
		this->lowerMagazinePosition = MAGAZINE_POSITION::REFILL_POSITION;
		TRACE_FILE_FUNC_LINE_"this->lowerMagazinePosition = MAGAZINE_POSITION::REFILL_POSITION;");
		doorLockControl(true, false);
		doorLockControl(false, false);
	}
	return;
}

bool SingleTrayFeeder::initialize() {
	if (cWinThreadPointer == NULL) {
		cWinThreadPointer = AfxBeginThread(SingleTrayFeeder::treatCommand, (LPVOID)0);

		if (cWinThreadPointer == NULL) {
			TRACE_FILE_FUNC_LINE_"thread run failed. return false.");
			SendAlarm(ERR_TRAY_FEEDER_INIT_FAILED, _T("SingleTrayFeeder initialize."));
			return false;
		}

		cWinThreadPointer->m_bAutoDelete = TRUE;
	}

	TRACE_FILE_FUNC_LINE_"returns true.");
	return true;
}

void SingleTrayFeeder::shutDown() {
	generalMutex.lock();
	if (cWinThreadPointer != NULL) {
		stopSign = true;
	}
	else {
		TRACE_FILE_FUNC_LINE_"stop but not running.");
	}
	generalMutex.unlock();
	return;
}

bool SingleTrayFeeder::pullPalletCommand(const int palletNumber, const bool isManualRun) {
	const int stfPalletNumber = (isManualRun == true && 1000 < palletNumber) ? (palletNumber / 1000) - 1 : palletNumber - 1;//여기서빼기.
	if (isManualRun == true && 1000 < palletNumber/* && GetRunModeNoLog() == NORMAL_MODE*/)//이거 할지 말지 모르겠다.
	{
		//manual pull pallet 할때 속도값을 같이 보내준다. 5자리 자연수. 앞두자리 : 팔레트번호, 뒤세자리 : 속도.

		//만약에 생산중일경우에 이거 문제될 수 있다. 갑자기 속도 변할 수 있음....
		SetYPalletSpeed(stfPalletNumber + 1, palletNumber % 1000);//함수 안에서 또 1은 빼기때문에 1 더해서 줘야함 (이상하지만 어쩔수 없어)
	}
	const bool isPalletNumberValid = (SingleTrayFeeder::MIN_PALLET_NUMBER_OF_COMMAND <= stfPalletNumber && stfPalletNumber <= SingleTrayFeeder::MAX_PALLET_NUMBER_OF_COMMAND);

	if (isPalletNumberValid == false) {
		CString temp2 = CString();
		temp2.Format(L"stfPalletNumber is %s (should be %d ~ %d). returns false."
			, L"invalid"
			, SingleTrayFeeder::MIN_PALLET_NUMBER_OF_COMMAND
			, SingleTrayFeeder::MAX_PALLET_NUMBER_OF_COMMAND
		);
		TRACE_FILE_FUNC_LINE_(CStringA)temp2);
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder pullPalletCommand."));
		return false;
	}

	if (isManualRun == true) {
		pushCommand(STFCommandData{ STFCommand::MANUAL_PULL_PALLET, stfPalletNumber });
	}
	else {
		pushCommand(STFCommandData{ STFCommand::AUTO_PULL_PALLET, stfPalletNumber });
	}

	//TRACE_FILE_FUNC_LINE_"returns true.");
	return true;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::pushCommand(const STFCommandData stfCommandData) {
	commandMutex.lock();
	if (stfCommandData.commandNumber == INT_MAX) {
		CString temp;
		temp.Format(L"this commandNumber(%d) is not allowed. returns.", stfCommandData.commandNumber);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder pushCommand."));
		commandMutex.unlock();
		return;
	}

	if (0 < commandQueue.size() && commandQueue.back().stfCommand == stfCommandData.stfCommand && commandQueue.back().commandNumber == stfCommandData.commandNumber) {
		//동일한 커맨드가 2개이상 쌓이는 것 방지.
		CString temp = CString();
		temp.Format(L"(%s,%d) is skipped because it's same command as last one.", (LPCTSTR)SingleTrayFeeder::STFCommandToString(stfCommandData.stfCommand), stfCommandData.commandNumber);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
	}
	else {
		commandQueue.push(stfCommandData);
		CString temp1 = CString();
		temp1.Format(L"■ %s : %2d, queue_size %2llu.", (LPCTSTR)SingleTrayFeeder::STFCommandToString(stfCommandData.stfCommand), stfCommandData.commandNumber, commandQueue.size());
		TRACE_FILE_FUNC_LINE_(CStringA)temp1);//혹시 queue에 너무 쌓일까봐 확인용도로 queue size를 출력.
	}
	commandMutex.unlock();
	return;
}

STFCommandData SingleTrayFeeder::popCommand() {
	commandMutex.lock();
	if (0 < this->commandQueue.size()) {
		commandQueue.front().commandNumber;
		const struct STFCommandData result = { commandQueue.front().stfCommand, commandQueue.front().commandNumber };
		commandQueue.pop();
		commandMutex.unlock();
		return result;
	}
	else {
		const struct STFCommandData result = { STFCommand::INITIALIZE, INT_MAX };//INT_MAX가 나오면 없다. 비어있다는 뜻으로 알면 됩니다.
		commandMutex.unlock();
		return result;
	}
}

int SingleTrayFeeder::getRemaningCommandCount() {
	commandMutex.lock();
	const size_t queueSize = commandQueue.size();
	commandMutex.unlock();
	return static_cast<int>(queueSize);
}

void SingleTrayFeeder::clearCommand() {
	commandMutex.lock();
	commandQueue = std::queue<STFCommandData>();
	commandMutex.unlock();
}

UINT SingleTrayFeeder::treatCommand(LPVOID parameter) {
	TRACE_CLASS_AND_METHOD;

	SingleTrayFeeder& instance = SingleTrayFeeder::GetInstance();
	SingleTrayFeederDB& dbInstance = SingleTrayFeederDB::GetInstance();
	SingleTrayFeederIO& ioInstance = SingleTrayFeederIO::GetInstance();

	STFCommand oldCommand = STFCommand::INITIALIZE;//티칭 연속으로 가능하게 하기 위해서 만듦. 직전 명령을 저장. + 연속해서 같은 동작 피하기 위해서도 사용.
	int oldCommandNumber = 0;
	bool homingFailed = false;
	if (instance.isHomeDone() == false) {
		homingFailed = true;
	}
	while (true) {
		instance.generalMutex.lock();
		if (instance.stopSign == true) {
			instance.stopSign = false;
			instance.generalMutex.unlock();
			TRACE_FILE_FUNC_LINE_"stopsign detected.");
			break;
		}
		instance.generalMutex.unlock();

		if (instance.getRemaningCommandCount() == 0) {
			if (instance.getSTFRunMode() == STFRunMode::STF_PROD_RUN) {
				ThreadSleep(TIME1MS);//생산중에는 빠릿빠릿하게 동작.
			}
			else {
				ThreadSleep(TIME250MS);
			}
		}

		const struct STFCommandData stfCommandData = instance.popCommand();

		if (stfCommandData.commandNumber == INT_MAX && instance.getSTFRunMode() == STFRunMode::STF_AGING_RUN)//에이징 런 동작을 위한 중괄호 블록.
		{
			//#1. 선언
			static int palletNumber = SingleTrayFeeder::MIN_PALLET_NUMBER_OF_COMMAND;

			//#2. 실시
			const bool result = instance.pullPallet(palletNumber);

			//#3. 결과확인
			if (result == false) {
				instance.setSTFRunMode(STFRunMode::STF_NORMAL_MODE);
				continue;
			}

			//#4. 다음단계준비
			palletNumber++;
			if (palletNumber == SingleTrayFeeder::MAX_PALLET_NUMBER_OF_COMMAND + 1) {
				palletNumber = SingleTrayFeeder::MIN_PALLET_NUMBER_OF_COMMAND;
			}
			continue;
		}

		if (stfCommandData.commandNumber == INT_MAX)//queue가 비어있으면 조건부로 oldCommand 초기화.
		{
			oldCommand = STFCommand::INITIALIZE;
			continue;
		}

		CString temp = CString();
		temp.Format(L"cmd data is %s, %d", (LPCTSTR)SingleTrayFeeder::STFCommandToString(stfCommandData.stfCommand), stfCommandData.commandNumber);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);

		bool noNeedHoming = true;//기본값 true. false면 홈 잡아야함. -> 또는 스탠바이로 바꿀거야.. 아마

		if (static_cast<int>(oldCommand) < static_cast<int>(STFCommand::TEACH) && oldCommand == stfCommandData.stfCommand && oldCommandNumber == stfCommandData.commandNumber) {
			TRACE_FILE_FUNC_LINE_"treat skipped because it is same as the last command.");
			continue;
		}

		if (homingFailed == true && (stfCommandData.stfCommand != STFCommand::HOME && stfCommandData.stfCommand != STFCommand::MOVE_STANDBY)) {
			TRACE_FILE_FUNC_LINE_"homingFailed == true. please HOME or STANDBY first.");
			SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("SingleTrayFeeder treatCommand."));
			continue;
		}

		//instance.setTreating(true);
		switch (stfCommandData.stfCommand) {
			case STFCommand::HOME://0
			{
				if (instance.getSTFRunMode() != STFRunMode::STF_INIT && instance.getSTFRunMode() != STFRunMode::STF_NORMAL_MODE) {
					TRACE_FILE_FUNC_LINE_"current STFRunMode is neither STF_INIT nor STF_NORMAL_MODE.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand HOME."));
					break;
				}

				const bool homeResult = instance.homeAll();
				if (homeResult == false) {
					homingFailed = true;
					instance.clearCommand();
				}
				else {
					homingFailed = false;//이거 원래 있었어야되는거 아니야?
				}
				break;
			}
			case STFCommand::MOVE_STANDBY:
			{
				if (homingFailed == true) {
					if (instance.homeAll() == true) {
						homingFailed = false;
					}
					else {
						instance.clearCommand();
					}
					break;
				}
				if (dbInstance.getRunnable() == false) {
					TRACE_FILE_FUNC_LINE_"is not runnable.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeeder treatCommand MOVE_STANDBY."));
					break;
				}
				if (instance.getSTFRunMode() != STFRunMode::STF_NORMAL_MODE && instance.getSTFRunMode() != STFRunMode::STF_INIT) {
					TRACE_FILE_FUNC_LINE_"current STFRunMode is neither STF_NORMAL_MODE nor STF_INIT");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand MOVE_STANDBY."));
					break;
				}
				if (instance.tryLockBothDoors() == false) {
					SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder treatCommand MOVE_STANDBY."));
					break;
				}

				bool moveStandByResult = false;

				if (instance.getCurrentPulledPalletNumber() != -1)//다른거 꺼낸 경우. (일반적인 case)
				{
					moveStandByResult = instance.pullPallet(-1);
				}
				else if (instance.yManualMoving == false && instance.zManualMoving == false)//Z축 매뉴얼이동 실시한 경우. (초반 셋업 case) + 매뉴얼 이동 안해도 여기 걸리긴 한다;
				{
					moveStandByResult = instance.pushPalletIntoMagazine(-1, true) && instance.takeThisPalletToWorkPosition(-1);
				}
				else//조그이동 or Y축 매뉴얼이동 실시한 경우. (초반 셋업 case)
				{
					if (instance.yManualMoving == true)//Y jog or manual 또는 Z manual + y jog or manual.
					{
						moveStandByResult = instance.pushPalletIntoMagazine(-1, true) && instance.takeThisPalletToWorkPosition(-1);
					}
					else if (instance.zManualMoving == true)//Z jog
					{
						moveStandByResult = instance.takeThisPalletToWorkPosition(-1);
					}
					else// (instance.yManualMoving == false && instance.zManualMoving == false) + 잘 있는데 굳이 시키면 여기에 걸린다.
					{
						moveStandByResult = instance.pullPallet(-1, true);
					}
				}
				if (moveStandByResult == true)//문열기.
				{
					instance.doorLockControl(true, false);
					instance.doorLockControl(false, false);
					instance.yManualMoving = false;
					instance.zManualMoving = false;
				}
				if (moveStandByResult == false) {
					instance.clearCommand();
				}
				break;
			}
			case STFCommand::MANUAL_PULL_PALLET:
			{
				if (instance.getSTFRunMode() != STFRunMode::STF_NORMAL_MODE) {
					TRACE_FILE_FUNC_LINE_"current STFRunMode is not STF_NORMAL_MODE.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand MANUAL_PULL_PALLET."));
					break;
				}
				if (dbInstance.getRunnable() == false) {
					TRACE_FILE_FUNC_LINE_"is not runnable.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeeder treatCommand MANUAL_PULL_PALLET."));
					break;
				}
				if (instance.tryLockBothDoors() == false) {
					SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder treatCommand MANUAL_PULL_PALLET."));
					break;
				}

				bool beforeWorkResult = true;
				if (instance.yManualMoving == true) {
					beforeWorkResult = instance.pushPalletIntoMagazine(-1, true);
				}
				if (instance.zManualMoving == true) {
					beforeWorkResult = instance.takeThisPalletToWorkPosition(-1, false);
				}
				if (beforeWorkResult == false) {
					TRACE_FILE_FUNC_LINE_"beforeWorkResult == false.");
					break;
				}

				if (instance.pullPallet(stfCommandData.commandNumber, true) == false)//이거 왜 pullPallet 호출할때 두번째 매개변수 true 뺐지? -> 스킵을 안하는 문제가 있었는데 수정했다.
				{
					instance.clearCommand();
				}
				break;
			}
			case STFCommand::START_AUTO_RUN:
			{
				if (dbInstance.getRunnable() == false) {
					TRACE_FILE_FUNC_LINE_"is not runnable.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeeder treatCommand START_AUTO_RUN."));
					break;
				}
				if (instance.tryLockBothDoors() == false) {
					SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder treatCommand START_AUTO_RUN."));
					break;
				}

				bool beforeWorkResult = true;
				if (instance.yManualMoving == true) {
					beforeWorkResult = instance.pushPalletIntoMagazine(-1, true);
				}
				if (instance.zManualMoving == true) {
					beforeWorkResult = instance.takeThisPalletToWorkPosition(-1, false);
				}
				if (beforeWorkResult == false) {
					TRACE_FILE_FUNC_LINE_"beforeWorkResult == false.");
					break;
				}

				if (instance.getSTFRunMode() == STFRunMode::STF_AGING_RUN)//에이징 중에도 시작은 가능하다. (실질적으로 가능.)
				{
					instance.setSTFRunMode(STFRunMode::STF_NORMAL_MODE);
				}

				if (instance.getSTFRunMode() != STFRunMode::STF_NORMAL_MODE) {
					TRACE_FILE_FUNC_LINE_"current STFRunMode is not STF_NORMAL_MODE.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand START_AUTO_RUN."));
					break;
				}

				//생산시작시 알람 초기화.
				instance.setMagazineEmptyAlarm(true, false);
				instance.setMagazineEmptyAlarm(false, false);

				for (int i = 0; i < STFMagazine::PALLET_COUNT; i++) {
					instance.upperMagazine.SetPalletEmptyStatus(i, false);
					instance.lowerMagazine.SetPalletEmptyStatus(i, false);
				}

				instance.setSTFRunMode(STFRunMode::STF_PROD_RUN);
				break;
			}
			case STFCommand::AUTO_PULL_PALLET:
			{
				if (instance.getSTFRunMode() != STFRunMode::STF_PROD_RUN) {
					TRACE_FILE_FUNC_LINE_"current STFRunMode is not STF_PROD_RUN.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand AUTO_PULL_PALLET."));
					instance.clearCommand();
					break;
				}
				// 여기서는 상황에 맞게 한쪽만 봐야돼. (도어락)
				if (stfCommandData.commandNumber < STFMagazine::PALLET_COUNT)//upperMagazine
				{
					if (instance.tryLockUpperDoor() == false) {
						TRACE_FILE_FUNC_LINE_"tryLockUpperDoor failed.");
						SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder treatCommand AUTO_PULL_PALLET."));
						instance.clearCommand();
						instance.setSTFRunMode(STFRunMode::STF_NORMAL_MODE);
						break;
					}
				}
				else//lowerMagazine
				{
					if (instance.tryLockLowerDoor() == false) {
						TRACE_FILE_FUNC_LINE_"tryLockLowerDoor failed.");
						SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder treatCommand AUTO_PULL_PALLET."));
						instance.clearCommand();
						instance.setSTFRunMode(STFRunMode::STF_NORMAL_MODE);
						break;
					}
				}
				if (instance.pullPallet(stfCommandData.commandNumber) == false) {
					instance.clearCommand();
					instance.setSTFRunMode(STFRunMode::STF_NORMAL_MODE);
				}
				break;
			}
			case STFCommand::AUTO_SET_PALLET_EMPTY:
			{
				if (instance.getSTFRunMode() != STFRunMode::STF_PROD_RUN) {
					TRACE_FILE_FUNC_LINE_"current STFStatus is not STF_PROD_RUN.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand AUTO_SET_PALLET_EMPTY."));
					break;
				}
				if (0 <= stfCommandData.commandNumber && stfCommandData.commandNumber < STFMagazine::PALLET_COUNT) {
					instance.upperMagazine.SetPalletEmptyStatus(stfCommandData.commandNumber, true);
				}
				else if (STFMagazine::PALLET_COUNT <= stfCommandData.commandNumber && stfCommandData.commandNumber < STFMagazine::PALLET_COUNT * 2) {
					instance.lowerMagazine.SetPalletEmptyStatus(stfCommandData.commandNumber - STFMagazine::PALLET_COUNT, true);
				}
				else {
					TRACE_FILE_FUNC_LINE_"commandNumber is out of range.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder treatCommand AUTO_SET_PALLET_EMPTY."));
					noNeedHoming = false;
					break;
				}
				break;
			}
			case STFCommand::AUTO_PALLET_REFILLED:
			{
				if (instance.getSTFRunMode() != STFRunMode::STF_PROD_RUN) {
					TRACE_FILE_FUNC_LINE_"current STFStatus is not STF_PROD_RUN.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand AUTO_PALLET_REFILLED."));
					break;
				}
				if (0 <= stfCommandData.commandNumber && stfCommandData.commandNumber < STFMagazine::PALLET_COUNT) {
					instance.upperMagazine.SetPalletEmptyStatus(stfCommandData.commandNumber, false);
				}
				else if (STFMagazine::PALLET_COUNT <= stfCommandData.commandNumber && stfCommandData.commandNumber < STFMagazine::PALLET_COUNT * 2) {
					instance.lowerMagazine.SetPalletEmptyStatus(stfCommandData.commandNumber - STFMagazine::PALLET_COUNT, false);
				}
				else {
					TRACE_FILE_FUNC_LINE_"commandNumber is out of range.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder treatCommand AUTO_PALLET_REFILLED."));
					noNeedHoming = true;
					break;
				}
				instance.CheckMagazineEmpty(*gcStep, *gcReadJobFile, false);
				break;
			}
			case STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_UPPER:
			{
				if (instance.getSTFRunMode() != STFRunMode::STF_PROD_RUN) {
					TRACE_FILE_FUNC_LINE_"current STFStatus is not STF_PROD_RUN.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand AUTO_MAGAZINE_EMPTY_ALARM_UPPER."));
					break;
				}
				bool magazineToStandbyResult = true;
				if (0 <= instance.getCurrentPulledPalletNumber() && instance.getCurrentPulledPalletNumber() < STFMagazine::PALLET_COUNT)//현재 꺼낸 팔레트가 위쪽 매거진.
				{
					magazineToStandbyResult = instance.pushPalletIntoMagazine(instance.getCurrentPulledPalletNumber()) && instance.takeThisMagazineToRefillPosition(STFMagazineType::UPPER);
				}
				else if (STFMagazine::PALLET_COUNT <= instance.getCurrentPulledPalletNumber() && instance.getCurrentPulledPalletNumber() < STFMagazine::PALLET_COUNT * 2)//현재 꺼낸 팔레트가 아래쪽 매거진.
				{
					magazineToStandbyResult = instance.takeThisMagazineToRefillPosition(STFMagazineType::UPPER);
				}
				else// instance.getCurrentPulledPalletNumber() == -1
				{
					magazineToStandbyResult = instance.takeThisMagazineToRefillPosition(STFMagazineType::UPPER);
				}
				if (magazineToStandbyResult == true) {
					instance.setMagazineEmptyAlarm(true, true);
					instance.doorLockControl(true, false);
				}
				else//magazineToStandbyResult == false
				{
					instance.clearCommand();
					instance.setSTFRunMode(STFRunMode::STF_NORMAL_MODE);
				}
				break;
			}
			case STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_LOWER:
			{
				if (instance.getSTFRunMode() != STFRunMode::STF_PROD_RUN) {
					TRACE_FILE_FUNC_LINE_"current STFStatus is not STF_PROD_RUN.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand AUTO_MAGAZINE_EMPTY_ALARM_LOWER."));
					break;
				}
				bool magazineToStandbyResult = true;
				if (0 <= instance.getCurrentPulledPalletNumber() && instance.getCurrentPulledPalletNumber() < STFMagazine::PALLET_COUNT)//현재 꺼낸 팔레트가 위쪽 매거진.
				{
					magazineToStandbyResult = instance.takeThisMagazineToRefillPosition(STFMagazineType::LOWER);
				}
				else if (STFMagazine::PALLET_COUNT <= instance.getCurrentPulledPalletNumber() && instance.getCurrentPulledPalletNumber() < STFMagazine::PALLET_COUNT * 2)//현재 꺼낸 팔레트가 아래쪽 매거진.
				{
					magazineToStandbyResult = instance.pushPalletIntoMagazine(instance.getCurrentPulledPalletNumber()) && instance.takeThisMagazineToRefillPosition(STFMagazineType::LOWER);

				}
				else// instance.getCurrentPulledPalletNumber() == -1
				{
					magazineToStandbyResult = instance.takeThisMagazineToRefillPosition(STFMagazineType::LOWER);
				}
				if (magazineToStandbyResult == true) {
					instance.setMagazineEmptyAlarm(false, true);
					instance.doorLockControl(false, false);
				}
				else//magazineToStandbyResult == false
				{
					instance.clearCommand();
					instance.setSTFRunMode(STFRunMode::STF_NORMAL_MODE);
				}
				break;
			}
			case STFCommand::STOP_AUTO_RUN:
			{
				if (instance.getSTFRunMode() == STFRunMode::STF_PROD_RUN) {
					instance.setSTFRunMode(STFRunMode::STF_NORMAL_MODE);
				}
				else {
					TRACE_FILE_FUNC_LINE_"■ current RunMode is not STF_PROD_RUN. ■");
				}
				break;
			}
			case STFCommand::START_AGING_RUN:
			{
				if (dbInstance.getRunnable() == false) {
					TRACE_FILE_FUNC_LINE_"is not runnable.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeeder treatCommand START_AGING_RUN."));
					break;
				}
				if (instance.getSTFRunMode() != STFRunMode::STF_NORMAL_MODE) {
					TRACE_FILE_FUNC_LINE_"current STFRunMode is not STF_NORMAL_MODE.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand START_AGING_RUN."));
					break;
				}
				if (instance.tryLockBothDoors() == false) {
					SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder treatCommand START_AGING_RUN."));
					break;
				}
				bool beforeWorkResult = true;
				if (instance.yManualMoving == true) {
					beforeWorkResult = instance.pushPalletIntoMagazine(-1, true);
				}
				if (instance.zManualMoving == true) {
					beforeWorkResult = instance.takeThisPalletToWorkPosition(-1, false);
				}
				if (beforeWorkResult == false) {
					TRACE_FILE_FUNC_LINE_"beforeWorkResult == false.");
					break;
				}
				instance.setSTFRunMode(STFRunMode::STF_AGING_RUN);
				break;
			}
			case STFCommand::STOP_AGING_RUN:
			{
				if (instance.getSTFRunMode() == STFRunMode::STF_AGING_RUN) {
					instance.setSTFRunMode(STFRunMode::STF_NORMAL_MODE);
				}
				else {
					TRACE_FILE_FUNC_LINE_"■ current RunMode is not STF_AGING_RUN. ■");
				}
				break;
			}
			case STFCommand::TEACH:
			{
				if (instance.getSTFRunMode() != STFRunMode::STF_NORMAL_MODE) {
					TRACE_FILE_FUNC_LINE_"current STFRunMode is not STF_NORMAL_MODE.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand TEACH."));
					break;
				}
				if (instance.isHomeDone() == false) {
					TRACE_FILE_FUNC_LINE_"isHomeDone is false.");
					SendAlarm(ERR_TRAY_FEEDER_HOMING_FAILED, _T("SingleTrayFeeder treatCommand TEACH."));
					break;
				}
				instance.teach(stfCommandData.stfCommand, stfCommandData.commandNumber);//bool 리턴타입이지만 false 리턴한다고 sendalarm을 안하는 것도 아니고 홈을 잡을 필요도 없기때문에 받아서 처리하지는 말자.
				break;
			}
			case STFCommand::MANUAL_MOVE_Z_TO_PALLET://이거 빈틈 발견함. (manual pull pallet 하고나서 이거 하면 박살날 위험 있다) 3 -> 2 case. -> 해결.
			{
				if (dbInstance.getBothZRunnable() == false) {
					TRACE_FILE_FUNC_LINE_"one of UZ or LZ is not runnable.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Z_TO_PALLET."));
					break;
				}
				if (instance.yManualMoving == true && dbInstance.getYRunnable() == false) {
					TRACE_FILE_FUNC_LINE_"yManualMoving == true.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Z_TO_PALLET."));
					break;
				}
				if (instance.getSTFRunMode() != STFRunMode::STF_NORMAL_MODE) {
					TRACE_FILE_FUNC_LINE_"current STFRunMode is not STF_NORMAL_MODE.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Z_TO_PALLET."));
					break;
				}
				if (instance.tryLockBothDoors() == false) {
					SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Z_TO_PALLET."));
					break;
				}
				if (
					(instance.yManualMoving == true && dbInstance.getYRunnable() == true)
					||
					instance.getCurrentPulledPalletNumber() != -1
					)//y 집어넣고 z 이동.
				{
					if (instance.pushPalletIntoMagazine(-1, true) == false) {
						TRACE_FILE_FUNC_LINE_"pushPalletIntoMagazine failed.");
						break;
					}
					instance.yManualMoving = false;
				}

				if (instance.takeThisPalletToWorkPosition(stfCommandData.commandNumber) == true) {
					if (stfCommandData.commandNumber == -1)//이때는 스탠바이한것과 동일한 동작이기 때문에 스탠바이 한것처럼 처리한다. -> 실질적으로 없는 기능이라 무의미함.
					{
						TRACE_FILE_FUNC_LINE_"treat as standby done. (door lock, status)");
						instance.doorLockControl(true, false);
						instance.doorLockControl(false, false);
						instance.setSTFStatus(STFStatus::IDLE);
					}
					instance.zManualMoving = false;
				}
				break;
			}
			case STFCommand::MANUAL_MOVE_Y_TO_MAGAZINE:
			{
				if (dbInstance.getYRunnable() == false) {
					TRACE_FILE_FUNC_LINE_"y is not runnable.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Y_TO_MAGAZINE."));
					break;
				}
				if (instance.zManualMoving == true && dbInstance.getBothZRunnable() == false) {
					TRACE_FILE_FUNC_LINE_"zManualMoving == true.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Y_TO_MAGAZINE."));
					break;
				}
				if (instance.getSTFRunMode() != STFRunMode::STF_NORMAL_MODE) {
					TRACE_FILE_FUNC_LINE_"current STFRunMode is not STF_NORMAL_MODE.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Y_TO_MAGAZINE."));
					break;
				}
				if (instance.tryLockBothDoors() == false) {
					SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Y_TO_MAGAZINE."));
					break;
				}
				if (instance.zManualMoving == true && dbInstance.getBothZRunnable() == true) {
					if (instance.takeThisPalletToWorkPosition(-1) == false) {
						TRACE_FILE_FUNC_LINE_"takeThisPalletToWorkPosition failed..");
						break;
					}
				}
				if (instance.pushPalletIntoMagazine(-1, true) == true) {
					instance.yManualMoving = false;
				}
				break;
			}
			case STFCommand::MANUAL_MOVE_Y_TO_ENDPOINT:
			{
				if (dbInstance.getYRunnable() == false) {
					TRACE_FILE_FUNC_LINE_"y is not runnable.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Y_TO_ENDPOINT."));
					break;
				}
				if (instance.zManualMoving == true && dbInstance.getBothZRunnable() == false) {
					TRACE_FILE_FUNC_LINE_"zManualMoving == true.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Y_TO_ENDPOINT."));
					break;
				}
				if (instance.getSTFRunMode() != STFRunMode::STF_NORMAL_MODE) {
					TRACE_FILE_FUNC_LINE_"current STFRunMode is not STF_NORMAL_MODE.");
					SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Y_TO_ENDPOINT."));
					break;
				}
				if (instance.tryLockBothDoors() == false) {
					SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder treatCommand MANUAL_MOVE_Y_TO_ENDPOINT."));
					break;
				}
				if (instance.zManualMoving == true && dbInstance.getBothZRunnable() == true)//Z축 리필위치로 치우고 y 이동.
				{
					if (instance.takeThisPalletToWorkPosition(-1) == false) {
						TRACE_FILE_FUNC_LINE_"takeThisPalletToWorkPosition failed..");
						break;
					}

				}

				instance.pullPalletFromWorkPosition(-1, true);
				instance.yManualMoving = true;
				break;
			}
			case STFCommand::JOG_Y:
			{
				instance.jogThis(getYAxisName(), stfCommandData.commandNumber);
				break;
			}
			case STFCommand::JOG_UZ:
			{
				instance.jogThis(getUpperZAxisName(), stfCommandData.commandNumber);
				break;
			}
			case STFCommand::JOG_LZ:
			{
				instance.jogThis(getLowerZAxisName(), stfCommandData.commandNumber);
				break;
			}
			default:
			{
				TRACE_FILE_FUNC_LINE_"■■■■■ case default. human error. ■■■■■");
				SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder treatCommand."));
				break;
			}
		}

		CString temp2;
		temp2.Format(L"%s(%2d) result : needHoming %s", (LPCTSTR)SingleTrayFeeder::STFCommandToString(stfCommandData.stfCommand), stfCommandData.commandNumber, noNeedHoming == false ? L"yes" : L"no");
		TRACE_FILE_FUNC_LINE_(CStringA)temp2);
		if (noNeedHoming == false) {
			instance.setSTFRunMode(STFRunMode::STF_INIT);
			instance.setSTFStatus(STFStatus::STOPPED);
			instance.clearCommand();
		}
		oldCommand = stfCommandData.stfCommand;
		oldCommandNumber = stfCommandData.commandNumber;
		continue;
	}//end of while(true).

	instance.cWinThreadPointer = NULL;
	TRACE_FILE_FUNC_LINE_"returns.");
	return 0;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeeder::pullPallet(const int palletNumber, const bool forceYToMagazine) {
	//이미 나와있는 경우. -> 아무것도 안해도 됨. -> 없애는게 낫지 않을까?? 뭔가 불안. -> 스킵하는게 있긴 있어야돼. -> 스탠바이할때는 스킵 없음. + 이외에는 forceYToMagazine에 관계없이 스킵.
	if (getCurrentPulledPalletNumber() == palletNumber && palletNumber != -1) {
		CString t2 = CString();
		t2.Format(L"[%d] pallet is already pulled out at the moment", palletNumber);
		TRACE_FILE_FUNC_LINE_(CStringA)t2);
		return true;
	}

	//1단계 Y축 이동.
	if (pushPalletIntoMagazine(getCurrentPulledPalletNumber(), this->getCurrentPulledPalletNumber() == -1) == false) {
		TRACE_FILE_FUNC_LINE_"PushPallet failed. return false.");
		return false;
	}

	//2단계 Z1, Z2축 이동.
	if (takeThisPalletToWorkPosition(palletNumber, true) == false) {
		TRACE_FILE_FUNC_LINE_"PalletToWorkPosition failed. return false.");
		return false;
	}

	//3단계 Y축 이동.
	if (
		palletNumber != -1
		&&
		this->pullPalletFromWorkPosition(palletNumber, true) == false
		) {
		TRACE_FILE_FUNC_LINE_"pullPalletFromWorkPosition failed. return false.");
		return false;
	}

	if (this->testSwitch == true) {
		TRACE_FILE_FUNC_LINE_"failed due to (this->testSwitch == true).");
		SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder pullPallet."));
		return false;
	}

	setCurrentPulledPalletNumber(palletNumber);
	return true;
}

bool SingleTrayFeeder::pushPalletIntoMagazine(const int palletNumber, const bool isSkipZToWork) {
	if (palletNumber < -1 || STFMagazine::PALLET_COUNT * 2 <= palletNumber) {
		CString temp1;
		temp1.Format(L"palletNumber(%d) is invalid.", palletNumber);
		TRACE_FILE_FUNC_LINE_(CStringA)temp1);
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder pushPalletIntoMagazine."));
		return false;
	}

	//slightUpDown; 만약에 Y 움직이다가 토크오버되어서 다시 가려고 하면 slightUpDown이 또 적용되려나? 확인해보기. 하나 빼고 매뉴얼 Y축 이동으로 집어넣고 다시 그거 빼기 하면 Z축 움직이는지 안움직이는지.
	long err = NO_ERR;

	if (isSkipZToWork == false && this->takeThisPalletToWorkPosition(palletNumber) == false) {
		TRACE_FILE_FUNC_LINE_"takeThisPalletToWorkPosition inside this function failed.");
		SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder pushPalletIntoMagazine."));
		return false;
	}

	if (SLIGHT_UP_DOWN_DISTANCE != 0.0) {
		if (palletNumber == -1) {
		}
		else if (0 <= palletNumber && palletNumber < STFMagazine::PALLET_COUNT) {
			setSTFStatus(STFStatus::Z1_TO_WORK);
			err = StartMoveWaitDelayedInposition(getUpperZAxisName(), SLIGHT_UP_DOWN_RATIO, Z_AXIS_TIMEOUT, SLIGHT_UP_DOWN_DISTANCE * (-1), Z_AXIS_INPOSITION, Z_AXIS_INPOSITION_TIME, true);
			setSTFStatus(STFStatus::IDLE);
		}
		else if (STFMagazine::PALLET_COUNT <= palletNumber && palletNumber < STFMagazine::PALLET_COUNT * 2) {
			setSTFStatus(STFStatus::Z2_TO_WORK);
			err = StartMoveWaitDelayedInposition(getLowerZAxisName(), SLIGHT_UP_DOWN_RATIO, Z_AXIS_TIMEOUT, SLIGHT_UP_DOWN_DISTANCE * (-1), Z_AXIS_INPOSITION, Z_AXIS_INPOSITION_TIME, true);
			setSTFStatus(STFStatus::IDLE);
		}
		if (err != NO_ERR) {
			TRACE_FILE_FUNC_LINE_"StartMoveWaitDelayedInposition failed. returns false.");
			return false;
		}
	}

	const double palletSpeedRatio = (palletNumber == -1) ? 1 : (getYPalletSpeed(palletNumber) / 100.0);

	setSTFStatus(STFStatus::Y_TO_MAGAZINE);

	int eventId;
	if (setTorqueLimitEvent(getYAxisName(), eventId) == false) {
		TRACE_FILE_FUNC_LINE_"setTorqueLimitEvent failed.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder pushPalletIntoMagazine."));
		return false;
	}

	err = StartPosWaitDelayedInposition(getYAxisName(), palletSpeedRatio, Y_AXIS_TIMEOUT, gcPowerCalibrationData->GetSTFYMagazinePos(), Y_AXIS_INPOSITION, Y_AXIS_INPOSITION_TIME, true);

	if (removeTorqueLimitEvent(eventId) == false) {
		TRACE_FILE_FUNC_LINE_"removeTorqueLimitEvent failed.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder pushPalletIntoMagazine."));
		return false;
	}

	if (err != NO_ERR) {
		TRACE_FILE_FUNC_LINE_"StartPosWaitDelayedInposition failed. returns false.");
		return false;
	}

	setSTFStatus(STFStatus::IDLE);
	setCurrentPulledPalletNumber(-1);

	if (SLIGHT_UP_DOWN_DISTANCE != 0.0) {
		if (palletNumber == -1) {
		}
		else if (0 <= palletNumber && palletNumber < STFMagazine::PALLET_COUNT) {
			setSTFStatus(STFStatus::Z1_TO_WORK);
			err = StartMoveWaitDelayedInposition(getUpperZAxisName(), SLIGHT_UP_DOWN_RATIO, Z_AXIS_TIMEOUT, SLIGHT_UP_DOWN_DISTANCE * (1), Z_AXIS_INPOSITION, Z_AXIS_INPOSITION_TIME, true);
			setSTFStatus(STFStatus::IDLE);
		}
		else if (STFMagazine::PALLET_COUNT <= palletNumber && palletNumber < STFMagazine::PALLET_COUNT * 2) {
			setSTFStatus(STFStatus::Z2_TO_WORK);
			err = StartMoveWaitDelayedInposition(getLowerZAxisName(), SLIGHT_UP_DOWN_RATIO, Z_AXIS_TIMEOUT, SLIGHT_UP_DOWN_DISTANCE * (1), Z_AXIS_INPOSITION, Z_AXIS_INPOSITION_TIME, true);
			setSTFStatus(STFStatus::IDLE);
		}
		if (err != NO_ERR) {
			TRACE_FILE_FUNC_LINE_"StartMoveWaitDelayedInposition failed. returns false.");
			return false;
		}
	}

	//동작 후 센서 확인.
	if (isStfSimulation == false && SingleTrayFeederIO::GetInstance().GetPalletPickPositionSensorOn() == false) {
		TRACE_FILE_FUNC_LINE_"motion is done but PALLET_PICK_POSITION_SENSOR is OFF. return false. + skipped on 2025.01.15");
		return false;
	}

	//Pallet Safety 확인..
	if (SingleTrayFeederIO::GetInstance().GetPalletSafetySensorDetected() == true) {
		ThreadSleep(TIME150MS);//기본 필터 시간이 100ms 이므로 충분히 기다렸다가 한번더 확인.
		if (SingleTrayFeederIO::GetInstance().GetPalletSafetySensorDetected() == true) {
			TRACE_FILE_FUNC_LINE_"motion is done but pallet safety sensor is on (=detected). return false.");
			SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder pushPalletIntoMagazine."));
			return false;
		}
	}

	if (SingleTrayFeederIO::GetInstance().GetPalletDetectSensorDetected() == true && false) {
		ThreadSleep(TIME150MS);//기본 필터 시간이 100ms 이므로 충분히 기다렸다가 한번더 확인.
		if (SingleTrayFeederIO::GetInstance().GetPalletDetectSensorDetected() == true) {
			TRACE_FILE_FUNC_LINE_"motion is done but pallet detect sensor is on (=detected). return false.");
			SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder pushPalletIntoMagazine."));
			return false;
		}
	}

	if (this->isStfSimulation == false && SingleTrayFeederIO::GetInstance().GetTrayDetectSensorDetected() == true) {
		ThreadSleep(TIME150MS);//기본 필터 시간이 100ms 이므로 충분히 기다렸다가 한번더 확인.
		if (SingleTrayFeederIO::GetInstance().GetTrayDetectSensorDetected() == true) {
			TRACE_FILE_FUNC_LINE_"motion is done but tray detect sensor is on (=detected). return false.");
			SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder pushPalletIntoMagazine."));
			return false;
		}
	}

	return true;
}

bool SingleTrayFeeder::takeThisPalletToWorkPosition(const int palletNumber, const bool useSimultaneousMagazineMove, const double ratio, const double torqueLimit) {
	//Pallet Safety 확인..
	if (SingleTrayFeederIO::GetInstance().GetPalletSafetySensorDetected() == true) {
		ThreadSleep(TIME150MS);//기본 필터 시간이 100ms 이므로 충분히 기다렸다가 한번더 확인.
		if (SingleTrayFeederIO::GetInstance().GetPalletSafetySensorDetected() == true) {
			TRACE_FILE_FUNC_LINE_"before moving, pallet safety sensor is detected. return false.");
			SendAlarm(ERR_TRAY_FEEDER_MAGAZINE_ACTION_FAILED, _T("SingleTrayFeeder takeThisPalletToWorkPosition."));
			return false;
		}
	}

	const bool isUpperMagazine = IsUpperPallet(palletNumber);
	const bool isLowerMagazine = IsLowerPallet(palletNumber);

	if (
		(palletNumber != -1 && useSimultaneousMagazineMove == true && simulMagazineMove == true)
		&&
		(
			(IsLowerPallet(palletNumber) == true && this->upperMagazinePosition == MAGAZINE_POSITION::WORK_POSITION)//아래쪽 팔레트를 꺼내려고 하고, 위쪽 매거진이 WORK 단에 있을 때.
			||                                                                                                      //또는
			(IsUpperPallet(palletNumber) == true && this->lowerMagazinePosition == MAGAZINE_POSITION::WORK_POSITION)//위쪽 팔레트를 꺼내려고 하고, 아래쪽 매거진이 WORK 단에 있을 때. 매거진 동시 이동 실시.
			)
		) {
		setSTFStatus((palletNumber < STFMagazine::PALLET_COUNT) ? STFStatus::Z1_TO_WORK : STFStatus::Z2_TO_WORK);
		setSTFStatus((palletNumber < STFMagazine::PALLET_COUNT) ? STFStatus::Z2_TO_REFILL : STFStatus::Z1_TO_REFILL);
		//
		PowerAxis xAxis, yAxis;
		double xAxisPos, yAxisPos;
		double inpos;
		int ms;
		int timeOut;

		//
		xAxis = PowerAxis::STF_UPPER_Z;
		yAxis = PowerAxis::STF_LOWER_Z;
		if (IsUpperPallet(palletNumber) == true) {
			xAxisPos = gcPowerCalibrationData->GetSTFUpperZTopPalletWorkPos() + ((double)PALLET_PITCH_13_MILLIMETER * palletNumber) + gcPowerCalibrationData->GetSTFPalletOffset(palletNumber);
			yAxisPos = gcPowerCalibrationData->GetSTFLowerZRefillPos();
		}
		else {
			xAxisPos = gcPowerCalibrationData->GetSTFUpperZRefillPos();
			yAxisPos = gcPowerCalibrationData->GetSTFLowerZTopPalletWorkPos() + (PALLET_PITCH_13_MILLIMETER * ((double)palletNumber - STFMagazine::PALLET_COUNT)) + gcPowerCalibrationData->GetSTFPalletOffset(palletNumber);
		}
		inpos = Z_AXIS_INPOSITION;
		ms = Z_AXIS_INPOSITION_TIME;
		timeOut = Z_AXIS_TIMEOUT;

		int upperZEventId, lowerZEventId;
		const bool upperZTorqueLimitEventSuccess = setTorqueLimitEvent(getUpperZAxisName(), upperZEventId, true);
		const bool lowerZTorqueLimitEventSuccess = setTorqueLimitEvent(getLowerZAxisName(), lowerZEventId, true);
		if (upperZTorqueLimitEventSuccess == false || lowerZTorqueLimitEventSuccess == false) {
			TRACE_FILE_FUNC_LINE_"upperZTorqueLimitEventSuccess == false || lowerZTorqueLimitEventSuccess == false..");
			SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder takeThisPalletToWorkPosition."));
			if (upperZTorqueLimitEventSuccess == true) {
				removeTorqueLimitEvent(upperZEventId);
			}
			if (lowerZTorqueLimitEventSuccess == true) {
				removeTorqueLimitEvent(lowerZEventId);
			}
		}

		const long err = LinearIntplPosWaitDelayedPosSetSTF(xAxis, yAxis, xAxisPos, yAxisPos, (ratio < 0.1) ? (0.1) : (1 < ratio ? 1 : ratio), inpos, ms, timeOut);
		if ((removeTorqueLimitEvent(upperZEventId) == false) || (removeTorqueLimitEvent(lowerZEventId) == false)) {
			TRACE_FILE_FUNC_LINE_"removeTorqueLimitEvent == false | removeTorqueLimitEvent == false failed.. returns false.");
			SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder takeThisPalletToWorkPosition."));
			return false;
		}

		if (err != NO_ERR) {
			TRACE_FILE_FUNC_LINE_"LinearIntplPosWaitDelayedPosSetSTF != NO_ERR.");
			return false;
		}

		goto AFTER_MOVE;

		setSTFStatus(STFStatus::IDLE);
		return true;
		//Pallet Safety 확인..
	}

	//1단계. 일단 방해되는거 치우기.
	bool upperMagazineToRefillPositionResult = true, lowerMagazineToRefillPositionResult = true;
	if (palletNumber == -1) {
		upperMagazineToRefillPositionResult = takeThisMagazineToRefillPosition(STFMagazineType::UPPER, ratio);
		lowerMagazineToRefillPositionResult = takeThisMagazineToRefillPosition(STFMagazineType::LOWER, ratio);
	}
	else if (0 <= palletNumber && palletNumber < STFMagazine::PALLET_COUNT) {
		lowerMagazineToRefillPositionResult = takeThisMagazineToRefillPosition(STFMagazineType::LOWER, ratio);
	}
	else// STFMagazine::PALLET_COUNT <= palletNumber && palletNumber < STFMagazine::PALLET_COUNT * 2
	{
		upperMagazineToRefillPositionResult = takeThisMagazineToRefillPosition(STFMagazineType::UPPER, ratio);
	}

	if (upperMagazineToRefillPositionResult == false || lowerMagazineToRefillPositionResult == false)//1단계 결과 확인.
	{
		CString temp2 = CString();
		temp2.Format(L"moving magazine to refill position failed.. upper : %s, lower : %s, palletNumber : %d"
			, (upperMagazineToRefillPositionResult == true) ? L"OK" : L"NG"
			, (lowerMagazineToRefillPositionResult == true) ? L"OK" : L"NG"
			, palletNumber
		);
		TRACE_FILE_FUNC_LINE_(CStringA)temp2);
		return false;
	}

	if (palletNumber == -1) {
		return true;
	}

	setSTFStatus((palletNumber < STFMagazine::PALLET_COUNT) ? STFStatus::Z1_TO_WORK : STFStatus::Z2_TO_WORK);

	const double palletOffset = gcPowerCalibrationData->GetSTFPalletOffset(palletNumber);
	if (palletOffset == DBL_MIN) {
		TRACE_FILE_FUNC_LINE_"palletOffset == DBL_MIN.");//여기 걸리면 개발자 잘못.
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder takeThisPalletToWorkPosition."));
		return false;
	}

	const double targetPosition =//삼항연산자.
		(IsUpperPallet(palletNumber))
		?
		gcPowerCalibrationData->GetSTFUpperZTopPalletWorkPos() + ((double)PALLET_PITCH_13_MILLIMETER * palletNumber) + palletOffset
		:
		gcPowerCalibrationData->GetSTFLowerZTopPalletWorkPos() + (PALLET_PITCH_13_MILLIMETER * ((double)palletNumber - STFMagazine::PALLET_COUNT)) + palletOffset
		;

	int eventId;
	if (setTorqueLimitEvent((IsUpperPallet(palletNumber)) ? getUpperZAxisName() : getLowerZAxisName(), eventId) == false) {
		TRACE_FILE_FUNC_LINE_"setTorqueLimitEvent failed.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder takeThisPalletToWorkPosition."));
		return false;
	}

	long err = StartPosWaitDelayedInposition(
		(IsUpperPallet(palletNumber)) ? getUpperZAxisName() : getLowerZAxisName(),
		(1 < ratio) ? (1) : ((ratio < 0.1) ? 0.1 : ratio),  //ratio는 최소 0.1, 최대 1 까지 유효.
		Z_AXIS_TIMEOUT,
		targetPosition,
		Z_AXIS_INPOSITION,
		Z_AXIS_INPOSITION_TIME,
		true
	);

	if (removeTorqueLimitEvent(eventId) == false) {
		TRACE_FILE_FUNC_LINE_"removeTorqueLimitEvent failed.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder takeThisPalletToWorkPosition."));
		return false;
	}

	if (err != NO_ERR) {
		TRACE_FILE_FUNC_LINE_"StartPosWaitDelayedInposition failed. returns false.");
		return false;
	}

AFTER_MOVE:

	if (palletNumber < STFMagazine::PALLET_COUNT) {
		this->upperMagazinePosition = MAGAZINE_POSITION::WORK_POSITION;
		TRACE_FILE_FUNC_LINE_"this->upperMagazinePosition = MAGAZINE_POSITION::WORK_POSITION;");
	}
	else// STFMagazine::PALLET_COUNT <= palletNumber
	{
		this->lowerMagazinePosition = MAGAZINE_POSITION::WORK_POSITION;
		TRACE_FILE_FUNC_LINE_"this->lowerMagazinePosition = MAGAZINE_POSITION::WORK_POSITION;");
	}
	setSTFStatus(STFStatus::IDLE);

	//Pallet Safety 확인..
	if (SingleTrayFeederIO::GetInstance().GetPalletSafetySensorDetected() == true) {
		ThreadSleep(TIME150MS);//기본 필터 시간이 100ms 이므로 충분히 기다렸다가 한번더 확인.
		if (SingleTrayFeederIO::GetInstance().GetPalletSafetySensorDetected() == true) {
			TRACE_FILE_FUNC_LINE_"motion is done but pallet safety sensor is detected. return false.");
			SendAlarm(ERR_TRAY_FEEDER_MAGAZINE_ACTION_FAILED, _T("SingleTrayFeeder takeThisPalletToWorkPosition."));
			return false;
		}
	}

	return true;
}

bool SingleTrayFeeder::takeThisPalletToWorkPosition(const int palletNumber, const double ratio, const double torqueLimit) {
	return takeThisPalletToWorkPosition(palletNumber, false, ratio, torqueLimit);
}

bool SingleTrayFeeder::takeThisPalletToWorkPosition(const int palletNumber, const bool useSimultaneousMagazineMove) {
	return takeThisPalletToWorkPosition(palletNumber, useSimultaneousMagazineMove, 1.0, 0.0);
}

bool SingleTrayFeeder::takeThisMagazineToRefillPosition(const STFMagazineType stfMagazineType, const double ratio, const bool isSkipSkipping) {
	//Pallet Safety 확인..
	if (SingleTrayFeederIO::GetInstance().GetPalletSafetySensorDetected() == true) {
		ThreadSleep(TIME150MS);//기본 필터 시간이 100ms 이므로 충분히 기다렸다가 한번더 확인.
		if (SingleTrayFeederIO::GetInstance().GetPalletSafetySensorDetected() == true) {
			TRACE_FILE_FUNC_LINE_"before move, pallet safety sensor is detected. return false.");
			SendAlarm(ERR_TRAY_FEEDER_MAGAZINE_ACTION_FAILED, _T("SingleTrayFeeder takeThisMagazineToRefillPosition."));
			return false;
		}
	}

	if (
		isSkipSkipping == false
		&&
		(
			(stfMagazineType == STFMagazineType::UPPER && this->upperMagazinePosition == MAGAZINE_POSITION::REFILL_POSITION)
			||
			(stfMagazineType == STFMagazineType::LOWER && this->lowerMagazinePosition == MAGAZINE_POSITION::REFILL_POSITION)
			)
		) {
		return true;
	}

	setSTFStatus((stfMagazineType == STFMagazineType::UPPER) ? STFStatus::Z1_TO_REFILL : STFStatus::Z2_TO_REFILL);

	int eventId;
	if (setTorqueLimitEvent((stfMagazineType == STFMagazineType::UPPER) ? getUpperZAxisName() : getLowerZAxisName(), eventId) == false) {
		TRACE_FILE_FUNC_LINE_"setTorqueLimitEvent failed.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder takeThisMagazineToRefillPosition."));
		return false;
	}

	long err = StartPosWaitDelayedInposition(
		(stfMagazineType == STFMagazineType::UPPER) ? getUpperZAxisName() : getLowerZAxisName(),
		(1 < ratio) ? (1) : ((ratio < 0.1) ? 0.1 : ratio),  //ratio는 최소 0.1, 최대 1 까지 유효.
		Z_AXIS_TIMEOUT,
		(stfMagazineType == STFMagazineType::UPPER) ? gcPowerCalibrationData->GetSTFUpperZRefillPos() : gcPowerCalibrationData->GetSTFLowerZRefillPos(),
		Z_AXIS_INPOSITION,
		Z_AXIS_INPOSITION_TIME,
		true
	);

	if (removeTorqueLimitEvent(eventId) == false) {
		TRACE_FILE_FUNC_LINE_"removeTorqueLimitEvent failed.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder takeThisMagazineToRefillPosition."));
		return false;
	}

	if (err != NO_ERR) {
		TRACE_FILE_FUNC_LINE_"StartPosWaitDelayedInposition failed. returns false.");
		return false;
	}

	if (stfMagazineType == STFMagazineType::UPPER) {
		this->upperMagazinePosition = MAGAZINE_POSITION::REFILL_POSITION;
	}
	else// stfMagazineType == STFMagazineType::LOWER
	{
		this->lowerMagazinePosition = MAGAZINE_POSITION::REFILL_POSITION;
	}
	setSTFStatus(STFStatus::IDLE);

	//Pallet Safety 확인..
	if (SingleTrayFeederIO::GetInstance().GetPalletSafetySensorDetected() == true) {
		ThreadSleep(TIME150MS);//기본 필터 시간이 100ms 이므로 충분히 기다렸다가 한번더 확인.
		if (SingleTrayFeederIO::GetInstance().GetPalletSafetySensorDetected() == true) {
			TRACE_FILE_FUNC_LINE_"motion is done but, pallet safety sensor is detected. return false.");
			SendAlarm(ERR_TRAY_FEEDER_MAGAZINE_ACTION_FAILED, _T("SingleTrayFeeder takeThisMagazineToRefillPosition."));
			return false;
		}
	}

	return true;
}

bool SingleTrayFeeder::takeThisMagazineToRefillPosition(const STFMagazineType stfMagazineType, const bool isSkipSkipping) {
	return this->takeThisMagazineToRefillPosition(stfMagazineType, 1.0, isSkipSkipping);
}

bool SingleTrayFeeder::pullPalletFromWorkPosition(const int palletNumber, const bool isSkipZToWork, bool isSkipSensorBeforeMove) {
	if (palletNumber < -1 || STFMagazine::PALLET_COUNT * 2 <= palletNumber) {
		CString temp1;
		temp1.Format(L"palletNumber(%d) is invalid.", palletNumber);
		TRACE_FILE_FUNC_LINE_(CStringA)temp1);
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder pullPalletFromWorkPosition."));
		return false;
	}

	//나오기 전 센서 확인.
	if (isSkipSensorBeforeMove == false && SingleTrayFeederIO::GetInstance().GetPalletDetectSensorDetected() == true && false) {
		TRACE_FILE_FUNC_LINE_"before move, pallet detect sensor is on. return false.");
		SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder pullPalletFromWorkPosition."));
		return false;
	}

	if (isSkipSensorBeforeMove == false && this->isStfSimulation == false && SingleTrayFeederIO::GetInstance().GetTrayDetectSensorDetected() == true) {
		TRACE_FILE_FUNC_LINE_"before move, tray detect sensor is on. return false.");
		SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder pullPalletFromWorkPosition."));
		return false;
	}

	if (isSkipZToWork == false && this->takeThisPalletToWorkPosition(palletNumber) == false) {
		TRACE_FILE_FUNC_LINE_"takeThisPalletToWorkPosition inside this function failed.");
		SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder pullPalletFromWorkPosition."));
		return false;
	}

	long err = NO_ERR;
	if (SLIGHT_UP_DOWN_DISTANCE != 0.0) {
		if (palletNumber == -1) {
		}
		else if (0 <= palletNumber && palletNumber < STFMagazine::PALLET_COUNT) {
			setSTFStatus(STFStatus::Z1_TO_WORK);
			err = StartMoveWaitDelayedInposition(getUpperZAxisName(), SLIGHT_UP_DOWN_RATIO, Z_AXIS_TIMEOUT, SLIGHT_UP_DOWN_DISTANCE * (1), Z_AXIS_INPOSITION, Z_AXIS_INPOSITION_TIME, true);
			setSTFStatus(STFStatus::IDLE);
		}
		else if (STFMagazine::PALLET_COUNT <= palletNumber && palletNumber < STFMagazine::PALLET_COUNT * 2) {
			setSTFStatus(STFStatus::Z2_TO_WORK);
			err = StartMoveWaitDelayedInposition(getLowerZAxisName(), SLIGHT_UP_DOWN_RATIO, Z_AXIS_TIMEOUT, SLIGHT_UP_DOWN_DISTANCE * (1), Z_AXIS_INPOSITION, Z_AXIS_INPOSITION_TIME, true);
			setSTFStatus(STFStatus::IDLE);
		}
		if (err != NO_ERR) {
			TRACE_FILE_FUNC_LINE_"StartMoveWaitDelayedInposition failed. returns false.");
			return false;
		}
	}

	const double palletSpeedRatio = (palletNumber == -1) ? 1 : (getYPalletSpeed(palletNumber) / 100.0);

	setSTFStatus(STFStatus::Y_TO_ENDPOINT);

	int eventId;
	if (setTorqueLimitEvent(getYAxisName(), eventId) == false) {
		TRACE_FILE_FUNC_LINE_"setTorqueLimitEvent failed.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder pullPalletFromWorkPosition."));
		return false;
	}

	err = StartPosWaitDelayedInposition(getYAxisName(), palletSpeedRatio, Y_AXIS_TIMEOUT, gcPowerCalibrationData->GetSTFYEndPos(), Y_AXIS_INPOSITION, Y_AXIS_INPOSITION_TIME, true);

	if (removeTorqueLimitEvent(eventId) == false) {
		TRACE_FILE_FUNC_LINE_"removeTorqueLimitEvent failed.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder pullPalletFromWorkPosition."));
		return false;
	}

	if (err != NO_ERR) {
		TRACE_FILE_FUNC_LINE_"StartPosWaitDelayedInposition failed. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder pullPalletFromWorkPosition."));
		return false;
	}

	setSTFStatus(STFStatus::IDLE);

	if (SLIGHT_UP_DOWN_DISTANCE != 0.0) {
		if (palletNumber == -1) {
		}
		else if (0 <= palletNumber && palletNumber < STFMagazine::PALLET_COUNT) {
			setSTFStatus(STFStatus::Z1_TO_WORK);
			err = StartMoveWaitDelayedInposition(getUpperZAxisName(), SLIGHT_UP_DOWN_RATIO, Z_AXIS_TIMEOUT, SLIGHT_UP_DOWN_DISTANCE * (-1), Z_AXIS_INPOSITION, Z_AXIS_INPOSITION_TIME, true);
			setSTFStatus(STFStatus::IDLE);
		}
		else if (STFMagazine::PALLET_COUNT <= palletNumber && palletNumber < STFMagazine::PALLET_COUNT * 2) {
			setSTFStatus(STFStatus::Z2_TO_WORK);
			err = StartMoveWaitDelayedInposition(getLowerZAxisName(), SLIGHT_UP_DOWN_RATIO, Z_AXIS_TIMEOUT, SLIGHT_UP_DOWN_DISTANCE * (-1), Z_AXIS_INPOSITION, Z_AXIS_INPOSITION_TIME, true);
			setSTFStatus(STFStatus::IDLE);
		}
		if (err != NO_ERR) {
			TRACE_FILE_FUNC_LINE_"StartMoveWaitDelayedInposition failed. returns false.");
			return false;
		}
	}

	if (palletNumber == -1) {
		return true;
	}

	//Pallet Detect 확인.. palletNumber != -1 일때만.
	if (isStfSimulation == false && SingleTrayFeederIO::GetInstance().GetPalletDetectSensorDetected() == false)////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	{
		ThreadSleep(TIME150MS);//기본 필터 시간이 100ms 이므로 충분히 기다렸다가 한번더 확인.
		if (SingleTrayFeederIO::GetInstance().GetPalletDetectSensorDetected() == false && getSTFRunMode() != STFRunMode::STF_AGING_RUN) {
			TRACE_FILE_FUNC_LINE_"motion is done but, pallet detect sensor is off. return false.");
			SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder pullPalletFromWorkPosition."));
			return false;
		}
	}

	//Tray Detect 확인.. palletNumber != -1 일때만.
	if (isStfSimulation == false && SingleTrayFeederIO::GetInstance().GetTrayDetectSensorDetected() == false) {
		TRACE_FILE_FUNC_LINE_"motion is done but, tray detect sensor is off.. just warning.. ■");
	}

	return true;
}

//-------------------------------------------------------------------------------------------------------------

int SingleTrayFeeder::getCurrentPulledPalletNumber() {
	this->generalMutex.lock();
	const int currentPulledPalletNumber = this->currentPulledPalletNumber;
	this->generalMutex.unlock();
	return currentPulledPalletNumber;
}

void SingleTrayFeeder::setCurrentPulledPalletNumber(const int currentPulledPalletNumber) {
	this->generalMutex.lock();

	CString temp;
	temp.Format(L"%d", currentPulledPalletNumber);
	TRACE_FILE_FUNC_LINE_(CStringA)temp);

	this->currentPulledPalletNumber = currentPulledPalletNumber;

	this->generalMutex.unlock();

	return;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::setSTFStatus(const STFStatus stfStatus) {
	CString temp = CString();
	temp.Format(L"%s", (LPCTSTR)SingleTrayFeeder::STFStatusToString(stfStatus));
	this->generalMutex.lock();
	this->stfStatus = stfStatus;
	TRACE_FILE_FUNC_LINE_(CStringA)temp);
	this->generalMutex.unlock();
}

STFStatus SingleTrayFeeder::getSTFStatus() {
	CString temp;
	this->generalMutex.lock();
	const STFStatus result = this->stfStatus;
	this->generalMutex.unlock();
	return result;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::setSTFRunMode(const STFRunMode stfRunMode) {
	CString temp = CString();
	temp.Format(L"%s", (LPCTSTR)SingleTrayFeeder::STFRunModeToString(stfRunMode));
	generalMutex.lock();
	const STFRunMode stfRunModeOld = this->stfRunMode;
	this->stfRunMode = stfRunMode;
	TRACE_FILE_FUNC_LINE_(CStringA)temp);
	generalMutex.unlock();
	if (stfRunModeOld == STFRunMode::STF_PROD_RUN && stfRunMode != STFRunMode::STF_PROD_RUN) {
		SingleTrayFeederIO::GetInstance().ClearBlinkSet();
	}
	if (stfRunMode == STFRunMode::STF_PROD_RUN) {
		SingleTrayFeederIO::GetInstance().STFTowerLampControl(0, 0, 1);//초록 켜기
	}
	else if (stfRunMode != STFRunMode::STF_PROD_RUN) {
		SingleTrayFeederIO::GetInstance().STFTowerLampControl(0, 1, 1);//노랑 초록 같이 켜기
	}
	return;
}

STFRunMode SingleTrayFeeder::getSTFRunMode() {
	this->generalMutex.lock();
	const STFRunMode result = this->stfRunMode;
	this->generalMutex.unlock();
	return result;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeeder::isHomeDone() {
	Cwmx3Axis* yAxis = GetWmx3AxisByName(getYAxisName());
	Cwmx3Axis* upperZAxis = GetWmx3AxisByName(getUpperZAxisName());
	Cwmx3Axis* lowerZAxis = GetWmx3AxisByName(getLowerZAxisName());
	if (yAxis == NULL || upperZAxis == NULL || lowerZAxis == NULL) {
		TRACE_FILE_FUNC_LINE_"one of Axes is NULL");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeeder isHomeDone."));
		return false;
	}

	wmx3Api::CoreMotionAxisStatus yStatus = wmx3Api::CoreMotionAxisStatus();
	wmx3Api::CoreMotionAxisStatus upperZStatus = wmx3Api::CoreMotionAxisStatus();
	wmx3Api::CoreMotionAxisStatus lowerZStatus = wmx3Api::CoreMotionAxisStatus();
	if (yAxis->GetCoreMotionAxisStatus(&yStatus) == false || upperZAxis->GetCoreMotionAxisStatus(&upperZStatus) == false || lowerZAxis->GetCoreMotionAxisStatus(&lowerZStatus) == false) {
		TRACE_FILE_FUNC_LINE_"GetCoreMotionAxisStatus failed.");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeeder isHomeDone."));
		return false;
	}

	if (yStatus.homeDone == true && upperZStatus.homeDone == true && lowerZStatus.homeDone == true) {
		return true;
	}

	return true;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeeder::teach(const STFCommand stfCommand, const int commandNumber) {
	//this->setSTFStatus(STFStatus::INIT);//티칭 다 하면 homing 무조건 한번 하고 그 다음에 다른 동작 하게 하기위해서.//이미 움직일 때 INIT으로 할거라서 여기서는 안할게.

	Cwmx3Axis* yAxis = GetWmx3AxisByName(getYAxisName());
	Cwmx3Axis* upperZAxis = GetWmx3AxisByName(getUpperZAxisName());
	Cwmx3Axis* lowerZAxis = GetWmx3AxisByName(getLowerZAxisName());

	if (yAxis == NULL || upperZAxis == NULL || lowerZAxis == NULL) {
		TRACE_FILE_FUNC_LINE_"one of yAxis, upperZAxis, lowerZAxis is NULL. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeeder teach."));
		return false;
	}

	wmx3Api::CoreMotionAxisStatus yAxisStatus = wmx3Api::CoreMotionAxisStatus();
	wmx3Api::CoreMotionAxisStatus upperZAxisStatus = wmx3Api::CoreMotionAxisStatus();
	wmx3Api::CoreMotionAxisStatus lowerZAxisStatus = wmx3Api::CoreMotionAxisStatus();

	if (yAxis->GetCoreMotionAxisStatus(&yAxisStatus) == false || upperZAxis->GetCoreMotionAxisStatus(&upperZAxisStatus) == false || lowerZAxis->GetCoreMotionAxisStatus(&lowerZAxisStatus) == false) {
		TRACE_FILE_FUNC_LINE_"GetCoreMotionAxisStatus failed.");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeeder teach."));
		return false;
	}

	//밀리미터단위

	const double yPos = yAxisStatus.posCmd * yAxis->GetResol();
	const double upperZPos = upperZAxisStatus.posCmd * upperZAxis->GetResol();
	const double lowerZPos = lowerZAxisStatus.posCmd * lowerZAxis->GetResol();

	switch (commandNumber) {
		case 0://Y_END
		{
			if (yAxisStatus.negativeLS == true) {
				TRACE_FILE_FUNC_LINE_"teach Y_END Y-axis negativieLS detected.");
				SendAlarm(ERR_TRAY_FEEDER_SENSOR_TEACH_BLOCKED, _T("SingleTrayFeeder teach."));
				return false;
			}
			gcPowerCalibrationData->SetSTFYEndPos(yPos);
			break;
		}
		case 1://Y_MAGAZINE
		{
			if (isStfSimulation == false && SingleTrayFeederIO::GetInstance().GetPalletPickPositionSensorOn() == false) {
				TRACE_FILE_FUNC_LINE_"teach Y_MAGAZINE Y-axis PickPositionSensor not detected.");
				return false;
			}
			gcPowerCalibrationData->SetSTFYMagazinePos(yPos);
			break;
		}
		case 2://UZ_REFILL
		{
			if (upperZAxisStatus.positiveLS == true) {
				TRACE_FILE_FUNC_LINE_"teach UZ_REFILL Z-axis positiveLS detected.");
				SendAlarm(ERR_TRAY_FEEDER_SENSOR_TEACH_BLOCKED, _T("SingleTrayFeeder teach."));
				return false;
			}
			gcPowerCalibrationData->SetSTFUpperZRefillPos(upperZPos);
			break;
		}
		case 3://UZ_TOP_PALLET_WORK_POS
		{
			if (upperZAxisStatus.negativeLS == true) {
				TRACE_FILE_FUNC_LINE_"teach UZ_TOP_PALLET_WORK_POS Z-axis negativeLS detected.");
				SendAlarm(ERR_TRAY_FEEDER_SENSOR_TEACH_BLOCKED, _T("SingleTrayFeeder teach."));
				return false;
			}
			gcPowerCalibrationData->SetSTFUpperZTopPalletWorkPos(upperZPos);
			break;
		}
		case 4://LZ_REFILL
		{
			if (lowerZAxisStatus.negativeLS == true) {
				TRACE_FILE_FUNC_LINE_"teach LZ_REFILL Z-axis negativeLS detected.");
				SendAlarm(ERR_TRAY_FEEDER_SENSOR_TEACH_BLOCKED, _T("SingleTrayFeeder teach."));
				return false;
			}
			gcPowerCalibrationData->SetSTFLowerZRefillPos(lowerZPos);
			break;
		}
		case 5://LZ_TOP_PALLET_WORK_POS
		{
			if (lowerZAxisStatus.positiveLS == true) {
				TRACE_FILE_FUNC_LINE_"teach LZ_TOP_PALLET_WORK_POS Z-axis positiveLS detected.");
				SendAlarm(ERR_TRAY_FEEDER_SENSOR_TEACH_BLOCKED, _T("SingleTrayFeeder teach."));
				return false;
			}
			gcPowerCalibrationData->SetSTFLowerZTopPalletWorkPos(lowerZPos);
			break;
		}
		case 6://UZ_BOTTOM_PALLET_WORK_POS
		{

		}
		case 7://LZ_BOTTOM_PALLET_WORK_POS
		{

		}
		default:
		{
			TRACE_FILE_FUNC_LINE_"bad request(default case). human error..?");
			SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder teach."));
			return false;
		}
	}

	if (SingleTrayFeederDB::GetInstance().UpdateDB() == false) {
		TRACE_FILE_FUNC_LINE_"SingleTrayFeederDB::GetInstance().UpdateDB() == false.");
		return false;
	}

	return true;
}//end of SingleTrayFeeder::teach.

void SingleTrayFeeder::getRefillList(std::deque<int>& result) {
	result.clear();
	bool haveEmptyPalletUpper = false;
	bool haveEmptyPalletLower = false;
	for (int i = 0; i < STFMagazine::PALLET_COUNT; i++) {
		if (upperMagazine.GetPalletEmptyStatus(i) == false)//이게 아니라 queue 전체를 봐야지.
		{
			result.push_back(i + 1);
		}
		else {
			haveEmptyPalletUpper = true;
		}
		if (lowerMagazine.GetPalletEmptyStatus(i) == false) {
			result.push_back(i + STFMagazine::PALLET_COUNT + 1);
		}
		else {
			haveEmptyPalletLower = true;
		}
	}
	if (haveEmptyPalletUpper == false) {
		setMagazineEmptyAlarm(true, false);//이거 아닌거 같아. 이게 아니라 pushCommand를 해야지.
	}
	if (haveEmptyPalletLower == false) {
		setMagazineEmptyAlarm(false, false);//이거 아닌거 같아.
	}
	return;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::CheckMagazineEmpty(CStep& cStep, CReadJobFile& cReadJobFile, bool& emptyUpper, bool& emptyLower, const bool runAlarm)//
{
	if (&cStep == nullptr || &cReadJobFile == nullptr) {
		TRACE_FILE_FUNC_LINE_"cStep or cReadJobFile is nullptr.");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeeder CheckMagazineEmpty."));
		return;
	}

	if (GetUse() == false) {
		TRACE_FILE_FUNC_LINE_"GetUse() == false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder CheckMagazineEmpty."));
		return;
	}

	static unsigned long long timeBefore = _time_get();//너무 로그 많이 나와서 임시로 이렇게 처리.
	if (500 < _time_elapsed(timeBefore)) {
		timeBefore = _time_get();
	}

	bool OpenUpper = false;
	bool OpenLower = false;

	for (long insertNo = 1; insertNo <= MAXINSERTNO; insertNo++) {
		if (cStep.GetUseFromInsertNo(insertNo) == 0) {
			continue;
		}

		const int FeederNo = cStep.GetFeederNoFromInsertNo(insertNo);
		if (cStep.GetFeederUse(FeederNo) == 0) {
			continue;
		}

		const int FeederType = cStep.GetFeederType(FeederNo);
		if (FeederType != TYPE_SINGLE_TRAY_FEEDER) {
			continue;
		}

		std::deque<long> NextFeederList = cReadJobFile.GetNextFeederList(FeederNo);
		CString temp1;
		temp1.Format(L"insertNo(%d), feederlist size is %llu", insertNo, NextFeederList.size());

		int RemainCntUpper = 0;
		int RemainCntLower = 0;
		int EmptyCntUpper = 0;
		int EmptyCntLower = 0;

		for (long cnt = 0; cnt < NextFeederList.size(); cnt++) {
			const int TrayMaxPocket = cStep.GetTrayMaxPocket(NextFeederList.at(cnt));
			const int TrayNowPocket = cStep.GetTrayNowPocket(NextFeederList.at(cnt));
			const int PalletNo = cStep.GetPalletNoFromFeederNo(NextFeederList.at(cnt));//1~40
			CString temp2;
			temp2.Format(L"feederNo : %d, maxPocket : %d, nowPocket : %d, palletNo : %d, getSendEmpty : %s"
				, NextFeederList.at(cnt), TrayMaxPocket, TrayNowPocket, PalletNo,
				cStep.GetSendEmpty(NextFeederList.at(cnt)) == true ? L"T" : L"F");

			if (1 <= PalletNo && PalletNo <= STFMagazine::PALLET_COUNT)// 1 ~ 20
			{
				if (cStep.GetSendEmpty(NextFeederList.at(cnt)) == true || TrayMaxPocket <= TrayNowPocket) {
					EmptyCntUpper++;
				}
				else {
					RemainCntUpper++;
				}
			}
			else// 21 ~ 40
			{
				if (cStep.GetSendEmpty(NextFeederList.at(cnt)) == true || TrayMaxPocket <= TrayNowPocket) {
					EmptyCntLower++;
				}
				else {
					RemainCntLower++;
				}
			}
		}

		if (OpenUpper == false && RemainCntUpper == 0 && EmptyCntUpper > 0) {
			OpenUpper = true;
		}

		if (OpenLower == false && RemainCntLower == 0 && EmptyCntLower > 0) {
			OpenLower = true;
		}
	}

	emptyUpper = OpenUpper;
	emptyLower = OpenLower;

	CString temp;
	temp.Format(L"result emptyUpper:%s, emptyLower:%s", emptyUpper ? L"true" : L"false", emptyLower ? L"true" : L"false");

	if (runAlarm == false) {
		return;
	}
	if (OpenUpper == true && IsEmptyAlarmPallet(true) == false) {
		pushCommand({ STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_UPPER, 0 });
	}

	if (OpenLower == true && IsEmptyAlarmPallet(false) == false) {
		pushCommand({ STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_LOWER, 0 });
	}
}

void SingleTrayFeeder::CheckMagazineEmpty(CStep& cStep, CReadJobFile& cReadJobFile, const bool runAlarm) {
	bool emptyUpper, emptyLower;
	this->CheckMagazineEmpty(cStep, cReadJobFile, emptyUpper, emptyLower, runAlarm);
}

bool SingleTrayFeeder::GetRefillStatus(CStep& cStep, CPowerMain& cPowerMain) {
	if (GetUse() == false) {
		return false;
	}

	std::deque<int> refillList = std::deque<int>();//이건 0 ~ 39. -> 이걸 1 ~ 40으로 고치자. .. 고침.

	getRefillList(refillList);

	if (refillList.size() == 0) {
		return false;
	}

	bool refilled = false;
	for (long FeederNo = 1; FeederNo <= MAXFEEDERNO; ++FeederNo) {
		if (cStep.GetFeederUse(FeederNo) == 0 || cStep.GetSendEmpty(FeederNo) == false) {
			continue;
		}

		const long FeederType = cStep.GetFeederType(FeederNo);
		if (FeederType != TYPE_SINGLE_TRAY_FEEDER) {
			continue;
		}

		const long PalletNo = cStep.GetPalletNoFromFeederNo(FeederNo);//이건 1 ~ 40.
		for (size_t findPallet = 0; findPallet < refillList.size(); findPallet++) {
			if (refillList.at(findPallet) == PalletNo) {
				refilled = true;
				cPowerMain.SetRefill(FeederNo, true);
			}
		}
	}

	if (refilled == true) {
		cPowerMain.RefillDone();
	}
	return refilled;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::SetYPalletSpeed(const int palletNumber, const int speed) {
	const int stfPalletNumber = palletNumber - 1;
	if (stfPalletNumber < 0 || STFMagazine::PALLET_COUNT * 2 <= stfPalletNumber) {
		CString temp = CString();
		temp.Format(L"invalid stfPalletNumber(%d).", stfPalletNumber);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder SetYPalletSpeed."));
		return;
	}
	if (speed <= 0 || 100 < speed)//100이하의 자연수만 허용.
	{
		CString temp = CString();
		temp.Format(L"invalid speed(%d).", speed);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder SetYPalletSpeed."));
		return;
	}
	CString temp;
	temp.Format(L"stfPalletNumber:%d, speed:%d", stfPalletNumber, speed);
	TRACE_FILE_FUNC_LINE_(CStringA)temp);
	yPalletSpeed.at(stfPalletNumber) = speed;
	return;
}

int SingleTrayFeeder::getYPalletSpeed(const int palletNumber) {
	if (palletNumber < 0 || STFMagazine::PALLET_COUNT * 2 <= palletNumber) {
		TRACE_FILE_FUNC_LINE_"invalid palletNumber.");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder getYPalletSpeed."));
		return 100;
	}
	return yPalletSpeed.at(palletNumber);
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::SetUse(const bool use) {
	if (use == true && GetUseSingleTrayFeeder() == false) {
		TRACE_FILE_FUNC_LINE_"GetUseSingleTrayFeeder() is false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder SetUse."));
		return;
	}
	if (this->use == true && use == false) {
		TRACE_FILE_FUNC_LINE_"changed from TRUE to FALSE.");
	}
	if (this->use == false && use == true)//디버그 편하게 하기 위해 false에서 true로 바뀔때 최초에 한번 로그 남깁니다. -> 근데 매뉴얼 검사 시에도 이게 출력되긴한다..
	{
		TRACE_FILE_FUNC_LINE_"changed from FALSE to TRUE.");
	}
	this->use = use;
}

bool SingleTrayFeeder::GetUse() const {
	return use;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeeder::IsEmptyAlarmPallet(const bool isUpper)//
{
	commandMutex.lock();
	std::queue<STFCommandData> tempQueue = this->commandQueue;
	bool result = false;
	while (true) {
		if (isUpper == true && getMagazineEmptyAlarm(true) == true) {
			result = true;
			break;
		}
		else if (isUpper == false && getMagazineEmptyAlarm(false) == true) {
			result = true;
			break;
		}

		if (tempQueue.empty() == true) {
			break;
		}

		STFCommandData stfCommandData = tempQueue.front();
		if (isUpper == true && stfCommandData.stfCommand == STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_UPPER) {
			result = true;
			break;
		}
		else if (isUpper == false && stfCommandData.stfCommand == STFCommand::AUTO_MAGAZINE_EMPTY_ALARM_LOWER) {
			result = true;
			break;
		}
		tempQueue.pop();
		continue;
	}
	commandMutex.unlock();
	return result;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::setMagazineEmptyAlarm(const bool upper, const bool empty) {
	generalMutex.lock();//꼭 해야되나?
	if (upper == true) {
		upperMagazineEmptyAlarm = empty;
		if (empty == true) {
			SingleTrayFeederIO::GetInstance().BlinkControl(IN_STF_UPPER_REFILL_LED, true);
		}
		else//empty == false
		{
			SingleTrayFeederIO::GetInstance().BlinkControl(IN_STF_UPPER_REFILL_LED, false);
			if (gcPowerIO->Getdo1(IN_STF_UPPER_REFILL_LED) == OUTON) {
				gcPowerIO->do1(IN_STF_UPPER_REFILL_LED, OUTOFF);
			}
		}
	}
	else {
		lowerMagazineEmptyAlarm = empty;
		if (empty == true) {
			SingleTrayFeederIO::GetInstance().BlinkControl(IN_STF_LOWER_REFILL_LED, true);
		}
		else//empty == false
		{
			SingleTrayFeederIO::GetInstance().BlinkControl(IN_STF_LOWER_REFILL_LED, false);
			if (gcPowerIO->Getdo1(IN_STF_LOWER_REFILL_LED) == OUTON) {
				gcPowerIO->do1(IN_STF_LOWER_REFILL_LED, OUTOFF);
			}
		}
	}
	CString temp;
	temp.Format(L"%s %s", upper == true ? L"▲▲▲▲▲UPPER▲▲▲▲▲" : L"▼▼▼▼▼LOWER▼▼▼▼▼", empty == true ? L"■■■■■EMPTY_ALARM■■■■■" : L"□□□□□CLEAR_ALARM□□□□□");
	TRACE_FILE_FUNC_LINE_(CStringA)temp);

	if (upperMagazineEmptyAlarm == true && lowerMagazineEmptyAlarm == true)//둘다 비어있으면
	{
		SingleTrayFeederIO::GetInstance().STFTowerLampControl(1, 0, 0);//빨강 켜기
	}
	else if (upperMagazineEmptyAlarm == false && lowerMagazineEmptyAlarm == false)//둘다 리필되어있으면
	{
		SingleTrayFeederIO::GetInstance().STFTowerLampControl(0, 0, 1);//초록 켜기
	}
	else//하나는 비어있고 하나는 리필되어있으면
	{
		SingleTrayFeederIO::GetInstance().STFTowerLampControl(0, 1, 0);//노랑 켜기
	}

	generalMutex.unlock();//꼭 해야되나?
	return;
}

bool SingleTrayFeeder::getMagazineEmptyAlarm(const bool upper) {
	generalMutex.lock();
	const bool result = upper == true ? upperMagazineEmptyAlarm : lowerMagazineEmptyAlarm;
	generalMutex.unlock();
	return result;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::doorLockControl(const bool upper, const bool lock) {
	if (upper == true) {
		if (lock == true) {
			if (gcPowerIO->Getdo1(OUT_STF_UPPER_DOOR_LOCK) == OUTOFF) {
				TRACE_FILE_FUNC_LINE_"upper door lock..");
				gcPowerIO->do1(OUT_STF_UPPER_DOOR_LOCK, OUTON);
			}
		}
		else {
			if (gcPowerIO->Getdo1(OUT_STF_UPPER_DOOR_LOCK) == OUTON) {
				TRACE_FILE_FUNC_LINE_"upper door unlock..");
				gcPowerIO->do1(OUT_STF_UPPER_DOOR_LOCK, OUTOFF);
			}
		}
	}
	else {
		if (lock == true) {
			if (gcPowerIO->Getdo1(OUT_STF_LOWER_DOOR_LOCK) == OUTOFF) {
				TRACE_FILE_FUNC_LINE_"lower door lock..");
				gcPowerIO->do1(OUT_STF_LOWER_DOOR_LOCK, OUTON);
			}
		}
		else {
			if (gcPowerIO->Getdo1(OUT_STF_LOWER_DOOR_LOCK) == OUTON) {
				TRACE_FILE_FUNC_LINE_"lower door unlock..");
				gcPowerIO->do1(OUT_STF_LOWER_DOOR_LOCK, OUTOFF);
			}
		}
	}
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeeder::IsUpperPallet(const int palletNo) {
	if (0 <= palletNo && palletNo < STFMagazine::PALLET_COUNT) {
		return true;
	}
	return false;
}

bool SingleTrayFeeder::IsLowerPallet(const int palletNo) {
	if (STFMagazine::PALLET_COUNT <= palletNo && palletNo < STFMagazine::PALLET_COUNT * 2) {
		return true;
	}
	return false;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::InputAction(const int io, const bool isActivate) {
	switch (io) {
		case IN_STF_UPPER_REFILL:
		{
			if (isActivate == true)//지금 누른 경우.
			{
				if (getSTFRunMode() == STFRunMode::STF_PROD_RUN && getMagazineEmptyAlarm(true) == true && SingleTrayFeederIO::GetInstance().GetUpperDoorOpened() == false)//
				{
					doorLockControl(true, true);//위쪽 문 그냥 잠가버림. (항상 모두 리필할거니까) -> 이거 아닌 것 같은데?
					SingleTrayFeederIO::GetInstance().BlinkControl(IN_STF_UPPER_REFILL_LED, false);
					if (gcPowerIO->Getdo1(IN_STF_UPPER_REFILL_LED) == OUTOFF) {
						gcPowerIO->do1(IN_STF_UPPER_REFILL_LED, OUTON);
					}
				}
			}
			else//isActivate == false 눌렀다가 뗀 경우.
			{
				if (getSTFRunMode() == STFRunMode::STF_PROD_RUN && getMagazineEmptyAlarm(true) == true && SingleTrayFeederIO::GetInstance().GetUpperDoorOpened() == false)//
				{
					if (gcPowerIO->Getdo1(IN_STF_UPPER_REFILL_LED) == OUTON) {
						gcPowerIO->do1(IN_STF_UPPER_REFILL_LED, OUTOFF);
					}
					for (int i = 0; i < STFMagazine::PALLET_COUNT; i++) {
						pushCommand({ STFCommand::AUTO_PALLET_REFILLED, i });
					}
				}
			}
			break;
		}
		case IN_STF_STANDBY:
		{
			if (isActivate == true)//지금 누른 경우.
			{
				if (getSTFRunMode() == STFRunMode::STF_INIT || getSTFRunMode() == STFRunMode::STF_NORMAL_MODE) {
					if (gcPowerIO->Getdo1(IN_STF_STANDBY_LED) == OUTOFF) {
						gcPowerIO->do1(IN_STF_STANDBY_LED, OUTON);
					}
				}
			}
			else//isActivate == false 눌렀다가 뗀 경우.
			{
				if (getSTFRunMode() == STFRunMode::STF_INIT || getSTFRunMode() == STFRunMode::STF_NORMAL_MODE) {
					if (gcPowerIO->Getdo1(IN_STF_STANDBY_LED) == OUTON) {
						gcPowerIO->do1(IN_STF_STANDBY_LED, OUTOFF);
					}
					pushCommand({ STFCommand::MOVE_STANDBY, 0 });
				}
			}
			break;
		}
		case IN_STF_LOWER_REFILL:
		{
			if (isActivate == true)//지금 누른 경우.
			{
				if (getSTFRunMode() == STFRunMode::STF_PROD_RUN && getMagazineEmptyAlarm(false) == true && SingleTrayFeederIO::GetInstance().GetLowerDoorOpened() == false)//
				{
					doorLockControl(false, true);//아래쪽 문 그냥 잠가버림. (항상 모두 리필할거니까) -> 이거 맞아?
					SingleTrayFeederIO::GetInstance().BlinkControl(IN_STF_LOWER_REFILL_LED, false);
					if (gcPowerIO->Getdo1(IN_STF_LOWER_REFILL_LED) == OUTOFF) {
						gcPowerIO->do1(IN_STF_LOWER_REFILL_LED, OUTON);
					}
				}
			}
			else//isActivate == false 눌렀다가 뗀 경우.
			{
				if (getSTFRunMode() == STFRunMode::STF_PROD_RUN && getMagazineEmptyAlarm(false) == true && SingleTrayFeederIO::GetInstance().GetLowerDoorOpened() == false)//
				{
					if (gcPowerIO->Getdo1(IN_STF_LOWER_REFILL_LED) == OUTON) {
						gcPowerIO->do1(IN_STF_LOWER_REFILL_LED, OUTOFF);
					}
					for (int i = STFMagazine::PALLET_COUNT; i < STFMagazine::PALLET_COUNT * 2; i++) {
						pushCommand({ STFCommand::AUTO_PALLET_REFILLED, i });
					}
				}
			}
			break;
		}
		case IN_STF_EMERGENCY:
		{
			if (isActivate == true)//지금 누른 경우.
			{
				emergencyAction();
			}
			else//isActivate == false 눌렀다가 뗀 경우.
			{
				//how?
			}
			break;
		}
		case IN_STF_UPPER_DOOR_CLOSE:
		{
			if (isActivate == false)//열린경우
			{
				SingleTrayFeederIO::GetInstance().BlinkControl(IN_STF_UPPER_REFILL_LED, false);
				if (gcPowerIO->Getdo1(IN_STF_UPPER_REFILL_LED) == OUTOFF) {
					gcPowerIO->do1(IN_STF_UPPER_REFILL_LED, OUTON);
				}
			}
			else//닫힌경우
			{
				if (gcPowerIO->Getdo1(IN_STF_UPPER_REFILL_LED) == OUTON) {
					gcPowerIO->do1(IN_STF_UPPER_REFILL_LED, OUTOFF);
				}
				if (getSTFRunMode() == STFRunMode::STF_PROD_RUN && getMagazineEmptyAlarm(true) == true) {
					SingleTrayFeederIO::GetInstance().BlinkControl(IN_STF_UPPER_REFILL_LED, true);
				}
			}
			break;
		}
		case IN_STF_LOWER_DOOR_CLOSE:
		{
			if (isActivate == false)//열린경우
			{
				SingleTrayFeederIO::GetInstance().BlinkControl(IN_STF_LOWER_REFILL_LED, false);
				if (gcPowerIO->Getdo1(IN_STF_LOWER_REFILL_LED) == OUTOFF) {
					gcPowerIO->do1(IN_STF_LOWER_REFILL_LED, OUTON);
				}
			}
			else//닫힌경우
			{
				if (gcPowerIO->Getdo1(IN_STF_LOWER_REFILL_LED) == OUTON) {
					gcPowerIO->do1(IN_STF_LOWER_REFILL_LED, OUTOFF);
				}
				if (getSTFRunMode() == STFRunMode::STF_PROD_RUN && this->getMagazineEmptyAlarm(false) == true) {
					SingleTrayFeederIO::GetInstance().BlinkControl(IN_STF_LOWER_REFILL_LED, true);
				}
			}
			break;
		}
		default:
		{
			TRACE_FILE_FUNC_LINE_"case default.");
			SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder InputAction."));
			break;
		}
	}
	return;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeeder::tryLockBothDoors()//
{
	return tryLockUpperDoor() && tryLockLowerDoor();
}

bool SingleTrayFeeder::tryLockUpperDoor() {
	if (
		SingleTrayFeederIO::GetInstance().GetUpperDoorOpened() == false
		) {
		doorLockControl(true, true);

		Cwmx3Axis* stfUpperZAxis = GetWmx3AxisByName(SingleTrayFeeder::getUpperZAxisName());
		if (stfUpperZAxis == NULL) {
			TRACE_FILE_FUNC_LINE_"stfUpperZAxis == NULL.");
			doorLockControl(true, false);
			return false;
		}

		wmx3Api::CoreMotionAxisStatus coreMotionAxisStatus = wmx3Api::CoreMotionAxisStatus();
		if (stfUpperZAxis->GetCoreMotionAxisStatus(&coreMotionAxisStatus) == false) {
			TRACE_FILE_FUNC_LINE_"GetCoreMotionAxisStatus == false.");
			doorLockControl(true, false);
			return false;
		}

		if (coreMotionAxisStatus.servoOn == true) {
			return true;
		}

		if (stfUpperZAxis->ClearAmpAlarm() != wmx3Api::ErrorCode::None) {
			TRACE_FILE_FUNC_LINE_"ClearAmpAlarm() != wmx3Api::ErrorCode::None.");
			doorLockControl(true, false);
			return false;
		}

		const unsigned long long timeBeforeClearAmpAlarm = _time_get();
		while (true) {
			if (stfUpperZAxis->GetCoreMotionAxisStatus(&coreMotionAxisStatus) == true && coreMotionAxisStatus.ampAlarm == false) {
				CString temp;
				temp.Format(L"clear amp alarm elapsed : %llu", _time_elapsed(timeBeforeClearAmpAlarm));
				TRACE_FILE_FUNC_LINE_(CStringA)temp);
				break;
			}
			if (1000 < _time_elapsed(timeBeforeClearAmpAlarm)) {
				TRACE_FILE_FUNC_LINE_"clear amp alarm timeout.");
				doorLockControl(true, false);
				return false;
			}
			ThreadSleep(TIME10MS);
		}

		if (stfUpperZAxis->ServoOn() != wmx3Api::ErrorCode::None) {
			TRACE_FILE_FUNC_LINE_"ServoOn() != wmx3Api::ErrorCode::None.");
			doorLockControl(true, false);
			return false;
		}

		const unsigned long long timeBeforeServoOn = _time_get();
		while (true) {
			if (stfUpperZAxis->GetCoreMotionAxisStatus(&coreMotionAxisStatus) == true && coreMotionAxisStatus.servoOn == true) {
				CString temp;
				temp.Format(L"servo on elapsed : %llu", _time_elapsed(timeBeforeServoOn));
				TRACE_FILE_FUNC_LINE_(CStringA)temp);
				break;
			}
			if (1000 < _time_elapsed(timeBeforeServoOn)) {
				doorLockControl(true, false);
				TRACE_FILE_FUNC_LINE_"servo on timeout.");
				SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder tryLockUpperDoor."));
				break;
			}
			ThreadSleep(TIME10MS);
		}

		return true;
	}
	return false;
}

bool SingleTrayFeeder::tryLockLowerDoor() {
	if (
		SingleTrayFeederIO::GetInstance().GetLowerDoorOpened() == false
		) {
		doorLockControl(false, true);

		Cwmx3Axis* stfLowerZAxis = GetWmx3AxisByName(SingleTrayFeeder::getLowerZAxisName());
		if (stfLowerZAxis == NULL) {
			TRACE_FILE_FUNC_LINE_"stfLowerZAxis == NULL.");
			doorLockControl(false, false);
			return false;
		}

		wmx3Api::CoreMotionAxisStatus coreMotionAxisStatus = wmx3Api::CoreMotionAxisStatus();
		if (stfLowerZAxis->GetCoreMotionAxisStatus(&coreMotionAxisStatus) == false) {
			TRACE_FILE_FUNC_LINE_"GetCoreMotionAxisStatus == false.");
			doorLockControl(false, false);
			return false;
		}

		if (coreMotionAxisStatus.servoOn == true) {
			return true;
		}

		if (stfLowerZAxis->ClearAmpAlarm() != wmx3Api::ErrorCode::None) {
			TRACE_FILE_FUNC_LINE_"ClearAmpAlarm() != wmx3Api::ErrorCode::None.");
			doorLockControl(false, false);
			return false;
		}

		const unsigned long long timeBeforeClearAmpAlarm = _time_get();
		while (true) {
			if (stfLowerZAxis->GetCoreMotionAxisStatus(&coreMotionAxisStatus) == true && coreMotionAxisStatus.ampAlarm == false) {
				CString temp;
				temp.Format(L"clear amp alarm elapsed : %llu", _time_elapsed(timeBeforeClearAmpAlarm));
				TRACE_FILE_FUNC_LINE_(CStringA)temp);
				break;
			}
			if (1000 < _time_elapsed(timeBeforeClearAmpAlarm)) {
				TRACE_FILE_FUNC_LINE_"clear amp alarm timeout.");
				doorLockControl(false, false);
				return false;
			}
			ThreadSleep(TIME10MS);
		}

		if (stfLowerZAxis->ServoOn() != wmx3Api::ErrorCode::None) {
			TRACE_FILE_FUNC_LINE_"ServoOn() != wmx3Api::ErrorCode::None.");
			doorLockControl(false, false);
			return false;
		}

		const unsigned long long timeBeforeServoOn = _time_get();
		while (true) {
			if (stfLowerZAxis->GetCoreMotionAxisStatus(&coreMotionAxisStatus) == true && coreMotionAxisStatus.servoOn == true) {
				CString temp;
				temp.Format(L"servo on elapsed : %llu", _time_elapsed(timeBeforeServoOn));
				TRACE_FILE_FUNC_LINE_(CStringA)temp);
				break;
			}
			if (1000 < _time_elapsed(timeBeforeServoOn)) {
				TRACE_FILE_FUNC_LINE_"servo on timeout.");
				SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder tryLockLowerDoor."));
				break;
			}
			ThreadSleep(TIME10MS);
		}

		return true;
	}
	return false;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::emergencyAction() {
	TRACE_CLASS_AND_METHOD;
	SendAlarm(ERR_TRAY_FEEDER_PUSH_EMERGENCY, _T("SingleTrayFeeder emergencyAction."));

	setSTFStatus(STFStatus::STOPPED);

	SingleTrayFeederIO::GetInstance().STFTowerLampControl(2, 0, 0);//빨강 깜박이기
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::simulateWorkToExit() {
	if (isStfSimulation == true && thread1 == NULL) {
		TRACE_CLASS_AND_METHOD;
		thread1 = AfxBeginThread(SingleTrayFeeder::workToExit, (LPVOID)0);
	}
}

UINT SingleTrayFeeder::workToExit(LPVOID parameter) {
	TRACE_FILE_FUNC_LINE_"starts.");
	SingleTrayFeeder& instance = SingleTrayFeeder::GetInstance();

	ThreadSleep(TIME500MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_LOW), gcPowerIO->GetIOBit(IN_FCONV_WORK1_LOW), 0);//work 끄기
	ThreadSleep(TIME50MS);
	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_EXIST), gcPowerIO->GetIOBit(IN_FCONV_WORK1_EXIST), 0);//work 끄기
	ThreadSleep(TIME50MS);
	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_OUT), gcPowerIO->GetIOBit(IN_FCONV_WORK1_OUT), 0);//work 끄기

	ThreadSleep(TIME500MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_EXIT_EXIST), gcPowerIO->GetIOBit(IN_FCONV_EXIT_EXIST), 1);//exit 켜기

	ThreadSleep(TIME5000MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_EXIT_EXIST), gcPowerIO->GetIOBit(IN_FCONV_EXIT_EXIST), 0);//exit 끄기

	ThreadSleep(TIME5000MS);
	TRACE_FILE_FUNC_LINE_"returns.");
	instance.thread1 = NULL;
	return 0;
}

void SingleTrayFeeder::simulateStopperDown() {
	if (isStfSimulation == true && thread2 == NULL) {
		TRACE_CLASS_AND_METHOD;
		thread2 = AfxBeginThread(SingleTrayFeeder::stopperDown, (LPVOID)0);
	}
}

UINT SingleTrayFeeder::stopperDown(LPVOID parameter) {
	TRACE_FILE_FUNC_LINE_"starts.");
	SingleTrayFeeder& instance = SingleTrayFeeder::GetInstance();

	ThreadSleep(TIME500MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_STOP_UP), gcPowerIO->GetIOBit(IN_FCONV_WORK1_STOP_UP), 0);// stopper up sensor 끄기

	ThreadSleep(TIME500MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_STOP_DOWN), gcPowerIO->GetIOBit(IN_FCONV_WORK1_STOP_DOWN), 1);//stopper down 켜기

	ThreadSleep(TIME5000MS);
	TRACE_FILE_FUNC_LINE_"returns.");
	instance.thread2 = NULL;
	return 0;
}

void SingleTrayFeeder::simulateInPCBOn() {
	if (isStfSimulation == true && thread3 == NULL) {
		TRACE_CLASS_AND_METHOD;
		thread3 = AfxBeginThread(SingleTrayFeeder::inPCBOn, (LPVOID)0);
	}
}

UINT SingleTrayFeeder::inPCBOn(LPVOID parameter) {
	TRACE_FILE_FUNC_LINE_"starts.");
	SingleTrayFeeder& instance = SingleTrayFeeder::GetInstance();

	ThreadSleep(TIME500MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_ENTRY_ENT), gcPowerIO->GetIOBit(IN_FCONV_ENTRY_ENT), 1);//IN PCB 센서 켜기
	ThreadSleep(TIME50MS);
	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_ENTRY_EXIST), gcPowerIO->GetIOBit(IN_FCONV_ENTRY_EXIST), 1);//IN PCB 센서 켜기

	ThreadSleep(TIME5000MS);
	TRACE_FILE_FUNC_LINE_"returns.");
	instance.thread3 = NULL;
	return 0;
}

void SingleTrayFeeder::simulateInToWork() {
	if (isStfSimulation == true && thread4 == NULL) {
		TRACE_CLASS_AND_METHOD;
		thread4 = AfxBeginThread(SingleTrayFeeder::inToWork, (LPVOID)0);
	}
}

UINT SingleTrayFeeder::inToWork(LPVOID parameter) {
	TRACE_FILE_FUNC_LINE_"starts.");
	SingleTrayFeeder& instance = SingleTrayFeeder::GetInstance();

	ThreadSleep(TIME500MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_ENTRY_ENT), gcPowerIO->GetIOBit(IN_FCONV_ENTRY_ENT), 0);//IN PCB 센서 끄기
	ThreadSleep(TIME50MS);
	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_ENTRY_EXIST), gcPowerIO->GetIOBit(IN_FCONV_ENTRY_EXIST), 0);//IN PCB 센서 끄기

	ThreadSleep(TIME500MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_LOW), gcPowerIO->GetIOBit(IN_FCONV_WORK1_LOW), 1);//work 켜기
	ThreadSleep(TIME50MS);
	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_EXIST), gcPowerIO->GetIOBit(IN_FCONV_WORK1_EXIST), 1);//work 켜기
	ThreadSleep(TIME50MS);
	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_OUT), gcPowerIO->GetIOBit(IN_FCONV_WORK1_OUT), 1);//work 켜기

	ThreadSleep(TIME5000MS);
	TRACE_FILE_FUNC_LINE_"returns.");
	instance.thread4 = NULL;
	return 0;
}

void SingleTrayFeeder::simulatePusherPlateDown() {
	if (isStfSimulation == true && thread5 == NULL) {
		TRACE_CLASS_AND_METHOD;
		thread5 = AfxBeginThread(SingleTrayFeeder::pusherPlateDown, (LPVOID)0);
	}
}

UINT SingleTrayFeeder::pusherPlateDown(LPVOID parameter) {
	TRACE_FILE_FUNC_LINE_"starts.");
	SingleTrayFeeder& instance = SingleTrayFeeder::GetInstance();

	ThreadSleep(TIME250MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_PUSH_UP), gcPowerIO->GetIOBit(IN_FCONV_WORK1_PUSH_UP), 0);//pusher plate up sensor 켜기

	ThreadSleep(TIME500MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_PUSH_DN), gcPowerIO->GetIOBit(IN_FCONV_WORK1_PUSH_DN), 1);//pusher plate down sensor 켜기

	ThreadSleep(TIME5000MS);
	TRACE_FILE_FUNC_LINE_"returns.");
	instance.thread5 = NULL;
	return 0;
}

void SingleTrayFeeder::simulateStopperUp() {
	if (isStfSimulation == true && thread6 == NULL) {
		TRACE_CLASS_AND_METHOD;
		thread6 = AfxBeginThread(SingleTrayFeeder::stopperUp, (LPVOID)0);
	}
}

UINT SingleTrayFeeder::stopperUp(LPVOID parameter) {
	TRACE_FILE_FUNC_LINE_"starts.");
	SingleTrayFeeder& instance = SingleTrayFeeder::GetInstance();

	ThreadSleep(TIME250MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_STOP_DOWN), gcPowerIO->GetIOBit(IN_FCONV_WORK1_STOP_DOWN), 0);//stopper down 끄기

	ThreadSleep(TIME250MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_WORK1_STOP_UP), gcPowerIO->GetIOBit(IN_FCONV_WORK1_STOP_UP), 1);// stopper up sensor 끄기

	ThreadSleep(TIME5000MS);
	TRACE_FILE_FUNC_LINE_"returns.");
	instance.thread6 = NULL;
	return 0;
}

void SingleTrayFeeder::simulateOutToIn() {
	if (isStfSimulation == true && thread7 == NULL) {
		TRACE_CLASS_AND_METHOD;
		thread7 = AfxBeginThread(SingleTrayFeeder::outToIn, (LPVOID)0);
	}
}

UINT SingleTrayFeeder::outToIn(LPVOID parameter) {
	TRACE_FILE_FUNC_LINE_"starts.");
	SingleTrayFeeder& instance = SingleTrayFeeder::GetInstance();

	ThreadSleep(TIME1000MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_EXIT_EXIST), gcPowerIO->GetIOBit(IN_FCONV_EXIT_EXIST), 0);//exit 끄기

	ThreadSleep(TIME1000MS);

	instance.simuApi.SetInBit(1202, 0, 1);//WORK PCB 센서 켜기

	ThreadSleep(TIME1000MS);

	instance.simuApi.SetInBit(1202, 0, 0);//WORK PCB 센서 끄기

	ThreadSleep(TIME1000MS);

	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_ENTRY_ENT), gcPowerIO->GetIOBit(IN_FCONV_ENTRY_ENT), 1);//IN PCB 센서 켜기
	ThreadSleep(TIME50MS);
	instance.simuApi.SetInBit(gcPowerIO->GetIOAddr(IN_FCONV_ENTRY_EXIST), gcPowerIO->GetIOBit(IN_FCONV_ENTRY_EXIST), 1);//IN PCB 센서 켜기

	ThreadSleep(TIME5000MS);
	TRACE_FILE_FUNC_LINE_"returns.");
	instance.thread7 = NULL;
	return 0;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeeder::jogThis(const CString axisName, const int distanceInMicrometer)//토크 리미트 넣고싶은데? -> 해결.
{
	if (getCurrentPulledPalletNumber() != -1 && pullPallet(-1, true) == false) {
		TRACE_FILE_FUNC_LINE_"move stand by before jog failed.");
		return true;
	}

	long timeout;
	double inposition;
	long inpositionTime;
	bool isYAxis;

	if (axisName.Compare(getYAxisName()) == 0)//y축
	{
		timeout = Y_AXIS_TIMEOUT;
		inposition = Y_AXIS_INPOSITION;
		inpositionTime = Y_AXIS_INPOSITION_TIME;
		isYAxis = true;
	}
	else//z축
	{
		timeout = Z_AXIS_TIMEOUT;
		inposition = Z_AXIS_INPOSITION;
		inpositionTime = Z_AXIS_INPOSITION_TIME;
		isYAxis = false;
	}

	if (isYAxis == true && zManualMoving == true) {
		TRACE_FILE_FUNC_LINE_"zManualMoving == true.");
		SendAlarm(ERR_TRAY_FEEDER_PALLET_ACTION_FAILED, _T("SingleTrayFeeder jogThis."));
		return true;
	}
	if (isYAxis == false && yManualMoving == true) {
		TRACE_FILE_FUNC_LINE_"yManualMoving == true.");
		SendAlarm(ERR_TRAY_FEEDER_MAGAZINE_ACTION_FAILED, _T("SingleTrayFeeder jogThis."));
		return true;
	}
	if (getSTFRunMode() != STFRunMode::STF_NORMAL_MODE) {
		TRACE_FILE_FUNC_LINE_"current STFRunMode is not STF_NORMAL_MODE.");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_RUN_MODE, _T("SingleTrayFeeder jogThis."));
		return true;
	}
	if (tryLockBothDoors() == false) {
		SendAlarm(ERR_TRAY_FEEDER_DOOR_OPEN, _T("SingleTrayFeeder jogThis."));
		return true;
	}

	const double distanceInMillimeter = distanceInMicrometer / 1000.0;

	int eventId;
	if (setTorqueLimitEvent(axisName, eventId) == false) {
		TRACE_FILE_FUNC_LINE_"setTorqueLimitEvent failed.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder jogThis."));
		return false;
	}

	if (isYAxis == true) {
		yManualMoving = true;
	}
	else {
		zManualMoving = true;
	}

	if (axisName.Compare(getUpperZAxisName()) == 0) {
		this->upperMagazinePosition = MAGAZINE_POSITION::NONE;
	}
	else if (axisName.Compare(getLowerZAxisName()) == 0) {
		this->lowerMagazinePosition = MAGAZINE_POSITION::NONE;
	}

	const long err = StartTeachMoveWaitDelayedInposition(axisName, 1, timeout, distanceInMillimeter, inposition, inpositionTime, true);

	if (removeTorqueLimitEvent(eventId) == false) {
		TRACE_FILE_FUNC_LINE_"removeTorqueLimitEvent failed.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder jogThis."));
		return false;
	}

	if (err != NO_ERR) {
		if (MOTION_TIMEOUT(0) <= err && err < ALARM_CLEAR_FAIL(0)) {
			TRACE_FILE_FUNC_LINE_"StartTeachMoveWaitDelayedInposition failed(motion timeout). returns true.");
			SendAlarm(err, _T("StartTeachMoveWaitDelayedInposition failed(motion timeout). returns true."));
			return true;
		}
		else {
			TRACE_FILE_FUNC_LINE_"StartTeachMoveWaitDelayedInposition failed. returns true.");
			return true;//이거 하는게 맞는지 잘 모르겠다.

			//return false;//어차피 알람 나오니까 대부분 리밋 문제라서 넘어감.
		}
	}

	return true;
}

bool SingleTrayFeeder::setTorqueLimitEvent(const CString axisName, int& eventId, const double torqueLimit, const bool moveToRefillPosition) {
	constexpr double triggeredMoveSpeedRatio = 0.5;//최고 속도,가속도의 해당 배수로 이동.

	Cwmx3Axis* axis = GetWmx3AxisByName(axisName);
	wmx3Api::CoreMotionAxisStatus coreMotionAxisStatus = wmx3Api::CoreMotionAxisStatus();
	if (axis == NULL) {
		TRACE_FILE_FUNC_LINE_"axis is NULL. returns false.");
		return false;
	}
	if (axis->GetCoreMotionAxisStatus(&coreMotionAxisStatus) == false) {
		TRACE_FILE_FUNC_LINE_"GetCoreMotionAxisStatus failed.. returns false.");
		return false;
	}
	if (axisName.Compare(getYAxisName()) == 0) {
		eventId = EVENTID_STF_Y_OVER_TORQUE;
	}
	else if (axisName.Compare(getUpperZAxisName()) == 0) {
		eventId = EVENTID_STF_UZ_OVER_TORQUE;
	}
	else if (axisName.Compare(getLowerZAxisName()) == 0) {
		eventId = EVENTID_STF_LZ_OVER_TORQUE;
	}
	else {
		TRACE_FILE_FUNC_LINE_"unknown axisName.. returns false.");
		return false;
	}

	if (axisName.Compare(getYAxisName()) == 0 && moveToRefillPosition == true) {
		TRACE_FILE_FUNC_LINE_"axisName.Compare(getYAxisName()) == 0 && moveToRefillPosition == true. returns false.");
		return false;
	}

	if (
		(axisName.Compare(getUpperZAxisName()) == 0 || axisName.Compare(getLowerZAxisName()) == 0)
		&&
		moveToRefillPosition == true
		&&
		SingleTrayFeederDB::GetInstance().getBothZRunnable() == false
		) {
		TRACE_FILE_FUNC_LINE_"moveToRefillPosition == true && getBothZRunnable() == false. returns false.");
		return false;
	}

	wmx3Api::CoreMotionEventInput coreMotionEventInput = wmx3Api::CoreMotionEventInput();

	coreMotionEventInput.inputFunction = wmx3Api::CoreMotionEventInput::CoreMotionEventInputType::GreaterTrq;

	coreMotionEventInput.input.greaterTrq.axis = axis->GetAxisMap();
	if (axisName.Compare(getYAxisName()) == 0) {
		coreMotionEventInput.input.greaterTrq.trq = (torqueLimit != 0.0) ? torqueLimit : gcPowerCalibrationData->GetSTFYTorqueLimit();//이 값보다 크게 나오면 트리거
	}
	else//axisName.Compare(getUpperZAxisName()) == 0 또는 lowerZ
	{
		coreMotionEventInput.input.greaterTrq.trq = (torqueLimit != 0.0) ? torqueLimit : gcPowerCalibrationData->GetSTFZTorqueLimit();//이 값보다 크게 나오면 트리거
	}
	coreMotionEventInput.input.greaterTrq.invert = 0;
	coreMotionEventInput.input.greaterTrq.enableUnsigned = 1;//절댓값으로 비교.

	wmx3Api::CoreMotionEventOutput coreMotionEventOutput = wmx3Api::CoreMotionEventOutput();

	coreMotionEventOutput.outputFunction = wmx3Api::CoreMotionEventOutput::CoreMotionEventOutputType::StartSinglePos;

	coreMotionEventOutput.output.startSinglePos.axis = axis->GetAxisMap();
	coreMotionEventOutput.output.startSinglePos.target = coreMotionAxisStatus.actualPos;//이 함수 호출 시점의 위치(출발위치)로 이동.
	if (moveToRefillPosition == true) {
		if (axisName.Compare(getUpperZAxisName()) == 0) {
			coreMotionEventOutput.output.startSinglePos.target = gcPowerCalibrationData->GetSTFUpperZRefillPos() * axis->GetUnResol();//이 매거진의 리필 위치로 이동.
		}
		else if (axisName.Compare(getLowerZAxisName()) == 0) {
			coreMotionEventOutput.output.startSinglePos.target = gcPowerCalibrationData->GetSTFLowerZRefillPos() * axis->GetUnResol();//이 매거진의 리필 위치로 이동.
		}
	}

	coreMotionEventOutput.output.startSinglePos.type = wmx3Api::ProfileType::T::SCurve;
	coreMotionEventOutput.output.startSinglePos.velocity = axis->GetMoveProfile().velocity * triggeredMoveSpeedRatio;
	coreMotionEventOutput.output.startSinglePos.acc = axis->GetMoveProfile().acc * triggeredMoveSpeedRatio;
	coreMotionEventOutput.output.startSinglePos.dec = axis->GetMoveProfile().dec * triggeredMoveSpeedRatio;
	coreMotionEventOutput.output.startSinglePos.startingVelocity = 0;
	coreMotionEventOutput.output.startSinglePos.endVelocity = 0;

	wmx3Api::EventOption eventOption = wmx3Api::EventOption();

	eventOption.singleShot = 0;
	eventOption.disableAfterActivate = 1;
	eventOption.enable = 1;

	wmx3Api::EventControl* eventControl = GetEventControl();

	wmx3Api::AllEventID allEventID = wmx3Api::AllEventID();

	if (const long apiCallResult = eventControl->GetAllEventID(&allEventID) != wmx3Api::ErrorCode::None) {
		wchar_t errorMessage[256];
		wmx3Api::WMX3Api::ErrorToString(apiCallResult, errorMessage, 256);
		CString temp = CString();
		temp.Format(L"%s : %ld(%s)", L"GetAllEventID", apiCallResult, errorMessage);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		return false;
	}

	const int oldEventCount = allEventID.count;

	int newEventId;//참조 없음;
	if (const long apiCallResult = eventControl->SetEvent(&newEventId, &coreMotionEventInput, &coreMotionEventOutput, eventId, &eventOption) != wmx3Api::ErrorCode::None) {
		wchar_t errorMessage[256];
		wmx3Api::WMX3Api::ErrorToString(apiCallResult, errorMessage, 256);
		CString temp = CString();
		temp.Format(L"%s : %ld(%s)", L"SetEvent", apiCallResult, errorMessage);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		return false;
	}

	const unsigned long long timeBefore = _time_get();
	while (true) {
		if (eventControl->GetAllEventID(&allEventID) == wmx3Api::ErrorCode::None && allEventID.count == oldEventCount + 1) {
			//CString temp;
			//temp.Format(L"set event time elapsed : %llu", _time_elapsed(timeBefore));
			//TRACE_FILE_FUNC_LINE_(CStringA)temp);
			break;
		}
		if (1000 < _time_elapsed(timeBefore)) {
			TRACE_FILE_FUNC_LINE_"set Event timeout. returns false.");
			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}

bool SingleTrayFeeder::setTorqueLimitEvent(const CString axisName, int& eventId, const bool moveToRefillPosition) {
	return this->setTorqueLimitEvent(axisName, eventId, 0.0, moveToRefillPosition);
}

bool SingleTrayFeeder::removeTorqueLimitEvent(const int eventId) {
	wmx3Api::EventControl* eventControl = GetEventControl();

	wmx3Api::AllEventID allEventID = wmx3Api::AllEventID();

	if (const long apiCallResult = eventControl->GetAllEventID(&allEventID) != wmx3Api::ErrorCode::None) {
		wchar_t errorMessage[256];
		wmx3Api::WMX3Api::ErrorToString(apiCallResult, errorMessage, 256);
		CString temp = CString();
		temp.Format(L"%s : %ld(%s)", L"GetAllEventID", apiCallResult, errorMessage);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder removeTorqueLimitEvent."));
		return false;
	}

	bool eventIdFound = false;
	const int oldEventCount = allEventID.count;
	for (int i = 0; i < allEventID.count; i++) {
		if (allEventID.id[i] == eventId) {
			eventIdFound = true;
			break;
		}
	}

	if (eventIdFound == false)//이미 singleshot 발동하고 스스로 clear 된 경우. -> singleShot 사용 안함.
	{
		TRACE_FILE_FUNC_LINE_"eventIdFound == false. returns true.");
		return true;
	}

	if (const long apiCallResult = eventControl->RemoveEvent(eventId) != wmx3Api::ErrorCode::None) {
		wchar_t errorMessage[256];
		wmx3Api::WMX3Api::ErrorToString(apiCallResult, errorMessage, 256);
		CString temp = CString();
		temp.Format(L"%s : %ld(%s)", L"RemoveEvent", apiCallResult, errorMessage);
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeeder removeTorqueLimitEvent."));
		return false;
	}

	const unsigned long long timeBefore = _time_get();
	while (true) {
		if (eventControl->GetAllEventID(&allEventID) == wmx3Api::ErrorCode::None && allEventID.count == oldEventCount - 1) {
			break;
		}
		if (1000 < _time_elapsed(timeBefore)) {
			TRACE_FILE_FUNC_LINE_"remove Event timeout. returns false.");
			return false;
		}
		ThreadSleep(TIME1MS);
	}

	return true;
}

CString SingleTrayFeeder::getYAxisName() {
	return PowerAxisAliasName[49];
}

CString SingleTrayFeeder::getUpperZAxisName() {
	return PowerAxisAliasName[50];
}

CString SingleTrayFeeder::getLowerZAxisName() {
	return PowerAxisAliasName[51];
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeeder::returnMagazineToLastServoPosition() {
	bool upperMagazineMoveResult = false;
	switch (this->upperMagazinePosition) {
		case MAGAZINE_POSITION::NONE:
		{
			upperMagazineMoveResult = this->takeThisMagazineToRefillPosition(STFMagazineType::UPPER);
			break;
		}
		case MAGAZINE_POSITION::WORK_POSITION:
		{
			const int currentPulledPalletNumber = this->getCurrentPulledPalletNumber();
			if (currentPulledPalletNumber == -1) {
				TRACE_FILE_FUNC_LINE_"UPPER move skipped due to (currentPulledPalletNumber == -1). ");
			}
			else {
				upperMagazineMoveResult = this->takeThisPalletToWorkPosition(currentPulledPalletNumber);
			}
			break;
		}
		case MAGAZINE_POSITION::REFILL_POSITION:
		{
			upperMagazineMoveResult = this->takeThisMagazineToRefillPosition(STFMagazineType::UPPER, true);
			break;
		}
		default:
		{
			TRACE_FILE_FUNC_LINE_"UPPER MAGAZINE case default.");
			SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder returnMagazineToLastServoPosition."));
			break;
		}
	}

	bool lowerMagazineMoveResult = false;
	switch (this->lowerMagazinePosition) {
		case MAGAZINE_POSITION::NONE:
		{
			lowerMagazineMoveResult = this->takeThisMagazineToRefillPosition(STFMagazineType::LOWER);
			break;
		}
		case MAGAZINE_POSITION::WORK_POSITION:
		{
			const int currentPulledPalletNumber = this->getCurrentPulledPalletNumber();
			if (currentPulledPalletNumber == -1) {
				//lowerMagazineMoveResult = this->takeThisMagazineToRefillPosition(STFMagazineType::LOWER);
				TRACE_FILE_FUNC_LINE_"LOWER move skipped due to (currentPulledPalletNumber == -1). ");
			}
			else {
				lowerMagazineMoveResult = this->takeThisPalletToWorkPosition(currentPulledPalletNumber);
			}
			break;
		}
		case MAGAZINE_POSITION::REFILL_POSITION:
		{
			lowerMagazineMoveResult = this->takeThisMagazineToRefillPosition(STFMagazineType::LOWER, true);
			break;
		}
		default:
		{
			TRACE_FILE_FUNC_LINE_"LOWER MAGAZINE case default.");
			SendAlarm(ERR_TRAY_FEEDER_INVALID_MESSAGE, _T("SingleTrayFeeder returnMagazineToLastServoPosition."));
			break;
		}
	}

	if (upperMagazineMoveResult == true && this->upperMagazinePosition == MAGAZINE_POSITION::REFILL_POSITION) {
		this->doorLockControl(true, false);
	}

	if (lowerMagazineMoveResult == true && this->lowerMagazinePosition == MAGAZINE_POSITION::REFILL_POSITION) {
		this->doorLockControl(false, false);
	}

	if (this->getCurrentPulledPalletNumber() != -1) {
		this->pullPalletFromWorkPosition(this->getCurrentPulledPalletNumber(), true, true);
	}

	return;
}

//-------------------------------------------------------------------------------------------------------------

#undef CLASSNAME
#undef TRACE_CLASS_AND_METHOD
#undef TRACE_FILE_FUNC_LINE_
//end of file.