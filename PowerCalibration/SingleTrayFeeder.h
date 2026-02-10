#pragma once
#include <mutex>
#include <queue>

#include <WMX3Api.h>
#include <CoreMotionApi.h>
#include <IOApi.h>
#include <SimuApi.h>

#include "STFMagazine.h"
#include "CStep.h"
#include "CReadJobFile.h"
#include "CPowerMain.h"
#include "GlobalDefine.h"
#include "CHomeStatus.h"

///외부에서 입력가능한 명령.
///#1. SET_SPEED 아래로는 무조건 전부 TEACH 하는 커맨드이어야함.
///안그러면 스레드내부에서 oldCommand 지역변수와 SET_SPEED를 integer로 캐스팅해서 대소비교를 실시하는데 (연속 티칭 가능하도록)
/// SET_SPEED 아래에 티칭 말고 다른게 섞여있으면 해당 대소비교에 비정상 case 가 포함되기 때문에 (2024.04.09)
/// MANUAL_MOVE 3가지 + JOG 6가지 티칭 아래에 추가함 (일부러)
enum class STFCommand {
	INITIALIZE = -1,                    //스레드 시작하는 명령.

	HOME = 0,                           //0
	MOVE_STANDBY,
	MANUAL_PULL_PALLET,
	START_AUTO_RUN,
	AUTO_PULL_PALLET,

	AUTO_SET_PALLET_EMPTY,              //5
	AUTO_PALLET_REFILLED,
	AUTO_MAGAZINE_EMPTY_ALARM_UPPER,
	AUTO_MAGAZINE_EMPTY_ALARM_LOWER,
	STOP_AUTO_RUN,

	START_AGING_RUN,                    //10
	STOP_AGING_RUN,
	STOP_ALL,

	/*
	* 0 : Y_END
	* 1 : Y_MAGAZINE
	* 2 : UZ_REFILL
	* 3 : UZ_TOP_PALLET_WORK_POS
	* 4 : LZ_REFILL
	* 5 : LZ_TOP_PALLET_WORK_POS
	*/
	TEACH,                              //13

	MANUAL_MOVE_Z_TO_PALLET,            //14
	MANUAL_MOVE_Y_TO_MAGAZINE,
	MANUAL_MOVE_Y_TO_ENDPOINT,

	JOG_Y,                              //17
	JOG_UZ,
	JOG_LZ,

	SET_Y_TORQUE_LIMIT,
	SET_Z_TORQUE_LIMIT,

	SET_PALLET_OFFSET,
};

//내부적으로 운영 상태를 저장하기 위한 용도.
enum class STFRunMode {
	STF_INIT,
	STF_AGING_RUN,
	STF_PROD_RUN,
	STF_NORMAL_MODE,
};

//현재 구체적으로 무얼 하고있는지 저장하기 위한 용도.
enum class STFStatus {
	INIT,
	HOMING,
	Y_TO_MAGAZINE,
	Y_TO_ENDPOINT,
	Z1_TO_WORK,
	Z1_TO_REFILL,
	Z2_TO_WORK,
	Z2_TO_REFILL,
	IDLE,
	STOPPED,
};

struct STFCommandData {
	const STFCommand    stfCommand = STFCommand::INITIALIZE;
	const int           commandNumber = INT_MAX;
};

/**
*
* 싱글 트레이 피더 개발 레드마인
* http://192.168.0.199:30002/issues/2434
*
*/
class SingleTrayFeeder {
private:
	bool testSwitch = false;

	//-------------------------------------------------------------------------------------------------------------
		/*
		* 클래스 구조
		*/
public:
	static SingleTrayFeeder& GetInstance();

private:
	SingleTrayFeeder();
	~SingleTrayFeeder();
	SingleTrayFeeder& operator=(const SingleTrayFeeder& ref);

	friend class CHomeStatus;

	//-------------------------------------------------------------------------------------------------------------
		/*
		* 실험적 기능.
		*/

private:
	//아래는 실험적 기능 (테스트중.. -> 삭제 예정.)
	bool            startTorqueCheck(const STFMagazineType torqueCheckMagazineType);
	double          stopTorqueCheck();
	bool            torqueCheckStopSign;
	STFMagazineType torqueCheckMagazineType;
	CWinThread* torqueCheck;
	double          torqueCheckResult;
	static UINT     checkTorque(LPVOID param);
	bool            startAutoCollisionCheck(const int torqueTolerance);

	//-------------------------------------------------------------------------------------------------------------
		/*
		* 상수, 변수, 정적 함수
		*/

public:
	static CString          getYAxisName();
	static CString          getUpperZAxisName();
	static CString          getLowerZAxisName();

private:
	static CString          STFCommandToString(const STFCommand stfCommand);
	static CString          STFRunModeToString(const STFRunMode stfRunMode);
	static CString          STFStatusToString(const STFStatus stfStatus);

private:
	static constexpr int    ERR_DOOR_OPEN = ERR_TRAY_FEEDER_DOOR_OPEN;
	static constexpr int    ERR_ACTION_FAILED = ERR_DOOR_OPEN + 1;
	static constexpr int    ERR_SENSOR_TEACH_BLOCKED = ERR_DOOR_OPEN + 2;
	static constexpr int    ERR_BAD_REQUEST = ERR_DOOR_OPEN + 3;
	static constexpr int    ERR_INVALID_STATUS = ERR_DOOR_OPEN + 5;
	static constexpr int    ERR_HOMING_FAIL = ERR_DOOR_OPEN + 6;

	//이거 만약에 엄청 느리게 하면 30초 안에 안 끝날 수도 있을 것 같다. 유동적으로 적용해야할듯.
	static constexpr int    GLOBAL_WAIT_TIME_IN_MILLI = TIME30000MS;

	static constexpr int    MIN_PALLET_NUMBER_OF_COMMAND = 0;//PULL 명령시.. min 이상 ~ max 이하의 값만 허용. -1에서 0으로 변경
	static constexpr int    MAX_PALLET_NUMBER_OF_COMMAND = STFMagazine::PALLET_COUNT * 2 - 1;//PULL 명령시.. min 이상 ~ max 이하의 값만 허용.

	static constexpr int    PALLET_PITCH_13_MILLIMETER = 13;//13mm라고 답변 받음.

public:
	//밀리초
	static constexpr long   Y_AXIS_TIMEOUT = TIME1000MS;
	//밀리초
	static constexpr long   Z_AXIS_TIMEOUT = TIME1000MS;

	//밀리미터
	static constexpr double Y_AXIS_INPOSITION = 0.010;
	//밀리미터
	static constexpr double Z_AXIS_INPOSITION = 0.010;

	//밀리초
	static constexpr long   Y_AXIS_INPOSITION_TIME = TIME100MS;
	//밀리초
	static constexpr long   Z_AXIS_INPOSITION_TIME = TIME100MS;

private:
	//밀리미터
	double                  SLIGHT_UP_DOWN_DISTANCE;

	static constexpr double SLIGHT_UP_DOWN_RATIO = 1.0;//0.0이하이거나 1.0초과하면 문제생길 수 있음.

	static constexpr int    UNDER_TORQUE_LIMIT = 50;
	static constexpr int    OVER_TORQUE_LIMIT = 200;

	//Y 랑 Z 랑 토크 제한 분리하고 싶어서. write 할 때직접 접근하지 말고 함수 통해서 접근.
	//int                     Y_TORQUE_LIMIT;
	//int                     Z_TORQUE_LIMIT;

	//void                    setYTorqueLimit(const int yTorqueLimit);
	//void                    setZTorqueLimit(const int zTorqueLimit);

//-------------------------------------------------------------------------------------------------------------
	/*
	* 클라이언트 코드.
	*/

public:
	/// <summary>
	/// SingleTrayFeederIO monitor함수(스레드) 에서 상태가 변화했을 때(버튼 눌림/뗌, 문 열림/닫힘) 마다 호출해준다.
	/// 이 함수에서 blocking 하거나 너무 오래 걸리는 동작 하면 다른 IO 입력 대응에 지장 있음.
	/// </summary>
	/// <param name="io">IONUMBER of IODefine.h</param>
	/// <param name="isActivate">true : switch 눌림, 센서 감지됨</param>
	void                            InputAction(const int io, const bool isActivate);

	/// <summary>
	/// 
	/// </summary>
	/// <param name="palletNo">범위 : 0 ~ 39</param>
	/// <returns></returns>
	static bool                     IsUpperPallet(const int palletNo);
	/// <summary>
	/// 
	/// </summary>
	/// <param name="palletNo">범위 : 0 ~ 39</param>
	/// <returns></returns>
	static bool                     IsLowerPallet(const int palletNo);

	void    TreatMessage(const CString Message);
	void    TreatMessage(const STFCommand stfCommand, const bool isWait);
	void    TreatMessage(const STFCommand stfCommand, const long commandNumber);
	/// <summary>
	/// 
	/// </summary>
	/// <param name="stfCommand"></param>
	/// <param name="commandNumber">팔레트 번호 의 경우 1~40 범위인지 0~39 범위인지 꼭 확인할 것.</param>
	/// <param name="commandNumberTwo"></param>
	/// <param name="isWait"></param>
	void    TreatMessage(const STFCommand stfCommand, const int commandNumber = 0, const int commandNumberTwo = 0, const bool isWait = false);

public:
	/// <summary>
	/// 클래스 외부에서 팔레트 꺼낼 때 호출. (매뉴얼동작 또는 생산중)
	/// </summary>
	/// <param name="palletNumber">1~40 팔레트 번호 범위 조심.</param>
	/// <param name="isManual">true면 매뉴얼동작, false면 생산중</param>
	/// <param name="isWait">true면 기다린다는 뜻(동기적), false면 비동기적으로 동작.</param>
	void    PullPallet(const int palletNumber, const bool isManual = true, const bool isWait = true);
	void    PullPallet(int& errorCode, const int palletNumber, const bool isManual = true, const bool isWait = true);

	//-------------------------------------------------------------------------------------------------------------
		/*
		* 생산 관련 클라이언트 코드 등.
		*/

public:
	/// <summary>
	/// 잡파일 피더 목록에 싱글 트레이 피더 타입을 사용으로 저장한 항목이 있으면 true. 없으면 false로 유지.
	/// 어디서 언제 호출? : CReadJobFile에서 initialize할때 false. 위에서 말한 case발견시 true.
	/// </summary>
	void                            SetUse(const bool use);
	bool                            GetUse() const;
private:
	bool                            use;
	/// <summary>
	/// 호출한 순간에 리필상태인 팔레트번호의 deque를 리턴.한군데서만 쓰면 없애는게 낫다.
	/// 팔레트 번호는 0 ~ 39 인데 -> 1 ~ 40 으로 수정.
	/// 호출 시점에 비어있는게 있으면 즉시 setMagazineEmptyAlarm 해버린다. (일단 그냥 사용)
	/// </summary>

public:
	/// <summary>
	/// isUpper 값에 따라 위쪽 또는 아래쪽 팔레트가 현재 또는 미래에 Empty Alarm 상태 (Magazine Not Ready 같은 상태) 인지 여부를 리턴한다.
	/// </summary>
	bool                            IsEmptyAlarmPallet(const bool isUpper);

	void                            Prepare(CStep& gcStep, CReadJobFile& cReadJobFile);
	/// <summary>
	/// 삽입설정중 싱글트레이피더 쓰는 모든 항목 하나하나 가지고, nextFeederList 를 전부 뽑아온다음에,
	/// 매거진 기준으로 위쪽매거진에 해당 트레이가 다 비어있으면 emptyUpper를 true로 재정의.
	/// 동일하게 아래매거진에 해당 트레이가 다 비어있으면 emptyLower를 true로 재정의.
	/// 한가지 자재라도 비어있으면 true이다. (true면 해당 매거진 올려서 리필 해야된다는 뜻이야.)
	/// 언제 어디서 호출? : MainStep::STEP, MainStep::IS_EMPTY, CPick.cpp, CPowerMain.cpp 등..
	/// </summary>
	void                            CheckMagazineEmpty(CStep& cStep, CReadJobFile& cReadJobFile, bool& emptyUpper, bool& emptyLower, const bool runAlarm = false);
	void                            CheckMagazineEmpty(CStep& cStep, CReadJobFile& cReadJobFile, const bool runAlarm = true);

	/// <summary>
	/// 이 함수 내부의 팔레트 번호와 refillList의 팔레트 번호가 안맞아.. -> 해결.
	/// 등록된 모든 피더에 대해서.. 싱글트레이피더타입의 사용하는 피더에 대해서 해당 팔레트가 리필인지 
	/// 여부를 확인해서 해당 피더 번호 맞춰서 gcPowerMain->SetRefill(FeederNo, true); 를 호출하고, 
	/// 한번이라도 이 함수를 호출했으면 마지막에 gcPowerMain->RefillDone();도 호출하고 끝낸다.
	/// 언제 어디서 호출? : MainStep::STEP, MainStep::IS_EMPTY 에서 호출.
	/// </summary>
	/// <returns>리필된게 있으면 true</returns>
	bool                            GetRefillStatus(CStep& cStep, CPowerMain& cPowerMain);

private:
	void                            getRefillList(std::deque<int>& result);

	//-------------------------------------------------------------------------------------------------------------
		/*
		* 내부 동작
		*/

private:
	/// 개발자의 테스트를 돕기위한 편의기능.
	void                            printCommands();

	bool                            homeAll();

	void                            homeDone();

	//스레드 시작.
	bool                            initialize();

	//스레드 종료.
	void                            shutDown();

	/// <summary>
	/// Single Tray Feeder에 대한 명령을 내리는 함수.
	/// 어떤 pallet을 pull하려면 무조건 다음과 같은 순서로 동작.
	/// (가능한 경우 생략)
	/// 1. 나와있는 pallet 집어넣기. (Y축 이동)
	/// 2. magazine 위치시키기. (Z축 이동)
	/// 3. pallet 꺼내기. (Y축 이동)
	/// </summary>
	/// <param name="palletNumber">1~40범위로 받음 (주의)</param>
	/// <returns>명령 입력 성공시 true. 실패시 false.</returns>
	bool                            pullPalletCommand(const int palletNumber, const bool isManualRun);

	bool                            simulMagazineMove;//기본값 true.

	bool                            yManualMoving;
	bool                            zManualMoving;

	wmx3Api::simuApi::Simu          simuApi;//simuApi 호출은 시뮬레이션상황에서, SimuConfigurator를 실행해야 작동됨.(약간 wmx 버그?)

	STFMagazine                     upperMagazine;
	STFMagazine                     lowerMagazine;
	CWinThread* cWinThreadPointer;
	std::mutex                      generalMutex;

	std::mutex                      commandMutex;
	std::queue<STFCommandData>      commandQueue;
	//stfCommandData.commandNumber가 INT_MAX인 경우 SendAlarm.
	void                            pushCommand(const STFCommandData stfCommandData);
	/// <summary>
	/// return한 STFCommandData.commandNumber 가 INT_MAX일 경우, commandQueue가 empty라는 뜻입니다.
	/// 사실 getRemainingCommandCount 함수를 만들지 않을 생각으로 popCommand를 다음과 같이 만들었는데 이거 릴리즈 전에는 좀 고쳐야할듯. 
	/// </summary>
	STFCommandData                  popCommand();
	int                             getRemaningCommandCount();
	void                            clearCommand();

	static UINT                     treatCommand(LPVOID parameter);

	int                             currentPulledPalletNumber;
	//always returns -1 or 0~19 or 20~39
	int                             getCurrentPulledPalletNumber();
	void                            setCurrentPulledPalletNumber(const int currentPulledPalletNumber);

	bool                            stopSign;

	const bool                      isStfSimulation;

	STFStatus                       stfStatus;
	void                            setSTFStatus(const STFStatus stfStatus);
	STFStatus                       getSTFStatus();

	STFRunMode                      stfRunMode;
	void                            setSTFRunMode(const STFRunMode stfRunMode);
	STFRunMode                      getSTFRunMode();

	//싱글 트레이 피더 3개의 축에 대해서만 호밍 완료 여부를 리턴.
	bool                            isHomeDone();

	/// <param name="commandNumber">: 오프셋, 속도 티칭/설정시 유효.</param>
	bool                            teach(const STFCommand stfCommand, const int commandNumber = -1);

	std::array<int, STFMagazine::PALLET_COUNT * 2>  yPalletSpeed;//잡파일에서 설정한 Y 속도저장. ex)30 50 100

public:
	/// <param name="palletNumber">1~40</param>
	void                            SetYPalletSpeed(const int palletNumber, const int speed);

private:
	/// <param name="palletNumber">0~39</param>
	int                             getYPalletSpeed(const int palletNumber);

	bool                            upperMagazineEmptyAlarm;
	bool                            lowerMagazineEmptyAlarm;
	void                            setMagazineEmptyAlarm(const bool upper, const bool empty);
	bool                            getMagazineEmptyAlarm(const bool upper);

	void                            doorLockControl(const bool upper, const bool lock);

public:
	bool                            tryLockBothDoors();

private:
	bool                            tryLockUpperDoor();
	bool                            tryLockLowerDoor();

private:
	void                            emergencyAction();

	/// <summary>
	/// set과 동시에 enable상태로 설정됩니다.
	/// </summary>
	/// <param name="axisName">축 이름</param>
	/// <param name="eventId">받아서 remove할때 쓰는용도</param>
	/// <param name="torqueLimit">0.0이면 기본값 사용. 이 파라미터 왜 넣었는지 기억안남. 지금 보기엔 필요없음.</param>
	/// <param name="moveToRefillPosition">true면 토크오버시 출발위치가 아니라 리필위치로 이동.</param>
	/// <returns>성공하면 true 실패하면 false</returns>
	bool                            setTorqueLimitEvent(const CString axisName, int& eventId, const double torqueLimit = 0.0, const bool moveToRefillPosition = false);
	bool                            setTorqueLimitEvent(const CString axisName, int& eventId, const bool moveToRefillPosition);

	/// <summary>
	/// set 했던 event를 해제 (clear)
	/// </summary>
	/// <param name="eventId"></param>
	/// <returns>성공시 true</returns>
	bool                            removeTorqueLimitEvent(const int eventId);

	//-------------------------------------------------------------------------------------------------------------
		/*
		* 핵심 내부 동작 (축 이동 관련 등)
		*/

private:
	/// <summary>
	/// 
	/// </summary>
	/// <param name="forceYToMagazine">true이면 항상 Y축이 들어가는 동작을 한다.</param>
	bool                            pullPallet(const int palletNumber, const bool forceYToMagazine = false);
	/// <summary>
	/// 내부에 Z축 움직이는 동작 있음.
	/// </summary>
	/// <param name="palletNumber"></param>
	/// <param name="isSkipZToWork">true면 Z축 가져오는 움직임 스킵.</param>
	/// <returns></returns>
	bool                            pushPalletIntoMagazine(const int palletNumber, const bool isSkipZToWork = false);
	/// <summary>
	/// 내부에 다른 Z축을 리필위치로 치워주는 동작 있음.
	/// </summary>
	/// <param name="palletNumber">유효성 검사 동작 없음. 미리 -1 ~ 39 인거 확인하고 넣어야함.</param>
	/// <param name="ratio">z축이 해당 비율의 속도로 이동. 0.1 ~ 1 의 값만 유효하게 동작</param>
	bool                            takeThisPalletToWorkPosition(const int palletNumber, const bool useSimultaneousMagazineMove, const double ratio, const double torqueLimit);
	bool                            takeThisPalletToWorkPosition(const int palletNumber, const double ratio = 1.0, const double torqueLimit = 0.0);
	bool                            takeThisPalletToWorkPosition(const int palletNumber, const bool useSimultaneousMagazineMove);
	bool                            takeThisMagazineToRefillPosition(const STFMagazineType stfMagazineType, const double ratio = 1.0, const bool isSkipSkipping = false);
	bool                            takeThisMagazineToRefillPosition(const STFMagazineType stfMagazineType, const bool isSkipSkipping);
	/// <summary>
	/// 내부에 Z축 움직이는 동작 있음.
	/// </summary>
	/// <param name="palletNumber"></param>
	/// <param name="isSkipZToWork">true면 Z축 가져오는 움직임 스킵.</param>
	/// <param name="isSkipSensorBeforeMove">true면 센서 무시하고 그냥 나온다. 서보 온하면서 자리잡기 용.</param>
	/// <returns></returns>
	bool                            pullPalletFromWorkPosition(const int palletNumber, const bool isSkipZToWork = false, const bool isSkipSensorBeforeMove = false);

	/// <summary>
	/// 해당 축을 해당 거리만큼 해당 방향으로 상대이동. (기존 HMI의 Relative Jog 이동하고 같다..)
	/// </summary>
	/// <param name="axisNumber">축번호.</param>
	/// <param name="distanceInMicrometer">마이크로미터단위</param>
	/// <returns>항상 true.</returns>
	bool                            jogThis(const CString axisName, const int distanceInMicrometer);

	enum class MAGAZINE_POSITION {
		NONE,
		WORK_POSITION,
		REFILL_POSITION,
	};
	//각 매거진 위치를 저장하기 위한 변수. -> 도어 열려서 전원 차단되었을때 bypass 하기 위해서..
	MAGAZINE_POSITION               upperMagazinePosition, lowerMagazinePosition;

public:
	void                            returnMagazineToLastServoPosition();

	//순수 테스트용 ----------------------------------------------------------------
public://나중엔 다 지워야돼...
	void                            simulateWorkToExit();
	void                            simulateStopperDown();
	void                            simulateInPCBOn();
	void                            simulateInToWork();
	void                            simulatePusherPlateDown();
	void                            simulateStopperUp();
	void                            simulateOutToIn();

private:
	CWinThread* thread1 = NULL;
	CWinThread* thread2 = NULL;
	CWinThread* thread3 = NULL;
	CWinThread* thread4 = NULL;
	CWinThread* thread5 = NULL;
	CWinThread* thread6 = NULL;
	CWinThread* thread7 = NULL;

	static UINT                     workToExit(LPVOID parameter);
	static UINT                     stopperDown(LPVOID parameter);
	static UINT                     inPCBOn(LPVOID parameter);
	static UINT                     inToWork(LPVOID parameter);
	static UINT                     pusherPlateDown(LPVOID parameter);
	static UINT                     stopperUp(LPVOID parameter);
	static UINT                     outToIn(LPVOID parameter);
	//순수 테스트용 ----------------------------------------------------------------
};
