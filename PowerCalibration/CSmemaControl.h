#pragma once
#include "CPowerThread.h"
#include "GlobalDefine.h"

class CSmemaControl : public CPowerThread {
public:
	CSmemaControl();
	~CSmemaControl();
	void InitSmema();
	void Run();
	void SetIO(long Conv, long In, long Out);
	long CheckPrevSmema(long Conv);
	long CheckNextSmema(long Conv);
	void PrevSmemaOut(long Conv, UBYTE output);
	void NextSmemaOut(long Conv, UBYTE output);
	void ShowSmemaIO();
	CString GetConvName(long Conv);

private:
	static UINT StartSmemaControl(LPVOID wParam);
	SmemaControl m_bSmema[MAX_CONV];
	long m_ShowID;
	long LastConv = EXIT_CONV;
};

extern CSmemaControl* gcSmemaControl;