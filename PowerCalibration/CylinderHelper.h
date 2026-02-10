#pragma once

#include <WMX3Api.h>
#include <IOApi.h>
#include <SimuApi.h>
#include "CylinderOscillator.h"
#include "CylinderOscillateInfo.h"

// CylinderHelper 대화 상자 클래스
class CylinderHelper : public CDialogEx {
	DECLARE_DYNAMIC(CylinderHelper)

public:
	CylinderHelper(CWnd* pParent = nullptr);   // 표준 생성자입니다.
	virtual ~CylinderHelper();

	// 대화 상자 데이터입니다.
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DIALOG_FOR_CYLINDER_HELPER_BUTTON };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 지원입니다.

	DECLARE_MESSAGE_MAP()

private:
	//WMX3ApiAdapter& wmx3ApiAdapter;
	//LPCTSTR lpctstrForMessageBox;
	//CString cStringForMessageBox;
	//ExecutionResult* executionResult;

	//void createMessageBoxIfItsFalse(const bool TrueOrFalse, LPCTSTR& LpctstrForMessageBox);
	//void createMessageBoxIfItsFalse(const bool TrueOrFalse, CString& cStringForMessageBox);
	//void setTextOnThisStaticMessageAndFreeMemory(CStatic& StaticMessage, const char* Message);
	//void setTextOnThisStaticMessage(CStatic& StaticMessage, CString& cStringInstance);
	//void createMessageBox(CString& cStringInstance);
	//void checkIfDeviceIsStillValid();
	//void fromIntToCStringInBinary(const int inputInt, CString& cString);
	int getIntFromThisEditControl(CEdit& editControl);
	//void updateStaticTextForCylinderAndReps();
	//void updateStaticTextForBothWaitTime();
	//int reps;
	//int selectedIndexOfCylinders;
	//int delay;
	void updateStaticTextForCMD_MSG_Show();

public:
	/*
	afx_msg void OnBnClickedCreateDeviceButton();
	afx_msg void OnBnClickedCloseDeviceButton();
	afx_msg void OnBnClickedButtonForModeCheck();
	afx_msg void OnBnClickedButtonForTest();
	afx_msg void OnLbnSelchangeListboxForCylinder();
	afx_msg void OnEnChangeEditcontrolForReps();
	afx_msg void OnCbnSelchangeComboboxForCylinder();
	afx_msg void OnEnChangeEditcontrolForWaitTimeBeforeForward();
	afx_msg void OnEnChangeEditcontrolForWaitTimeBeforeBackward();
	afx_msg void OnBnClickedCheckboxForUsingSameWaitTime();
	afx_msg void OnBnClickedButtonForExecution();
	afx_msg void OnBnClickedButtonForForcingRealRunMode();
	afx_msg void OnBnClickedButtonForLoadCylinders();
	afx_msg void OnBnClickedButtonForStopNow();
	CEdit editControlForReps;
	CComboBox comboBoxForCylinder;
	CStatic staticTextForCylinderAndReps;
	CEdit editControlForWaitTimeBeforeForward;
	CEdit editControlForWaitTimeBeforeBackward;
	CButton checkBoxForUsingSameWaitTime;
	CStatic staticTextForBothWaitTime;
	CButton buttonForExecution;
	CEdit editControlForMessageFromThread;
	CStatic staticMessageForTest;
	CListBox listBoxForCylinder;
	CStatic deviceStatus;
	*/
	afx_msg void OnBnClickedExitButton();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	virtual BOOL OnInitDialog();
	afx_msg void OnBnClickedButtonForCallBackHmi();
	CEdit editControlForCMD1;
	CEdit editControlForCMD2;
	CEdit editControlForCMD3;
	CEdit editControlForCMD_MSG;
	CStatic staticTextForCMD_MSG_Show;
	afx_msg void OnEnChangeEditForCmd1();
	afx_msg void OnEnChangeEditForCmd2();
	afx_msg void OnEnChangeEditForCmd3();
	afx_msg void OnEnChangeEditForCmdMsg();
	afx_msg void OnBnClickedRadioTowerLampAlarm();
	afx_msg void OnBnClickedRadioTowerLampEmpty();
	afx_msg void OnBnClickedRadioTowerLampWaitPcb();
	afx_msg void OnBnClickedRadioTowerLampInPcb();
	afx_msg void OnBnClickedRadioTowerLampOutPcb();
	afx_msg void OnBnClickedRadioTowerLampRun();
	afx_msg void OnBnClickedRadioTowerLampNormal();
};
