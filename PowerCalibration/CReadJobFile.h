#pragma once
#include "GlobalDefine.h"
#include "tinyxml2.h"
#include <string>

using namespace std;

typedef struct _INSERT_INFO {
	long index = 0;
	long Step = 0;
	long Use = 0;
	long FeederNo = 0;
	long PickOrder = 0;
	long InsertOrder = 0;
	long HeadNo = 0;
	Point_XYRZ pt = { 0.0, 0.0 };
	long BlockNo = 0;
	long NozzleNo = 0;
	long RecogTable = 0; // 0:feeder대로 1:front 고정 2:rear 고정
	//double InsertOffset;
	CString LocationID = _T("");
	CString PartName = _T("");
	long NozzleNoPick = 0;
}INSERT_INFO;

class CReadJobFile {
public:
	CReadJobFile();
	~CReadJobFile();
	void Initial();
	void InitPcb();
	void InitPick(long index);
	void InitPackage(long index);
	void InitFeeder(long index);
	void InitRetryLed(long index);
	void InitInsert(long insertNo);
	void InitMeasureHeight(long order);
	void InitInsertInfo(INSERT_INFO* info);
	void InitRoller();

	void SetProduction(PRODUCTION Prod);
	void SetPcb(PCB Pcb);
	void SetOrigin(ORIGIN Origin);
	/// <param name="BlockNo">1~</param>
	void SetBlockOrigin(ORIGIN BlockOrigin, long BlockNo);
	void SetMark(FIDUCIAL FidMark);
	void SetBlockMark(FIDUCIAL FidMark, long BlockNo);
	void SetPick(PICK Pick, long FeederNo);
	void SetDiscard(DISCARD Discard, long FeederNo);
	void SetPackage(PACKAGE Package, long FeederNo);
	long SetInsert(INSERT Insert, long InsertNo);
	long SetMeasureHeight(MEASUREHEIGHT inspect);
	void SetFeeder(FEEDER Feeder, long FeederNo);
	void SetRetryLed(RETRY_LED RetryLed, long FeederNo);
	void SetNozzle(NOZZLE Nozzle, long NozzleNo);
	void SetStandby(STANDBY Standby);
	void SetPickupZStandBy(double PickupZStandby);
	void SetTray(TRAY_INFO Tray, long FeederNo);;
	long SetAvoidMotion(long InsertNo, long Order, long Use, Point_XYRZ xyrz, long timing);
	void SetPartDrop(PART_DROP data);
	PART_DROP GetPartDrop();
	PRODUCTION GetProduction();
	PCB GetPcb();
	ORIGIN GetOrigin();
	/// <param name="BlockNo">1~</param>
	ORIGIN GetBlockOrigin(long BlockNo);
	FIDUCIAL GetMark();
	FIDUCIAL GetBlockMark(long BlockNo);
	PICK GetPick(long FeederNo);
	DISCARD GetDiscard(long FeederNo);
	PACKAGE GetPackage(long PackageNo);
	//INSERT GetInsert(long InsertNo);
	/// <param name="order">0~</param>
	MEASUREHEIGHT GetMeasureHeight(long order);
	FEEDER GetFeeder(long FeederNo);
	RETRY_LED GetRetryLed(long PackageNo);
	NOZZLE GetNozzle(long NozzleNo);
	STANDBY GetStandyBy();
	double GetPickupZStandBy();
	/// <param name="InsertNo">1~</param>
	AVOIDMOTION GetAvoidMotion(long InsertNo);
	void InitAvoidMotion(long insertNo);
	TRAY_INFO GetTray(long FeederNo);
	bool GetTrayFromName(CString trayName, TRAY_INFO* data);

	void SetDivideInspect(DIVIDE_INSPECT Data);
	void InitDivideInspect();
	DIVIDE_INSPECT GetDivideInspect(long FeederNo);

	void SetPartPress(long Order, PART_PRESS data);
	/// <param name="Order">1~</param>
	PART_PRESS GetPartPress(long Order);

	void AddClinching(ClinchingData data);
	std::deque<ClinchingData> GetClinchingListUsed(long InsertNo);
	ClinchingData GetClinchingOne(long InsertNo, long Order, long Phase);
	void SetClinchingStandby(Point_XYRZC pt);
	Point_XYRZC GetClinchingStandby();

	long ReadFile();
	long CheckJobFileValid();
	long GetPackgeIndexFromFeederNo(long FeederNo);
	std::deque<long> GetNextFeederList(long FeederNo);
	bool LoadJobFileXML(CString fileName);
	/// <param name="InsertNo">1~</param>
	INSERT_INFO GetInsertInfo(long InsertNo);
	INSERT GetInsert(long InsertNo);
	long GetInsertNo(long blockNo, long index);

	bool Read_TRAY_DIRECT(CString fileName, CString trayName, TRAY_INFO* data);

	void SetBarcode(BARCODE Barcode, long MaxIndex);
	void SetBarcodeBlock1(BARCODE Barcode, long MaxIndex);
	void SetBarcodeBlock2(BARCODE Barcode, long MaxIndex);
	BARCODE GetBarcode();

	/// <param name="BlockNo">1~100</param>
	BLOCKSKIP_HM GetBlockSkipHM(long BlockNo);
	BARCODE GetBarcodeBlock1();
	BARCODE GetBarcodeBlock2();
	/// <param name="Data">Data.BlockNo : 1~100</param>
	void SetBlockSkipHM(BLOCKSKIP_HM Data);
	void SetMeasureHeightTotal(long Count);
	long GetMeasureHeightTotal();

	/// <summary>
	/// BLOCK_SEQ_PATTERN, BLOCK_SEQ_STEP 모드로 생산 시 회피, 삽입, 누름, 높이검사, 클린칭에 대해서 1번블록 기준으로 다른 블록도 동일하게 생산하도록 데이터 복사.
	/// </summary>
	/// <returns>성공 시 0</returns>
	long AddBlockSequence();

	void setRollerConveyorData(RollerConveyorData data);
	RollerConveyorData getRollerConveyorData();

	std::deque<FIDUCIAL_GROUP> GetFiducialGroup();

private:
	/// <summary>
	/// BLOCK_SEQ_STEP 일때 : 전체 가지고 복사
	/// BLOCK_SEQ_PATTERN 일때 : 한 스텝씩 복사.
	/// #1. 한스텝짜리 삽입설정 데크 구하기.
	/// #2. 해당 데크 가지고 복사.
	/// 공통 : 마지막에 SetProduction (TotalInsertCount, UseInsertCount 갱신)
	/// </summary>
	/// <param name="existingInsertInfoDeque">복제하기 전 기존의 삽입설정 정보를 저장한 deque</param>
	/// <returns>항상 0</returns>
	int addInsertSequence(const std::deque<INSERT_INFO>& existingInsertInfoDeque);

	/// <summary>
	/// addInsertSequence와 같은 원리.
	/// </summary>
	/// <param name="existingInsertInfoDeque">기존 삽입설정</param>
	/// <param name="existingAvoidMotionDeque">기존 회피장착설정</param>
	/// <returns></returns>
	int addAvoidSequence(const std::deque<INSERT_INFO>& existingInsertInfoDeque, const std::deque<AVOIDMOTION>& existingAvoidMotionDeque);

	/// <summary>
	/// addInsertSequence와 같은 원리.
	/// </summary>
	/// <param name="existingInsertInfoDeque">복제하기 전 기존의 모든 삽입설정 정보 저장.</param>
	/// <param name="existingPartPressDeque"></param>
	/// <returns></returns>
	int addPartPressSequence(const std::deque<INSERT_INFO>& existingInsertInfoDeque, const std::deque<PART_PRESS>& existingPartPressDeque);

	/// <summary>
	/// addInsertSequence와 같은 원리.
	/// </summary>
	/// <param name="existingInsertInfoDeque"></param>
	/// <param name="existingMeasureHeightDeque"></param>
	/// <returns></returns>
	int addHeightMeasureSequence(const std::deque<INSERT_INFO>& existingInsertInfoDeque, const std::deque<MEASUREHEIGHT>& existingMeasureHeightDeque);

	/// <summary>
	/// 전달받은 INSERT_INFO 데크에서 previousStepNo 스텝 이후에 처음으로 등장하는 스텝에 해당하는 데크를 stepInsertInfoDeque에 담는다.
	/// stepInsertInfoDeque.clear() 하면서 시작.
	/// 반복문 안에서 stepNo = getNextStepDeque(deque, deque, stepNo); 이런식으로 사용하면 된다. (기본값 -1 인 stepNo 가 -1이 될때까지 반복하는식)
	/// </summary>
	/// <param name="existingInsertInfoDeque"></param>
	/// <param name="stepInsertInfoDeque"></param>
	/// <param name="previousStepNo">이 스텝번호 다음 스텝번호의 삽입설정 데이터들을 데크에 담아준다. -1이면 맨 처음걸로 저장.</param>
	/// <returns>stepInsertInfoDeque의 스텝번호(저장한스텝번호)를 리턴. 데이터가 없을 경우 -1</returns>
	int getNextStepDeque(const std::deque<INSERT_INFO>& existingInsertInfoDeque, std::deque<INSERT_INFO>& stepInsertInfoDeque, const int& previousStepNo);

	/// <summary>
	/// addInsertSequence와 같은 원리.
	/// </summary>
	/// <param name="existingInsertInfoDeque"></param>
	/// <param name="existingClinchingDataDeque"></param>
	/// <returns></returns>
	int addClinchingSequence(const std::deque<INSERT_INFO>& existingInsertInfoDeque, const std::deque<ClinchingData>& existingClinchingDataDeque);

	ORIGIN ParseOriginFromStr(CString str);
	ORIGIN ParseBlockOriginFromStr(CString str);
	FIDUCIAL ParseFiducialFromStr(CString str);

	void InitFiducialGroup();
	void AddFiducialGroup(FIDUCIAL_GROUP data);
	void ShowFiducialGroup();
	void MakeFileName();
	CString GetFileName();
	void SetDir(CString Dir);
	void SetHeader(CString Header);
	void SetExtension(CString Ext);

	bool Read_Production(tinyxml2::XMLDocument* DocJobFile);
	bool Read_PCB(tinyxml2::XMLDocument* DocJobFile);
	bool Read_ORIGIN(tinyxml2::XMLDocument* DocJobFile);
	bool Read_FIDUCIAL(tinyxml2::XMLDocument* DocJobFile);
	bool Read_PICK(tinyxml2::XMLDocument* DocJobFile);
	bool Read_FEEDER(tinyxml2::XMLDocument* DocJobFile);
	bool Read_PACKAGE(tinyxml2::XMLDocument* DocJobFile);
	bool Read_INSERT(tinyxml2::XMLDocument* DocJobFile);
	bool Read_LED_VALUE(tinyxml2::XMLDocument* DocJobFile);
	bool Read_NOZZLE(tinyxml2::XMLDocument* DocJobFile);
	bool Read_DISCARD(tinyxml2::XMLDocument* DocJobFile);
	bool Read_Standby(tinyxml2::XMLDocument* DocJobFile);
	bool Read_BARCODE(tinyxml2::XMLDocument* DocJobFile);
	bool Read_MEASUREHEIGHT(tinyxml2::XMLDocument* DocJobFile);
	bool Read_TRAY(tinyxml2::XMLDocument* DocJobFile);
	bool Read_AVOIDMOTION(tinyxml2::XMLDocument* DocJobFile);
	bool Read_PartDrop(tinyxml2::XMLDocument* DocJobFile);
	bool Read_DivideInspect(tinyxml2::XMLDocument* DocJobFile);
	bool Read_PartPress(tinyxml2::XMLDocument* DocJobFile);
	bool Read_Clinching(tinyxml2::XMLDocument* DocJobFile);
	bool Read_ClinchingStandby(tinyxml2::XMLDocument* DocJobFile);
	bool Read_Block(tinyxml2::XMLDocument* DocJobFile);
	//bool Read_DumpTray(tinyxml2::XMLDocument* DocJobFile);
	bool Read_BlockSkipHM(tinyxml2::XMLDocument* DocJobFile);
	bool Read_Roller(tinyxml2::XMLDocument* DocJobFile);

	/// <param name="InsertNo">1~</param>
	bool SetInsertInfo(INSERT_INFO Insert, long InsertNo);

	//bool Read_Conveyor(tinyxml2::XMLDocument* DocJobFile);
	std::string ToStdString(CString strText);
	CString GetXMLError(tinyxml2::XMLError ErrXML);
	bool GetValue(tinyxml2::XMLElement* element, CString name, long* result);
	bool GetValue(tinyxml2::XMLElement* element, CString name, CString* strText);
	bool GetValue(tinyxml2::XMLElement* element, CString name, bool* result);
	bool GetValue(tinyxml2::XMLElement* element, CString name, double* result);


	PRODUCTION m_Production;
	PCB m_Pcb;
	ORIGIN m_Origin;
	ORIGIN m_BlockOrigin[MAXBLOCKNO];
	FIDUCIAL m_Mark;
	FIDUCIAL m_BlockMark[MAXBLOCKNO];
	PICK m_Pick[MAXFEEDERNO];
	PACKAGE m_Package[MAXPACKAGENO];
	INSERT m_Insert[MAXINSERTNO];
	MEASUREHEIGHT m_MeasureHeight[MAXINSERTNO];
	FEEDER m_Feeder[MAXFEEDERNO];
	RETRY_LED m_RetryLed[MAXPACKAGENO];
	NOZZLE m_Nozzle[MAXNOZZLENO];
	DISCARD m_Discard[MAXFEEDERNO];
	STANDBY m_Standby;
	double m_PickupZStandby;
	CString m_StrFileName, m_StrDir, m_StrHeader, m_StrExtension;
	TRAY_INFO m_Tray[MAXFEEDERNO];
	AVOIDMOTION m_AvoidMotion[MAXINSERTNO];
	PART_DROP m_PartDrop;
	DIVIDE_INSPECT m_DividePackage[MAXFEEDERNO];

	INSERT_INFO m_InsertInfo[MAXINSERTNO];
	PART_PRESS m_PartPress[MAXINSERTNO];
	std::deque<ClinchingData> m_Clinching;
	Point_XYRZC m_ClinchingStandby;

	RollerConveyorData m_rollerData;

	CString m_strJobFile;
	CString m_strProduction;
	CString m_strStandby;
	CString m_strConveyor;
	CString m_strPCB;
	CString m_strOrigin;
	CString m_strFiducial;
	CString m_strBlock;
	CString m_strPick;
	CString m_strFeeder;
	CString m_strTray;
	CString m_strPackage;
	CString m_strInsert;
	CString m_strNozzle;
	CString m_strHeightMeasurement;
	CString m_strAvoid;
	CString m_strCamDroppedObjectInSpect;
	CString m_strDivision;
	CString m_strPartPress;
	CString m_strBlockSkipHM;//"BlockSkip"
	CString m_strRollerConveyor;

	CString m_strBarcode;
	long m_MeasureHeightTotal;
	BARCODE m_Barcode;
	BARCODE m_BarcodeBlock1, m_BarcodeBlock2;
	BLOCKSKIP_HM m_BlockSkipHM[MAXBLOCKNO];
	CString m_strClinching;
	CString m_strClinchingStandby;

	std::deque<FIDUCIAL_GROUP> m_FiducialGroup;
};

extern CReadJobFile* gcReadJobFile;
