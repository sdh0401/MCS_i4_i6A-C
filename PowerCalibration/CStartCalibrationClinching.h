#pragma once
#include "CPowerThread.h"

class CStartCalibrationClinching : public CPowerThread {
public:
	CStartCalibrationClinching();
	~CStartCalibrationClinching();
	void SetJigThickness(double thickness);
	double GetJigThickness();

	long TeachClinchingZ();
	long TeachClinchingR();
	long TeachClinchingXYHome();
	long ClinchingXY2DCompen();
	long ClinchingRotateOffset();
private:
	double m_JigThickness;
};

extern CStartCalibrationClinching* gcStartCalibrationClinching;