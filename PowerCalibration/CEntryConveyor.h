#pragma once
#include "CPowerConveyor.h"

class CEntryConveyor : public CPowerConveyor {
public:
	CEntryConveyor(bool bReverse);
	~CEntryConveyor();
	bool IsSaftyStep(ConveyorStep Step);
	static UINT StartEntryConveyor(LPVOID wParam);
	void Run(long ProdMode);
	long Aging(bool dir);
	CString GetBarcodeCarrier();
	CString GetBarcodeBlock1();
};

extern CEntryConveyor* gcEntryConveyor;
