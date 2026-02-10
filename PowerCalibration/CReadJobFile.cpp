#include "pch.h"
#include "CReadJobFile.h"
#include "AxisInformation.h"
#include "CApplicationTime.h"
#include "GlobalDefine.h"
//#include "ErrorCode.h"
#include "CTokenizer.h"
#include "Trace.h"
#include "CPowerLog.h"
#include "CStep.h"
#include <list>
#include "CMachineConfig.h"
#include "tinyxml2.h"
#include <string>
#include "GlobalData.h"
#include <algorithm>
#include "CDiscard.h"
#include "SingleTrayFeeder.h"

using namespace std;


CReadJobFile* gcReadJobFile;
CReadJobFile::CReadJobFile() {
	Initial();
	SetDir(_T("C:\\Power\\i6.0\\RUN"));
	SetHeader(_T("power"));
	SetExtension(_T("run"));
	MakeFileName();
}

CReadJobFile::~CReadJobFile() {
}

void CReadJobFile::MakeFileName() {
	m_StrFileName.Format(_T("%s\\%s.%s"), (LPCTSTR)m_StrDir, (LPCTSTR)m_StrHeader, (LPCTSTR)m_StrExtension);
}

CString CReadJobFile::GetFileName() {
	return m_StrFileName;
}

void CReadJobFile::SetDir(CString Dir) {
	m_StrDir = Dir;
}

void CReadJobFile::SetHeader(CString Header) {
	m_StrHeader = Header;
}

void CReadJobFile::SetExtension(CString Ext) {
	m_StrExtension = Ext;
}

void CReadJobFile::Initial() {
	ZeroMemory(&m_Production, sizeof(m_Production));
	InitPcb();
	ZeroMemory(&m_Origin, sizeof(m_Origin));
	ZeroMemory(&m_BlockOrigin, sizeof(m_BlockOrigin[MAXBLOCKNO]));
	ZeroMemory(&m_Mark, sizeof(m_Mark));
	ZeroMemory(&m_BlockMark, sizeof(m_BlockMark[MAXBLOCKNO]));
	ZeroMemory(&m_Discard, sizeof(m_Discard[MAXFEEDERNO]));
	for (long index = 0; index < MAXFEEDERNO; ++index) {
		InitPick(index);
		InitPackage(index);
		InitFeeder(index);
		InitRetryLed(index);
	}
	for (long NzlCount = 0; NzlCount < MAXNOZZLENO; ++NzlCount) {
		m_Nozzle[NzlCount].No = 0;
		m_Nozzle[NzlCount].Type = 0;
		m_Nozzle[NzlCount].TipHeight = 0.0;
		m_Nozzle[NzlCount].PusherHeight = 0.0;
		m_Nozzle[NzlCount].Empty = 0;
		m_Nozzle[NzlCount].EmptyDiff = 0;
		m_Nozzle[NzlCount].Exist = 0;
		m_Nozzle[NzlCount].ExistDiff = 0;
	}
	for (long InsertNo = 0; InsertNo < MAXINSERTNO; ++InsertNo) {
		InitInsert(InsertNo);
		InitMeasureHeight(InsertNo);
		InitAvoidMotion(InsertNo);

		InitInsertInfo(&m_InsertInfo[InsertNo]);
	}
	m_PickupZStandby = 0;
	m_PartDrop.Use = false;
	m_PartDrop.led.Top = m_PartDrop.led.Mid = m_PartDrop.led.Bot = 0;

	m_strJobFile = _T("JobFile");
	m_strProduction = _T("Production");
	m_strStandby = _T("Standby");
	m_strConveyor = _T("Conveyor");
	m_strPCB = _T("PCB");
	m_strOrigin = _T("Origin");
	m_strFiducial = _T("Fiducial");
	m_strBlock = _T("Block");
	m_strPick = _T("Pick");
	m_strFeeder = _T("Feeder");
	m_strTray = _T("Tray");
	m_strPackage = _T("Package");
	m_strInsert = _T("Insert");
	m_strNozzle = _T("Nozzle");
	m_strHeightMeasurement = _T("HeightMeasurement");
	m_strAvoid = _T("Avoid");
	m_strDivision = _T("Division");
	m_strCamDroppedObjectInSpect = _T("CamDroppedObjectInSpect");
	m_strPartPress = _T("ComponentPress");
	m_strBarcode = _T("BarCode");
	m_strClinching = _T("Clinching");
	m_strClinchingStandby = _T("ClinchingStandby");
	m_strBlockSkipHM = _T("BlockSkip");
	m_strRollerConveyor = _T("RollerConveyor");

	InitRoller();

	InitDivideInspect();

	for (long InsertNo = 0; InsertNo < MAXINSERTNO; ++InsertNo) {
		m_PartPress[InsertNo].Use = false;
		m_PartPress[InsertNo].InsertNo = 0;
		m_PartPress[InsertNo].Order = 0;
		m_PartPress[InsertNo].LocationID.Empty();
		m_PartPress[InsertNo].pt.x = 0.000;
		m_PartPress[InsertNo].pt.y = 0.000;
		m_PartPress[InsertNo].pt.r = 0.000;
		m_PartPress[InsertNo].pt.z = 0.000;
		m_PartPress[InsertNo].HeadNo = 0;
		m_PartPress[InsertNo].NozzleNo = 0;
		m_PartPress[InsertNo].PressDelay = 0;
		m_PartPress[InsertNo].LowDistance = 0.0;
		m_PartPress[InsertNo].LowSpeed = 0.0;
		m_PartPress[InsertNo].TorqueLimit = 0.0;
	}

	m_Clinching.clear();
	if (GetUseSingleTrayFeeder() == true) {
		SingleTrayFeeder::GetInstance().SetUse(false);
	}
}

void CReadJobFile::InitPcb() {
	m_Pcb.Name.Format(_T("PwrPcb"));
	m_Pcb.Length = 200.0;
	m_Pcb.Width = 200.0;
	m_Pcb.Thickness = 1.0;						// PCB 고정단의 고정 위치 + Thickness
	m_Pcb.MaxComponentHeight = 10.0;			// Max Component Height
	m_Pcb.StandByPusherZOffsetHeight = 10.0;	// PCB 대기 중에 정지 위치 + InsertPos
	m_Pcb.UseBlockType = 0;						// 0:Single 1:Matrix 2:Non-Matrix
	m_Pcb.UseFiducial = 0;						// 0:No Use 1:Single 2:Block
	m_Pcb.MaxBlockCount = 0;					// Max Block Count
	m_Pcb.UseBlockCount = 0;					// Use Block Count
	m_Pcb.MaxPcbLoadingCount = 0;				// 0:Three 1:Only One
	m_Pcb.BlockSequenceMode = 0;				// 0:Step 1:Pattern 2:Overall
	m_Pcb.UseHeightMeasurement = 0;				// 0:No Use 1:Use
	m_Pcb.UseSimultaneousLoading = 0;			// 0:No Use 1:Use
	m_Pcb.SimulLoadType = 0;
	m_Pcb.SkipStopperDownOnPcbLoadUse = 0;		// 0:No Use 1:Use
}

void CReadJobFile::InitPick(long index) {
	m_Pick[index].FeederNo = 0;
	m_Pick[index].NextFeedNo = 0;
	m_Pick[index].Use = 0;
	m_Pick[index].UseSimultaneous = 0;
	m_Pick[index].Offset.x = m_Pick[index].Offset.y = m_Pick[index].Offset.r = m_Pick[index].Offset.z = 0.0;
}

void CReadJobFile::InitPackage(long index) {
	m_Package[index].Name.Format(_T("PwrPackage%03d"), index + 1);
	m_Package[index].Length = 10.0;
	m_Package[index].Width = 10.0;
	m_Package[index].Height = 10.0;
	ZeroMemory(&m_Package[index].Led, sizeof(m_Package[index].Led));
	m_Package[index].PickDelay = TIME100MS;
	m_Package[index].BlowDelay = TIME100MS;
	m_Package[index].ReleaseDelay = TIME100MS;
	m_Package[index].Ratio.xy = m_Package[index].Ratio.r = m_Package[index].Ratio.z = 0;
	m_Package[index].PickRetry = DEFAULT_PICKRETRY;
	m_Package[index].TwoStepPick.Use = 0;
	m_Package[index].TwoStepPick.Dist = 1.0;
	m_Package[index].TwoStepPick.Ratio = 1.0;
	m_Package[index].TwoStepInsert.Use = 0;
	m_Package[index].TwoStepInsert.Dist = 1.0;
	m_Package[index].TwoStepInsert.Ratio = 1.0;
	m_Package[index].RecogAngle = 90.0;
	m_Package[index].PartEmptyStop = 0;
	m_Package[index].LaserControl = 0;
	m_Package[index].CatchDelay = 0;
	m_Package[index].TwoStepInsertUp.Use = 0;
	m_Package[index].TwoStepInsertUp.Dist = 1.0;
	m_Package[index].TwoStepInsertUp.Ratio = 1.0;
	m_Package[index].PartTorqueLimit.PickDown.Use = false;
	m_Package[index].PartTorqueLimit.PickDown.TorqueLimit = 0.0;
	m_Package[index].PartTorqueLimit.PickDown2nd.Use = false;
	m_Package[index].PartTorqueLimit.PickDown2nd.TorqueLimit = 0.0;
	m_Package[index].PartTorqueLimit.InsertDown.Use = false;
	m_Package[index].PartTorqueLimit.InsertDown.TorqueLimit = 0.0;
	m_Package[index].PartTorqueLimit.InsertDown2nd.Use = false;
	m_Package[index].PartTorqueLimit.InsertDown2nd.TorqueLimit = 0.0;
	m_Package[index].TurnUnt.Type = TurnUnitType::None;
	m_Package[index].TurnUnt.FeedTiming = 0;
	m_Package[index].TurnUnt.Location = 0;
	m_Package[index].TurnUnt.NozzleNoPick = 0;
	m_Package[index].TurnUnt.PtTray.x = 0.0;
	m_Package[index].TurnUnt.PtTray.y = 0.0;
	m_Package[index].TurnUnt.PtTray.r = 0.0;
	m_Package[index].TurnUnt.PtTray.z = 0.0;
	m_Package[index].TurnUnt.PtPocket.x = 0.0;
	m_Package[index].TurnUnt.PtPocket.y = 0.0;
	m_Package[index].TurnUnt.PtPocket.r = 0.0;
	m_Package[index].TurnUnt.PtPocket.z = 0.0;
}

void CReadJobFile::InitFeeder(long index) {
	m_Feeder[index].PackageName.Format(_T("PwrPackage%03d"), index + 1);
	m_Feeder[index].TrayName.Format(_T("PwrTray%03d"), index + 1);
	m_Feeder[index].No = 0;
	m_Feeder[index].Type = 0;
	m_Feeder[index].TimeOut = TIME5000MS;
	m_Feeder[index].ReadyIONo = 0;
	m_Feeder[index].ReleaseIONo = 0;
	m_Feeder[index].ReadyIOWaitTime = TIME500MS;
	m_Feeder[index].TrayMaxPocket = 0;
	m_Feeder[index].TrayNowPocket = 0;
	m_Feeder[index].ReadyIOType = 0;
	m_Feeder[index].PickLevel.Use = false;
	m_Feeder[index].PickLevel.FirstPocketFind = false;
	m_Feeder[index].PickLevel.BeforeLevel = 0;
	m_Feeder[index].PickLevel.AfterLevel = 0;
	m_Feeder[index].PickLevel.DifferentLevel = 0;
}

void CReadJobFile::InitRetryLed(long index) {
	m_RetryLed[index].PackageName.Format(_T("PwrPackage%03d"), index + 1);
	m_RetryLed[index].MaxRetry = 0;
	for (long LedCount = 0; LedCount < MAXRETRYCNT_5; ++LedCount) {
		ZeroMemory(&m_RetryLed[index].Led[LedCount], sizeof(m_RetryLed[index].Led[LedCount]));
	}
}

void CReadJobFile::InitInsert(long insertNo) {
	m_Insert[insertNo].index = 0;
	m_Insert[insertNo].Step = 0;
	m_Insert[insertNo].Use = 0;
	m_Insert[insertNo].FeederNo = 0;
	m_Insert[insertNo].PickOrder = 0;
	m_Insert[insertNo].InsertOrder = 0;
	m_Insert[insertNo].HeadNo = 0;
	m_Insert[insertNo].pt.x = m_Insert[insertNo].pt.y = m_Insert[insertNo].pt.r = m_Insert[insertNo].pt.z = 0.0;
	m_Insert[insertNo].BlockNo = 0;
	m_Insert[insertNo].NozzleNo = 0;
	m_Insert[insertNo].RecogTable = FRONT_GANTRY;
	//m_Insert[insertNo].LocationID.Format(_T("PwrLocationID%04d"), insertNo + 1);

}

void CReadJobFile::InitMeasureHeight(long order) {
	m_MeasureHeight[order].Use = 0;
	m_MeasureHeight[order].LocateID.Format(_T("PwrHMLocationID%04d"), order + 1);
	m_MeasureHeight[order].Order = 0;
	m_MeasureHeight[order].pt.x = 0.0;
	m_MeasureHeight[order].pt.y = 0.0;
	m_MeasureHeight[order].pt.t = 0.0;
	m_MeasureHeight[order].Tolerance = 0.0;
	m_MeasureHeight[order].Method = 0;
	m_MeasureHeight[order].InsertNo = 0;
	m_MeasureHeight[order].GroupNo = 0;
	m_MeasureHeight[order].GantryNo = 0;
}

void CReadJobFile::InitInsertInfo(INSERT_INFO* info) {
	info->index = 0;
	info->Step = 0;
	info->Use = 0;
	info->FeederNo = 0;
	info->PickOrder = 0;
	info->InsertOrder = 0;
	info->HeadNo = 0;
	info->pt.x = 0.0;
	info->pt.y = 0.0;
	info->pt.r = 0.0;
	info->pt.z = 0.0;
	info->BlockNo = 0;
	info->NozzleNo = 0;
	info->RecogTable = FRONT_GANTRY;
	info->LocationID.Format(_T("PwrLocationIDInit"));
	info->PartName.Format(_T("PwrPartNameInit"));
}

void CReadJobFile::InitRoller() {
	RollerConveyorData data;
	data.Use = false;
	data.RollerForceLimit = 0.0;

	setRollerConveyorData(data);
}

long CReadJobFile::ReadFile() {
	long Err = NO_ERR;
	ULONGLONG time = _time_get();

	Initial();
	if (LoadJobFileXML((LPCTSTR)GetFileName()) == false) {
		SendAlarm(JOBFILE_OPEN_FAIL, _T("ReadFile Open Fail"));
		return JOBFILE_OPEN_FAIL;
	}

	Err = CheckJobFileValid();
	if (Err != NO_ERR) {
		SendAlarm(JOBFILE_OPEN_FAIL, _T("Job file valid error"));
		return Err;
	}
	TRACE(_T("[PWR] ReadFile(%s) Complete Elapsed:%d[ms]\n"), (LPCTSTR)GetFileName(), _time_elapsed(time));

	return NO_ERR;
}

ORIGIN CReadJobFile::ParseOriginFromStr(CString str) {
	ORIGIN Origin;
	CTokenizer* cTokenizer = new CTokenizer(str, _T(","), FALSE);
	ASSERT(cTokenizer->GetCount() > 0);
	if (gcPowerLog->IsShowCommunicationLog() == true) {
		TRACE("[PWR] CReadJobFile ParseOriginFromStr TokenCount:%d\n", cTokenizer->GetCount());
	}
	CString strValue;
	double dValue[20];
	ZeroMemory(&dValue, sizeof(dValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		strValue = cTokenizer->GetString(i);
		dValue[i] = cTokenizer->GetDouble(i);
	}
	Origin.pt.x = dValue[0];
	Origin.pt.y = dValue[1];
	Origin.pt.r = 0.0;
	Origin.Use = 1;
	delete cTokenizer;
	return Origin;
}

ORIGIN CReadJobFile::ParseBlockOriginFromStr(CString str) {
	ORIGIN Origin;
	CTokenizer* cTokenizer = new CTokenizer(str, _T(","), FALSE);
	ASSERT(cTokenizer->GetCount() > 0);
	if (gcPowerLog->IsShowCommunicationLog() == true) {
		TRACE("[PWR] CReadJobFile ParseBlockOriginFromStr TokenCount:%d\n", cTokenizer->GetCount());
	}
	long iCnt = 0, dCnt = 0;
	CString strValue;
	int iValue[20];
	double dValue[20];
	ZeroMemory(&iValue, sizeof(iValue));
	ZeroMemory(&dValue, sizeof(dValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		strValue = cTokenizer->GetString(i);
		if (strValue.Find(_T(".")) >= 0) {
			dValue[dCnt] = cTokenizer->GetDouble(i);
			dCnt++;
		}
		else {
			iValue[iCnt] = cTokenizer->GetInt(i);
			iCnt++;
		}
	}
	Origin.Use = iValue[0];
	Origin.pt.x = dValue[0];
	Origin.pt.y = dValue[1];
	Origin.pt.r = dValue[2];
	delete cTokenizer;
	return Origin;
}

FIDUCIAL CReadJobFile::ParseFiducialFromStr(CString str) {
	FIDUCIAL Fiducial;
	CTokenizer* cTokenizer = new CTokenizer(str, _T(","), FALSE);
	ASSERT(cTokenizer->GetCount() > 0);
	if (gcPowerLog->IsShowCommunicationLog() == true) {
		TRACE("[PWR] CReadJobFile ParseFiducialFromStr TokenCount:%d\n", cTokenizer->GetCount());
	}
	long iCnt = 0, dCnt = 0;
	CString strValue;
	int iValue[20];
	double dValue[20];
	ZeroMemory(&iValue, sizeof(iValue));
	ZeroMemory(&dValue, sizeof(dValue));
	for (int i = 0; i < cTokenizer->GetCount(); i++) {
		strValue = cTokenizer->GetString(i);
		if (strValue.Find(_T(".")) >= 0) {
			dValue[dCnt] = cTokenizer->GetDouble(i);
			dCnt++;
		}
		else {
			iValue[iCnt] = cTokenizer->GetInt(i);
			iCnt++;
		}
	}
	Fiducial.MarkNo[0] = iValue[0] + 1;
	Fiducial.pt[0].x = dValue[0];
	Fiducial.pt[0].y = dValue[1];
	Fiducial.Led[0].Red = iValue[1];
	Fiducial.Led[0].Blue = iValue[2];

	Fiducial.MarkNo[1] = iValue[3] + 1;
	Fiducial.pt[1].x = dValue[2];
	Fiducial.pt[1].y = dValue[3];
	Fiducial.Led[1].Red = iValue[4];
	Fiducial.Led[1].Blue = iValue[5];
	delete cTokenizer;
	return Fiducial;
}

void CReadJobFile::InitFiducialGroup() {
	m_FiducialGroup.clear();
}

void CReadJobFile::AddFiducialGroup(FIDUCIAL_GROUP data) {
	m_FiducialGroup.push_back(data);
}

void CReadJobFile::ShowFiducialGroup() {
	TRACE(_T("[PWR] ShowFiducialGroup Count:%d\n"), m_FiducialGroup.size());

	for (long i = 0; i < m_FiducialGroup.size(); i++) {
		TRACE(_T("[PWR] idx:%d Group:%d MarkNo:%d Blue:%d Red:%d XY:%.3f, %.3f\n"),
			i, m_FiducialGroup.at(i).GroupNo, m_FiducialGroup.at(i).MarkNo, m_FiducialGroup.at(i).Led.Blue, m_FiducialGroup.at(i).Led.Red,
			m_FiducialGroup.at(i).pt.x, m_FiducialGroup.at(i).pt.y);
	}
}

std::deque<FIDUCIAL_GROUP> CReadJobFile::GetFiducialGroup() {
	return m_FiducialGroup;
}


void CReadJobFile::SetProduction(PRODUCTION Prod) {
	m_Production = Prod;
	TRACE(_T("[PWR] Version(%d) Plan(%04d) Prod(%04d) Mode(%d) Location(%d) FirstPicking(%d) TotalFeeder(%d) UsedFeeder(%d) TotalInsert(%d) UsedInsert(%d)\n"),
		Prod.JobFileVersion, Prod.PlanQuantity, Prod.ProdQuantity, Prod.ProdMode, Prod.BoardLocation,
		Prod.FirstPickingTiming, Prod.TotalFeederCount, Prod.UseFeederCount, Prod.TotalInsertCount, Prod.UseInsertCount);
	TRACE(_T("[PWR] RefillModePTFSS24DL(%d)\n"),
		Prod.RefillModePTFSS24DL);
}

void CReadJobFile::SetPcb(PCB Pcb) {
	if (Pcb.SimulLoadType > SIMULLOAD_OUTON) {
		TRACE(_T("[PWR] SimulLoadType Reset(%d)\n"), Pcb.SimulLoadType);
		Pcb.SimulLoadType = SIMULLOAD_NOUSE;
	}

	m_Pcb = Pcb;
	TRACE(_T("[PWR] PCB Name(%s) Length(%.3f) Width(%.3f) Thickness(%.3f) MaxComponentHeight(%.3f) StandByPusherZOffset(%.3f)\n"),
		Pcb.Name, Pcb.Length, Pcb.Width, Pcb.Thickness, Pcb.MaxComponentHeight, Pcb.StandByPusherZOffsetHeight);
	TRACE(_T("[PWR] PCB BlockType(%d) Fiducial(%d) MaxBlock(%d) UseBlock(%d) MaxPcbLoadingCount(%d) BlockSequenceMode(%d) BlockSkipUse(%d)\n"),
		Pcb.UseBlockType, Pcb.UseFiducial, Pcb.MaxBlockCount,
		Pcb.UseBlockCount, Pcb.MaxPcbLoadingCount, Pcb.BlockSequenceMode, Pcb.BlockSkipUse);
	TRACE(_T("[PWR] Use MeasureHeight:%d Simultaneous Loading:%d\n"), Pcb.UseHeightMeasurement, Pcb.UseSimultaneousLoading);
	TRACE(_T("[PWR] Pusher Up%03d%% Down%03d%% SimulLoadType:%d UseLastPickReUse:%d\n"), Pcb.PusherRatioUp, Pcb.PusherRatioDown, Pcb.SimulLoadType, Pcb.UseLastPickReUse);
	TRACE(_T("[PWR] Use Skip Stopper Down On Pcb Load:%d\n"), Pcb.SkipStopperDownOnPcbLoadUse);
}

void CReadJobFile::SetOrigin(ORIGIN Origin) {
	m_Origin = Origin;
	TRACE(_T("[PWR] OriginXY(%.3f,%.3f)\n"), Origin.pt.x, Origin.pt.y);
}

void CReadJobFile::SetBlockOrigin(ORIGIN BlockOrigin, long BlockNo) {
	if (BlockNo > 0) {
		m_BlockOrigin[BlockNo - 1] = BlockOrigin;
		TRACE(_T("[PWR] Block(%03d) OriginXYR(%.3f,%.3f,%.3f) Use(%d) Group(%d)\n"), BlockNo, BlockOrigin.pt.x, BlockOrigin.pt.y, BlockOrigin.pt.r, BlockOrigin.Use, BlockOrigin.Group);
	}
}

void CReadJobFile::SetMark(FIDUCIAL FidMark) {
	m_Mark = FidMark;
	TRACE(_T("[PWR] Mark Use(%d,%d) No(%d,%d) XY1(%.3f,%.3f) XY2(%.3f,%.3f) LED1(%03d,%03d) LED2(%03d,%03d)\n"),
		FidMark.Use[0], FidMark.Use[1],
		FidMark.MarkNo[0], FidMark.MarkNo[1],
		FidMark.pt[0].x, FidMark.pt[0].y,
		FidMark.pt[1].x, FidMark.pt[1].y,
		FidMark.Led[0].Red, FidMark.Led[0].Blue,
		FidMark.Led[1].Red, FidMark.Led[1].Blue);
}

void CReadJobFile::SetBlockMark(FIDUCIAL FidMark, long BlockNo) {
	if (BlockNo > 0) {
		m_BlockMark[BlockNo - 1] = FidMark;
		TRACE(_T("[PWR] Block Mark(%d,%d) Use(%d,%d) No(%d,%d) XYXY1(%.3f,%.3f) XY2(%.3f,%.3f) LED1(%03d,%03d) LED2(%03d,%03d)\n"),
			BlockNo,
			FidMark.Use[0], FidMark.Use[1],
			FidMark.MarkNo[0], FidMark.MarkNo[1],
			FidMark.pt[0].x, FidMark.pt[0].y,
			FidMark.pt[1].x, FidMark.pt[1].y,
			FidMark.Led[0].Red, FidMark.Led[0].Blue,
			FidMark.Led[1].Red, FidMark.Led[1].Blue);
	}
}

void CReadJobFile::SetPick(PICK Pick, long FeederNo) {
	if (FeederNo > 0) {
		m_Pick[FeederNo - 1] = Pick;
		TRACE(_T("[PWR] Pick FeederNo(%d) Next(%d) Use(%d) Simul(%d) OffsetXYRZ(%.3f,%.3f,%.3f,%.3f)\n"),
			Pick.FeederNo, Pick.NextFeedNo, Pick.Use, Pick.UseSimultaneous, Pick.Offset.x, Pick.Offset.y, Pick.Offset.r, Pick.Offset.z);
	}
}

void CReadJobFile::SetPackage(PACKAGE Package, long PackageNo) {
	if (PackageNo > 0) {
		m_Package[PackageNo - 1] = Package;
		TRACE(_T("[PWR] Package(%d,%s) Length,Width,Height,Lead(%.3f,%.3f,%.3f,%.3f) Led(Top,Mid,Bot)(%d,%d,%d) Pick,Blow,Release(%04d,%04d,%04d) Speed(%03d%%,%03d%%,%03d%%) Retry(%d)\n"),
			PackageNo,
			Package.Name,
			Package.Length, Package.Width, Package.Height, Package.LeadHeight,
			Package.Led.Top, Package.Led.Mid, Package.Led.Bot,
			Package.PickDelay, Package.BlowDelay, Package.ReleaseDelay,
			(long)(Package.Ratio.xy * 100), (long)(Package.Ratio.r * 100), (long)(Package.Ratio.z * 100), Package.PickRetry);
		TRACE(_T("[PWR] TwoStepPick Use:%d Dist:%.3f Ratio:%03d%% TwoStepInsert Use:%d Dist:%.3f Ratio:%03d%% InsertZOffset:%.3f\n"),
			Package.TwoStepPick.Use, Package.TwoStepPick.Dist, (long)(Package.TwoStepPick.Ratio * 100),
			Package.TwoStepInsert.Use, Package.TwoStepInsert.Dist, (long)(Package.TwoStepInsert.Ratio * 100),
			Package.InsertZOffset);
		TRACE(_T("[PWR] Recog Angle:%.3f RecogHeight:%.3f EmptyStop:%d\n"), Package.RecogAngle, Package.RecogOffsetHeight, Package.PartEmptyStop);
		TRACE(_T("[PWR] LaserControl:%d CatchDelay:%d\n"), Package.LaserControl, Package.CatchDelay);

		TRACE(_T("[PWR] TwoStepInsertUp Use:%d Dist:%.3f Ratio:%03d%%\n"),
			Package.TwoStepInsertUp.Use, Package.TwoStepInsertUp.Dist, (long)(Package.TwoStepInsertUp.Ratio * 100));

		TRACE(_T("[PWR] PartTorque PickDown:%d,%.1f PickDown2nd:%d,%.1f InsertDown:%d,%.1f InsertDown2nd:%d,%.1f\n"),
			Package.PartTorqueLimit.PickDown.Use, Package.PartTorqueLimit.PickDown.TorqueLimit,
			Package.PartTorqueLimit.PickDown2nd.Use, Package.PartTorqueLimit.PickDown2nd.TorqueLimit,
			Package.PartTorqueLimit.InsertDown.Use, Package.PartTorqueLimit.InsertDown.TorqueLimit,
			Package.PartTorqueLimit.InsertDown2nd.Use, Package.PartTorqueLimit.InsertDown2nd.TorqueLimit);

		TRACE(_T("[PWR] TurnUnit Type:%d Loc:%d PickHead:%d PickNozzle:%d PutXYRZ:%.3f %.3f %.3f %.3f TakeXYRZ:%.3f %.3f %.3f %.3f\n"),
			Package.TurnUnt.Type, Package.TurnUnt.Location, Package.TurnUnt.HeadNoPick, Package.TurnUnt.NozzleNoPick,
			Package.TurnUnt.PtTray.x, Package.TurnUnt.PtTray.y, Package.TurnUnt.PtTray.r, Package.TurnUnt.PtTray.z,
			Package.TurnUnt.PtPocket.x, Package.TurnUnt.PtPocket.y, Package.TurnUnt.PtPocket.r, Package.TurnUnt.PtPocket.z);
	}
}

long CReadJobFile::SetInsert(INSERT Insert, long InsertNo) {
	long Err = NO_ERR;
	if (InsertNo > 0) {
		if (Insert.PickOrder == 0) {
			Err = INVALID_PICKORDER(InsertNo);
			TRACE(_T("[PWR] Err(%d) Insert(%d) index(%d) Step(%d) Use(%d) PickOrder(%d)\n"),
				Err, InsertNo, Insert.index, Insert.Step, Insert.Use, Insert.PickOrder);
		}
		else if (Insert.InsertOrder == 0) {
			Err = INVALID_INSERTORDER(InsertNo);
			TRACE(_T("[PWR] Err(%d) Insert(%d) index(%d) Step(%d) Use(%d) InsertOrder(%d)\n"),
				Err, InsertNo, Insert.index, Insert.Step, Insert.Use, Insert.InsertOrder);
		}
		else {
			m_Insert[InsertNo - 1] = Insert;
			m_Insert[InsertNo - 1].pt.z = GetInsertByZ(FRONT_GANTRY);
			TRACE(_T("[PWR] Insert(%d) index(%d) Step(%d) Use(%d) FeederNo(%03d) PickOrder(%d) InsertOrder(%d)\n"),
				InsertNo, Insert.index, Insert.Step, Insert.Use, Insert.FeederNo, Insert.PickOrder, Insert.InsertOrder);
			TRACE(_T("[PWR] HeadNo(%d) XYRZ(%.3f,%.3f,%.3f,%.3f) BlockNo:%03d NozzleNo:%d RecogTable:%d\n"),
				Insert.HeadNo, Insert.pt.x, Insert.pt.y, Insert.pt.r, Insert.pt.z, Insert.BlockNo, Insert.NozzleNo, Insert.RecogTable);
		}
	}
	return Err;
}

long CReadJobFile::SetMeasureHeight(MEASUREHEIGHT inspect) {
	long Err = NO_ERR;
	long order = inspect.Order;
	if (order > 0) {
		m_MeasureHeight[order - 1] = inspect;

		TRACE(_T("[PWR] SetMeasureHeight Order:%d XY:%.3f,%.3f Tol:%.3f Use:%d Method:%d Group:%d Gantry:%d height:%.3f InsertNo:%d\n"), inspect.Order, inspect.pt.x, inspect.pt.y, inspect.Tolerance, inspect.Use, inspect.Method, inspect.GroupNo,
			inspect.GantryNo, inspect.pt.t, inspect.InsertNo);
	}
	return Err;
}



void CReadJobFile::SetFeeder(FEEDER Feeder, long FeederNo) {
	if (FeederNo > 0) {
		m_Feeder[FeederNo - 1] = Feeder;
		TRACE(_T("[PWR] Feeder No(%d) PackageName(%s) Type(%d) TimeOut(%d) IO(%d,%d,%d) IOWaitTime(%d) TrayName(%s) Max(%d) Now(%d) ReadyIOType(%d) Level(%d,%d) Pallet(%d) StfSpeed(%d)\n"),
			Feeder.No, Feeder.PackageName, Feeder.Type,
			Feeder.TimeOut, Feeder.ReadyIONo, Feeder.ReleaseIONo, Feeder.ReadyIOType, Feeder.ReadyIOWaitTime,
			Feeder.TrayName, Feeder.TrayMaxPocket, Feeder.TrayNowPocket, Feeder.ReadyIOType,
			Feeder.PickLevel.BeforeLevel, Feeder.PickLevel.AfterLevel, Feeder.PalletNo, Feeder.SpeedPTFSS24DL);

		if (GetUseSingleTrayFeeder() == true && Feeder.Type == TYPE_SINGLE_TRAY_FEEDER) {
			if (m_Pick[Feeder.No - 1].Use == 1)//SetPick이 SetFeeder보다 먼저 완료되기 때문에 여기에서 m_Pick을 참조해도 괜찮다.
			{
				SingleTrayFeeder::GetInstance().SetUse(true);
			}
		}
	}
}

void CReadJobFile::SetRetryLed(RETRY_LED RetryLed, long PackageNo) {
	if (PackageNo > 0) {
		//RETRY_LED RetryLedLocal;
		//RetryLedLocal.MaxRetry = RetryLed.MaxRetry;
		//RetryLedLocal.PackageName.Format(_T("%s"), (LPCTSTR)(RetryLed.PackageName));
		//for (long index = 0; index < RetryLedLocal.MaxRetry; ++index)
		//{
		//	RetryLedLocal.Led[index].Top = RetryLed.Led[index].Top;
		//	RetryLedLocal.Led[index].Mid = RetryLed.Led[index].Mid;
		//	RetryLedLocal.Led[index].Bot = RetryLed.Led[index].Bot;
		//}


		m_RetryLed[PackageNo - 1] = RetryLed;
		TRACE(_T("[PWR] Retry Pacakge(%s) Retry(%d) LED(%d,%d,%d)(%d,%d,%d)(%d,%d,%d)(%d,%d,%d)(%d,%d,%d)\n"),
			m_RetryLed[PackageNo - 1].PackageName, m_RetryLed[PackageNo - 1].MaxRetry,
			m_RetryLed[PackageNo - 1].Led[0].Top, m_RetryLed[PackageNo - 1].Led[0].Mid, m_RetryLed[PackageNo - 1].Led[0].Bot,
			m_RetryLed[PackageNo - 1].Led[1].Top, m_RetryLed[PackageNo - 1].Led[1].Mid, m_RetryLed[PackageNo - 1].Led[1].Bot,
			m_RetryLed[PackageNo - 1].Led[2].Top, m_RetryLed[PackageNo - 1].Led[2].Mid, m_RetryLed[PackageNo - 1].Led[2].Bot,
			m_RetryLed[PackageNo - 1].Led[3].Top, m_RetryLed[PackageNo - 1].Led[3].Mid, m_RetryLed[PackageNo - 1].Led[3].Bot,
			m_RetryLed[PackageNo - 1].Led[4].Top, m_RetryLed[PackageNo - 1].Led[4].Mid, m_RetryLed[PackageNo - 1].Led[4].Bot);
	}
}

void CReadJobFile::SetNozzle(NOZZLE Nozzle, long NozzleNo) {
	if (NozzleNo > 0) {
		m_Nozzle[NozzleNo - 1] = Nozzle;
		TRACE(_T("[PWR] Nozzle No,Type(%d,%d) Tip,Pusher,%.3f,%.3f Empty,Diff,Exist,Diff(%d,%d,%d,%d)\n"),
			Nozzle.No, Nozzle.Type,
			Nozzle.TipHeight, Nozzle.PusherHeight,
			Nozzle.Empty, Nozzle.EmptyDiff, Nozzle.Exist, Nozzle.ExistDiff);
	}
}

void CReadJobFile::SetDiscard(DISCARD Discard, long FeederNo) {
	if (FeederNo > 0) {
		m_Discard[FeederNo - 1] = Discard;
		TRACE(_T("[PWR] Discard FeederNo(%04d) Mode(%d) XY(%.3f,%.3f)\n"), Discard.FeederNo,
			Discard.Mode, Discard.pt.x, Discard.pt.y);
	}
}

void CReadJobFile::SetStandby(STANDBY Standby) {
	m_Standby = Standby;
	TRACE(_T("[PWR] Standby XYRZ(%.3f,%.3f,%.3f,%.3f)\n"), m_Standby.pt.x, m_Standby.pt.y, m_Standby.pt.r, m_Standby.pt.z);
}

void CReadJobFile::SetPickupZStandBy(double PickupZStandby) {
	m_PickupZStandby = PickupZStandby;
	TRACE(_T("[PWR] PickupZStandby (%.3f)\n"), m_PickupZStandby);
}

void CReadJobFile::SetTray(TRAY_INFO Tray, long FeederNo) {
	if (FeederNo > 0) {
		m_Tray[FeederNo - 1] = Tray;
		TRACE(_T("[PWR] Tray Name(%s)\n"), Tray.Name, Tray.MaxPocket);
		for (long Count = 0; Count < Tray.MaxPocket; ++Count) {
			TRACE(_T("[PWR] Tray Count(%03d) X,Y,%.3f,%.3f\n"), Count + 1, Tray.pt[Count].x, Tray.pt[Count].y);
		}
	}
}

long CReadJobFile::SetAvoidMotion(long InsertNo, long Order, long Use, Point_XYRZ xyrz, long timing) {
	long Err = NO_ERR;
	if (InsertNo > 0) {
		m_AvoidMotion[InsertNo - 1].insertNo = InsertNo;
		if (Order > 0) {
			m_AvoidMotion[InsertNo - 1].Order[Order - 1] = Order;
			m_AvoidMotion[InsertNo - 1].Use[Order - 1] = Use;
			m_AvoidMotion[InsertNo - 1].pt[Order - 1].x = xyrz.x;
			m_AvoidMotion[InsertNo - 1].pt[Order - 1].y = xyrz.y;
			m_AvoidMotion[InsertNo - 1].pt[Order - 1].r = xyrz.r;
			m_AvoidMotion[InsertNo - 1].Height[Order - 1] = xyrz.z;
			m_AvoidMotion[InsertNo - 1].Count++;
			m_AvoidMotion[InsertNo - 1].Count = 0;
			for (int i = 0; i < MAX_AVOID_COUNT; i++) {
				if (m_AvoidMotion[InsertNo - 1].Use[i] == YES_USE) {
					m_AvoidMotion[InsertNo - 1].Count++;
				}
			}
			m_AvoidMotion[InsertNo - 1].Timing[Order - 1] = timing;
			if (Use == YES_USE) {
				TRACE(_T("[PWR] Avoid(%03d) Order:%d Use:%d XYRH,%.3f,%.3f,%.3f,%.3f Count:%d Timing:%d\n"),
					InsertNo, Order, Use, xyrz.x, xyrz.y, xyrz.r, xyrz.z, m_AvoidMotion[InsertNo - 1].Count, timing);
			}
		}
	}
	return Err;
}

void CReadJobFile::SetPartDrop(PART_DROP data) {
	m_PartDrop = data;
	TRACE(_T("[PWR] SetPartDrop Use:%d Led:%d,%d,%d)\n"), m_PartDrop.Use, m_PartDrop.led.Top, m_PartDrop.led.Mid, m_PartDrop.led.Bot);

}

PART_DROP CReadJobFile::GetPartDrop() {
	return m_PartDrop;
}

PRODUCTION CReadJobFile::GetProduction() {
	PRODUCTION ProdInfo;
	ProdInfo = m_Production;
	return ProdInfo;
}

PCB CReadJobFile::GetPcb() {
	PCB PcbInfo;
	PcbInfo = m_Pcb;
	return PcbInfo;
}

ORIGIN CReadJobFile::GetOrigin() {
	ORIGIN Origin;
	Origin = m_Origin;
	return Origin;
}

ORIGIN CReadJobFile::GetBlockOrigin(long BlockNo) {
	ORIGIN BlockOrigin;
	ZeroMemory(&BlockOrigin, sizeof(BlockOrigin));
	if (BlockNo > 0 && BlockNo <= MAXBLOCKNO) {
		BlockOrigin = m_BlockOrigin[BlockNo - 1];
	}
	return BlockOrigin;
}

FIDUCIAL CReadJobFile::GetMark() {
	FIDUCIAL MarkData;
	MarkData = m_Mark;
	return MarkData;
}

FIDUCIAL CReadJobFile::GetBlockMark(long BlockNo) {
	FIDUCIAL BlockMark;
	ZeroMemory(&BlockMark, sizeof(BlockMark));
	if (BlockNo > 0 && BlockNo <= MAXBLOCKNO) {
		BlockMark = m_BlockMark[BlockNo - 1];
	}
	return BlockMark;
}

PICK CReadJobFile::GetPick(long FeederNo) {
	PICK Pick;
	Pick.FeederNo = 0;
	Pick.NextFeedNo = 0;
	Pick.Use = 0;
	Pick.UseSimultaneous = 0;
	Pick.Offset.x = Pick.Offset.y = Pick.Offset.r = Pick.Offset.z = 0.0;
	if (FeederNo > 0 && FeederNo <= MAXFEEDERNO) {
		Pick = m_Pick[FeederNo - 1];
	}
	return Pick;
}

PACKAGE CReadJobFile::GetPackage(long PackageNo) {
	PACKAGE Package;
	Package.Name.Format(_T("PwrPackage%03d"), PackageNo + 1);
	Package.Length = 10.0;
	Package.Width = 10.0;
	Package.Height = 10.0;
	Package.LeadHeight = 3.0;
	ZeroMemory(&Package.Led, sizeof(Package.Led));
	//Package.NozzleNo = 0;
	Package.PickDelay = TIME100MS;
	Package.BlowDelay = TIME100MS;
	Package.ReleaseDelay = TIME100MS;
	Package.Ratio.xy = Package.Ratio.r = Package.Ratio.z = 0;
	Package.PickRetry = 0;
	Package.RecogAngle = 0.0;
	Package.RecogOffsetHeight = 0.0;
	if (PackageNo > 0 && PackageNo <= MAXPACKAGENO) {
		Package = m_Package[PackageNo - 1];
	}
	return Package;
}

//INSERT CReadJobFile::GetInsert(long InsertNo)
//{
//	INSERT Insert;
//	Insert.index = 0;
//	Insert.Step = 0;
//	Insert.Use = 0;
//	Insert.FeederNo = 0;
//	Insert.PickOrder = 0;
//	Insert.InsertOrder = 0;
//	Insert.HeadNo = 0;
//	Insert.pt.x = Insert.pt.y = Insert.pt.r = Insert.pt.z = 0.0;
//	Insert.BlockNo = 0;
//	Insert.NozzleNo = 0;
//	Insert.RecogTable = FRONT_GANTRY;
//	if (InsertNo > 0 && InsertNo <= MAXINSERTNO)
//	{
//		Insert = m_Insert[InsertNo - 1];
//	}
//	return Insert;
//}

FEEDER CReadJobFile::GetFeeder(long FeederNo) {
	FEEDER Feeder;
	Feeder.PackageName.Format(_T("PwrPackage%03d"), FeederNo + 1);
	Feeder.No = 0;
	Feeder.Type = 0;
	Feeder.TimeOut = TIME5000MS;
	Feeder.ReadyIONo = 0;
	Feeder.ReleaseIONo = 0;
	Feeder.ReadyIOWaitTime = TIME500MS;
	if (FeederNo > 0 && FeederNo <= MAXFEEDERNO) {
		Feeder = m_Feeder[FeederNo - 1];
	}
	return Feeder;
}

MEASUREHEIGHT CReadJobFile::GetMeasureHeight(long order) {
	long Err = NO_ERR;

	MEASUREHEIGHT temp;

	temp.Use = 0;

	if (order >= 0 && order < MAXINSERTNO) {
		temp = m_MeasureHeight[order];
	}

	return temp;
}

RETRY_LED CReadJobFile::GetRetryLed(long PackageNo) {
	RETRY_LED RetryLed;
	RetryLed.PackageName.Format(_T("PwrPackage%03d"), PackageNo + 1);
	RetryLed.MaxRetry = 0;
	RetryLed.Led[0].Top = RetryLed.Led[0].Mid = RetryLed.Led[0].Bot = 0;
	RetryLed.Led[1].Top = RetryLed.Led[1].Mid = RetryLed.Led[1].Bot = 0;
	RetryLed.Led[2].Top = RetryLed.Led[2].Mid = RetryLed.Led[2].Bot = 0;
	RetryLed.Led[3].Top = RetryLed.Led[3].Mid = RetryLed.Led[3].Bot = 0;
	RetryLed.Led[4].Top = RetryLed.Led[4].Mid = RetryLed.Led[4].Bot = 0;
	if (PackageNo > 0 && PackageNo <= MAXPACKAGENO) {
		RetryLed = m_RetryLed[PackageNo - 1];
	}
	return RetryLed;
}

NOZZLE CReadJobFile::GetNozzle(long NozzleNo) {
	NOZZLE Nozzle;
	ZeroMemory(&Nozzle, sizeof(Nozzle));
	if (NozzleNo > 0 && NozzleNo <= MAXNOZZLENO) {
		Nozzle = m_Nozzle[NozzleNo - 1];
	}
	return Nozzle;
}

DISCARD CReadJobFile::GetDiscard(long FeederNo) {
	DISCARD Discard;
	ZeroMemory(&Discard, sizeof(Discard));
	if (FeederNo > 0 && FeederNo <= MAXFEEDERNO) {
		Discard = m_Discard[FeederNo - 1];
	}
	return Discard;
}

STANDBY CReadJobFile::GetStandyBy() {
	STANDBY StandBy;
	ZeroMemory(&StandBy, sizeof(StandBy));
	StandBy = m_Standby;
	//TRACE(_T("[PWR] StandBy XYRZ(%.3f,%.3f,%.3f,%.3f)\n"), StandBy.pt.x, StandBy.pt.y, StandBy.pt.r, StandBy.pt.z);
	return StandBy;
}

double CReadJobFile::GetPickupZStandBy() {
	double PickupZStandBy = 0.0;
	PickupZStandBy = m_PickupZStandby;
	TRACE(_T("[PWR] PickupZStandBy (%.3f)\n"), PickupZStandBy);
	return PickupZStandBy;
}

long CReadJobFile::CheckJobFileValid() {
	long Err = NO_ERR, Use = 0, PackageNo = 0, PackageIndex = 0, TrayNo = 0, TrayIndex = 0;
	CString PackageName, TrayName;
	long FeederType = 0;

	TRACE(_T("[PWR] CheckJobFileValid Start\n"));
	for (long FeederNo = 0; FeederNo < MAXFEEDERNO; ++FeederNo) {
		Use = gcReadJobFile->GetPick(FeederNo + 1).Use;
		if (Use == 0) {
			continue;
		}
		PackageName = gcReadJobFile->GetFeeder(FeederNo + 1).PackageName;
		TRACE(_T("[PWR] CheckJobFileValid Fd:%d PackageName:%s Start Find\n"), FeederNo + 1, PackageName);
		for (PackageNo = 0; PackageNo < MAXPACKAGENO; ++PackageNo) {
			if (PackageName.CompareNoCase(gcReadJobFile->GetPackage(PackageNo).Name) == 0) {
				PackageIndex = PackageNo;
				TRACE(_T("[PWR] CheckJobFileValid Fd:%d PackageName:%s Found Index(%d)\n"), FeederNo + 1, PackageName, PackageIndex);
				break;
			}
		}
		if (PackageNo == MAXPACKAGENO) {
			return INVALID_PACKAGENAME(FeederNo + 1);
		}

		FeederType = gcReadJobFile->GetFeeder(FeederNo + 1).Type;
		if (IsTrayTypeFeeder(FeederType) == true || IsLabelTypeFeeder(FeederType) == true) // Tray
		{
			TrayName = gcReadJobFile->GetFeeder(FeederNo + 1).TrayName;
			TRACE(_T("[PWR] CheckJobFileValid Fd:%d TrayName:%s Start Find\n"), FeederNo + 1, TrayName);
			for (TrayNo = 0; TrayNo < MAXTRAYNO; ++TrayNo) {
				if (TrayName.CompareNoCase(gcReadJobFile->GetTray(TrayNo).Name) == 0) {
					TrayIndex = TrayNo;
					TRACE(_T("[PWR] CheckJobFileValid Fd:%d TrayName:%s Found Index(%d)\n"), FeederNo + 1, TrayName, TrayIndex);
					break;
				}
			}
			if (TrayNo == MAXPACKAGENO) {
				return INVALID_TRAYNAME(FeederNo + 1);
			}
		}

	}

	for (long FeederNo = 1; FeederNo <= MAXFEEDERNO; ++FeederNo) {
		if (GetPick(FeederNo).Use == 0) {
			continue;
		}

		bool feederFind = false;

		for (long InsertNo = 1; InsertNo <= MAXINSERTNO; InsertNo++) {
			if (GetInsertInfo(InsertNo).Use == 0) {
				continue;
			}

			if (GetInsertInfo(InsertNo).FeederNo == FeederNo) {
				feederFind = true;
				break;
			}

			std::deque<long> FeederList = GetNextFeederList(GetInsertInfo(InsertNo).FeederNo);
			std::deque<long>::iterator it;

			it = find(FeederList.begin(), FeederList.end(), FeederNo);

			if (it != FeederList.end()) {
				feederFind = true;
				break;
			}

		}

		if (feederFind == false) {
			TRACE(_T("[PWR] CheckJobFileValid Unused Feeder:%d\n"), FeederNo);

			PICK temp = GetPick(FeederNo);
			temp.Use = 0;
			SetPick(temp, FeederNo);
		}
	}

	//동일한 x y 좌표의 origin이 여러개 있으면 안된다. -> 수정된 ReadInsertFromOrigin 함수 동작 때문에.
	std::deque<ORIGIN> blockOrigins = std::deque<ORIGIN>();
	for (int i = 1; i <= GetPcb().MaxBlockCount; i++) {
		const ORIGIN blockOrigin = GetBlockOrigin(i);
		for (int j = 0; j < blockOrigins.size(); j++) {
			if (blockOrigin.pt.x == blockOrigins.at(j).pt.x && blockOrigin.pt.y == blockOrigins.at(j).pt.y) {
				TRACE_FILE_FUNC_LINE_"Multiple block origins with the same x and y coordinates are not allowed.");
				Err = ERR_IDENTICAL_XY_BLOCK_ORIGIN_FOUND;
				Err = SendAlarm(Err, L"Multiple block origins with the same x and y coordinates are not allowed.");
				break;
			}
			continue;
		}
		if (Err != NO_ERR) {
			break;
		}
		blockOrigins.push_back(blockOrigin);
		continue;
	}

	TRACE(_T("[PWR] CheckJobFileValid End Err:%d\n"), Err);
	return Err;
}

long CReadJobFile::AddBlockSequence() {
	long Err = NO_ERR;
	const PCB Pcb = GetPcb();//GetPcb();
	const int totalBlockCount = Pcb.MaxBlockCount;

	if (Pcb.UseBlockType == PCB_SINGLE)//기존방식인 PCB_SINGLE 블록타입이면 할게없다.
	{
		TRACE_FILE_FUNC_LINE_"early return due to (Pcb.UseBlockType == PCB_SINGLE).");
		return Err;
	}
	if (totalBlockCount < 2)//총 블록 개수가 2개미만이면 할게없다.
	{
		TRACE_FILE_FUNC_LINE_"early return due to 'totalBlockCount < 2'.");
		return Err;
	}
	if (Pcb.BlockSequenceMode != BLOCK_SEQ_PATTERN && Pcb.BlockSequenceMode != BLOCK_SEQ_STEP)//패턴이랑 스텝일 때만 동작.
	{
		TRACE_FILE_FUNC_LINE_"early return due to (Pcb.BlockSequenceMode != BLOCK_SEQ_PATTERN && Pcb.BlockSequenceMode != BLOCK_SEQ_STEP).");
		return Err;
	}

	const int totalInsertCount = GetProduction().TotalInsertCount;
	if (totalInsertCount < 1) {
		TRACE_FILE_FUNC_LINE_"early return due to 'totalInsertCount < 1'");
		return Err;//NO_ERR
	}

	CString temp;
	temp.Format(L"starts. before add, existing totalInsertCount : %d, totalBlockCount : %d", totalInsertCount, totalBlockCount);
	TRACE_FILE_FUNC_LINE_(CStringA)temp);

	if (MAXINSERTNO < Pcb.MaxBlockCount * totalInsertCount)//?
	{
		Err = ERR_TOTAL_INSERT_COUNT_INCLUDING_BLOCK_OVER_LIMIT;
		temp.Format(L"[blockCount] * [totalInsertCount] is over MAXINSERTNO(%d)", MAXINSERTNO);
		Err = SendAlarm(Err, temp);
		return Err;
	}

	std::deque<INSERT_INFO> _existingInsertInfoDeque = std::deque<INSERT_INFO>();//기존의 모든 삽입설정 정보 저장.
	for (int i = 1; i <= totalInsertCount; i++)//일단 기존 데이터 저장.
	{
		_existingInsertInfoDeque.push_back(GetInsertInfo(i));
	}
	const std::deque<INSERT_INFO>& existingInsertInfoDeque = _existingInsertInfoDeque;

	std::deque<AVOIDMOTION> existingAvoidMotionDeque = std::deque<AVOIDMOTION>();//기존의 모든 AVOIDMOTION 설정 정보 저장. 데크 사이즈는 삽입설정 행의 개수와 동일하다. (주의) -> 그래서 사실 개수 초과 검사할 필요 없음.
	for (int i = 0; i < existingInsertInfoDeque.size(); i++) {
		//existingAvoidMotionDeque.push_back(GetAvoidMotion(existingInsertInfoDeque.at(i).index));
		const AVOIDMOTION avoidMotion = GetAvoidMotion(i);
		existingAvoidMotionDeque.push_back(avoidMotion);
		temp.Format(L"existingInsertInfoDeque.index : %d, count : %d, insertNo : %d, locateID : %s", existingInsertInfoDeque.at(i).index, avoidMotion.Count, avoidMotion.insertNo, (LPCTSTR)avoidMotion.LocateID);
		//TRACE_FILE_FUNC_LINE_(CStringA)temp);//꼭 필요해?
	}

	//AVOID 설정 정보 개수 초과 검사. -> 삽입설정 개수와 같아서 검사할 필요가 없다.

	//#. 기존의 모든 부품누름 정보 저장. 
	std::deque<PART_PRESS> existingPartPressDeque = std::deque<PART_PRESS>();//기존의 모든 PART_PRESS 설정 정보 저장. -> 부품 누름 정보 저장하는 방식이 다른것들하고 조금 달라서 이거 따로 저장하는 동작 구성해야함.
	for (int i = 1; i <= MAXINSERTNO; i++) {
		const PART_PRESS partPress = GetPartPress(i);
		if (partPress.LocationID.IsEmpty() == true) {
			break;//아예 설정안된거면 그냥 거기서 빠져나와도 괜찮다.
		}
		existingPartPressDeque.push_back(partPress);
		temp.Format(L"pushingback into existingPartPressDeque partPress.InsertNo : %d, partPress.Order : %d, partPress.pt.xyrz : (%.3f %.3f %.3f %.3f)", partPress.InsertNo, partPress.Order, partPress.pt.x, partPress.pt.y, partPress.pt.r, partPress.pt.z);
		//TRACE_FILE_FUNC_LINE_(CStringA)temp);//꼭 필요해?
	}

	//PART_PRESS 설정 개수 초과 검사.
	if (MAXINSERTNO < Pcb.MaxBlockCount * existingPartPressDeque.size()) {
		Err = ERR_TOTAL_INSERT_COUNT_INCLUDING_BLOCK_OVER_LIMIT;
		temp.Format(L"[blockCount] * [existingPartPressDeque.size()] is over MAXINSERTNO(%d)", MAXINSERTNO);
		Err = SendAlarm(Err, temp);
		return Err;
	}

	//#. 기존 모든 높이검사 정보 저장. (쓰는것만저장..)->밖으로뺀다.
	std::deque<MEASUREHEIGHT> existingMeasureHeightDeque = std::deque<MEASUREHEIGHT>();//기존의 모든 MEASUREHEIGHT 설정 정보 저장.
	for (int i = 0; i < MAXINSERTNO; i++) {
		const MEASUREHEIGHT measureHeight = GetMeasureHeight(i);
		if (measureHeight.Use == YES_USE) {
			existingMeasureHeightDeque.push_back(measureHeight);
		}
	}

	//MEASUREHEIGHT 설정 개수 초과 검사
	if (MAXINSERTNO < Pcb.MaxBlockCount * existingMeasureHeightDeque.size()) {
		Err = ERR_TOTAL_INSERT_COUNT_INCLUDING_BLOCK_OVER_LIMIT;
		temp.Format(L"[blockCount] * [existingMeasureHeightDeque.size()] is over MAXINSERTNO(%d)", MAXINSERTNO);
		Err = SendAlarm(Err, temp);
		return Err;
	}

	//기존의 모든 클린칭 설정 정보 저장.
	std::deque<ClinchingData> existingClinchingDataDeque = m_Clinching;

	//클린칭 블록개수 복사 시 MEASUREHEIGHT 설정 개수 초과 검사 -> 애초에 데크이기 때문에 상관이 없다!
	;

	addInsertSequence(existingInsertInfoDeque);
	addAvoidSequence(existingInsertInfoDeque, existingAvoidMotionDeque);//avoid 개수는 삽입설정 행의 개수와 동일

	addPartPressSequence(existingInsertInfoDeque, existingPartPressDeque);//partpress 개수는 삽입설정 개수와 별개
	addHeightMeasureSequence(existingInsertInfoDeque, existingMeasureHeightDeque);//heightMeasure 개수는..

	addClinchingSequence(existingInsertInfoDeque, existingClinchingDataDeque);

	//#. 끝.
	TRACE_FILE_FUNC_LINE_"returns.");
	return Err;//NO_ERR
}

void CReadJobFile::setRollerConveyorData(RollerConveyorData data) {
	m_rollerData.Use = data.Use; // RollerForceLimit
	m_rollerData.RollerForceLimit = data.RollerForceLimit;
	TRACE(_T("[PWR] setRollerConveyorData Use:%d, RollerForceLimit:%.3f\n"), data.Use, data.RollerForceLimit);
}

RollerConveyorData CReadJobFile::getRollerConveyorData() {
	RollerConveyorData Data;
	Data = m_rollerData;
	TRACE(_T("[PWR] RollerConveyorData Use:%d, ForcePlusLimit:%.3f,\n"), Data.Use, Data.RollerForceLimit);
	return Data;
}

int CReadJobFile::addInsertSequence(const std::deque<INSERT_INFO>& existingInsertInfoDeque) {
	TRACE_FILE_FUNC_LINE_"starts.");

	int stepNo = -1;//getNextStepDeque 전용.

	int setInsertIndex = 1;//SetInsertInfo 전용. 당연히 1번부터 사용.

	if (GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP)//스텝모드일때? -> 패턴일때 한스텝짜리 복사하는걸 기존 전체 삽입설정 가지고 복사하면 돼. 함수 안에서 약간의 코드중복..
	{
		for (int i = 1; i <= GetPcb().MaxBlockCount; i++)//i = 1, 2, .., MaxBlockCount
		{
			const int addStepNo = ((existingInsertInfoDeque.back().Step) - (existingInsertInfoDeque.front().Step) + 1) * (i - 1);//BLOCK_SEQ_STEP일때 step 번호에 얼마나 더해야할지. 기존 의 스텝 개수 ex) 기존에 2 3 5 스텝으로 해놨으면 매 블록마다 [4]를 더해야한다 (5 - 2 + 1 = [4])
			const int blockNo = i;//1, 2, .., MaxBlockCount
			for (int j = 0; j < existingInsertInfoDeque.size(); j++) {
				INSERT_INFO insertInfo = existingInsertInfoDeque.at(j);
				insertInfo.BlockNo = blockNo;
				insertInfo.Step += addStepNo;
				//insertInfo.index = setInsertIndex;
				insertInfo.LocationID.AppendFormat(L"[Block%02d]", blockNo);
				SetInsertInfo(insertInfo, setInsertIndex);
				setInsertIndex++;
			}
		}
		goto SET_PRODUCTION;
	}

	int setStepNo = existingInsertInfoDeque.at(0).Step;//SetInsertInfo 전용. 기존 삽입설정에서 쓰는 스텝번호부터 사용.

	while (true) {
		//#. 한스텝짜리 삽입설정 데크 구하기.
		std::deque<INSERT_INFO> stepInsertInfoDeque = std::deque<INSERT_INFO>();
		stepNo = getNextStepDeque(existingInsertInfoDeque, stepInsertInfoDeque, stepNo);
		if (stepNo == -1 && stepInsertInfoDeque.empty() == true) {
			//TRACE_FILE_FUNC_LINE_"break by (stepNo == -1 && stepInsertInfoDeque.empty() == true).");
			break;
		}

		//#. 해당 데크 가지고 복사.
		for (int i = 1; i <= GetPcb().MaxBlockCount; i++)//i = 1, 2, .., MaxBlockCount
		{
			const int blockNo = i;//1, 2, .., MaxBlockCount
			for (int j = 0; j < stepInsertInfoDeque.size(); j++) {
				INSERT_INFO insertInfo = stepInsertInfoDeque.at(j);
				insertInfo.BlockNo = blockNo;
				insertInfo.Step = setStepNo;
				//insertInfo.index = setInsertIndex;
				insertInfo.LocationID.AppendFormat(L"[Block%02d]", blockNo);
				SetInsertInfo(insertInfo, setInsertIndex);
				setInsertIndex++;
			}
			setStepNo++;
		}
	}//while(true)

//스텝모드에서 바로 여기로 건너뛰기용.
SET_PRODUCTION:
	//#. SetProduction (TotalInsertCount, UseInsertCount 갱신)
	setInsertIndex--;//마지막에 1 더하기 때문에 그거 빼야지 실제 총 삽입 포인트 개수다.
	PRODUCTION production = GetProduction();
	production.TotalInsertCount = setInsertIndex;
	production.UseInsertCount *= GetPcb().MaxBlockCount;//UseInsertCount 아무도 쓰지는 않지만 그래도 로그가 제대로 나와야하니까 간단하게 블록개수만큼 곱하기만 한다.
	SetProduction(production);

	TRACE_FILE_FUNC_LINE_"returns.");
	return 0;
}

int CReadJobFile::addAvoidSequence(const std::deque<INSERT_INFO>& existingInsertInfoDeque, const std::deque<AVOIDMOTION>& existingAvoidMotionDeque) {
	TRACE_FILE_FUNC_LINE_"starts.");
	int stepNo = -1;
	int insertIndex = 1;

	if (GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP)//스텝모드일때? -> 패턴일때 한스텝짜리 복사하는걸 기존 전체 삽입설정 가지고 복사하면 돼. 약간의 코드중복..
	{
		for (int k = 1; k <= GetPcb().MaxBlockCount; k++) {
			for (int i = 0; i < existingAvoidMotionDeque.size(); i++) {
				AVOIDMOTION avoidMotionToCopy = existingAvoidMotionDeque.at(i);
				avoidMotionToCopy.insertNo = insertIndex;
				for (int j = 0; j < MAX_AVOID_COUNT; j++) {
					SetAvoidMotion(avoidMotionToCopy.insertNo, avoidMotionToCopy.Order[j], avoidMotionToCopy.Use[j], Point_XYRZ{ avoidMotionToCopy.pt[j].x, avoidMotionToCopy.pt[j].y, avoidMotionToCopy.pt[j].r, avoidMotionToCopy.Height[j] }, avoidMotionToCopy.Timing[j]);
				}
				insertIndex++;
			}
		}
		TRACE_FILE_FUNC_LINE_"returns.");
		return 0;
	}//if (GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP)

	while (true) {
		//#. 기존 삽입설정에서 스텝별로 나누기.
		std::deque<INSERT_INFO> stepInsertInfoDeque = std::deque<INSERT_INFO>();
		stepNo = getNextStepDeque(existingInsertInfoDeque, stepInsertInfoDeque, stepNo);
		if (stepNo == -1 && stepInsertInfoDeque.empty() == true) {
			//TRACE_FILE_FUNC_LINE_"break due to (stepNo == -1 && stepInsertInfoDeque.empty() == true).");
			break;
		}

		//#. 스텝별 회피설정 구하기. : GetAvoidMotion 대신에 기존 저장한 데크에서 가져오려면 어떻게해? -> 그냥 .at(index-1) 하면 해결.
		std::deque<AVOIDMOTION> stepAvoidMotionDeque;
		for (int i = 0; i < stepInsertInfoDeque.size(); i++) {
			stepAvoidMotionDeque.push_back(existingAvoidMotionDeque.at(i));
		}

		//#. 스텝별 삽입설정 + 스텝별 회피설정 가지고 복사. + LocateID [Block00] 붙이기 추가
		for (int k = 1; k <= GetPcb().MaxBlockCount; k++) {
			for (int i = 0; i < stepAvoidMotionDeque.size(); i++) {
				AVOIDMOTION avoidMotionToCopy = stepAvoidMotionDeque.at(i);
				avoidMotionToCopy.insertNo = insertIndex;
				avoidMotionToCopy.LocateID.AppendFormat(L"[Block%02d]", k);//사실 여기서 하면 안되고 Insert 개수 늘릴때 거기서 한번에 해야되는데 이거 어쩔 수 없어보인다. 서로 맞춰야할듯. 위험하지만..
				for (int j = 0; j < MAX_AVOID_COUNT; j++) {
					//if (j < avoidMotionToCopy.Count)//기존 count 개수만큼만 다시 set. 안그러면 10줄씩 로그가 너무 많아서.. -> Use 가 YES_USE일때만 로그 출력하게 해서 해결.
					{
						SetAvoidMotion(avoidMotionToCopy.insertNo, avoidMotionToCopy.Order[j], avoidMotionToCopy.Use[j], Point_XYRZ{ avoidMotionToCopy.pt[j].x, avoidMotionToCopy.pt[j].y, avoidMotionToCopy.pt[j].r, avoidMotionToCopy.Height[j] }, avoidMotionToCopy.Timing[j]);
						//잠재적 문제 의심 : 쓰는 부분만 Set하면 블록이 늘어나면서 앞에 Avoid 안해야되는 부분에 대해서 안하도록 set을 안할경우 하게될 가능성이 보인다.(오동작) -> 가능성이 보이는게 아니라 실제로 그렇게 오동작하게 되어있다. 이거 고쳐야돼 -> 고치는중. -> 해결.
					}
				}
				insertIndex++;
			}
		}
	}//while(true)

	TRACE_FILE_FUNC_LINE_"returns.");
	return 0;
}

int CReadJobFile::addPartPressSequence(const std::deque<INSERT_INFO>& existingInsertInfoDeque, const std::deque<PART_PRESS>& existingPartPressDeque) {
	TRACE_FILE_FUNC_LINE_"starts.");
	CString temp = L"";

	if (existingPartPressDeque.size() == 0) {
		TRACE_FILE_FUNC_LINE_"early return due to 'existingPartPressDeque.size() == 0'.");
		return 0;
	}

	int setPartPressOrder = 1;//SetPartPress 방식이 Order 1부터 그냥 넣는 방식이어서 그 Order을 저장하기 위한.. + STEP 방식에서도 같이 사용.

	if (GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP) {
		for (int i = 0; i < GetPcb().MaxBlockCount; i++) {
			const int valueToAddOnInsertNo = (int)existingInsertInfoDeque.size() * i;//이거 조금 수정 들어가야함. 첫 스텝은 이상없는데 두번째 스텝부터 잘못됐다.. + 직전 스텝까지의 모든 삽입설정 개수 * 총 블록개수 - 1 더해야함....ㅜㅜ 하는중. 완성. -> 이거 STEP 에서는 좀 이상하다.?
			for (int j = 0; j < existingPartPressDeque.size(); j++) {
				PART_PRESS partPressToSet = existingPartPressDeque.at(j);
				partPressToSet.InsertNo += valueToAddOnInsertNo;
				this->SetPartPress(setPartPressOrder, partPressToSet);
				setPartPressOrder++;
			}
		}
		TRACE_FILE_FUNC_LINE_"returns.");
		return 0;
	}//if (GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP)

	int stepNo = -1;//getNextStepDeque 함수 사용할때 쓰기 위한 변수. -1부터 할거라서 -1 초기값.
	constexpr int MAX_LOOP = static_cast<int>(MAXINSERTNO * 1.1);//단순 바퀴수 제한 용도. 실수방지.
	int currentLoop = 0;//단순 바퀴수 제한 용도. 실수방지.
	int cumulativeInsertCountIncludingBlockFactor = 0;//직전 스텝까지의 모든 삽입설정 개수 * 총 블록개수 - 1 이걸 InsertNo 에 같이 더해줘야 누름설정의 InsertNo 정보가 중간에 블록 시퀀스때문에 늘어난 부분을 감안해서 계산이 된다.
	while (true) {
		if (currentLoop++ > MAX_LOOP)//걸리면 내잘못?
		{
			TRACE_FILE_FUNC_LINE_"break due to 'currentLoop++ > MAX_LOOP'.!!!!! how?");
			break;
		}

		//#. 한 스텝에 해당하는 INSERT_INFO 데크 구하기. : 일단 첫 스텝만 가지고 연습..! -> 한스텝 정상동작 확인 함. -> 완성.
		std::deque<INSERT_INFO> stepInsertInfoDeque = std::deque<INSERT_INFO>();
		stepNo = getNextStepDeque(existingInsertInfoDeque, stepInsertInfoDeque, stepNo);
		if (stepInsertInfoDeque.size() == 0 && stepNo == -1)//다 하면 여기 걸리는거 정상.
		{
			//TRACE_FILE_FUNC_LINE_"break due to 'stepInsertInfoDeque.size() == 0 && stepNo == -1'.");
			break;//정상
		}

		//#. 한스텝짜리 PART_PRESS 데크 구하기.
		std::deque<PART_PRESS> stepPartPressDeque = std::deque<PART_PRESS>();
		for (int i = 0; i < existingPartPressDeque.size(); i++) {
			const PART_PRESS& currentPartPress = existingPartPressDeque.at(i);//기존 전체 누름에서 한개씩 [누름이] 꺼냄.
			const INSERT_INFO& currentInsertInfo = existingInsertInfoDeque.at((size_t)currentPartPress.InsertNo - 1);//기존 삽입에서 [누름이]와 대응되는 삽입을 찾는 동작.
			if (currentInsertInfo.Step == stepNo)//왜 이조건을 넣었지? 이 조건때문에 BLOCK_SEQ_STEP 에서는 제대로 동작을 안한다. 분석 필요함. -> 한스텝짜리 삽입설정을 걸러냈는데 그 스텝번호랑 [누름이] 중에서 스텝번호 같은애들만 걸러내는 동작..ㅜㅜㅜㅜ
			{
				stepPartPressDeque.push_back(currentPartPress);
			}
		}

		//#. 한스텝짜리 (INSERT_INFO 데크랑?) PART_PRESS 데크 가지고 복사하기
		for (int i = 0; i < GetPcb().MaxBlockCount; i++) {
			const int valueToAddOnInsertNo = (int)stepInsertInfoDeque.size() * i + cumulativeInsertCountIncludingBlockFactor;//이거 조금 수정 들어가야함. 첫 스텝은 이상없는데 두번째 스텝부터 잘못됐다.. + 직전 스텝까지의 모든 삽입설정 개수 * 총 블록개수 - 1 더해야함....ㅜㅜ 하는중. 완성.
			for (int j = 0; j < stepPartPressDeque.size(); j++) {
				PART_PRESS partPressToSet = stepPartPressDeque.at(j);
				partPressToSet.InsertNo += valueToAddOnInsertNo;
				this->SetPartPress(setPartPressOrder, partPressToSet);
				setPartPressOrder++;
			}
		}
		cumulativeInsertCountIncludingBlockFactor += (int)stepInsertInfoDeque.size() * ((size_t)GetPcb().MaxBlockCount - 1);
	}//while(true)

	TRACE_FILE_FUNC_LINE_"returns.");
	return 0;
}

int CReadJobFile::addHeightMeasureSequence(const std::deque<INSERT_INFO>& existingInsertInfoDeque, const std::deque<MEASUREHEIGHT>& existingMeasureHeightDeque) {
	TRACE_FILE_FUNC_LINE_"starts.");

	int orderToSet = 1;//1부터 차례차례 높이검사 정보 Set 하기 위해서. + STEP 방식도 같이 사용.

	if (GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP) {
		for (int j = 0; j < GetPcb().MaxBlockCount; j++) {
			const int valueToAddOnInsertNo = j * (int)existingInsertInfoDeque.size();
			for (int i = 0; i < existingMeasureHeightDeque.size(); i++) {
				MEASUREHEIGHT measureHeightToSet = existingMeasureHeightDeque.at(i);
				measureHeightToSet.Order = orderToSet;
				orderToSet++;
				measureHeightToSet.InsertNo += valueToAddOnInsertNo;
				if (measureHeightToSet.GroupNo != 0) {
					//GroupNo 최대가 20이라서 블럭간 완전히 구별되도록 그냥 20을 더했다.
					measureHeightToSet.GroupNo += j * 20;
				}
				measureHeightToSet.LocateID.AppendFormat(L"[Block%02d]", j + 1);//높이 검사 이력 볼때 이름 같아서 뭐가뭔지 모르니깐 이렇게 표시해서 일단 구분 가능하도록 한다.
				SetMeasureHeight(measureHeightToSet);//SetMeasureHeight 할때 매개변수의 order 속성이 1 이상이어야 한다. 그럼 그거를 배열에 저장하는데 order-1 자리에 저장한다. 근데 order이 뭔데?
			}
		}
		TRACE_FILE_FUNC_LINE_"returns.");
		return 0;
	}//if (GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP)

	int stepNo = -1;//스텝번호.
	int cumulativeInsertCountIncludingBlockFactor = 0;//다음 스텝의 높이검사 정보 InsertNo Set 할때 앞에 삽입설정 개수랑 블록개수 계산해서 그만큼 띄워야되니까 그거 계산용.
	while (true) {
		//#. 한 스텝짜리 INSERT_INFO 데크 구하기.
		std::deque<INSERT_INFO> stepInsertInfoDeque = std::deque<INSERT_INFO>();
		stepNo = getNextStepDeque(existingInsertInfoDeque, stepInsertInfoDeque, stepNo);
		if (stepNo == -1 && stepInsertInfoDeque.size() == 0) {
			//TRACE_FILE_FUNC_LINE_"break due to (stepNo == -1 && stepInsertInfoDeque.size() == 0).");//정상
			break;
		}

		//#. 한 스텝짜리 HEIGHTMEASURE 데크 구하기.
		std::deque<MEASUREHEIGHT> stepMeasureHeightDeque = std::deque<MEASUREHEIGHT>();
		for (int i = 0; i < existingMeasureHeightDeque.size(); i++) {
			const MEASUREHEIGHT& currentMeasureHeight = existingMeasureHeightDeque.at(i);
			const INSERT_INFO& currentInsertInfo = existingInsertInfoDeque.at((size_t)currentMeasureHeight.InsertNo - 1);
			if (currentInsertInfo.Step == stepNo) {
				stepMeasureHeightDeque.push_back(currentMeasureHeight);
			}
		}

		//#. 한 스텝자리 INSERT_INFO 데크 가지고 복사하기.
		for (int j = 0; j < GetPcb().MaxBlockCount; j++) {
			const int valueToAddOnInsertNo = j * (int)stepInsertInfoDeque.size() + cumulativeInsertCountIncludingBlockFactor;
			for (int i = 0; i < stepMeasureHeightDeque.size(); i++) {
				MEASUREHEIGHT measureHeightToSet = stepMeasureHeightDeque.at(i);
				measureHeightToSet.Order = orderToSet;
				orderToSet++;
				measureHeightToSet.InsertNo += valueToAddOnInsertNo;
				if (measureHeightToSet.GroupNo != 0) {
					//GroupNo 최대가 20이라서 완전히 구별되도록 그냥 20을 더했다.
					measureHeightToSet.GroupNo += j * 20;
				}
				measureHeightToSet.LocateID.AppendFormat(L"[Block%02d]", j + 1);//높이 검사 이력 볼때 이름 같아서 뭐가뭔지 모르니깐 이렇게 표시해서 일단 구분 가능하도록 한다.
				SetMeasureHeight(measureHeightToSet);//SetMeasureHeight 할때 매개변수의 order 속성이 1 이상이어야 한다. 그럼 그거를 배열에 저장하는데 order-1 자리에 저장한다. 근데 order이 뭔데?
			}
		}
		cumulativeInsertCountIncludingBlockFactor += (int)stepInsertInfoDeque.size() * (GetPcb().MaxBlockCount - 1);
	}//while(true)

	TRACE_FILE_FUNC_LINE_"returns.");
	return 0;
}

int CReadJobFile::getNextStepDeque(const std::deque<INSERT_INFO>& existingInsertInfoDeque, std::deque<INSERT_INFO>& stepInsertInfoDeque, const int& previousStepNo) {
	stepInsertInfoDeque.clear();
	int stepNoToSave = -1;
	if (existingInsertInfoDeque.size() == 0) {
		TRACE_FILE_FUNC_LINE_"early return due to 'existingInsertInfoDeque.size() == 0'.");
		return stepNoToSave;
	}

	if (GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP && false)//이래도 되나? -> 이거 별로야.
	{
		if (previousStepNo == -1)//맨처음에 들어왔을때
		{
			stepNoToSave = existingInsertInfoDeque.back().Step;//이거 그렇게 정확한 정보 아니다.. 하지만 BLOCK_SEQ_STEP으로 더블체크 하기때문에 일단 그냥 넘어갈게. 현재 논리상으로 -1 만 아니면 작동되기 때문에.
			stepInsertInfoDeque = existingInsertInfoDeque;
			CString temp;
			temp.Format(L"returning with stepNoToSave : %d, stepInsertInfoDeque.size() : %llu due to 'GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP'.", stepNoToSave, stepInsertInfoDeque.size());
			TRACE_FILE_FUNC_LINE_(CStringA)temp);
			return stepNoToSave;
		}
		else//그 다음에 들어왔을 때 -> 계속하게 하면 안된다.
		{
			return stepNoToSave;//-1 그대로 바로 리턴.
		}
	}

	bool previousStepNoFound = false;
	for (int i = 0; i < existingInsertInfoDeque.size(); i++) {
		const INSERT_INFO& currentInsertInfo = existingInsertInfoDeque.at(i);
		if (stepNoToSave == -1)//아직 저장할 스텝 못 찾았을 때 만 여기 걸림.
		{
			if (previousStepNo == -1)//처음부터 저장하기로 했으면.
			{
				previousStepNoFound = true;//이전 스텝번호 이미 만났다고 표시하기.
				stepNoToSave = currentInsertInfo.Step;//저장할 스텝번호를 현재(첫) 스텝번호로.
			}
			else if (previousStepNo == currentInsertInfo.Step)//현재 스텝번호가 previousStepNo 와 일치
			{
				previousStepNoFound = true;
				continue;//다시 일치하지 않을때까지 (저장시작할때까지) 스킵.
			}
			else//아직 일치하기전 또는 일치하고 난 후 저장할 차례.
			{
				if (previousStepNoFound == false)//일치하기전이면
				{
					continue;//일치할때까지 스킵.
				}
				else//(previousStepNoFound == true) 일치하고 난 후 저장할 차례면
				{
					stepNoToSave = currentInsertInfo.Step;//저장할 스텝번호를 현재 스텝번호로.
				}
			}
		}

		if (stepNoToSave == currentInsertInfo.Step)//저장할 스텝번호면?
		{
			stepInsertInfoDeque.push_back(existingInsertInfoDeque.at(i));//저장.
		}
		else//여기는 언제걸림? 걸릴일 없을듯? 저장 다하고 다른 스텝 만나서 빠져나올 때.
		{
			CString temp;
			temp.Format(L"returning with stepNoToSave : %d, previousStepNo : %d, stepInsertInfoDeque.size() : %llu, (stopped due to currentInsertInfo.Step : %d)", stepNoToSave, previousStepNo, stepInsertInfoDeque.size(), currentInsertInfo.Step);
			TRACE_FILE_FUNC_LINE_(CStringA)temp);
			break;//break 이지만 바로 리턴.
		}
		if (i == existingInsertInfoDeque.size() - 1)//그냥 다 읽어서 빠졌을 때도 TRACE 해야된다.
		{
			CString temp;
			temp.Format(L"returning with stepNoToSave : %d, previousStepNo : %d, stepInsertInfoDeque.size() : %llu, (stopped due to encountering end of deque)", stepNoToSave, previousStepNo, stepInsertInfoDeque.size());
			TRACE_FILE_FUNC_LINE_(CStringA)temp);
			break;//break 안해도 빠져나와진다.
		}
	}//for(i)
	if (stepNoToSave == -1) {
		CString temp;
		temp.Format(L"returning with stepNoToSave : %d, previousStepNo : %d, stepInsertInfoDeque.size() : %llu", stepNoToSave, previousStepNo, stepInsertInfoDeque.size());
		TRACE_FILE_FUNC_LINE_(CStringA)temp);
	}
	return stepNoToSave;
}

int CReadJobFile::addClinchingSequence(const std::deque<INSERT_INFO>& existingInsertInfoDeque, const std::deque<ClinchingData>& existingClinchingDataDeque) {
	TRACE_FILE_FUNC_LINE_"starts");

	TRACE_FILE_FUNC_LINE_"m_Clinching.clear();"); m_Clinching.clear();//클린칭은 데크에 담기 때문에 clear 하고 다시 (AddClinching 통해서)push_back 해야된다.. ?? -> 사실 clear 안해도 되는데 좀 복잡하니까 편하게 clear 후 다시 add한다.

	if (GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP)//this function returns at the end of this block.
	{
		for (int i = 0; i < GetPcb().MaxBlockCount; i++) {
			const int valueToAddOnInsertNo = i * (int)existingInsertInfoDeque.size();
			for (int j = 0; j < existingClinchingDataDeque.size(); j++) {
				ClinchingData clinchingDataToSet = existingClinchingDataDeque.at(j);
				clinchingDataToSet.InsertNo += valueToAddOnInsertNo;
				AddClinching(clinchingDataToSet);
			}
		}
		TRACE_FILE_FUNC_LINE_"returns.");
		return 0;
	}//if (GetPcb().BlockSequenceMode == BLOCK_SEQ_STEP)

	int stepNo = -1;//스텝번호.
	int cumulativeInsertCountIncludingBlockFactor = 0;//복사해서 Set 할때 앞에 삽입설정 행 개수 * 블록 수 계산해서 띄워야 되니까 그거 반영하기 위해서.
	while (true) {
		//#. 한 스텝짜리 InsertInfoDeque 구하기
		std::deque<INSERT_INFO> stepInsertInfoDeque = std::deque<INSERT_INFO>();
		stepNo = getNextStepDeque(existingInsertInfoDeque, stepInsertInfoDeque, stepNo);
		if (stepNo == -1 && stepInsertInfoDeque.empty() == true) {
			break;
		}

		//#. 한 스텝짜리 ClinchingDataDeque 구하기
		std::deque<ClinchingData> stepClinchingDataDeque = std::deque<ClinchingData>();
		for (int i = 0; i < existingClinchingDataDeque.size(); i++) {
			const ClinchingData& currentClinchingData = existingClinchingDataDeque.at(i);
			const INSERT_INFO& currentInsertInfo = existingInsertInfoDeque.at((size_t)currentClinchingData.InsertNo - 1);
			if (stepNo == currentInsertInfo.Step) {
				stepClinchingDataDeque.push_back(currentClinchingData);
			}
		}

		//#. 복사하기
		for (int i = 0; i < GetPcb().MaxBlockCount; i++) {
			const int valueToAddOnInsertNo = i * (int)stepInsertInfoDeque.size() + cumulativeInsertCountIncludingBlockFactor;
			for (int j = 0; j < stepClinchingDataDeque.size(); j++) {
				ClinchingData clinchingDataToSet = stepClinchingDataDeque.at(j);
				clinchingDataToSet.InsertNo += valueToAddOnInsertNo;
				AddClinching(clinchingDataToSet);
			}
		}
		cumulativeInsertCountIncludingBlockFactor += (int)stepInsertInfoDeque.size() * (GetPcb().MaxBlockCount - 1);
	}//while(true)

	TRACE_FILE_FUNC_LINE_"returns.");
	return 0;
}

long CReadJobFile::GetPackgeIndexFromFeederNo(long FeederNo) {
	long PackageIndex = 0;
	CString PackageName = GetFeeder(FeederNo).PackageName;


	for (long PackageNo = 0; PackageNo < MAXPACKAGENO; ++PackageNo) {
		if (PackageName.CompareNoCase(GetPackage(PackageNo).Name) == 0) {
			PackageIndex = PackageNo;
			break;
		}
	}

	return PackageIndex;
}

std::deque<long> CReadJobFile::GetNextFeederList(long FeederNo) {
	long PrevFeederNo = FeederNo;
	long NextFeederNo = 0;
	std::deque<long> NextFeederNoList;

	NextFeederNoList.push_back(PrevFeederNo);

	for (long cnt = 0; cnt < MAXFEEDERNO; cnt++) {
		NextFeederNo = GetPick(PrevFeederNo).NextFeedNo;

		if (NextFeederNo == 0 || GetPick(NextFeederNo).Use == 0 || NextFeederNo == FeederNo) {
			break;
		}
		else {
			NextFeederNoList.push_back(NextFeederNo);
			PrevFeederNo = NextFeederNo;
		}
	}


	return NextFeederNoList;
}


AVOIDMOTION CReadJobFile::GetAvoidMotion(long InsertNo) {
	long Err = NO_ERR;
	AVOIDMOTION temp;
	temp.insertNo = InsertNo;
	temp.Count = 0;
	temp.LocateID.Format(_T("PwrLoc%04d"), InsertNo + 1);
	for (long index = 0; index < MAX_AVOID_COUNT; ++index) {
		temp.Order[index] = index;
		temp.pt[index].x = temp.pt[index].y = temp.pt[index].r = 0.0;
		temp.Height[index] = 10.0;
		temp.Use[index] = 0;
		temp.Timing[index] = 0;
	}
	if (InsertNo > 0 && InsertNo <= MAXINSERTNO) {
		temp = m_AvoidMotion[InsertNo - 1];
		//TRACE(_T("[PWR] GetAvoidMotion InsertNo:%d Count:%d\n"), InsertNo, m_AvoidMotion[InsertNo - 1].Count);
		for (long order = 0; order < MAX_AVOID_COUNT; ++order) {
			if (m_AvoidMotion[InsertNo - 1].Use[order] == 1) {
				TRACE(_T("[PWR] GetAvoidMotion Order:%d XYRH,%.3f,%.3f,%.3f,%.3f Timing:%d, insertNo:%d\n"), order + 1, m_AvoidMotion[InsertNo - 1].pt[order].x, m_AvoidMotion[InsertNo - 1].pt[order].y,
					m_AvoidMotion[InsertNo - 1].pt[order].r, m_AvoidMotion[InsertNo - 1].Height[order], m_AvoidMotion[InsertNo - 1].Timing[order], m_AvoidMotion[InsertNo - 1].insertNo);
			}
		}
	}
	return temp;
}

void CReadJobFile::InitAvoidMotion(long insertNo) {
	for (long index = 0; index < MAX_AVOID_COUNT; ++index) {
		m_AvoidMotion[insertNo].Order[index] = index + 1;
		m_AvoidMotion[insertNo].LocateID.Format(_T("PwrLoc%04dOrd%02d"), insertNo + 1, index + 1);
		m_AvoidMotion[insertNo].insertNo = insertNo + 1;
		m_AvoidMotion[insertNo].Count = 0;
		m_AvoidMotion[insertNo].pt[index].x = m_AvoidMotion[insertNo].pt[index].y = m_AvoidMotion[insertNo].pt[index].r = 0.0;
		m_AvoidMotion[insertNo].Height[index] = 10.0;
		m_AvoidMotion[insertNo].Use[index] = 0;
		m_AvoidMotion[insertNo].Timing[index] = 0;
	}
}

TRAY_INFO CReadJobFile::GetTray(long FeederNo) {
	TRAY_INFO Tray;
	Tray.Name.Format(_T("PwrTray%03d"), FeederNo + 1);
	Tray.MaxPocket = 1;
	for (long Count = 0; Count < MAXPOCKETNO; ++Count) {
		ZeroMemory(&Tray.pt[Count], sizeof(Tray.pt[Count]));
	}
	if (FeederNo > 0 && FeederNo <= MAXTRAYNO) {
		Tray = m_Tray[FeederNo - 1];
	}
	return Tray;
}

bool CReadJobFile::GetTrayFromName(CString trayName, TRAY_INFO* data) {
	for (long idx = 0; idx < MAXTRAYNO; idx++) {
		if (m_Tray[idx].Name.CompareNoCase(trayName) == 0) {
			*data = m_Tray[idx];
			return true;
		}
	}

	return false;
}


void CReadJobFile::SetDivideInspect(DIVIDE_INSPECT Data) {
	long FeederNo = Data.FeederNo;
	CString strFunc(__func__);
	CString strLog;

	strLog.Empty();
	if (0 < FeederNo && FeederNo <= MAXFEEDERNO) {
		m_DividePackage[FeederNo - 1] = Data;
		strLog.Format(_T("[PWR] %s Feeder:%d Cnt:%d Package:%s"), (LPCTSTR)strFunc, Data.FeederNo, Data.Count, (LPCTSTR)Data.PackageName);

		for (long Cnt = 0; Cnt < Data.Count; Cnt++) {
			strLog.AppendFormat(_T("(%.3f %.3f)"), Data.Offset[Cnt].x, Data.Offset[Cnt].y);
		}

		TRACE(_T("%s \n"), strLog);
	}
}

void CReadJobFile::InitDivideInspect() {
	for (long FeederNo = 0; FeederNo < MAXFEEDERNO; FeederNo++) {
		m_DividePackage[FeederNo].Use = false;
		m_DividePackage[FeederNo].FeederNo = FeederNo + 1;
		m_DividePackage[FeederNo].PackageName.Format(_T("PwrDivide%3d"), FeederNo + 1);
		m_DividePackage[FeederNo].Count = 0;

		for (long i = 0; i < DIVIDE_INSPECT_MAX_COUNT; i++) {
			m_DividePackage[FeederNo].Offset[i].x = 0.000;
			m_DividePackage[FeederNo].Offset[i].y = 0.000;
			m_DividePackage[FeederNo].Offset[i].r = 0.000;
			m_DividePackage[FeederNo].Offset[i].z = 0.000;
		}
	}
}

DIVIDE_INSPECT CReadJobFile::GetDivideInspect(long FeederNo) {
	DIVIDE_INSPECT Data;

	if (0 < FeederNo && FeederNo <= MAXFEEDERNO) {
		Data = m_DividePackage[FeederNo - 1];
	}

	return Data;
}

void CReadJobFile::SetPartPress(long Order, PART_PRESS data) {
	if (Order > 0 && Order <= MAXINSERTNO) {
		m_PartPress[Order - 1] = data;
		if (data.Use == 1) {
			TRACE(_T("[PWR] SetPartPress Ord:%d Head:%d XYRZ:%.3f,%.3f,%.3f,%.3f Delay:%d, InsertNo:%d\n"), Order, data.HeadNo, data.pt.x, data.pt.y, data.pt.r, data.pt.z, data.PressDelay, data.InsertNo);
		}

	}
}

PART_PRESS CReadJobFile::GetPartPress(long Order) {
	PART_PRESS data;

	if (Order > 0 && Order <= MAXINSERTNO) {
		data = m_PartPress[Order - 1];
	}

	return data;
}

void CReadJobFile::AddClinching(ClinchingData data) {
	TRACE(_T("[PWR] AddClinching InsertNo:%d Ord:%d Phase:%d Mode:%d XYRZC:%.3f,%.3f,%.3f,%.3f,%.3f Ratio:%.1f Use:%d\n")
		, data.InsertNo, data.Order, data.Phase, data.Mode, data.pt.x, data.pt.y, data.pt.r, data.pt.z, data.pt.c, data.Speed, data.Use);

	m_Clinching.push_back(data);
}

std::deque<ClinchingData> CReadJobFile::GetClinchingListUsed(long InsertNo) {
	ClinchingData temp;

	std::deque<ClinchingData> filteredDeque;

	for (size_t i = 0; i < m_Clinching.size(); i++) {
		temp = m_Clinching.at(i);
		if (temp.InsertNo == InsertNo && temp.Use == 1) {
			filteredDeque.push_back(temp);
		}
	}

	return filteredDeque;
}

ClinchingData CReadJobFile::GetClinchingOne(long InsertNo, long Order, long Phase) {
	ClinchingData temp;
	temp.Use = 0;
	temp.Order = -1;

	for (size_t i = 0; i < m_Clinching.size(); i++) {
		temp = m_Clinching.at(i);
		if (temp.InsertNo == InsertNo && temp.Order == Order && temp.Phase == Phase) {
			return temp;
		}
	}

	return temp;
}

void CReadJobFile::SetClinchingStandby(Point_XYRZC pt) {
	m_ClinchingStandby = pt;
	TRACE(_T("[PWR] SetClinchingStandby XYRZC:%.3f,%.3f,%.3f,%.3f,%.3f\n"), pt.x, pt.y, pt.r, pt.z, pt.c);
}

Point_XYRZC CReadJobFile::GetClinchingStandby() {
	return m_ClinchingStandby;
}

bool CReadJobFile::LoadJobFileXML(CString fileName) {
	CString strFunc(__func__);
	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLDocument DocJobFile;
	bool readResult = true;

	ErrXML = DocJobFile.LoadFile(ToStdString(fileName).c_str());
	if (ErrXML != tinyxml2::XMLError::XML_SUCCESS) {
		TRACE(_T("[PWR] %s Error(%d,%s)\n"), strFunc, ErrXML, GetXMLError(ErrXML));
		return false;
	}

	readResult = Read_Production(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_Production\n"), strFunc);
		return false;
	}

	readResult = Read_PCB(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_PCB\n"), strFunc);
		return false;
	}
	readResult = Read_ORIGIN(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_ORIGIN\n"), strFunc);
		return false;
	}

	readResult = Read_FIDUCIAL(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_FIDUCIAL\n"), strFunc);
		return false;
	}

	readResult = Read_PICK(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_PICK\n"), strFunc);
		return false;
	}

	readResult = Read_FEEDER(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_FEEDER\n"), strFunc);
		return false;
	}

	readResult = Read_PACKAGE(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_PACKAGE\n"), strFunc);
		return false;
	}

	readResult = Read_INSERT(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_INSERT\n"), strFunc);
		return false;
	}

	readResult = Read_LED_VALUE(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_LED_VALUE\n"), strFunc);
		return false;
	}

	readResult = Read_NOZZLE(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_NOZZLE\n"), strFunc);
		return false;
	}

	readResult = Read_DISCARD(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_DISCARD\n"), strFunc);
		return false;
	}

	readResult = Read_Standby(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_Standby\n"), strFunc);
		return false;
	}

	readResult = Read_BARCODE(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_BARCODE\n"), strFunc);
		return false;
	}

	readResult = Read_MEASUREHEIGHT(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_MEASUREHEIGHT\n"), strFunc);
		return false;
	}

	readResult = Read_TRAY(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_Production\n"), strFunc);
		return false;
	}

	readResult = Read_AVOIDMOTION(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_AVOIDMOTION\n"), strFunc);
		return false;
	}

	readResult = Read_PartDrop(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_PartDrop\n"), strFunc);
		return false;
	}

	readResult = Read_DivideInspect(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_DivideInspect\n"), strFunc);
		return false;
	}

	readResult = Read_PartPress(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_PartPress\n"), strFunc);
		//return false;
	}

	readResult = Read_BlockSkipHM(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_BlockSkipHM\n"), strFunc);
		return false;
	}

	readResult = Read_Clinching(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_Clinching\n"), strFunc);
		//return false;
	}

	readResult = Read_ClinchingStandby(&DocJobFile);
	if (readResult == false) {
		TRACE(_T("[PWR] %s Error - Read_Clinching\n"), strFunc);
		//return false;
	}

	readResult = Read_Block(&DocJobFile);
	if (readResult == false && GetPcb().UseBlockType != PCB_SINGLE)//호환성을 위해 SINGLE이 아닌데 Block정보가 없을때만 실패처리.
	{
		TRACE(_T("[PWR] %s Error - Read_Block\n"), strFunc);
		return false;
	}

	if (GetRollerUse()) {
		readResult = Read_Roller(&DocJobFile);
		if (readResult == false) {
			TRACE(_T("[PWR] %s Error - Read_Roller\n"), strFunc);
			return false;
		}
	}

	return true;
}

bool CReadJobFile::Read_Production(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	PRODUCTION readData = GetProduction();
	readData.JobFileVersion = 0;

	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strProduction;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PlanCount");
	if (GetValue(element, strTemp, &readData.PlanQuantity) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("CompleteCount");
	if (GetValue(element, strTemp, &readData.ProdQuantity) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("RunMode");
	if (GetValue(element, strTemp, &readData.ProdMode) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PCBLoactionAfterProduction");
	if (GetValue(element, strTemp, &readData.BoardLocation) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PCBLoactionAfterProduction");
	if (GetValue(element, strTemp, &readData.BoardLocation) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("FirstPickOption");
	if (GetValue(element, strTemp, &readData.FirstPickingTiming) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("FeederCount");
	if (GetValue(element, strTemp, &readData.TotalFeederCount) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("FeederCount");
	if (GetValue(element, strTemp, &readData.TotalFeederCount) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("FeederUseCount");
	if (GetValue(element, strTemp, &readData.UseFeederCount) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("FeederUseCount");
	if (GetValue(element, strTemp, &readData.UseFeederCount) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("InsertCount");
	if (GetValue(element, strTemp, &readData.TotalInsertCount) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("InsertUseCount");
	if (GetValue(element, strTemp, &readData.UseInsertCount) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PTFMaterialExhaustionMethod");
	if (GetValue(element, strTemp, &readData.RefillModePTFSS24DL) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		readData.RefillModePTFSS24DL = 0;
	}

	SetProduction(readData);

	return true;
}

bool CReadJobFile::Read_PCB(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	PCB readData = GetPcb();
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strPCB;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Name");
	if (GetValue(element, strTemp, &readData.Name) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Length");
	if (GetValue(element, strTemp, &readData.Length) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Width");
	if (GetValue(element, strTemp, &readData.Width) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Thickness");
	if (GetValue(element, strTemp, &readData.Thickness) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("MaxComponentHeight");
	if (GetValue(element, strTemp, &readData.MaxComponentHeight) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("StandbyPusherOffset");
	if (GetValue(element, strTemp, &readData.StandByPusherZOffsetHeight) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("BlockType");
	if (GetValue(element, strTemp, &readData.UseBlockType) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("BlockCount");
	if (GetValue(element, strTemp, &readData.MaxBlockCount) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("BlockInsertSequence");
	if (GetValue(element, strTemp, &readData.BlockSequenceMode) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("BlockSkipUse");
	if (GetValue(element, strTemp, &readData.BlockSkipUse) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("LastPickupComponentReUse");
	if (GetValue(element, strTemp, &readData.UseLastPickReUse) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("SkipStopperDownOnPcbLoadUse");
	if (GetValue(element, strTemp, &readData.SkipStopperDownOnPcbLoadUse) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	//////////////////////////////////// Fiducial Read ////////////////////////////////////

	strTemp = m_strFiducial;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Use");
	if (GetValue(element, strTemp, &readData.UseFiducial) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	//////////////////////////////////// Conveyor Read ////////////////////////////////////

	strTemp = m_strConveyor;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PCBLoadingCount");
	if (GetValue(element, strTemp, &readData.MaxPcbLoadingCount) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PCBLoadingType");
	if (GetValue(element, strTemp, &readData.SimulLoadType) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PusherZUpRatio");
	if (GetValue(element, strTemp, &readData.PusherRatioUp) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PusherZDownRatio");
	if (GetValue(element, strTemp, &readData.PusherRatioDown) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	//////////////////////////////////// Production Read ////////////////////////////////////
	strTemp = m_strProduction;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("HeightMeasureUse");
	if (GetValue(element, strTemp, &readData.UseHeightMeasurement) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}
	//////////////////////////////////// Production Read ////////////////////////////////////

	SetPcb(readData);

	return true;
}

bool CReadJobFile::Read_ORIGIN(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	ORIGIN readData = GetOrigin();
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strOrigin;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionX");
	if (GetValue(element, strTemp, &readData.pt.x) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionY");
	if (GetValue(element, strTemp, &readData.pt.y) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}
	readData.pt.r = 0.000;
	readData.Use = 1;

	SetOrigin(readData);

	return true;
}

bool CReadJobFile::Read_FIDUCIAL(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	FIDUCIAL readData = GetMark();
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strFiducial;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Fiducial1Index");
	if (GetValue(element, strTemp, &readData.MarkNo[0]) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Position1X");
	if (GetValue(element, strTemp, &readData.pt[0].x) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Position1Y");
	if (GetValue(element, strTemp, &readData.pt[0].y) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Fiducial1Index");
	if (GetValue(element, strTemp, &readData.MarkNo[0]) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Position2X");
	if (GetValue(element, strTemp, &readData.pt[1].x) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Position2Y");
	if (GetValue(element, strTemp, &readData.pt[1].y) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Fiducial2Index");
	if (GetValue(element, strTemp, &readData.MarkNo[1]) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	readData.MarkNo[0]++;
	readData.MarkNo[1]++;

	InitFiducialGroup();
	FIDUCIAL_GROUP markData;
	CString strMarkInfo = _T("MarkInfo");
	for (tinyxml2::XMLElement* eleMarkInfo = element->FirstChildElement(ToStdString(strMarkInfo).c_str()); eleMarkInfo != 0; eleMarkInfo = eleMarkInfo->NextSiblingElement(ToStdString(strMarkInfo).c_str())) {
		strTemp = _T("Index");
		if (GetValue(eleMarkInfo, strTemp, &markData.MarkNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("LEDTop");
		if (GetValue(eleMarkInfo, strTemp, &markData.Led.Red) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("LEDMiddle");
		if (GetValue(eleMarkInfo, strTemp, &markData.Led.Blue) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Group");
		if (GetValue(eleMarkInfo, strTemp, &markData.GroupNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}
		AddFiducialGroup(markData);

		if (markData.MarkNo + 1 == readData.MarkNo[0]) {
			readData.Led[0].Red = markData.Led.Red;
			readData.Led[0].Blue = markData.Led.Blue;
		}

		if (markData.MarkNo + 1 == readData.MarkNo[1]) {
			readData.Led[1].Red = markData.Led.Red;
			readData.Led[1].Blue = markData.Led.Blue;
		}
	}

	readData.Use[0] = readData.Use[1] = 1;
	SetMark(readData);
	ShowFiducialGroup();

	return true;
}

bool CReadJobFile::Read_PICK(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* elementPick = NULL;
	tinyxml2::XMLElement* elementFeeder = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandlePick(DocJobFile);
	tinyxml2::XMLHandle docHandleFeeder(DocJobFile);

	PICK readData = GetPick(1);
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strPick;
	elementPick = docHandlePick.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (elementPick == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	long makrNo = 0;
	CString strPickInfo = _T("PickInfo");
	for (tinyxml2::XMLElement* elementPickInfo = elementPick->FirstChildElement(ToStdString(strPickInfo).c_str()); elementPickInfo != 0; elementPickInfo = elementPickInfo->NextSiblingElement(ToStdString(strPickInfo).c_str())) {
		strTemp = _T("Feeder");
		if (GetValue(elementPickInfo, strTemp, &readData.FeederNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("NextFeeder");
		if (GetValue(elementPickInfo, strTemp, &readData.NextFeedNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		//if (GetUsePathLinearIntpl() == 1)
		//{
		//	readData.NextFeedNo = readData.FeederNo + 1;
		//}

		strTemp = _T("Use");
		if (GetValue(elementPickInfo, strTemp, &readData.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("MultiPickupUse");
		if (GetValue(elementPickInfo, strTemp, &readData.UseSimultaneous) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = m_strFeeder;
		elementFeeder = docHandleFeeder.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
		if (elementFeeder == NULL) {
			TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
			return false;
		}

		CString strFeederInfo = _T("FeederInfo");
		long feederNo = 0;
		bool feederInfoFind = false;

		for (tinyxml2::XMLElement* elementFeederInfo = elementFeeder->FirstChildElement(ToStdString(strFeederInfo).c_str()); elementFeederInfo != 0; elementFeederInfo = elementFeederInfo->NextSiblingElement(ToStdString(strFeederInfo).c_str())) {
			strTemp = _T("Number");
			if (GetValue(elementFeederInfo, strTemp, &feederNo) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			if (readData.FeederNo != feederNo) {
				continue;
			}

			strTemp = _T("PositionOffsetX");
			if (GetValue(elementFeederInfo, strTemp, &readData.Offset.x) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			strTemp = _T("PositionOffsetY");
			if (GetValue(elementFeederInfo, strTemp, &readData.Offset.y) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			strTemp = _T("PositionOffsetR");
			if (GetValue(elementFeederInfo, strTemp, &readData.Offset.r) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			strTemp = _T("PositionOffsetZ");
			if (GetValue(elementFeederInfo, strTemp, &readData.Offset.z) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			feederInfoFind = true;
			break;
		}

		if (feederInfoFind == false) {
			TRACE(_T("[PWR] %s Feeder%d find fail\n"), strFunc, readData.FeederNo);
			return false;
		}

		SetPick(readData, readData.FeederNo);
	}

	return true;
}

bool CReadJobFile::Read_FEEDER(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* elementFeeder = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandleFeeder(DocJobFile);

	FEEDER readData = GetFeeder(1);
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strFeeder;
	elementFeeder = docHandleFeeder.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (elementFeeder == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strFeederInfo = _T("FeederInfo");
	for (tinyxml2::XMLElement* elementFeederInfo = elementFeeder->FirstChildElement(ToStdString(strFeederInfo).c_str()); elementFeederInfo != 0; elementFeederInfo = elementFeederInfo->NextSiblingElement(ToStdString(strFeederInfo).c_str())) {
		strTemp = _T("Package");
		if (GetValue(elementFeederInfo, strTemp, &readData.PackageName) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Number");
		if (GetValue(elementFeederInfo, strTemp, &readData.No) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Type");
		if (GetValue(elementFeederInfo, strTemp, &readData.Type) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("FeedingTimeOut");
		if (GetValue(elementFeederInfo, strTemp, &readData.TimeOut) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("ReadyIO");
		if (GetValue(elementFeederInfo, strTemp, &readData.ReadyIONo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("UseReleaseIO");
		if (GetValue(elementFeederInfo, strTemp, &readData.ReleaseIONo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("ReadyIOType");
		if (GetValue(elementFeederInfo, strTemp, &readData.ReadyIOType) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			readData.ReadyIOType = 0;
		}

		if (readData.ReleaseIONo == 1) {
			readData.ReleaseIONo = readData.ReadyIONo;
		}
		else {
			readData.ReleaseIONo = 0;
		}

		strTemp = _T("ReadyIOWaitTime");
		if (GetValue(elementFeederInfo, strTemp, &readData.ReadyIOWaitTime) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TrayName");
		if (GetValue(elementFeederInfo, strTemp, &readData.TrayName) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TrayMaxIndex");
		if (GetValue(elementFeederInfo, strTemp, &readData.TrayMaxPocket) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TrayIndex");
		if (GetValue(elementFeederInfo, strTemp, &readData.TrayNowPocket) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		readData.TrayNowPocket--;


		strTemp = _T("SuctionDifferenceValue");
		if (GetValue(elementFeederInfo, strTemp, &readData.PickLevel.DifferentLevel) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}
		readData.PickLevel.Use = false;
		readData.PickLevel.FirstPocketFind = false;
		if (IsLabelTypeFeeder(readData.Type) == true) {
			readData.ReleaseIONo = 0;
			readData.ReadyIOType = 0;

			if (readData.PickLevel.DifferentLevel > 0) {
				readData.PickLevel.Use = true;
				readData.TrayNowPocket = 0;
			}
		}
		else if (IsTrayTypeFeeder(readData.Type) == true) {
			if (readData.ReadyIONo != 0 || readData.ReleaseIONo != 0 || readData.ReadyIOType != 0) {
				TRACE(_T("[PWR] Tray Feeder No(%d) Ready IO Clear(%d,%d) \n"), readData.No, readData.ReadyIONo, readData.ReleaseIONo);
				readData.ReadyIONo = readData.ReleaseIONo = readData.ReadyIOType = 0;
			}
		}

		if (IsPTFSS24DL(readData.Type) == true || readData.Type == TYPE_SINGLE_TRAY_FEEDER) {
			strTemp = _T("STFPalletNumber");
			if (GetValue(elementFeederInfo, strTemp, &readData.PalletNo) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			strTemp = _T("STFSpeed");
			if (GetValue(elementFeederInfo, strTemp, &readData.SpeedPTFSS24DL) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}
		}

		if (IsTwinTrayFeeder(readData.Type) == true) {
			strTemp = _T("TTFPalletNumber");
			if (GetValue(elementFeederInfo, strTemp, &readData.PalletNo) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}
			strTemp = _T("TTFYSpeed");
			if (GetValue(elementFeederInfo, strTemp, &readData.SpeedTTFY) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}
		}

		SetFeeder(readData, readData.No);
	}

	return true;
}

bool CReadJobFile::Read_PACKAGE(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* elementPackage = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandlePackage(DocJobFile);

	PACKAGE readData = GetPackage(1);

	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strPackage;
	elementPackage = docHandlePackage.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (elementPackage == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strPackageInfo = _T("PackageInfo");
	long PackageCount = 1;
	for (tinyxml2::XMLElement* elementPackageInfo = elementPackage->FirstChildElement(ToStdString(strPackageInfo).c_str()); elementPackageInfo != 0; elementPackageInfo = elementPackageInfo->NextSiblingElement(ToStdString(strPackageInfo).c_str())) {
		strTemp = _T("Name");
		if (GetValue(elementPackageInfo, strTemp, &readData.Name) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Length");
		if (GetValue(elementPackageInfo, strTemp, &readData.Length) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Width");
		if (GetValue(elementPackageInfo, strTemp, &readData.Width) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Height");
		if (GetValue(elementPackageInfo, strTemp, &readData.Height) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("LeadHeight");
		if (GetValue(elementPackageInfo, strTemp, &readData.LeadHeight) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Led1Top");
		if (GetValue(elementPackageInfo, strTemp, &readData.Led.Top) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Led1Middle");
		if (GetValue(elementPackageInfo, strTemp, &readData.Led.Mid) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Led1Bottom");
		if (GetValue(elementPackageInfo, strTemp, &readData.Led.Bot) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickDelay");
		if (GetValue(elementPackageInfo, strTemp, &readData.PickDelay) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("BlowDelay");
		if (GetValue(elementPackageInfo, strTemp, &readData.BlowDelay) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("ReleaseDelay");
		if (GetValue(elementPackageInfo, strTemp, &readData.ReleaseDelay) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("SpeedXY");
		if (GetValue(elementPackageInfo, strTemp, &readData.Ratio.xy) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("SpeedR");
		if (GetValue(elementPackageInfo, strTemp, &readData.Ratio.r) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("SpeedZ");
		if (GetValue(elementPackageInfo, strTemp, &readData.Ratio.z) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		readData.Ratio.xy = readData.Ratio.xy / 100.0;
		readData.Ratio.r = readData.Ratio.r / 100.0;
		readData.Ratio.z = readData.Ratio.z / 100.0;

		strTemp = _T("PickRetryCount");
		if (GetValue(elementPackageInfo, strTemp, &readData.PickRetry) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickDownUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.TwoStepPick.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}
		strTemp = _T("PickDownDistance");
		if (GetValue(elementPackageInfo, strTemp, &readData.TwoStepPick.Dist) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickDownRatio");
		if (GetValue(elementPackageInfo, strTemp, &readData.TwoStepPick.Ratio) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertDownUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.TwoStepInsert.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}
		strTemp = _T("InsertDownDistance");
		if (GetValue(elementPackageInfo, strTemp, &readData.TwoStepInsert.Dist) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertDownRatio");
		if (GetValue(elementPackageInfo, strTemp, &readData.TwoStepInsert.Ratio) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		readData.TwoStepPick.Ratio = readData.TwoStepPick.Ratio / 100.0;
		readData.TwoStepInsert.Ratio = readData.TwoStepInsert.Ratio / 100.0;

		strTemp = _T("InsertZOffset");
		if (GetValue(elementPackageInfo, strTemp, &readData.InsertZOffset) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("VisionRecogAngle");
		if (GetValue(elementPackageInfo, strTemp, &readData.RecogAngle) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("VisionHeightOffset");
		if (GetValue(elementPackageInfo, strTemp, &readData.RecogOffsetHeight) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PartEmptyStopUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.PartEmptyStop) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PreRotationUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.RotationHeightOffset_Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PreRotationHeight");
		if (GetValue(elementPackageInfo, strTemp, &readData.RotationHeightOffset_ZOffset) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Led1LaserControlUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.LaserControl) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("DelayBeforeCatchImageByCam");
		if (GetValue(elementPackageInfo, strTemp, &readData.CatchDelay) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickErrRateCheckUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.PickErrorCond.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickErrRateReferenceCount");
		if (GetValue(elementPackageInfo, strTemp, &readData.PickErrorCond.ReferenceCount) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickErrRateErrCount");
		if (GetValue(elementPackageInfo, strTemp, &readData.PickErrorCond.AlarmCount) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertCompleteMode");
		if (GetValue(elementPackageInfo, strTemp, &readData.InsertCompleteMode) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertUpUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.TwoStepInsertUp.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertUpDistance");
		if (GetValue(elementPackageInfo, strTemp, &readData.TwoStepInsertUp.Dist) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertUpRatio");
		if (GetValue(elementPackageInfo, strTemp, &readData.TwoStepInsertUp.Ratio) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickTorqueLimitUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.PartTorqueLimit.PickDown.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickTorqueLimit");
		if (GetValue(elementPackageInfo, strTemp, &readData.PartTorqueLimit.PickDown.TorqueLimit) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickDownTorqueLimitUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.PartTorqueLimit.PickDown2nd.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickDownTorqueLimit");
		if (GetValue(elementPackageInfo, strTemp, &readData.PartTorqueLimit.PickDown2nd.TorqueLimit) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertTorqueLimitUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.PartTorqueLimit.InsertDown.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertTorqueLimit");
		if (GetValue(elementPackageInfo, strTemp, &readData.PartTorqueLimit.InsertDown.TorqueLimit) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertDownTorqueLimitUse");
		if (GetValue(elementPackageInfo, strTemp, &readData.PartTorqueLimit.InsertDown2nd.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertDownTorqueLimit");
		if (GetValue(elementPackageInfo, strTemp, &readData.PartTorqueLimit.InsertDown2nd.TorqueLimit) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitUse");
		long use = 0;
		if (GetValue(elementPackageInfo, strTemp, &use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}
		if (use == 1) {
			readData.TurnUnt.Type = GetTunrUnitType();
		}
		else {
			readData.TurnUnt.Type = TurnUnitType::None;
		}

		strTemp = _T("TurnUnit");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.Location) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitHead");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.HeadNoPick) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitNozzle");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.NozzleNoPick) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitPutPositionX");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.PtTray.x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitPutPositionY");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.PtTray.y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitPutPositionR");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.PtTray.r) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitPutPositionZ");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.PtTray.z) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitTakePositionX");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.PtPocket.x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitTakePositionY");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.PtPocket.y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitTakePositionR");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.PtPocket.r) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("TurnUnitTakePositionZ");
		if (GetValue(elementPackageInfo, strTemp, &readData.TurnUnt.PtPocket.z) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		SetPackage(readData, PackageCount);
		PackageCount++;
	}

	return true;
}

bool CReadJobFile::Read_INSERT(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* elementInsert = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandleInsert(DocJobFile);

	INSERT_INFO readData;

	InitInsertInfo(&readData);

	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strInsert;
	elementInsert = docHandleInsert.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (elementInsert == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strInsertInfo = _T("InsertInfo");

	for (tinyxml2::XMLElement* elementInsertInfo = elementInsert->FirstChildElement(ToStdString(strInsertInfo).c_str()); elementInsertInfo != 0; elementInsertInfo = elementInsertInfo->NextSiblingElement(ToStdString(strInsertInfo).c_str())) {
		strTemp = _T("Index");
		if (GetValue(elementInsertInfo, strTemp, &readData.index) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Step");
		if (GetValue(elementInsertInfo, strTemp, &readData.Step) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Use");
		if (GetValue(elementInsertInfo, strTemp, &readData.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Feeder");
		if (GetValue(elementInsertInfo, strTemp, &readData.FeederNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Feeder");
		if (GetValue(elementInsertInfo, strTemp, &readData.FeederNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PartName");
		if (GetValue(elementInsertInfo, strTemp, &readData.PartName) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("LocationID");
		if (GetValue(elementInsertInfo, strTemp, &readData.LocationID) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PickOrder");
		if (GetValue(elementInsertInfo, strTemp, &readData.PickOrder) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertOrder");
		if (GetValue(elementInsertInfo, strTemp, &readData.InsertOrder) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Head");
		if (GetValue(elementInsertInfo, strTemp, &readData.HeadNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionX");
		if (GetValue(elementInsertInfo, strTemp, &readData.pt.x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionY");
		if (GetValue(elementInsertInfo, strTemp, &readData.pt.y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionR");
		if (GetValue(elementInsertInfo, strTemp, &readData.pt.r) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionZ");
		if (GetValue(elementInsertInfo, strTemp, &readData.pt.z) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("BlockNo");
		if (GetValue(elementInsertInfo, strTemp, &readData.BlockNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("NozzleNumber");
		if (GetValue(elementInsertInfo, strTemp, &readData.NozzleNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("UseCameraType");
		if (GetValue(elementInsertInfo, strTemp, &readData.RecogTable) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		readData.NozzleNoPick = readData.NozzleNo;

		SetInsertInfo(readData, readData.index);
	}
	return true;
}

bool CReadJobFile::Read_LED_VALUE(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* elementPackage = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandlePackage(DocJobFile);

	RETRY_LED readData = GetRetryLed(1);
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strPackage;
	elementPackage = docHandlePackage.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (elementPackage == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strPackageInfo = _T("PackageInfo");
	long PackageCount = 1;
	for (tinyxml2::XMLElement* elementPackageInfo = elementPackage->FirstChildElement(ToStdString(strPackageInfo).c_str()); elementPackageInfo != 0; elementPackageInfo = elementPackageInfo->NextSiblingElement(ToStdString(strPackageInfo).c_str())) {
		strTemp = _T("Name");
		if (GetValue(elementPackageInfo, strTemp, &readData.PackageName) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("LedRetryCnt");
		if (GetValue(elementPackageInfo, strTemp, &readData.MaxRetry) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		for (long cnt = 0; cnt < MAXRETRYCNT_5; cnt++) {
			strTemp.Format(_T("Led%dTop"), cnt + 1);
			if (GetValue(elementPackageInfo, strTemp, &readData.Led[cnt].Top) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			strTemp.Format(_T("Led%dMiddle"), cnt + 1);
			if (GetValue(elementPackageInfo, strTemp, &readData.Led[cnt].Mid) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			strTemp.Format(_T("Led%dBottom"), cnt + 1);
			if (GetValue(elementPackageInfo, strTemp, &readData.Led[cnt].Bot) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}
		}

		SetRetryLed(readData, PackageCount);
		PackageCount++;

	}
	return true;
}

bool CReadJobFile::Read_NOZZLE(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* elementNozzle = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandlePackage(DocJobFile);

	NOZZLE readData = GetNozzle(1);
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strNozzle;
	elementNozzle = docHandlePackage.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (elementNozzle == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strNozzleInfo = _T("NozzleInfo");
	for (tinyxml2::XMLElement* elementNozzleInfo = elementNozzle->FirstChildElement(ToStdString(strNozzleInfo).c_str()); elementNozzleInfo != 0; elementNozzleInfo = elementNozzleInfo->NextSiblingElement(ToStdString(strNozzleInfo).c_str())) {
		strTemp = _T("Number");
		if (GetValue(elementNozzleInfo, strTemp, &readData.No) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Type");
		if (GetValue(elementNozzleInfo, strTemp, &readData.Type) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("GripperTipHeight");
		if (GetValue(elementNozzleInfo, strTemp, &readData.TipHeight) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("GripperPusherHeight");
		if (GetValue(elementNozzleInfo, strTemp, &readData.PusherHeight) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		SetNozzle(readData, readData.No);
	}
	return true;
}

bool CReadJobFile::Read_DISCARD(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* elementFeeder = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandleFeeder(DocJobFile);

	DISCARD readData = GetDiscard(1);
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strFeeder;
	elementFeeder = docHandleFeeder.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (elementFeeder == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strFeederInfo = _T("FeederInfo");

	for (tinyxml2::XMLElement* elementFeederInfo = elementFeeder->FirstChildElement(ToStdString(strFeederInfo).c_str()); elementFeederInfo != 0; elementFeederInfo = elementFeederInfo->NextSiblingElement(ToStdString(strFeederInfo).c_str())) {
		strTemp = _T("Number");
		if (GetValue(elementFeederInfo, strTemp, &readData.FeederNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("DiscardMode");
		if (GetValue(elementFeederInfo, strTemp, &readData.Mode) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("DiscardPositionX");
		if (GetValue(elementFeederInfo, strTemp, &readData.pt.x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("DiscardPositionY");
		if (GetValue(elementFeederInfo, strTemp, &readData.pt.y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("DiscardPositionR");
		if (GetValue(elementFeederInfo, strTemp, &readData.pt.r) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("DiscardPositionZ");
		if (GetValue(elementFeederInfo, strTemp, &readData.pt.z) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		SetDiscard(readData, readData.FeederNo);
	}
	return true;
}

bool CReadJobFile::Read_Standby(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	STANDBY readData = GetStandyBy();
	double zpos = 0.000;
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strStandby;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionX");
	if (GetValue(element, strTemp, &readData.pt.x) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionY");
	if (GetValue(element, strTemp, &readData.pt.y) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionR");
	if (GetValue(element, strTemp, &readData.pt.r) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionZ");
	if (GetValue(element, strTemp, &readData.pt.z) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}


	strTemp = _T("PickupZStandby");
	if (GetValue(element, strTemp, &zpos) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	SetPickupZStandBy(zpos);
	SetStandby(readData);

	return true;
}

bool CReadJobFile::Read_BARCODE(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	BARCODE readData;// = GetBarcode();
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strBarcode;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("UseType");
	if (GetValue(element, strTemp, &readData.Use) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	//strTemp = _T("PositionX");
	//if (GetValue(element, strTemp, &readData.pt.x) == false)
	//{
	//	TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
	//	return false;
	//}

	//strTemp = _T("PositionY");
	//if (GetValue(element, strTemp, &readData.pt.y) == false)
	//{
	//	TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
	//	return false;
	//}

	strTemp = _T("LedBlue");
	if (GetValue(element, strTemp, &readData.Led.Blue) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("LedRed");
	if (GetValue(element, strTemp, &readData.Led.Red) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("BarCodeType");
	if (GetValue(element, strTemp, &readData.Type) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("MESUse");
	if (GetValue(element, strTemp, &readData.Mes.Use) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("ReferenceBarCode");
	if (GetValue(element, strTemp, &readData.RefBarCode) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	long GroupNo = 0;
	long MaxGroupNo = 0;
	CString strPosInfo = _T("PositionInfo");
	for (tinyxml2::XMLElement* elePosInfo = element->FirstChildElement(ToStdString(strPosInfo).c_str()); elePosInfo != 0; elePosInfo = elePosInfo->NextSiblingElement(ToStdString(strPosInfo).c_str())) {
		strTemp = _T("Index");
		if (GetValue(elePosInfo, strTemp, &GroupNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Position_X");
		if (GetValue(elePosInfo, strTemp, &readData.pt[GroupNo].x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}
		strTemp = _T("Position_Y");
		if (GetValue(elePosInfo, strTemp, &readData.pt[GroupNo].y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		if (MaxGroupNo < GroupNo)
			MaxGroupNo = GroupNo;
	}

	SetBarcode(readData, MaxGroupNo);
	SetBarcodeBlock1(readData, MaxGroupNo);
	SetBarcodeBlock2(readData, MaxGroupNo);

	return true;
}

bool CReadJobFile::Read_MEASUREHEIGHT(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	MEASUREHEIGHT readData = GetMeasureHeight(1);
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strHeightMeasurement;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strInfo = _T("HeightMeasurementInfo");

	for (tinyxml2::XMLElement* elementInfo = element->FirstChildElement(ToStdString(strInfo).c_str()); elementInfo != 0; elementInfo = elementInfo->NextSiblingElement(ToStdString(strInfo).c_str())) {
		strTemp = _T("Order");
		if (GetValue(elementInfo, strTemp, &readData.Order) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("LocationID");
		if (GetValue(elementInfo, strTemp, &readData.LocateID) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionX");
		if (GetValue(elementInfo, strTemp, &readData.pt.x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionY");
		if (GetValue(elementInfo, strTemp, &readData.pt.y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Height");
		if (GetValue(elementInfo, strTemp, &readData.pt.t) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Tolerence");
		if (GetValue(elementInfo, strTemp, &readData.Tolerance) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Use");
		if (GetValue(elementInfo, strTemp, &readData.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("SeqType");
		if (GetValue(elementInfo, strTemp, &readData.Method) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertIndex");
		if (GetValue(elementInfo, strTemp, &readData.InsertNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Group");
		if (GetValue(elementInfo, strTemp, &readData.GroupNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Gantry");
		if (GetValue(elementInfo, strTemp, &readData.GantryNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		if (readData.Method == 3)
			readData.LocateID.Insert(0, _T("[Corr]"));

		SetMeasureHeight(readData);
	}

	return true;
}

bool CReadJobFile::Read_TRAY(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* elementTray = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	TRAY_INFO readData = GetTray(1);
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strTray;
	elementTray = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (elementTray == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strTrayInfo = _T("TrayInfo");
	long trayCount = 1;

	for (tinyxml2::XMLElement* elementTrayInfo = elementTray->FirstChildElement(ToStdString(strTrayInfo).c_str()); elementTrayInfo != 0; elementTrayInfo = elementTrayInfo->NextSiblingElement(ToStdString(strTrayInfo).c_str())) {
		strTemp = _T("Name");
		if (GetValue(elementTrayInfo, strTemp, &readData.Name) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("MaxIndex");
		if (GetValue(elementTrayInfo, strTemp, &readData.MaxPocket) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		CString strTrayIndexInfo = _T("TrayIndexInfo");
		long trayIndex = 0;

		for (tinyxml2::XMLElement* elementTrayIndexInfo = elementTrayInfo->FirstChildElement(ToStdString(strTrayIndexInfo).c_str()); elementTrayIndexInfo != 0; elementTrayIndexInfo = elementTrayIndexInfo->NextSiblingElement(ToStdString(strTrayIndexInfo).c_str())) {
			if (trayIndex >= MAXPOCKETNO) {
				TRACE(_T("[PWR] %s %s Max Count Over\n"), strFunc, readData.Name);
				return false;
			}

			strTemp = _T("OffsetX");
			if (GetValue(elementTrayIndexInfo, strTemp, &readData.pt[trayIndex].x) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			strTemp = _T("OffsetY");
			if (GetValue(elementTrayIndexInfo, strTemp, &readData.pt[trayIndex].y) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			trayIndex++;
		}

		if (readData.MaxPocket != trayIndex) {
			TRACE(_T("[PWR] %s %s Count Missmatch(%d != %d)\n"), strFunc, readData.Name, readData.MaxPocket, trayIndex);
			return false;
		}

		SetTray(readData, trayCount);
		trayCount++;
	}

	return true;
}

bool CReadJobFile::Read_AVOIDMOTION(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	MEASUREHEIGHT readData = GetMeasureHeight(1);
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strAvoid;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strInfo = _T("AvoidInfo");
	CString strLocateID = _T("");
	Point_XYRZ xyrz;
	xyrz.x = xyrz.y = xyrz.r = xyrz.z = 0.0;
	long insertNo = 0, Order = 0, Use = 0;

	for (tinyxml2::XMLElement* elementInfo = element->FirstChildElement(ToStdString(strInfo).c_str()); elementInfo != 0; elementInfo = elementInfo->NextSiblingElement(ToStdString(strInfo).c_str())) {
		strTemp = _T("LocationID");
		if (GetValue(elementInfo, strTemp, &strLocateID) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Order");
		if (GetValue(elementInfo, strTemp, &Order) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("InsertIndex");
		if (GetValue(elementInfo, strTemp, &insertNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionX");
		if (GetValue(elementInfo, strTemp, &xyrz.x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionY");
		if (GetValue(elementInfo, strTemp, &xyrz.y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionR");
		if (GetValue(elementInfo, strTemp, &xyrz.r) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionZ");
		if (GetValue(elementInfo, strTemp, &xyrz.z) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		if (xyrz.z < 5.0) // 최소 Avoid 안전 높이
		{
			xyrz.z = 5.0;
		}

		strTemp = _T("Use");
		if (GetValue(elementInfo, strTemp, &Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Type");
		long timing = 0;
		if (GetValue(elementInfo, strTemp, &timing) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			timing = 0;
		}

		SetAvoidMotion(insertNo, Order, Use, xyrz, timing);
	}

	return true;
}

bool CReadJobFile::Read_PartDrop(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	PART_DROP readData = GetPartDrop();
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strCamDroppedObjectInSpect;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Use");
	if (GetValue(element, strTemp, &readData.Use) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("LedTop");
	if (GetValue(element, strTemp, &readData.led.Top) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("LedMiddle");
	if (GetValue(element, strTemp, &readData.led.Mid) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("LedBottom");
	if (GetValue(element, strTemp, &readData.led.Bot) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	SetPartDrop(readData);

	return true;
}

bool CReadJobFile::Read_DivideInspect(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	DIVIDE_INSPECT readData = GetDivideInspect(1);
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strDivision;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strInfo = _T("DivisionInfo");

	for (tinyxml2::XMLElement* elementInfo = element->FirstChildElement(ToStdString(strInfo).c_str()); elementInfo != 0; elementInfo = elementInfo->NextSiblingElement(ToStdString(strInfo).c_str())) {
		strTemp = _T("Feeder");
		if (GetValue(elementInfo, strTemp, &readData.FeederNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Package");
		if (GetValue(elementInfo, strTemp, &readData.PackageName) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Package");
		if (GetValue(elementInfo, strTemp, &readData.PackageName) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Count");
		if (GetValue(elementInfo, strTemp, &readData.Count) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		CString strPositionInfo = _T("DivisionPositionInfo");
		long divideCount = 0;

		for (tinyxml2::XMLElement* elementPositionInfo = elementInfo->FirstChildElement(ToStdString(strPositionInfo).c_str());
			elementPositionInfo != 0;
			elementPositionInfo = elementPositionInfo->NextSiblingElement(ToStdString(strPositionInfo).c_str())) {
			if (divideCount >= DIVIDE_INSPECT_MAX_COUNT) {
				TRACE(_T("[PWR] %s %s Max Count Over\n"), strFunc, readData.PackageName);
				return false;
			}

			strTemp = _T("OffsetX");
			if (GetValue(elementPositionInfo, strTemp, &readData.Offset[divideCount].x) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			strTemp = _T("OffsetY");
			if (GetValue(elementPositionInfo, strTemp, &readData.Offset[divideCount].y) == false) {
				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
				return false;
			}

			divideCount++;
		}

		if (readData.Count != divideCount) {
			TRACE(_T("[PWR] %s %s Count Missmatch(%d != %d)\n"), strFunc, readData.PackageName, readData.Count, divideCount);
			return false;
		}

		if (readData.Count > 0) {
			readData.Use = true;
		}
		else {
			readData.Use = false;
		}
		SetDivideInspect(readData);
	}

	return true;
}

bool CReadJobFile::Read_PartPress(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	PART_PRESS readData = GetPartPress(1);
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strPartPress;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	long readCnt = 1;

	CString strInfo = _T("ComponentPressInfo");
	for (tinyxml2::XMLElement* elementInfo = element->FirstChildElement(ToStdString(strInfo).c_str()); elementInfo != 0; elementInfo = elementInfo->NextSiblingElement(ToStdString(strInfo).c_str())) {
		strTemp = _T("InsertIndex");
		if (GetValue(elementInfo, strTemp, &readData.InsertNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Order");
		if (GetValue(elementInfo, strTemp, &readData.Order) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("LocationID");
		if (GetValue(elementInfo, strTemp, &readData.LocationID) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionX");
		if (GetValue(elementInfo, strTemp, &readData.pt.x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionY");
		if (GetValue(elementInfo, strTemp, &readData.pt.y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionR");
		if (GetValue(elementInfo, strTemp, &readData.pt.r) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PositionZ");
		if (GetValue(elementInfo, strTemp, &readData.pt.z) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Head");
		if (GetValue(elementInfo, strTemp, &readData.HeadNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Nozzle");
		if (GetValue(elementInfo, strTemp, &readData.NozzleNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("LowSpeedDistance");
		if (GetValue(elementInfo, strTemp, &readData.LowDistance) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("LowSpeed");
		if (GetValue(elementInfo, strTemp, &readData.LowSpeed) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		readData.LowSpeed = readData.LowSpeed / 100.0;

		strTemp = _T("TorqueLimit");
		if (GetValue(elementInfo, strTemp, &readData.TorqueLimit) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Use");
		if (GetValue(elementInfo, strTemp, &readData.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("PressDelay");
		if (GetValue(elementInfo, strTemp, &readData.PressDelay) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		SetPartPress(readCnt, readData);
		readCnt++;
	}

	return true;
}

bool CReadJobFile::Read_BlockSkipHM(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	BLOCKSKIP_HM readData;
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strBlockSkipHM;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	CString strInfo = _T("BlockSkipInfo");
	for (tinyxml2::XMLElement* elementInfo = element->FirstChildElement(ToStdString(strInfo).c_str()); elementInfo != 0; elementInfo = elementInfo->NextSiblingElement(ToStdString(strInfo).c_str())) {
		strTemp = _T("Number");
		if (GetValue(elementInfo, strTemp, &readData.BlockNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Use");
		if (GetValue(elementInfo, strTemp, &readData.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("OffsetX");
		if (GetValue(elementInfo, strTemp, &readData.Pt.x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("OffsetY");
		if (GetValue(elementInfo, strTemp, &readData.Pt.y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Height");
		if (GetValue(elementInfo, strTemp, &readData.Height) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Tolerence");
		if (GetValue(elementInfo, strTemp, &readData.Tolerence) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		SetBlockSkipHM(readData);
	}

	return true;
}

bool CReadJobFile::Read_Roller(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	RollerConveyorData rollerData;
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strRollerConveyor;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("Use"); // 
	if (GetValue(element, strTemp, &rollerData.Use) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("RollerForceLimit");
	if (GetValue(element, strTemp, &rollerData.RollerForceLimit) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	setRollerConveyorData(rollerData);
	return true;
}

bool CReadJobFile::Read_Clinching(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	ClinchingData readData;
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	if (GetClinchingUse() == false) {
		return true;
	}

	strTemp = m_strClinching;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	long readCnt = 1;

	CString strInfo = _T("ClinchingInfo");
	for (tinyxml2::XMLElement* elementInfo = element->FirstChildElement(ToStdString(strInfo).c_str()); elementInfo != 0; elementInfo = elementInfo->NextSiblingElement(ToStdString(strInfo).c_str())) {
		strTemp = _T("InsertIndex");
		if (GetValue(elementInfo, strTemp, &readData.InsertNo) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("LocationID");
		if (GetValue(elementInfo, strTemp, &readData.LocationID) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Order");
		if (GetValue(elementInfo, strTemp, &readData.Order) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Phase");
		if (GetValue(elementInfo, strTemp, &readData.Phase) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("ClinchingMode");
		if (GetValue(elementInfo, strTemp, &readData.Mode) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("OffsetX");
		if (GetValue(elementInfo, strTemp, &readData.pt.x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("OffsetY");
		if (GetValue(elementInfo, strTemp, &readData.pt.y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("OffsetR");
		if (GetValue(elementInfo, strTemp, &readData.pt.r) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("OffsetZ");
		if (GetValue(elementInfo, strTemp, &readData.pt.z) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("OffsetC");
		if (GetValue(elementInfo, strTemp, &readData.pt.c) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		strTemp = _T("Speed");
		if (GetValue(elementInfo, strTemp, &readData.Speed) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		readData.Speed = readData.Speed / 100.0;

		strTemp = _T("Use");
		if (GetValue(elementInfo, strTemp, &readData.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		readData.CompenFiducial = true;
		AddClinching(readData);
	}

	return true;
}

bool CReadJobFile::Read_ClinchingStandby(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* element = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	Point_XYRZC readData;
	TRACE(_T("[PWR] %s Start\n"), strFunc);

	strTemp = m_strClinchingStandby;
	element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (element == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionX");
	if (GetValue(element, strTemp, &readData.x) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionY");
	if (GetValue(element, strTemp, &readData.y) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionR");
	if (GetValue(element, strTemp, &readData.r) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionZ");
	if (GetValue(element, strTemp, &readData.z) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	strTemp = _T("PositionC");
	if (GetValue(element, strTemp, &readData.c) == false) {
		TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
		return false;
	}

	SetClinchingStandby(readData);

	return true;
}

bool CReadJobFile::Read_Block(tinyxml2::XMLDocument* DocJobFile) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLElement* elementBlock = NULL;
	tinyxml2::XMLElement* elementTemp = NULL;
	tinyxml2::XMLHandle docHandle(DocJobFile);

	TRACE(_T("[PWR] %s Start\n"), strFunc);

	std::deque<ORIGIN> blockOrigins = std::deque<ORIGIN>();
	for (int i = 0; i < GetPcb().MaxBlockCount; i++) {
		blockOrigins.push_back(GetBlockOrigin(i));
	}

	//Block
	strTemp = m_strBlock;
	elementBlock = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
	if (elementBlock == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return false;
	}

	//BlockInfo
	const CString strBlockInfo = CString("BlockInfo");
	for (tinyxml2::XMLElement* elementBlockInfo = elementBlock->FirstChildElement(ToStdString(strBlockInfo).c_str()); elementBlockInfo != 0; elementBlockInfo = elementBlockInfo->NextSiblingElement(ToStdString(strBlockInfo).c_str())) {
		long blockIndex = 0;//0~

		//Index
		strTemp = _T("Index");
		if (GetValue(elementBlockInfo, strTemp, &blockIndex) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		ORIGIN blockOrigin = GetBlockOrigin(blockIndex);

		//Use
		strTemp = _T("Use");
		if (GetValue(elementBlockInfo, strTemp, &blockOrigin.Use) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		//OriginX
		strTemp = _T("OriginX");
		if (GetValue(elementBlockInfo, strTemp, &blockOrigin.pt.x) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		//OriginY
		strTemp = _T("OriginY");
		if (GetValue(elementBlockInfo, strTemp, &blockOrigin.pt.y) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		//OriginR
		strTemp = _T("OriginR");
		if (GetValue(elementBlockInfo, strTemp, &blockOrigin.pt.r) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		//Group
		strTemp = _T("Group");
		if (GetValue(elementBlockInfo, strTemp, &blockOrigin.Group) == false) {
			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
			return false;
		}

		SetBlockOrigin(blockOrigin, blockIndex + 1);
	}

	return true;
}

//
//bool CReadJobFile::Read_DumpTray(tinyxml2::XMLDocument* DocJobFile)
//{
//	CString strFunc(__func__);
//	CString strTemp;
//
//	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
//	tinyxml2::XMLElement* element = NULL;
//	tinyxml2::XMLElement* elementTemp = NULL;
//	tinyxml2::XMLHandle docHandle(DocJobFile);
//
//	TRACE(_T("[PWR] %s Start\n"), strFunc);
//
//	for (long dumpNo = 0; dumpNo < 2; dumpNo++)
//	{
//		CString trayName;
//		Point_XYRZ pt;
//		long nowPocket;
//		long headUse[MAXUSEDHEADNO] = {0, };
//
//		strTemp.Format(_T("DumpTray%d"), dumpNo + 1);
//		element = docHandle.FirstChildElement(ToStdString(m_strJobFile).c_str()).FirstChildElement(ToStdString(strTemp).c_str()).ToElement();
//		if (element == NULL)
//		{
//			TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
//			return false;
//		}
//
//		strTemp = _T("TrayName");
//		if (GetValue(element, strTemp, &trayName) == false)
//		{
//			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
//			return false;
//		}
//
//		strTemp = _T("PositionX");
//		if (GetValue(element, strTemp, &pt.x) == false)
//		{
//			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
//			return false;
//		}
//		strTemp = _T("PositionY");
//		if (GetValue(element, strTemp, &pt.y) == false)
//		{
//			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
//			return false;
//		}
//		strTemp = _T("PositionR");
//		if (GetValue(element, strTemp, &pt.r) == false)
//		{
//			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
//			return false;
//		}
//		strTemp = _T("PositionZ");
//		if (GetValue(element, strTemp, &pt.z) == false)
//		{
//			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
//			return false;
//		}
//
//		strTemp = _T("TrayIndex");
//		if (GetValue(element, strTemp, &nowPocket) == false)
//		{
//			TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
//			return false;
//		}
//
//		for (long headNo = 0; headNo < GetZAxisCount(); headNo++)
//		{
//			strTemp.Format(_T("Head%dUse"), headNo + 1);
//			if (GetValue(element, strTemp, &headUse[headNo]) == false)
//			{
//				TRACE(_T("[PWR] %s %s fail\n"), strFunc, strTemp);
//				return false;
//			}
//		}
//		SLIDING_DUMPBOX DataDumpTray;
//		TRAY_INFO trayInfo;
//
//		if (GetTrayFromName(trayName, &trayInfo) == false)
//		{
//			TRACE(_T("[PWR] %s %s tray find fail\n"), strFunc, trayName);
//			return false;
//		}
//
//		DataDumpTray.NowPocket = nowPocket;
//		DataDumpTray.ptRef = pt;
//
//		CopyMemory(DataDumpTray.PtOffset, trayInfo.pt, sizeof(DataDumpTray.PtOffset));
//
//		for (long headNo = 0; headNo < GetZAxisCount(); headNo++)
//		{
//			if (headUse[headNo] == 1)
//			{
//				DataDumpTray.AssignZAxis.push_back(GetZAxisFromHeadNo(FRONT_GANTRY, headNo + 1));
//			}
//		}
//
//		gcTrayDumpBox->SetBoxInfo();
//	}
//
//	return false;
//}

bool CReadJobFile::SetInsertInfo(INSERT_INFO Insert, long InsertNo) {
	if (InsertNo < 1 || InsertNo > MAXINSERTNO) {
		TRACE(_T("[PWR] SetInsertInfo InsertNo Error Insert(%d) \n"), InsertNo);
		return false;
	}

	if (Insert.PickOrder == 0) {
		TRACE(_T("[PWR] PickOrder Error Insert(%d) index(%d) Step(%d) Use(%d) PickOrder(%d)\n"),
			InsertNo, Insert.index, Insert.Step, Insert.Use, Insert.PickOrder);

		return false;
	}

	if (Insert.InsertOrder == 0) {
		TRACE(_T("[PWR] InsertOrder ErrorInsert(%d) index(%d) Step(%d) Use(%d) InsertOrder(%d)\n"),
			InsertNo, Insert.index, Insert.Step, Insert.Use, Insert.InsertOrder);
		return false;

	}

	if (GetPcb().UseBlockType == PCB_SINGLE)//Single 쓰면 무조건 0블록으로 가정하고 생산. -> HMI가 바꿔주는게 낫나?
	{
		const long oldBlockNo = Insert.BlockNo;
		Insert.BlockNo = 0;
		TRACE("[PWR] Loc(%s) BlockNo is changed from [%d] to [%d] due to [PCB BlockType SINGLE].", (CStringA)Insert.LocationID, oldBlockNo, Insert.BlockNo);
	}
	else if (GetPcb().UseBlockType == PCB_MAXTRIX || GetPcb().UseBlockType == PCB_NON_MAXTRIX)//Single이 아닐 때에 BlockNo 가 0이면 알람!
	{
		if (Insert.BlockNo == 0) {
			SendAlarm(JOBFILE_READSTRING_FAIL, L"BlockNo == 0 while PCB BlockType is (NON)MATRIX");
			return false;
		}
	}

	m_InsertInfo[InsertNo - 1] = Insert;
	m_InsertInfo[InsertNo - 1].pt.z = GetInsertByZ(FRONT_GANTRY);
	TRACE(_T("[PWR] Loc(%s) Insert(%d) index(%d) Step(%d) Use(%d) FeederNo(%03d) PickOrder(%d) InsertOrder(%d)\n"),
		Insert.LocationID, InsertNo, Insert.index, Insert.Step, Insert.Use, Insert.FeederNo, Insert.PickOrder, Insert.InsertOrder);
	TRACE(_T("[PWR] HeadNo(%d) XYRZ(%.3f,%.3f,%.3f,%.3f) BlockNo:%03d NozzleNo:%d RecogTable:%d\n"),
		Insert.HeadNo, Insert.pt.x, Insert.pt.y, Insert.pt.r, Insert.pt.z, Insert.BlockNo, Insert.NozzleNo, Insert.RecogTable);

	return true;
}

INSERT_INFO CReadJobFile::GetInsertInfo(long InsertNo) {
	INSERT_INFO data;

	InitInsertInfo(&data);

	if (InsertNo < 1 || InsertNo > MAXINSERTNO) {
		TRACE(_T("[PWR] GetInsertInfo InsertNo Error Insert(%d) \n"), InsertNo);
		return data;
	}

	data = m_InsertInfo[InsertNo - 1];
	return data;
}

INSERT CReadJobFile::GetInsert(long InsertNo) {
	INSERT data1;
	INSERT_INFO data2 = GetInsertInfo(InsertNo);

	data1.index = data2.index;
	data1.Step = data2.Step;
	data1.Use = data2.Use;
	data1.FeederNo = data2.FeederNo;
	data1.PickOrder = data2.PickOrder;
	data1.InsertOrder = data2.InsertOrder;
	data1.HeadNo = data2.HeadNo;
	data1.pt = data2.pt;
	data1.BlockNo = data2.BlockNo;
	data1.NozzleNo = data2.NozzleNo;
	data1.RecogTable = data2.RecogTable;
	data1.InsertOffset = 0.000;

	return data1;
}

long CReadJobFile::GetInsertNo(long blockNo, long index) {
	long insertNo = 0;
	for (int i = 0; i < MAXINSERTNO; i++) {
		if (m_InsertInfo[i].BlockNo == blockNo && m_InsertInfo[i].index == index) {
			insertNo = i;
			break;
		}
	}

	return insertNo;
}

bool CReadJobFile::Read_TRAY_DIRECT(CString fileName, CString trayName, TRAY_INFO* data) {
	CString strFunc(__func__);
	CString strTemp;

	tinyxml2::XMLError ErrXML = tinyxml2::XMLError::XML_SUCCESS;
	tinyxml2::XMLDocument DocJobFile;
	tinyxml2::XMLElement* elementTray = NULL;

	bool readResult = false;
	long trayCnt = 0;

	TRACE(_T("[PWR] %s Start\n"), strFunc);

	ErrXML = DocJobFile.LoadFile(ToStdString(fileName).c_str());
	if (ErrXML != tinyxml2::XMLError::XML_SUCCESS) {
		TRACE(_T("[PWR] %s Error(%d,%s)\n"), strFunc, ErrXML, GetXMLError(ErrXML));
		return readResult;
	}

	tinyxml2::XMLHandle docHandle(DocJobFile);


	strTemp = trayName;
	elementTray = docHandle.FirstChildElement("TrayFeederList").ToElement();
	if (elementTray == NULL) {
		TRACE(_T("[PWR] %s %s Null\n"), strFunc, strTemp);
		return readResult;
	}

	for (tinyxml2::XMLElement* elementTrayInfo = elementTray->FirstChildElement("TrayFeeder"); elementTrayInfo != 0; elementTrayInfo = elementTrayInfo->NextSiblingElement("TrayFeeder")) {
		if (elementTrayInfo->Attribute("TrayName", ToStdString(trayName).c_str())) {
			data->Name = trayName;
			for (tinyxml2::XMLElement* elementTrayPosition = elementTrayInfo->FirstChildElement("TrayPosition"); elementTrayPosition != 0; elementTrayPosition = elementTrayPosition->NextSiblingElement("TrayPosition")) {
				data->pt[trayCnt].x = elementTrayPosition->FindAttribute("OffsetX")->DoubleValue();
				data->pt[trayCnt].y = elementTrayPosition->FindAttribute("OffsetY")->DoubleValue();

				trayCnt++;
			}

			data->MaxPocket = trayCnt;

			TRACE(_T("[PWR] Tray Name:%s Count:%d\n"), data->Name, data->MaxPocket);

			for (size_t i = 0; i < trayCnt; i++) {
				TRACE(_T("[PWR] Tray XY:%.3f, %.3f\n"), data->pt[i].x, data->pt[i].y);

			}

			readResult = true;
			break;
		}
	}

	TRACE(_T("[PWR] %s Complete\n"), strFunc);

	return readResult;
}

std::string CReadJobFile::ToStdString(CString strText) {
	std::string strTemp = CT2CA(strText);

	return strTemp;
}

CString CReadJobFile::GetXMLError(tinyxml2::XMLError ErrXML) {
	CString strErr(tinyxml2::XMLDocument::ErrorIDToName(ErrXML));
	return strErr;
}


bool CReadJobFile::GetValue(tinyxml2::XMLElement* element, CString name, long* result) {
	int value = 0;

	if (element == NULL) {
		return false;
	}

	tinyxml2::XMLElement* elementTemp = element->FirstChildElement(ToStdString(name).c_str());

	if (elementTemp == NULL || elementTemp->QueryIntText(&value) != tinyxml2::XMLError::XML_SUCCESS) {
		return false;
	}

	*result = (long)value;

	return true;
}

bool CReadJobFile::GetValue(tinyxml2::XMLElement* element, CString name, CString* strText) {
	CString strTemp;
	strTemp.Empty();

	if (element == NULL) {
		return false;
	}

	tinyxml2::XMLElement* elementTemp = element->FirstChildElement(ToStdString(name).c_str());

	if (elementTemp == NULL) {
		return false;
	}

	const char* textPtr = elementTemp->GetText();
	if (textPtr != NULL) {
		strTemp = CString(textPtr);
	}
	else {
		strTemp.Empty();
	}

	if (strTemp.IsEmpty() == true) {
		return false;
	}

	*strText = strTemp;
	return true;
}

bool CReadJobFile::GetValue(tinyxml2::XMLElement* element, CString name, bool* result) {
	bool value = false;
	if (element == NULL) {
		return false;
	}

	tinyxml2::XMLElement* elementTemp = element->FirstChildElement(ToStdString(name).c_str());

	if (elementTemp == NULL || elementTemp->QueryBoolText(&value) != tinyxml2::XMLError::XML_SUCCESS) {
		return false;
	}

	*result = value;

	return true;
}

bool CReadJobFile::GetValue(tinyxml2::XMLElement* element, CString name, double* result) {
	double value = 0.000;
	if (element == NULL) {
		return false;
	}

	tinyxml2::XMLElement* elementTemp = element->FirstChildElement(ToStdString(name).c_str());

	if (elementTemp == NULL || elementTemp->QueryDoubleText(&value) != tinyxml2::XMLError::XML_SUCCESS) {
		return false;
	}

	*result = value;

	return true;
}

void CReadJobFile::SetMeasureHeightTotal(long Count) {
	m_MeasureHeightTotal = Count;
	TRACE(_T("[PWR] SetMeasureHeightTotal(%d)\n"), Count);
}

long CReadJobFile::GetMeasureHeightTotal() {
	return m_MeasureHeightTotal;
}


void CReadJobFile::SetBarcode(BARCODE Barcode, long MaxIndex) {
	m_Barcode = Barcode;
	TRACE(_T("[PWR] SetBarcode Use:%d Blue:%d Red:%d Mes.Use:%d BarcodeType:%d\n"), Barcode.Use, Barcode.Led.Blue, Barcode.Led.Red, Barcode.Mes.Use, Barcode.Type);
	for (long Index = 0; Index < MaxIndex; ++Index) {
		TRACE(_T("[PWR] Barcode Index(%03d) X,Y,%.3f,%.3f\n"), Index, Barcode.pt[Index].x, Barcode.pt[Index].y);
	}
	if (m_Barcode.Use == 2 && m_Barcode.Mes.Use == 3)
		SetConvBarcodeKeyenceUse(true);
	else
		SetConvBarcodeKeyenceUse(false);
}

void CReadJobFile::SetBarcodeBlock1(BARCODE Barcode, long MaxIndex) {
	m_BarcodeBlock1 = Barcode;
	TRACE(_T("[PWR] SetBarcodeBlock1 Use:%d Blue:%d Red:%d Mes.Use:%d BarcodeType:%d\n"), Barcode.Use, Barcode.Led.Blue, Barcode.Led.Red, Barcode.Mes.Use, Barcode.Type);
	for (long Index = 0; Index < MaxIndex; ++Index) {
		TRACE(_T("[PWR] Barcode Index(%03d) X,Y,%.3f,%.3f\n"), Index, Barcode.pt[Index].x, Barcode.pt[Index].y);
	}
}

void CReadJobFile::SetBarcodeBlock2(BARCODE Barcode, long MaxIndex) {
	m_BarcodeBlock2 = Barcode;
	TRACE(_T("[PWR] SetBarcodeBlock2 Use:%d Blue:%d Red:%d Mes.Use:%d BarcodeType:%d\n"), Barcode.Use, Barcode.Led.Blue, Barcode.Led.Red, Barcode.Mes.Use, Barcode.Type);
	for (long Index = 0; Index < MaxIndex; ++Index) {
		TRACE(_T("[PWR] Barcode Index(%03d) X,Y,%.3f,%.3f\n"), Index, Barcode.pt[Index].x, Barcode.pt[Index].y);
	}
}

BARCODE CReadJobFile::GetBarcode() {
	BARCODE Data;
	Data = m_Barcode;
	TRACE(_T("[PWR] GetBarcode0 Use:%d Blue:%d Red:%d Mes.Use:%d\n"), Data.Use, Data.Led.Blue, Data.Led.Red, Data.Mes.Use);
	return Data;
}

BARCODE CReadJobFile::GetBarcodeBlock1() {
	BARCODE Barcode;
	Barcode = m_BarcodeBlock1;
	TRACE(_T("[PWR] GetBarcode1 Use:%d Blue:%d Red:%d Mes.Use:%d Type:%d\n"), Barcode.Use, Barcode.Led.Blue, Barcode.Led.Red, Barcode.Mes.Use, Barcode.Type);
	return Barcode;
}

BARCODE CReadJobFile::GetBarcodeBlock2() {
	BARCODE Barcode;
	Barcode = m_BarcodeBlock2;
	TRACE(_T("[PWR] GetBarcode2 Use:%d Blue:%d Red:%d Mes.Use:%d Type:%d\n"), Barcode.Use, Barcode.Led.Blue, Barcode.Led.Red, Barcode.Mes.Use, Barcode.Type);
	return Barcode;
}

void CReadJobFile::SetBlockSkipHM(BLOCKSKIP_HM Data) {
	long BlockNo = Data.BlockNo;

	if (0 < BlockNo && BlockNo <= MAXBLOCKNO) {
		m_BlockSkipHM[BlockNo - 1] = Data;
		TRACE(_T("[PWR] SetBlockSkipHM Block:%d Use:%d XY:%.3f,%.3f Height:%.3f Tol:%.3f\n"), Data.BlockNo, Data.Use, Data.Pt.x, Data.Pt.y, Data.Height, Data.Tolerence);
	}
}

BLOCKSKIP_HM CReadJobFile::GetBlockSkipHM(long BlockNo) {
	BLOCKSKIP_HM data;
	ZeroMemory(&data, sizeof(data));

	if (0 < BlockNo && BlockNo <= MAXBLOCKNO) {
		data = m_BlockSkipHM[BlockNo - 1];
	}

	return data;
}

