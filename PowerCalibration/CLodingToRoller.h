#pragma once
#include "CPowerConveyor.h"

class CLodingToRoller : public CPowerConveyor {
public:
	CLodingToRoller();
	~CLodingToRoller();
	void Run(long From);
private:
	static UINT StartLoadingToRoller(LPVOID wParam);
};

extern CLodingToRoller* gcLoadingToRoller;