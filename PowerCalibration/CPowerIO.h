#pragma once
#include "GlobalDefine.h"
#include <mutex>

class CPowerIO {
public:
	CPowerIO(bool bReverse);
	~CPowerIO();
	void ReadIOConfig(bool bReverse);
	UBYTE di1(long no);
	ULONGLONG di1ElapsedTime(long port, long onoff);
	//ULONGLONG di1GetElapsedTime(long port, long onoff);
	void do1(long no, long onoff);
	ULONGLONG do1ElapsedTime(long port, long onoff);
	UBYTE Getdo1(long no);
	bool dit1(long port, long onoff, long dwTime);
	bool Getdot1(long port, long onoff, long dwTime);
	long GetReadyIONoFromReadyNo(long ReadyNo);
	long GetReleaseIONoFromReleaseNo(long ReleaseNo);
	long GetIOUsage(long No);
	long GetIOType(long No);
	long GetIOAddr(long No);
	char GetIOBit(long No);
	long IsOutput(long No);
	void SetAnalogInput(long No, long Level);
	long GetAnalogInput(long No);
	long GetAnalogLevel(long Gantry, long HeadNo);
	long GetAnalogLevel(long IONum);
	double GetHeight(long Gantry);
	double GetTemperature(CString strAxis);
	long GetInOutType(long PortNo);
	bool IsUsedIO(long inout, long addr, unsigned char bit, CString* description);
	bool IsUsedIO(const int IONUMBER_ON_IODEFINE_HEADER) const;
	void ShowIOInfo(long ionum);
private:
	void ReadAncIO();
	void ReadDoorIO();
	void ReadSmemaIO();
	void ReadTowerIO();
	void ReadSafetyIO();
	void ReadFeederIO();
	void ReadUserKeyIO();
	void ReadHeadAnalogIO();
	void ReadHeadSuctionBlowIO();
	void ReadHeightMeasurementIO();
	void ReadConveyorIO(bool bReverse);
	void ReadRollerConveyorIO(bool bReverse);
	void SetUseRollerConveyor();
	void ReadMachineEnvironmentIO();
	void ReadLaserIO();
	void ReadPusherPlateIO();
	void ReadTurnUnitIO();
	void ReadDumpBoxIO();
	void ReadFanStateIO();
	void ReadFeederFloatingIO();
	void ReadJigClampIO();
	IOStruct m_IOConfig[MAXIODEFINE];
	bool m_Simulation[MAXIODEFINE];
	void ReadIOMapRSA1st();
	void EditIOAddress(long addr, unsigned char bit, long ioNum);
	long m_IOVer;
	bool m_ReverseConveyor;
	void ReadIOMapi60A1st();
	void SetInputReverse(long PortNo, bool reverse);
	//모두 NO_USE로 초기화.
	void ReadSingleTrayFeederIO();
	void SetUseSingleTrayFeeder();
	void ReadTwinTrayFeederIO();
	void SetUseTwinTrayFeeder();

	std::mutex m_Mutex;
};

extern CPowerIO* gcPowerIO;
