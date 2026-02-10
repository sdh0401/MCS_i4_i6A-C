#pragma once
#include "CPowerConveyor.h"

class CReturnFromRoller : public CPowerConveyor {
public:
	CReturnFromRoller();
	~CReturnFromRoller();
	void Run(long To);
private:
	static UINT StartReturnFromRoller(LPVOID wParam);
};

extern CReturnFromRoller* gcReturnFromRoller;

