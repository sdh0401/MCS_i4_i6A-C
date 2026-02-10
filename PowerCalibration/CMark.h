#pragma once
#include "GlobalDefine.h"
class CMark {
public:
	CMark(long Gantry);
	~CMark();
	Point_XY GetMarkPosition(long MarkNo);
	ORIGIN GetOrigin();
	long FiducialMarkChecking();
	long Move1stFiducial();
	long MachineReferenceMarkChecking(MachineReferenceMark MachineRefMark, Ratio_XYRZ ratio);
	long MachineReferenceMarkCheckingAutoCompen(MachineReferenceMark MachineRefMark);
	long SetStandBy(STANDBY StandBy);
	Ratio_XYRZ GetMinRatio();
	long blockFiducialMarkChecking(const long blockNo);
private:
	long m_Gantry;
	STANDBY m_StandBy;
};

extern CMark* gcMark;
