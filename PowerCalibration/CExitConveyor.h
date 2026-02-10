#pragma once
#include "CPowerConveyor.h"

class CExitConveyor : public CPowerConveyor {
public:
	CExitConveyor(bool bReverse);
	~CExitConveyor();
	bool IsSaftyStep(ConveyorStep Step);
	static UINT StartExitConveyor(LPVOID wParam);
	void Run(long ProdMode);
	//void JigStopperUp();
	//bool IsJigStopperUp();
	//void JigStopperDown();
	//bool IsJigStopperDown();
	//void JigClampForward();
	//bool IsJigClampForward();
	//void JigClampBackward();
	//bool IsJigClampBackward();
};

extern CExitConveyor* gcExitConveyor;
