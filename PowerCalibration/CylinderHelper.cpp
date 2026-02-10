// CylinderHelper.cpp: 구현 파일
//

#include "pch.h"
#include "CylinderHelper.h"
#include "AxisInformation.h"
#include "resource.h"//이거 맨 위로 옮기면 컴파일 안된다....
#include "STFMagazine.h"
#include "SingleTrayFeeder.h"
#include "Trace.h"
#include "SingleTrayFeederDB.h"
#include "CPowerIO.h"
#include "SingleTrayFeederIO.h"
#include <set>
#include "CSqlite3File.h"

//#include "ExecutionResult.h"
//#include "tinyxml2.h"
//#include <filesystem>//폴더생성을 위해
//#include <string>
//#include "../../../../Header/IODefine.h"
//#include "CPowerIO.h"
//#include "CMachineInit.h"
//#include "CTokenizer.h"
//#include "GlobalData.h"

// CylinderHelper 대화 상자

IMPLEMENT_DYNAMIC(CylinderHelper, CDialogEx)

CylinderHelper::CylinderHelper(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_DIALOG_FOR_CYLINDER_HELPER_BUTTON, pParent)
	//, lpctstrForMessageBox(L"**No Message")
	//, wmx3ApiAdapter(WMX3ApiAdapter::GetInstance())
	//, selectedIndexOfCylinders(-1)
	//, reps(-1)
	//, executionResult(new ExecutionResult())
	//, delay(0)
{
}

CylinderHelper::~CylinderHelper() {
}

void CylinderHelper::DoDataExchange(CDataExchange* pDX) {
	CDialogEx::DoDataExchange(pDX);
	//DDX_Control(pDX, IDC_DEVICE_STATUS, deviceStatus);
	//DDX_Control(pDX, IDC_STATIC_MESSAGE_FOR_TEST, staticMessageForTest);
	//DDX_Control(pDX, IDC_LISTBOX_FOR_CYLINDER, listBoxForCylinder);
	//DDX_Control(pDX, IDC_EDITCONTROL_FOR_REPS, editControlForReps);
	//DDX_Control(pDX, IDC_COMBOBOX_FOR_CYLINDER, comboBoxForCylinder);
	//DDX_Control(pDX, IDC_STATIC_TEXT_FOR_CYLINDER_AND_REPS, staticTextForCylinderAndReps);
	//DDX_Control(pDX, IDC_EDITCONTROL_FOR_WAIT_TIME_BEFORE_FORWARD, editControlForWaitTimeBeforeForward);
	//DDX_Control(pDX, IDC_EDITCONTROL_FOR_WAIT_TIME_BEFORE_BACKWARD, editControlForWaitTimeBeforeBackward);
	//DDX_Control(pDX, IDC_CHECKBOX_FOR_USING_SAME_WAIT_TIME, checkBoxForUsingSameWaitTime);
	//DDX_Control(pDX, IDC_STATIC_TEXT_FOR_BOTH_WAIT_TIME, staticTextForBothWaitTime);
	//DDX_Control(pDX, IDC_BUTTON_FOR_EXECUTION, buttonForExecution);
	//DDX_Control(pDX, IDC_EDITCONTROL_FOR_MESSAGE_FROM_THREAD, editControlForMessageFromThread);
	DDX_Control(pDX, IDC_EDIT_FOR_CMD_1, editControlForCMD1);
	DDX_Control(pDX, IDC_EDIT_FOR_CMD_2, editControlForCMD2);
	DDX_Control(pDX, IDC_EDIT_FOR_CMD_3, editControlForCMD3);
	DDX_Control(pDX, IDC_EDIT_FOR_CMD_MSG, editControlForCMD_MSG);
	DDX_Control(pDX, IDC_STATIC_TEXT_FOR_CMD_MSG_SHOW, staticTextForCMD_MSG_Show);
}

BEGIN_MESSAGE_MAP(CylinderHelper, CDialogEx)
	//ON_BN_CLICKED(IDC_CREATE_DEVICE_BUTTON, &CylinderHelper::OnBnClickedCreateDeviceButton)
	//ON_BN_CLICKED(IDC_CLOSE_DEVICE_BUTTON, &CylinderHelper::OnBnClickedCloseDeviceButton)
	ON_BN_CLICKED(IDC_EXIT_BUTTON, &CylinderHelper::OnBnClickedExitButton)
	ON_WM_SYSCOMMAND()
	//ON_BN_CLICKED(IDC_BUTTON_FOR_MODE_CHECK, &CylinderHelper::OnBnClickedButtonForModeCheck)
	//ON_BN_CLICKED(IDC_BUTTON_FOR_TEST, &CylinderHelper::OnBnClickedButtonForTest)
	//ON_LBN_SELCHANGE(IDC_LISTBOX_FOR_CYLINDER, &CylinderHelper::OnLbnSelchangeListboxForCylinder)
	//ON_EN_CHANGE(IDC_EDITCONTROL_FOR_REPS, &CylinderHelper::OnEnChangeEditcontrolForReps)
	//ON_CBN_SELCHANGE(IDC_COMBOBOX_FOR_CYLINDER, &CylinderHelper::OnCbnSelchangeComboboxForCylinder)
	//ON_EN_CHANGE(IDC_EDITCONTROL_FOR_WAIT_TIME_BEFORE_FORWARD, &CylinderHelper::OnEnChangeEditcontrolForWaitTimeBeforeForward)
	//ON_EN_CHANGE(IDC_EDITCONTROL_FOR_WAIT_TIME_BEFORE_BACKWARD, &CylinderHelper::OnEnChangeEditcontrolForWaitTimeBeforeBackward)
	//ON_BN_CLICKED(IDC_CHECKBOX_FOR_USING_SAME_WAIT_TIME, &CylinderHelper::OnBnClickedCheckboxForUsingSameWaitTime)
	//ON_BN_CLICKED(IDC_BUTTON_FOR_EXECUTION, &CylinderHelper::OnBnClickedButtonForExecution)
	//ON_BN_CLICKED(IDC_BUTTON_FOR_FORCING_REAL_RUN_MODE, &CylinderHelper::OnBnClickedButtonForForcingRealRunMode)
	//ON_BN_CLICKED(IDC_BUTTON_FOR_LOAD_CYLINDERS, &CylinderHelper::OnBnClickedButtonForLoadCylinders)
	//ON_BN_CLICKED(IDC_BUTTON_FOR_STOP_NOW, &CylinderHelper::OnBnClickedButtonForStopNow)
	ON_BN_CLICKED(IDC_BUTTON_FOR_CALL_BACK_HMI, &CylinderHelper::OnBnClickedButtonForCallBackHmi)
	ON_EN_CHANGE(IDC_EDIT_FOR_CMD_1, &CylinderHelper::OnEnChangeEditForCmd1)
	ON_EN_CHANGE(IDC_EDIT_FOR_CMD_2, &CylinderHelper::OnEnChangeEditForCmd2)
	ON_EN_CHANGE(IDC_EDIT_FOR_CMD_3, &CylinderHelper::OnEnChangeEditForCmd3)
	ON_EN_CHANGE(IDC_EDIT_FOR_CMD_MSG, &CylinderHelper::OnEnChangeEditForCmdMsg)
	ON_BN_CLICKED(IDC_RADIO_TOWER_LAMP_ALARM, &CylinderHelper::OnBnClickedRadioTowerLampAlarm)
	ON_BN_CLICKED(IDC_RADIO_TOWER_LAMP_EMPTY, &CylinderHelper::OnBnClickedRadioTowerLampEmpty)
	ON_BN_CLICKED(IDC_RADIO_TOWER_LAMP_WAIT_PCB, &CylinderHelper::OnBnClickedRadioTowerLampWaitPcb)
	ON_BN_CLICKED(IDC_RADIO_TOWER_LAMP_IN_PCB, &CylinderHelper::OnBnClickedRadioTowerLampInPcb)
	ON_BN_CLICKED(IDC_RADIO_TOWER_LAMP_OUT_PCB, &CylinderHelper::OnBnClickedRadioTowerLampOutPcb)
	ON_BN_CLICKED(IDC_RADIO_TOWER_LAMP_RUN, &CylinderHelper::OnBnClickedRadioTowerLampRun)
	ON_BN_CLICKED(IDC_RADIO_TOWER_LAMP_NORMAL, &CylinderHelper::OnBnClickedRadioTowerLampNormal)
END_MESSAGE_MAP()

// CylinderHelper 메시지 처리기

/*
void CylinderHelper::OnBnClickedCreateDeviceButton()
{
	this->createMessageBoxIfItsFalse(this->wmx3ApiAdapter.CreateDevice(this->lpctstrForMessageBox, "Cylinder Helper"), this->lpctstrForMessageBox);
}

void CylinderHelper::OnBnClickedCloseDeviceButton()
{
	this->createMessageBoxIfItsFalse(this->wmx3ApiAdapter.CloseDevice(this->lpctstrForMessageBox), this->lpctstrForMessageBox);
}

void CylinderHelper::OnBnClickedButtonForModeCheck()
{
	const bool isSimulation = GetGlobalSimulationMode();

	if (isSimulation == false)
	{
		this->deviceStatus.SetWindowTextW(L"IT IS REAL RUN");
	}
	else
	{
		this->deviceStatus.SetWindowTextW(L"IT IS SIMULATION");
	}
	return;
}

void CylinderHelper::OnBnClickedButtonForTest()
{
	int itsZero = 0;
	const float meanForwardTime = static_cast<float>(0) / static_cast<float>(itsZero);
	CString cStringForMeanForwardTime;
	cStringForMeanForwardTime.Format(L"%0.3f", meanForwardTime);
	MessageBox(cStringForMeanForwardTime);



	//TRACE(_T("\n[PWR]\n[CylinderTester] : AllErrorLog\n%s\n%s\n[CylinderTester] : End Of AllErrorLog\n"), cstemp);




	ExecutionResult::EventSetsForEvent eventSetsButJustForIOAddressForForward;
	ExecutionResult::EventSetsForEvent eventSetsButJustForIOAddressForBackward;

	if (gcPowerIO->IsUsedIO(IN_FANC_CLAMP_LOCK) == false || gcPowerIO->IsUsedIO(IN_FANC_CLAMP_UNLOCK) == false || gcPowerIO->IsUsedIO(OUT_FANC_CLAMP_LOCK) == false)
	{
		//기본적으로 센서는 없으면 못쓰니까 바로 false. + OUT_UP 은 무조건 있다고 가정했기때문에 없으면 false.
		MessageBox(L"false");
	}

	if (
		WMX3ApiAdapter::getIOAddressAndIOBitFromgcPowerIO(IN_FANC_CLAMP_UNLOCK, eventSetsButJustForIOAddressForForward.inputEventSet.byteAddress, eventSetsButJustForIOAddressForForward.inputEventSet.bitAddress) == false
		||
		WMX3ApiAdapter::getIOAddressAndIOBitFromgcPowerIO(OUT_FANC_CLAMP_LOCK, eventSetsButJustForIOAddressForForward.outputEventSet.byteAddress, eventSetsButJustForIOAddressForForward.outputEventSet.bitAddress) == false
		||
		WMX3ApiAdapter::getIOAddressAndIOBitFromgcPowerIO(IN_FANC_CLAMP_LOCK, eventSetsButJustForIOAddressForBackward.inputEventSet.byteAddress, eventSetsButJustForIOAddressForBackward.inputEventSet.bitAddress) == false
		||
		WMX3ApiAdapter::getIOAddressAndIOBitFromgcPowerIO(OUT_FANC_CLAMP_UNLOCK, eventSetsButJustForIOAddressForBackward.outputEventSet.byteAddress, eventSetsButJustForIOAddressForBackward.outputEventSet.bitAddress) == false
		)
	{
		MessageBox(L"false");
	}
	else
	{
		MessageBox(L"true");
	}

	CString cs;

	cs.AppendFormat(L"**cylinderToMove**");
	cs.AppendFormat(L"\n");
	cs.AppendFormat(L"\n");
	cs.AppendFormat(L"\n");

	cs.AppendFormat(L"**eventSetsButJustForIOAddressForForward**");
	cs.AppendFormat(L"\n");
	cs.AppendFormat(L"input : (%d.%d) invert : (%u)", eventSetsButJustForIOAddressForForward.inputEventSet.byteAddress, eventSetsButJustForIOAddressForForward.inputEventSet.bitAddress, eventSetsButJustForIOAddressForForward.inputEventSet.invert);
	cs.AppendFormat(L"\n");
	cs.AppendFormat(L"output : (%d.%d) invert : (%u)", eventSetsButJustForIOAddressForForward.outputEventSet.byteAddress, eventSetsButJustForIOAddressForForward.outputEventSet.bitAddress, eventSetsButJustForIOAddressForForward.outputEventSet.invert);

	cs.AppendFormat(L"\n");
	cs.AppendFormat(L"\n");

	cs.AppendFormat(L"**eventSetsButJustForIOAddressForBackward**");
	cs.AppendFormat(L"\n");
	cs.AppendFormat(L"input : (%d.%d) invert : (%u)", eventSetsButJustForIOAddressForBackward.inputEventSet.byteAddress, eventSetsButJustForIOAddressForBackward.inputEventSet.bitAddress, eventSetsButJustForIOAddressForBackward.inputEventSet.invert);
	cs.AppendFormat(L"\n");
	cs.AppendFormat(L"output : (%d.%d) invert : (%u)", eventSetsButJustForIOAddressForBackward.outputEventSet.byteAddress, eventSetsButJustForIOAddressForBackward.outputEventSet.bitAddress, eventSetsButJustForIOAddressForBackward.outputEventSet.invert);
	cs.AppendFormat(L"\n");
	cs.AppendFormat(L"\n");

	MessageBox(cs);
	cs.Empty();



{//
	//this->executionResultDialog->CloseWindow();//이거 아직 정확히 모르겠다 .작동원리

	//executionResultDialog->staticTextForPrint.SetWindowTextW(L"hi?");

	//if (this->executionResult->isBeingUsed == false)
	//{
	//	CString cs;
	//	cs.Format(L"123123123\n");
	//	for (int i = 0; i < this->executionResult->repetitions; i++)
	//	{
	//		cs.AppendFormat(L"%llu ", this->executionResult->timeToMoveForward[i]);
	//		cs.AppendFormat(L"%llu \n", this->executionResult->timeToMoveBackward[i]);
	//	}
	//	this->executionResultDialog->staticTextForPrint.SetWindowTextW(cs);
	//}
}

{//그냥 동작을 구분하려고 만든 중괄호 블럭입니다.(임시?)
	//1202에서 읽어서 표시하는 동작.

	//const int unSignedCharFrom1202 = this->wmx3ApiAdapter.Read8BytesFrom1202();
	//CString cString;
	//this->fromIntToCStringInBinary(unSignedCharFrom1202, cString);
	//this->setTextOnThisStaticMessage(this->staticMessageForTest, cString);
	//cString.Empty();
}

}

void CylinderHelper::OnLbnSelchangeListboxForCylinder()
{

	{//임시로 메시지박스 출력으로 내용을 확인하자..
		const int selectedIndex = this->listBoxForCylinder.GetCurSel();//item이 없는 빈 곳을 클릭하면 -1반환.
		if (selectedIndex == -1)
		{
			return;
		}
		this->comboBoxForCylinder.SetCurSel(selectedIndex);
		this->updateStaticTextForCylinderAndReps();
		//this->listBoxForCylinder.GetText(selectedIndex, temp);//참고. index가 -1이면 매개변수가틀립니다 발생
	}
}
*/

/*
void CylinderHelper::createMessageBoxIfItsFalse(const bool trueOrFalse, LPCTSTR& lpctstrForMessageBox)
{
	if (trueOrFalse == false) {
		MessageBox(lpctstrForMessageBox);
	}
	lpctstrForMessageBox = L"**invalid message content";
}

void CylinderHelper::createMessageBoxIfItsFalse(const bool trueOrFalse, CString& cStringForMessageBox)
{
	if (trueOrFalse == false)
	{
		if (cStringForMessageBox.IsEmpty() == true)
		{
			MessageBox(L"CString is Empty! : CylinderHelper::createMessageBoxIfItsFalse");
		}
		MessageBox(cStringForMessageBox);
	}
	cStringForMessageBox.Empty();
}

//입력받은 텍스트로 UI요소(StaticMessage)의 캡션(text)을 변경하는 함수입니다+ 아마 다른 함수를 사용할 것 같다.
void CylinderHelper::setTextOnThisStaticMessageAndFreeMemory(CStatic& StaticMessage, const char* Message)
{
	//사용법 example) this->setTextOnThisStaticMessageAndFreeMemory(this->deviceStatus, "안녕하세요?");
	CString OneTimeUseCString(Message);
	StaticMessage.SetWindowTextW(OneTimeUseCString);
	OneTimeUseCString.Empty(); return;
}

void CylinderHelper::setTextOnThisStaticMessage(CStatic& StaticMessage, CString& cStringInstance)
{
	StaticMessage.SetWindowTextW(cStringInstance);
}
*/

/*
void CylinderHelper::createMessageBox(CString& cStringInstance)
{
	MessageBox(cStringInstance);
}
*/

void CylinderHelper::OnBnClickedExitButton()//미완성.
{
	//닫기전에할일이있으면 여기에다가
	this->EndDialog(0); return;
}

/*
void CylinderHelper::checkIfDeviceIsStillValid()
{
	this->createMessageBoxIfItsFalse(this->wmx3ApiAdapter.ExitDialog(this->lpctstrForMessageBox), this->lpctstrForMessageBox);
}
*/

/*
void CylinderHelper::fromIntToCStringInBinary(const int inputInt, CString& cString)
{
	cString.Empty();

	if (inputInt < 0)
	{
		cString.Append(L"실패!!");
		CString cStringFromErrorCode;
		this->wmx3ApiAdapter.ErrorCodeToCString(inputInt * -1, cStringFromErrorCode);
		cString.AppendFormat(L" : %d : %s", (inputInt * -1), (LPCTSTR)cStringFromErrorCode);
		cStringFromErrorCode.Empty();
		return;
	}

	for (int i = 0; i < 8; i++)
	{
		if (((inputInt >> i) & 0b00000001) == 0b00000001)
		{
			cString.Append(L"1");
		}
		else
		{
			cString.Append(L"0");
		}
	}
	return;
}
*/

int CylinderHelper::getIntFromThisEditControl(CEdit& editControl) {
	CString CStringForEditControl;
	editControl.GetWindowTextW(CStringForEditControl);
	const int result = _ttoi(CStringForEditControl);//_ttoi는 무조건 int범위로 반환한다. (못읽으면 0 반환)
	CStringForEditControl.Empty();
	return result;
}

void CylinderHelper::OnSysCommand(UINT nID, LPARAM lParam) {
	if (nID == SC_CLOSE)//닫기버튼 또는 'ALT+F4' 처리
	{
		this->OnBnClickedExitButton();
		return;
	}
	CDialogEx::OnSysCommand(nID, lParam);
}

BOOL CylinderHelper::PreTranslateMessage(MSG* pMsg) {
	if (pMsg->message == WM_KEYDOWN) {
		if (pMsg->wParam == VK_ESCAPE)//esc키 처리
		{
			this->OnBnClickedExitButton();
			return true;
		}
		if (pMsg->wParam == VK_RETURN)//enter키 처리
		{
			if (pMsg->hwnd == GetDlgItem(IDC_EDIT_FOR_CMD_MSG)->m_hWnd)//만약 해당 edit control 에서 엔터키를 누르면..
			{
				this->OnBnClickedButtonForCallBackHmi();//바로 아래 CallBackHMI 누른것처럼 동작해라.
			}
			//MessageBox(L"**Enter Key Detected");
			return true;
		}
	}
	return CDialogEx::PreTranslateMessage(pMsg);
}

BOOL CylinderHelper::OnInitDialog() {
	CDialogEx::OnInitDialog();

	// TODO:  여기에 추가 초기화 작업을 추가합니다.
	{
		this->editControlForCMD1.SetWindowTextW(L"1");
		this->editControlForCMD2.SetWindowTextW(L"0");
		this->editControlForCMD3.SetWindowTextW(L"0");
		updateStaticTextForCMD_MSG_Show();
	}

	return TRUE;  // return TRUE unless you set the focus to a control
				  // 예외: OCX 속성 페이지는 FALSE를 반환해야 합니다.
}

/*
void CylinderHelper::OnEnChangeEditcontrolForReps()
{
	this->updateStaticTextForCylinderAndReps();
}

void CylinderHelper::OnCbnSelchangeComboboxForCylinder()
{
	const int selectedIndex = this->comboBoxForCylinder.GetCurSel();
	if (selectedIndex == -1) {
		MessageBox(L"선택된 항목이 없습니다. : CylinderHelper::OnCbnSelchangeComboboxForCylinder");
		return;
	}
	this->listBoxForCylinder.SetCurSel(selectedIndex);
	this->updateStaticTextForCylinderAndReps();
}


void CylinderHelper::updateStaticTextForCylinderAndReps()
{
	const int rawIntegerFromEditControlForReps = this->getIntFromThisEditControl(this->editControlForReps);
	const int reps = (rawIntegerFromEditControlForReps <= 0) ? 1 : rawIntegerFromEditControlForReps;
	this->reps = reps;
	const int selectedIndexOfCylinders = this->comboBoxForCylinder.GetCurSel();
	this->selectedIndexOfCylinders = selectedIndexOfCylinders;


	CString cStringForStaticTextForCylinderAndReps;
	CString cStringForCylinderName;
	ExecutionResult::CylinderToCString(static_cast<ExecutionResult::T>(selectedIndexOfCylinders), cStringForCylinderName);
	cStringForStaticTextForCylinderAndReps.Format(L"\" [%s] 실린더를 [%d]번 반복할게요. \"", (LPCTSTR)cStringForCylinderName, reps);
	this->staticTextForCylinderAndReps.SetWindowTextW(cStringForStaticTextForCylinderAndReps);
	cStringForStaticTextForCylinderAndReps.Empty();
	cStringForCylinderName.Empty();
}
*/

/*
void CylinderHelper::OnEnChangeEditcontrolForWaitTimeBeforeForward()
{
	this->OnBnClickedCheckboxForUsingSameWaitTime();
}

void CylinderHelper::OnEnChangeEditcontrolForWaitTimeBeforeBackward()
{
	return;//임시로 기능 제한을 위해 : 현재는 동일한 전/후진 대기시간 사용
	if (this->checkBoxForUsingSameWaitTime.GetCheck())
	{
		return;
	}
	this->updateStaticTextForBothWaitTime();
}

void CylinderHelper::OnBnClickedCheckboxForUsingSameWaitTime()
{
	//if (this->checkBoxForUsingSameWaitTime.GetCheck())
	if (true)//임시로 전후진 대기시간 동일하게 제한.
	{
		this->editControlForWaitTimeBeforeBackward.SetReadOnly(true);
		CString cStringForEditControlForWaitTimeBeforeForward;
		this->editControlForWaitTimeBeforeForward.GetWindowTextW(cStringForEditControlForWaitTimeBeforeForward);
		this->editControlForWaitTimeBeforeBackward.SetWindowTextW(cStringForEditControlForWaitTimeBeforeForward);
		cStringForEditControlForWaitTimeBeforeForward.Empty();
	}
	else
	{
		this->editControlForWaitTimeBeforeBackward.SetReadOnly(false);
	}
	this->updateStaticTextForBothWaitTime();
}
void CylinderHelper::OnBnClickedButtonForExecution()
{

	//this->executionResultDialog->ShowWindow(SW_SHOW);//여러번 호출 가능 닫혔을때 호출하면 또 열린다.

	//executionResultDialog->staticTextForPrint.SetWindowTextW(L"hi?");

	/*
	switch (this->selectedIndexOfCylinders)
	{
	case 0:
	{
		if (this->setEventsForStopperCylinderSequence() == true)
		{
			this->startThreadForStopperCylinderTimeCheck();
		}
		break;
	}
	case 1:
	{
		this->startThreadForPusherCylinderTimeCheck();
		//if (this->setEventsForPusherCylinderSequence() == true)
		//{
		//}
	}
	}//switch-case



	const int cylinderInIndexNumber = this->selectedIndexOfCylinders;
	const int delay = this->delay;
	const int reps = this->reps;

	//CString c;
	//c.Format(L"cylinder : %d, delay : %d, reps : %d", cylinderInIndexNumber, delay, reps);
	//MessageBox(c);

	if (cylinderInIndexNumber == -1)
	{
		return;
	}

	if (reps == -1)
	{
		return;
	}


	this->executionResult->cylinderToMove = static_cast<ExecutionResult::T>(cylinderInIndexNumber);

	//#4. 동작 실시
	if (this->executionResult->isBeingUsed == true)
	{
		//already working
		//strSendMsg.Append(L"20000");//
		return;
	}
	this->executionResult->repetitions = reps;
	this->executionResult->delay = delay;

	CWinThread* cWinThreadPointer = NULL;

	cWinThreadPointer = AfxBeginThread(WMX3ApiAdapter::staticFunctionForGeneralThreading, (LPVOID)this->executionResult);

	if (cWinThreadPointer == NULL)
	{
		//worker thread create failed
		//strSendMsg.Append(L"20000");//
		this->executionResult->isBeingUsed = false;
		return;
	}
	cWinThreadPointer->m_bAutoDelete = true;

	//#5. return
	//strSendMsg.Append(L"0");//정상이라는 뜻
	//return;

	return;//



	//this->startThreadForPusherCylinderTimeCheck();


	//this->tryXMLCreate();

	//map...
	//std::map<wmx3Api::IOSourceType, wmx3Api::IOAddress> testMap;

	//뭐하는동작? : 실린더 다 읽어보는 동작 -> 이미 적용함 OnInitDialog에
	//CString c;
	//Cylinder::CylinderToCString(Cylinder::T::PUSHER_PLATE, c);
	//for (int i = 0; i < 2147483647; i++)
	//{
	//	Cylinder::CylinderToCString(static_cast<Cylinder::T>(i), c);
	//	const int compareResult = c.Compare(L"**undefined_cylinder");
	//	if (compareResult != 0)
	//	{
	//		c.AppendFormat(L" %d", i);
	//		MessageBox(c);
	//		continue;
	//	}
	//	if (compareResult == 0)
	//	{
	//		c.AppendFormat(L" %d", i);
	//		MessageBox(c);
	//		c.Empty();
	//		break;
	//	}
	//	if (i == (2147483647 - 1))
	//	{
	//		MessageBox(L"**fatal error : CylinderHelper::OnBnClickedButtonForExecution : i is 2147483646");
	//		return;
	//	}
	//}

	//CString cStringForMessageBoxContent("double check please");

	//const int result = MessageBox(cStringForMessageBoxContent, L"정말 시작해도 되나요?", MB_OKCANCEL | MB_ICONEXCLAMATION);
	//if (result == 1)
	//{
	//	//MessageBox(L"확인을 눌렀다.");
	//}
	//else if (result == 2)
	//{
	//	//MessageBox(L"취소를 눌렀다.");
	//}
}

void CylinderHelper::OnBnClickedButtonForForcingRealRunMode()
{
	this->wmx3ApiAdapter.forceRealRun();
	this->deviceStatus.SetWindowTextW(L"IT IS REAL RUN");
}

void CylinderHelper::OnBnClickedButtonForLoadCylinders()
{
	const int maxReps = 100;

	for (int i = 0; i < maxReps; i++)
	{
		//i 대신에 0으로 지워야 제대로 지워지나?
		this->listBoxForCylinder.DeleteString(0);
		this->comboBoxForCylinder.DeleteString(0);
	}

	CString cStringForCylinderName;
	for (int i = 0; i < maxReps; i++)
	{
		ExecutionResult::CylinderToCString(static_cast<ExecutionResult::T>(i), cStringForCylinderName);
		if (i == 0 && cStringForCylinderName.IsEmpty() == true)
		{
			if (gcMachineInit == NULL)
			{
				MessageBox(L"MCS not initialized : gcMachineInit is NULL");
				return;
			}
			if (GetRunMode() != NORMAL_MODE)
			{
				MessageBox(L"MCS not initialized : NOT_NORMAL_MODE");
				return;
			}
			else
			{
				MessageBox(L"unknown : CylinderHelper::OnBnClickedButtonForLoadCylinders");
				return;
			}
		}
		if (cStringForCylinderName.IsEmpty() == true)
		{
			break;
		}
		else
		{
			this->listBoxForCylinder.InsertString(i, cStringForCylinderName);
			this->comboBoxForCylinder.InsertString(i, cStringForCylinderName);
			continue;
		}
	}
	cStringForCylinderName.Empty();
	this->listBoxForCylinder.SetCurSel(0);
	this->comboBoxForCylinder.SetCurSel(0);

	this->updateStaticTextForCylinderAndReps();
	this->updateStaticTextForBothWaitTime();
}

void CylinderHelper::OnBnClickedButtonForStopNow()
{
	if (this->executionResult->isBeingUsed == false)
	{
		return;
	}
	CString cs;
	if (this->wmx3ApiAdapter.setEmergencyMemoryOn(cs) == false)
	{
		MessageBox(cs);
	}
	cs.Empty();
	return;
}
*/

/*
void CylinderHelper::updateStaticTextForBothWaitTime()
{
	const int waitTimeBeforeForward  = this->getIntFromThisEditControl(this->editControlForWaitTimeBeforeForward);
	const int waitTimeBeforeBackward = this->getIntFromThisEditControl(this->editControlForWaitTimeBeforeBackward);

	CString cStringForStaticTextForBothWaitTime;
	cStringForStaticTextForBothWaitTime.AppendFormat(
		L"\" 후진완료->전진시작전에 [%d] 밀리초 기다릴게요. \"\n"
		, waitTimeBeforeForward);
	cStringForStaticTextForBothWaitTime.AppendFormat(
		L"\" 전진완료->후진시작전에 [%d] 밀리초 기다릴게요. \""
		, waitTimeBeforeBackward);

	this->staticTextForBothWaitTime.SetWindowTextW(cStringForStaticTextForBothWaitTime);
	cStringForStaticTextForBothWaitTime.Empty();

	this->delay = waitTimeBeforeForward;
}
*/

void CylinderHelper::OnBnClickedButtonForCallBackHmi() {
	const int CMD1 = this->getIntFromThisEditControl(this->editControlForCMD1);
	const int CMD2 = this->getIntFromThisEditControl(this->editControlForCMD2);
	const int CMD3 = this->getIntFromThisEditControl(this->editControlForCMD3);

	CString cStringForEditControlForCMD_MSG;
	this->editControlForCMD_MSG.GetWindowTextW(cStringForEditControlForCMD_MSG);

	CallbackHMI(CMD1, CMD2, CMD3, cStringForEditControlForCMD_MSG);

	cStringForEditControlForCMD_MSG.Empty();
}

void CylinderHelper::updateStaticTextForCMD_MSG_Show() {
	const int CMD1 = this->getIntFromThisEditControl(this->editControlForCMD1);
	const int CMD2 = this->getIntFromThisEditControl(this->editControlForCMD2);
	const int CMD3 = this->getIntFromThisEditControl(this->editControlForCMD3);

	CString cStringForEditControlForCMD_MSG;
	this->editControlForCMD_MSG.GetWindowTextW(cStringForEditControlForCMD_MSG);

	CString cStringForStaticTextForCMD_MSG_Show;
	cStringForStaticTextForCMD_MSG_Show.AppendFormat(L"%d,%d,%d %s", CMD1, CMD2, CMD3, (LPCTSTR)cStringForEditControlForCMD_MSG);
	this->staticTextForCMD_MSG_Show.SetWindowTextW(cStringForStaticTextForCMD_MSG_Show);

	cStringForStaticTextForCMD_MSG_Show.Empty();
	cStringForEditControlForCMD_MSG.Empty();
}

void CylinderHelper::OnEnChangeEditForCmd1() {
	// TODO:  RICHEDIT 컨트롤인 경우, 이 컨트롤은
	// CDialogEx::OnInitDialog() 함수를 재지정 
	//하고 마스크에 OR 연산하여 설정된 ENM_CHANGE 플래그를 지정하여 CRichEditCtrl().SetEventMask()를 호출하지 않으면
	// 이 알림 메시지를 보내지 않습니다.

	// TODO:  여기에 컨트롤 알림 처리기 코드를 추가합니다.
	this->updateStaticTextForCMD_MSG_Show();
}

void CylinderHelper::OnEnChangeEditForCmd2() {
	// TODO:  RICHEDIT 컨트롤인 경우, 이 컨트롤은
	// CDialogEx::OnInitDialog() 함수를 재지정 
	//하고 마스크에 OR 연산하여 설정된 ENM_CHANGE 플래그를 지정하여 CRichEditCtrl().SetEventMask()를 호출하지 않으면
	// 이 알림 메시지를 보내지 않습니다.

	// TODO:  여기에 컨트롤 알림 처리기 코드를 추가합니다.
	this->updateStaticTextForCMD_MSG_Show();
}

void CylinderHelper::OnEnChangeEditForCmd3() {
	// TODO:  RICHEDIT 컨트롤인 경우, 이 컨트롤은
	// CDialogEx::OnInitDialog() 함수를 재지정 
	//하고 마스크에 OR 연산하여 설정된 ENM_CHANGE 플래그를 지정하여 CRichEditCtrl().SetEventMask()를 호출하지 않으면
	// 이 알림 메시지를 보내지 않습니다.

	// TODO:  여기에 컨트롤 알림 처리기 코드를 추가합니다.
	this->updateStaticTextForCMD_MSG_Show();
}

void CylinderHelper::OnEnChangeEditForCmdMsg() {
	// TODO:  RICHEDIT 컨트롤인 경우, 이 컨트롤은
	// CDialogEx::OnInitDialog() 함수를 재지정 
	//하고 마스크에 OR 연산하여 설정된 ENM_CHANGE 플래그를 지정하여 CRichEditCtrl().SetEventMask()를 호출하지 않으면
	// 이 알림 메시지를 보내지 않습니다.

	// TODO:  여기에 컨트롤 알림 처리기 코드를 추가합니다.
	this->updateStaticTextForCMD_MSG_Show();
}


void CylinderHelper::OnBnClickedRadioTowerLampAlarm()//A
{
	SingleTrayFeederDB::GetInstance().InitialTable();

	//SingleTrayFeederDB::GetInstance().getDB();

	//SingleTrayFeederDB::GetInstance().createDB();

	//std::queue<int> queue1;
	//queue1.push(1);
	//queue1.push(2);
	//queue1.push(3);
	//std::queue<int> queue2 = queue1;
	//while (true)
	//{
	//    if (queue2.empty() == true)
	//    {
	//        TRACE("[PWR] queue2 is empty. breaks.");//1 2 3 출력 이후 여기로 빠진다.
	//        break;
	//    }
	//    const int value = queue2.front();
	//    CString temp;
	//    temp.Format(L"[PWR] value is %d", value);//1 2 3 출력된다.
	//    TRACE("%s", (CStringA)temp);
	//    queue2.pop();
	//}
	//if (queue1.empty() == true)
	//{
	//    TRACE("[PWR] queue1 is empty.");
	//}
	//else
	//{
	//    TRACE("[PWR] queue1 is not empty.");//여기 걸린다.
	//}
}


void CylinderHelper::OnBnClickedRadioTowerLampEmpty() {
}


void CylinderHelper::OnBnClickedRadioTowerLampWaitPcb() {
	//SingleTrayFeederIO::GetInstance().StartMonitor();

	std::set<int> setA = std::set<int>();

	setA.insert(10);
	setA.insert(20);
	setA.insert(30);
	setA.insert(40);
	setA.insert(40);

	for (std::set<int>::iterator i = setA.begin(); i != setA.end(); i++) {
		int a = *i;
		TRACE("[PWR] a : %d", a);
	}

	setA.erase(setA.find(40));
	TRACE("trying to erase 40..");

	for (std::set<int>::iterator i = setA.begin(); i != setA.end(); i++) {
		int a = *i;
		TRACE("[PWR] a : %d", a);
	}

	TRACE("size is %llu", setA.size());

	return;
	setA.erase(setA.find(50));//여기서 런타임 에러 발생.
	TRACE("trying to erase 50..");

	for (std::set<int>::iterator i = setA.begin(); i != setA.end(); i++) {
		int a = *i;
		TRACE("[PWR] a : %d", a);
	}
}


void CylinderHelper::OnBnClickedRadioTowerLampInPcb() {
	//SingleTrayFeeder::GetInstance().home(SingleTrayFeeder::Y_AXIS_NUMBER);
	SingleTrayFeeder::GetInstance().simulateWorkToExit();
}


void CylinderHelper::OnBnClickedRadioTowerLampOutPcb() {
	while (true) {
		TRACE("hi");
		std::this_thread::sleep_for(std::chrono::milliseconds(1000));
		goto HERE;
	}
	return;

HERE:
	TRACE("I'm here.");
	return;
}


void CylinderHelper::OnBnClickedRadioTowerLampRun() {
}


void CylinderHelper::OnBnClickedRadioTowerLampNormal() {
}
