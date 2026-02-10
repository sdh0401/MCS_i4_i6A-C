#include "pch.h"
#include "CPowerIO.h"
#include "GlobalData.h"
#include "GlobalIODefine.h"
#include "GlobalDefine.h"
#include "Trace.h"
#include "CPowerLog.h"
#include "CPowerCalibrationData.h"
#include "CMachineConfig.h"
#include "SingleTrayFeeder.h"

CPowerIO* gcPowerIO;
CPowerIO::CPowerIO(bool bReverse) {
	for (long indx = 0; indx < MAXIODEFINE; ++indx) {
		m_IOConfig[indx].HWType = 0;
		m_IOConfig[indx].Usage = NO_USE;
		m_IOConfig[indx].Description.Format(_T("name%d"), indx);
		m_IOConfig[indx].IsOutput = 0;
	}

	ZeroMemory(&m_Simulation, sizeof(m_Simulation));
	m_IOVer = 0;
	m_ReverseConveyor = bReverse;
	TRACE(_T("[PWR] CPowerIO Version:%d Reverse Option:%d\n"), m_IOVer, m_ReverseConveyor);
	ReadIOConfig(m_ReverseConveyor);
}

CPowerIO::~CPowerIO() {
}

void CPowerIO::ReadIOConfig(bool bReverse) {
	//for (long indx = 0; indx < MAXIODEFINE; ++indx)
	//{
	//	m_IOConfig[indx].HWType = IO_WMX3_DIRECT;
	//}
	ReadAncIO();
	ReadDoorIO();
	ReadSmemaIO();
	ReadTowerIO();
	ReadSafetyIO();
	ReadFeederIO();
	ReadUserKeyIO();
	ReadHeadAnalogIO();
	ReadHeadSuctionBlowIO();
	ReadHeightMeasurementIO();
	ReadConveyorIO(bReverse);
	ReadMachineEnvironmentIO();
	ReadLaserIO();
	ReadPusherPlateIO();

	ReadIOMapRSA1st();

	ReadTurnUnitIO();

	ReadDumpBoxIO();

	ReadFanStateIO();

	ReadFeederFloatingIO();

	ReadSingleTrayFeederIO();

	ReadTwinTrayFeederIO();

	ReadJigClampIO();

	ReadRollerConveyorIO(bReverse);

	long ioVer = 0;
	if (gCMachineConfig->GetHWOptionIOMapVersion(&ioVer) == NO_ERR) {
		m_IOVer = ioVer;
		if (m_IOVer == 3) {
			ReadIOMapi60A1st();
		}
	}

	//m_IOConfig[OUT_FBUZZER].Usage = NO_USE;
}

void CPowerIO::ReadHeadAnalogIO() {
	m_IOConfig[IN_FHEAD1_ANALOG].Usage = YES_USE;
	m_IOConfig[IN_FHEAD1_ANALOG].HWType = IO_WMX3_ANALOG_WELCON;
	m_IOConfig[IN_FHEAD1_ANALOG].IOAddr = 5009;

	m_IOConfig[IN_FHEAD2_ANALOG].Usage = YES_USE;
	m_IOConfig[IN_FHEAD2_ANALOG].HWType = IO_WMX3_ANALOG_WELCON;
	m_IOConfig[IN_FHEAD2_ANALOG].IOAddr = 5011;

	m_IOConfig[IN_FHEAD3_ANALOG].Usage = YES_USE;
	m_IOConfig[IN_FHEAD3_ANALOG].HWType = IO_WMX3_ANALOG_WELCON;
	m_IOConfig[IN_FHEAD3_ANALOG].IOAddr = 5013;

	m_IOConfig[IN_FHEAD4_ANALOG].Usage = YES_USE;
	m_IOConfig[IN_FHEAD4_ANALOG].HWType = IO_WMX3_ANALOG_WELCON;
	m_IOConfig[IN_FHEAD4_ANALOG].IOAddr = 5018;

	m_IOConfig[IN_FHEAD5_ANALOG].Usage = NO_USE;
	m_IOConfig[IN_FHEAD5_ANALOG].HWType = IO_WMX3_ANALOG_WELCON;
	m_IOConfig[IN_FHEAD5_ANALOG].IOAddr = 5020;

	m_IOConfig[IN_FHEAD6_ANALOG].Usage = NO_USE;
	m_IOConfig[IN_FHEAD6_ANALOG].HWType = IO_WMX3_ANALOG_WELCON;
	m_IOConfig[IN_FHEAD6_ANALOG].IOAddr = 5022;

	for (long idx = IN_FHEAD1_ANALOG; idx <= IN_FHEAD6_ANALOG; idx++) {
		m_IOConfig[idx].IsOutput = 0;
		m_IOConfig[idx].Description.Format(_T("Front Head%d Vacuum Level"), idx - IN_FHEAD1_ANALOG + 1);
	}
}

void CPowerIO::ReadHeadSuctionBlowIO() {
	m_IOConfig[OUT_FHEAD1_BLO].Usage = YES_USE;
	m_IOConfig[OUT_FHEAD1_BLO].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD1_BLO].IOAddr = 5002;
	m_IOConfig[OUT_FHEAD1_BLO].IOBit = 0;
	m_IOConfig[OUT_FHEAD1_BLO].IsOutput = 1;

	m_IOConfig[OUT_FHEAD1_SUC].Usage = YES_USE;
	m_IOConfig[OUT_FHEAD1_SUC].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD1_SUC].IOAddr = 5002;
	m_IOConfig[OUT_FHEAD1_SUC].IOBit = 1;
	m_IOConfig[OUT_FHEAD1_SUC].IsOutput = 1;

	m_IOConfig[OUT_FHEAD2_BLO].Usage = YES_USE;
	m_IOConfig[OUT_FHEAD2_BLO].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD2_BLO].IOAddr = 5002;
	m_IOConfig[OUT_FHEAD2_BLO].IOBit = 2;
	m_IOConfig[OUT_FHEAD2_BLO].IsOutput = 1;

	m_IOConfig[OUT_FHEAD2_SUC].Usage = YES_USE;
	m_IOConfig[OUT_FHEAD2_SUC].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD2_SUC].IOAddr = 5002;
	m_IOConfig[OUT_FHEAD2_SUC].IOBit = 3;
	m_IOConfig[OUT_FHEAD2_SUC].IsOutput = 1;

	m_IOConfig[OUT_FHEAD3_BLO].Usage = YES_USE;
	m_IOConfig[OUT_FHEAD3_BLO].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD3_BLO].IOAddr = 5002;
	m_IOConfig[OUT_FHEAD3_BLO].IOBit = 4;
	m_IOConfig[OUT_FHEAD3_BLO].IsOutput = 1;

	m_IOConfig[OUT_FHEAD3_SUC].Usage = YES_USE;
	m_IOConfig[OUT_FHEAD3_SUC].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD3_SUC].IOAddr = 5002;
	m_IOConfig[OUT_FHEAD3_SUC].IOBit = 5;
	m_IOConfig[OUT_FHEAD3_SUC].IsOutput = 1;

	m_IOConfig[OUT_FHEAD4_BLO].Usage = YES_USE;
	m_IOConfig[OUT_FHEAD4_BLO].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD4_BLO].IOAddr = 5002;
	m_IOConfig[OUT_FHEAD4_BLO].IOBit = 6;
	m_IOConfig[OUT_FHEAD4_BLO].IsOutput = 1;

	m_IOConfig[OUT_FHEAD4_SUC].Usage = YES_USE;
	m_IOConfig[OUT_FHEAD4_SUC].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD4_SUC].IOAddr = 5002;
	m_IOConfig[OUT_FHEAD4_SUC].IOBit = 7;
	m_IOConfig[OUT_FHEAD4_SUC].IsOutput = 1;

	m_IOConfig[OUT_FHEAD5_BLO].Usage = NO_USE;
	m_IOConfig[OUT_FHEAD5_BLO].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD5_BLO].IOAddr = 5003;
	m_IOConfig[OUT_FHEAD5_BLO].IOBit = 0;
	m_IOConfig[OUT_FHEAD5_BLO].IsOutput = 1;

	m_IOConfig[OUT_FHEAD5_SUC].Usage = NO_USE;
	m_IOConfig[OUT_FHEAD5_SUC].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD5_SUC].IOAddr = 5003;
	m_IOConfig[OUT_FHEAD5_SUC].IOBit = 1;
	m_IOConfig[OUT_FHEAD5_SUC].IsOutput = 1;

	m_IOConfig[OUT_FHEAD6_BLO].Usage = NO_USE;
	m_IOConfig[OUT_FHEAD6_BLO].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD6_BLO].IOAddr = 5003;
	m_IOConfig[OUT_FHEAD6_BLO].IOBit = 2;
	m_IOConfig[OUT_FHEAD6_BLO].IsOutput = 1;

	m_IOConfig[OUT_FHEAD6_SUC].Usage = NO_USE;
	m_IOConfig[OUT_FHEAD6_SUC].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD6_SUC].IOAddr = 5003;
	m_IOConfig[OUT_FHEAD6_SUC].IOBit = 3;
	m_IOConfig[OUT_FHEAD6_SUC].IsOutput = 1;

	for (long idx = OUT_FHEAD1_SUC; idx <= OUT_FHEAD6_SUC; idx++) {
		m_IOConfig[idx].IsOutput = 1;
		m_IOConfig[idx].Description.Format(_T("Front Head%d Suction"), idx - OUT_FHEAD1_SUC + 1);
	}
	for (long idx = OUT_FHEAD1_BLO; idx <= OUT_FHEAD6_BLO; idx++) {
		m_IOConfig[idx].IsOutput = 1;
		m_IOConfig[idx].Description.Format(_T("Front Head%d Blow"), idx - OUT_FHEAD1_BLO + 1);
	}
}

void CPowerIO::ReadHeightMeasurementIO() {
	m_IOConfig[OUT_FHEAD_ZHMD_OFF].Usage = YES_USE;
	m_IOConfig[OUT_FHEAD_ZHMD_OFF].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FHEAD_ZHMD_OFF].IOAddr = 5003;
	m_IOConfig[OUT_FHEAD_ZHMD_OFF].IOBit = 4;
	m_IOConfig[OUT_FHEAD_ZHMD_OFF].IsOutput = 1;
	m_IOConfig[OUT_FHEAD_ZHMD_OFF].Description = _T("Front Height Measurement On/Off");

	m_IOConfig[IN_FHEAD_ZHMD_HEIGHT].Usage = YES_USE;
	m_IOConfig[IN_FHEAD_ZHMD_HEIGHT].HWType = IO_WMX3_ANALOG_WELCON;
	m_IOConfig[IN_FHEAD_ZHMD_HEIGHT].IOAddr = 5024;
}

void CPowerIO::ReadConveyorIO(bool bReverse) {
	if (bReverse == true) {
		// InBuffer
		m_IOConfig[IN_FCONV_ENTRY_ENT].Usage = YES_USE;
		m_IOConfig[IN_FCONV_ENTRY_ENT].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_ENTRY_ENT].IOAddr = 1302;
		m_IOConfig[IN_FCONV_ENTRY_ENT].IOBit = 1;

		m_IOConfig[IN_FCONV_ENTRY_EXIST].Usage = YES_USE;
		m_IOConfig[IN_FCONV_ENTRY_EXIST].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_ENTRY_EXIST].IOAddr = 1302;
		m_IOConfig[IN_FCONV_ENTRY_EXIST].IOBit = 0;

		// Work
		m_IOConfig[IN_FCONV_WORK1_LOW].Usage = YES_USE;
		m_IOConfig[IN_FCONV_WORK1_LOW].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_WORK1_LOW].IOAddr = 1202;
		m_IOConfig[IN_FCONV_WORK1_LOW].IOBit = 1;

		m_IOConfig[IN_FCONV_WORK1_EXIST].Usage = YES_USE;
		m_IOConfig[IN_FCONV_WORK1_EXIST].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_WORK1_EXIST].IOAddr = 1202;
		m_IOConfig[IN_FCONV_WORK1_EXIST].IOBit = 0;

		m_IOConfig[IN_FCONV_WORK1_OUT].Usage = YES_USE;
		m_IOConfig[IN_FCONV_WORK1_OUT].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_WORK1_OUT].IOAddr = 1102;
		m_IOConfig[IN_FCONV_WORK1_OUT].IOBit = 1;

		m_IOConfig[IN_FCONV_WORK1_STOP_UP].Usage = YES_USE;
		m_IOConfig[IN_FCONV_WORK1_STOP_UP].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_WORK1_STOP_UP].IOAddr = 1202;
		m_IOConfig[IN_FCONV_WORK1_STOP_UP].IOBit = 3;

		m_IOConfig[OUT_FCONV_WORK1_STOP_UP].Usage = YES_USE;
		m_IOConfig[OUT_FCONV_WORK1_STOP_UP].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_FCONV_WORK1_STOP_UP].IOAddr = 1202;
		m_IOConfig[OUT_FCONV_WORK1_STOP_UP].IOBit = 0;
		m_IOConfig[OUT_FCONV_WORK1_STOP_UP].IsOutput = 1;

		// OutBuffer
		m_IOConfig[IN_FCONV_EXIT_EXIST].Usage = YES_USE;
		m_IOConfig[IN_FCONV_EXIT_EXIST].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_EXIT_EXIST].IOAddr = 1102;
		m_IOConfig[IN_FCONV_EXIT_EXIST].IOBit = 0;
	}
	else {
		// InBuffer
		m_IOConfig[IN_FCONV_ENTRY_ENT].Usage = YES_USE;
		m_IOConfig[IN_FCONV_ENTRY_ENT].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_ENTRY_ENT].IOAddr = 1102;
		m_IOConfig[IN_FCONV_ENTRY_ENT].IOBit = 0;

		m_IOConfig[IN_FCONV_ENTRY_EXIST].Usage = YES_USE;
		m_IOConfig[IN_FCONV_ENTRY_EXIST].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_ENTRY_EXIST].IOAddr = 1102;
		m_IOConfig[IN_FCONV_ENTRY_EXIST].IOBit = 1;

		// Work
		m_IOConfig[IN_FCONV_WORK1_LOW].Usage = YES_USE;
		m_IOConfig[IN_FCONV_WORK1_LOW].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_WORK1_LOW].IOAddr = 1202;
		m_IOConfig[IN_FCONV_WORK1_LOW].IOBit = 1;

		m_IOConfig[IN_FCONV_WORK1_EXIST].Usage = YES_USE;
		m_IOConfig[IN_FCONV_WORK1_EXIST].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_WORK1_EXIST].IOAddr = 1202;
		m_IOConfig[IN_FCONV_WORK1_EXIST].IOBit = 0;

		m_IOConfig[IN_FCONV_WORK1_OUT].Usage = YES_USE;
		m_IOConfig[IN_FCONV_WORK1_OUT].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_WORK1_OUT].IOAddr = 1302;
		m_IOConfig[IN_FCONV_WORK1_OUT].IOBit = 0;

		m_IOConfig[IN_FCONV_WORK1_STOP_UP].Usage = YES_USE;
		m_IOConfig[IN_FCONV_WORK1_STOP_UP].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_WORK1_STOP_UP].IOAddr = 1202;
		m_IOConfig[IN_FCONV_WORK1_STOP_UP].IOBit = 3;

		m_IOConfig[OUT_FCONV_WORK1_STOP_UP].Usage = YES_USE;
		m_IOConfig[OUT_FCONV_WORK1_STOP_UP].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_FCONV_WORK1_STOP_UP].IOAddr = 1202;
		m_IOConfig[OUT_FCONV_WORK1_STOP_UP].IOBit = 0;
		m_IOConfig[OUT_FCONV_WORK1_STOP_UP].IsOutput = 1;

		// OutBuffer
		m_IOConfig[IN_FCONV_EXIT_EXIST].Usage = YES_USE;
		m_IOConfig[IN_FCONV_EXIT_EXIST].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FCONV_EXIT_EXIST].IOAddr = 1302;
		m_IOConfig[IN_FCONV_EXIT_EXIST].IOBit = 1;
	}

	m_IOConfig[IN_FCONV_WORK1_STOP_DOWN].Usage = YES_USE;
	m_IOConfig[IN_FCONV_WORK1_STOP_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FCONV_WORK1_STOP_DOWN].IOAddr = 1202;
	m_IOConfig[IN_FCONV_WORK1_STOP_DOWN].IOBit = 2;



	m_IOConfig[IN_FCONV_ENTRY_ENT].Description = _T("Front Inbuffer PCB In Sensor");
	m_IOConfig[IN_FCONV_ENTRY_EXIST].Description = _T("Front Inbuffer PCB Set Sensor");
	m_IOConfig[IN_FCONV_WORK1_LOW].Description = _T("Front Work PCB Low Sensor");
	m_IOConfig[IN_FCONV_WORK1_EXIST].Description = _T("Front Work PCB Set Sensor");
	m_IOConfig[IN_FCONV_WORK1_OUT].Description = _T("Front Work PCB Out Sensor");
	m_IOConfig[IN_FCONV_WORK1_STOP_UP].Description = _T("Front Work Stopper Up Sensor");
	m_IOConfig[IN_FCONV_WORK1_STOP_DOWN].Description = _T("Front Work Stopper Down Sensor");
	m_IOConfig[OUT_FCONV_WORK1_STOP_UP].Description = _T("Front Work Stopper Up Sol");
	m_IOConfig[IN_FCONV_EXIT_EXIST].Description = _T("Front Outbuffer PCB Set Sensor");
}

void CPowerIO::ReadRollerConveyorIO(bool bReverse) {
	// Stopper + PCB	
	m_IOConfig[IN_ROLLER_ENT].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_ENT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_ENT].IOAddr = 1502;
	m_IOConfig[IN_ROLLER_ENT].IOBit = 0;
	m_IOConfig[IN_ROLLER_ENT].Description = _T("Roller Conveyor PCB In Sensor");

	m_IOConfig[IN_ROLLER_EXIST].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_EXIST].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_EXIST].IOAddr = 1502;
	m_IOConfig[IN_ROLLER_EXIST].IOBit = 1;
	m_IOConfig[IN_ROLLER_EXIST].Description = _T("Roller Conveyor PCB Set Sensor");

	m_IOConfig[IN_ROLLER_OUT].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_OUT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_OUT].IOAddr = 1502;
	m_IOConfig[IN_ROLLER_OUT].IOBit = 2;
	m_IOConfig[IN_ROLLER_OUT].Description = _T("Roller Conveyor PCB Out Sensor");

	m_IOConfig[IN_ROLLER_RAIL_STOP_UP].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_RAIL_STOP_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_RAIL_STOP_UP].IOAddr = 1502;
	m_IOConfig[IN_ROLLER_RAIL_STOP_UP].IOBit = 3;
	m_IOConfig[IN_ROLLER_RAIL_STOP_UP].Description = _T("Roller Rail Stopper Sensor");

	m_IOConfig[OUT_ROLLER_RAIL_STOP_UP].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_RAIL_STOP_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_RAIL_STOP_UP].IOAddr = 1502;
	m_IOConfig[OUT_ROLLER_RAIL_STOP_UP].IOBit = 0;
	m_IOConfig[OUT_ROLLER_RAIL_STOP_UP].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_RAIL_STOP_UP].Description = _T("Roller Rail Stopper Sol");

	m_IOConfig[IN_ROLLER_STOP_UP].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_STOP_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_STOP_UP].IOAddr = 7000;
	m_IOConfig[IN_ROLLER_STOP_UP].IOBit = 0;
	m_IOConfig[IN_ROLLER_STOP_UP].Description = _T("Roller Conveyor Stopper Up Sensor");

	m_IOConfig[OUT_ROLLER_STOP_UP].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_STOP_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_STOP_UP].IOAddr = 7000;
	m_IOConfig[OUT_ROLLER_STOP_UP].IOBit = 0;
	m_IOConfig[OUT_ROLLER_STOP_UP].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_STOP_UP].Description = _T("Roller Conveyor Stopper Up Sol");

	m_IOConfig[IN_ROLLER_BACK_STOP_UP].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_BACK_STOP_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_BACK_STOP_UP].IOAddr = 7000;
	m_IOConfig[IN_ROLLER_BACK_STOP_UP].IOBit = 4;
	m_IOConfig[IN_ROLLER_BACK_STOP_UP].Description = _T("Roller Conveyor Back Stopper Up Sensor");

	m_IOConfig[OUT_ROLLER_BACK_STOP_UP].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_BACK_STOP_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_BACK_STOP_UP].IOAddr = 7000;
	m_IOConfig[OUT_ROLLER_BACK_STOP_UP].IOBit = 4;
	m_IOConfig[OUT_ROLLER_BACK_STOP_UP].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_BACK_STOP_UP].Description = _T("Roller Conveyor Back Stopper Up Sol");

	m_IOConfig[IN_ROLLER_STOP_DOWN].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_STOP_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_STOP_DOWN].IOAddr = 7000;
	m_IOConfig[IN_ROLLER_STOP_DOWN].IOBit = 1;
	m_IOConfig[IN_ROLLER_STOP_DOWN].Description = _T("Roller Conveyor Stopper Down Sensor");

	m_IOConfig[OUT_ROLLER_STOP_DOWN].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_STOP_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_STOP_DOWN].IOAddr = 7000;
	m_IOConfig[OUT_ROLLER_STOP_DOWN].IOBit = 1;
	m_IOConfig[OUT_ROLLER_STOP_DOWN].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_STOP_DOWN].Description = _T("Roller Conveyor Stopper Down Sol");

	m_IOConfig[IN_ROLLER_BACK_STOP_DOWN].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_BACK_STOP_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_BACK_STOP_DOWN].IOAddr = 7000;
	m_IOConfig[IN_ROLLER_BACK_STOP_DOWN].IOBit = 5;
	m_IOConfig[IN_ROLLER_BACK_STOP_DOWN].Description = _T("Roller Conveyor Back Stopper Down Sensor");

	m_IOConfig[OUT_ROLLER_BACK_STOP_DOWN].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_BACK_STOP_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_BACK_STOP_DOWN].IOAddr = 7000;
	m_IOConfig[OUT_ROLLER_BACK_STOP_DOWN].IOBit = 5;
	m_IOConfig[OUT_ROLLER_BACK_STOP_DOWN].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_BACK_STOP_DOWN].Description = _T("Roller Conveyor Back Stopper Down Sol");

	// Push Plate
	m_IOConfig[IN_ROLLER_PUSH_UP].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_PUSH_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_PUSH_UP].IOAddr = 7000;
	m_IOConfig[IN_ROLLER_PUSH_UP].IOBit = 2;
	m_IOConfig[IN_ROLLER_PUSH_UP].Description = _T("Roller Conveyor Push Plate Up Sensor");

	m_IOConfig[IN_ROLLER_PUSH_DOWN].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_PUSH_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_PUSH_DOWN].IOAddr = 7000;
	m_IOConfig[IN_ROLLER_PUSH_DOWN].IOBit = 3;
	m_IOConfig[IN_ROLLER_PUSH_DOWN].Description = _T("Roller Conveyor Push Plate Down Sensor");

	m_IOConfig[OUT_ROLLER_PUSH_UP].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_PUSH_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_PUSH_UP].IOAddr = 7000;
	m_IOConfig[OUT_ROLLER_PUSH_UP].IOBit = 2;
	m_IOConfig[OUT_ROLLER_PUSH_UP].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_PUSH_UP].Description = _T("Roller Conveyor Push Plate Up Sol");

	m_IOConfig[OUT_ROLLER_PUSH_DOWN].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_PUSH_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_PUSH_DOWN].IOAddr = 7000;
	m_IOConfig[OUT_ROLLER_PUSH_DOWN].IOBit = 3;
	m_IOConfig[OUT_ROLLER_PUSH_DOWN].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_PUSH_DOWN].Description = _T("Roller Conveyor Push Plate Down Sol");

	// Door
	m_IOConfig[IN_ROLLER_FRONT_DOOR].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_FRONT_DOOR].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_FRONT_DOOR].IOAddr = 7001;
	m_IOConfig[IN_ROLLER_FRONT_DOOR].IOBit = 0;
	m_IOConfig[IN_ROLLER_FRONT_DOOR].Description = _T("Roller Front Door Sensor");

	m_IOConfig[IN_ROLLER_REAR_DOOR].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_REAR_DOOR].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_REAR_DOOR].IOAddr = 7001;
	m_IOConfig[IN_ROLLER_REAR_DOOR].IOBit = 1;
	m_IOConfig[IN_ROLLER_REAR_DOOR].Description = _T("Roller Rear Door Sensor");

	m_IOConfig[IN_ROLLER_WIDTH_SAFETY_ON].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_WIDTH_SAFETY_ON].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_WIDTH_SAFETY_ON].IOAddr = 7001;
	m_IOConfig[IN_ROLLER_WIDTH_SAFETY_ON].IOBit = 3;
	m_IOConfig[IN_ROLLER_WIDTH_SAFETY_ON].Description = _T("Roller Width Safety Sensor");

	// Roller Cylinder
	m_IOConfig[IN_ROLLER_FWD].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_FWD].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_FWD].IOAddr = 7002;
	m_IOConfig[IN_ROLLER_FWD].IOBit = 0;
	m_IOConfig[IN_ROLLER_FWD].Description = _T("Roller FWD Sensor");

	m_IOConfig[IN_ROLLER_BWD].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_BWD].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_BWD].IOAddr = 7002;
	m_IOConfig[IN_ROLLER_BWD].IOBit = 1;
	m_IOConfig[IN_ROLLER_BWD].Description = _T("Roller BWD Sensor");

	m_IOConfig[IN_ROLLER1_UP].Usage = NO_USE;
	m_IOConfig[IN_ROLLER1_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER1_UP].IOAddr = 7002;
	m_IOConfig[IN_ROLLER1_UP].IOBit = 2;
	m_IOConfig[IN_ROLLER1_UP].Description = _T("Roller1 Up Sensor");

	m_IOConfig[IN_ROLLER1_DOWN].Usage = NO_USE;
	m_IOConfig[IN_ROLLER1_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER1_DOWN].IOAddr = 7002;
	m_IOConfig[IN_ROLLER1_DOWN].IOBit = 3;
	m_IOConfig[IN_ROLLER1_DOWN].Description = _T("Roller1 Down Sensor");

	m_IOConfig[IN_ROLLER2_UP].Usage = NO_USE;
	m_IOConfig[IN_ROLLER2_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER2_UP].IOAddr = 7002;
	m_IOConfig[IN_ROLLER2_UP].IOBit = 4;
	m_IOConfig[IN_ROLLER2_UP].Description = _T("Roller2 Up Sensor");

	m_IOConfig[IN_ROLLER2_DOWN].Usage = NO_USE;
	m_IOConfig[IN_ROLLER2_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER2_DOWN].IOAddr = 7002;
	m_IOConfig[IN_ROLLER2_DOWN].IOBit = 5;
	m_IOConfig[IN_ROLLER2_DOWN].Description = _T("Roller2 Down Sensor");

	m_IOConfig[IN_ROLLER3_UP].Usage = NO_USE;
	m_IOConfig[IN_ROLLER3_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER3_UP].IOAddr = 7002;
	m_IOConfig[IN_ROLLER3_UP].IOBit = 6;
	m_IOConfig[IN_ROLLER3_UP].Description = _T("Roller3 Up Sensor");

	m_IOConfig[IN_ROLLER3_DOWN].Usage = NO_USE;
	m_IOConfig[IN_ROLLER3_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER3_DOWN].IOAddr = 7002;
	m_IOConfig[IN_ROLLER3_DOWN].IOBit = 7;
	m_IOConfig[IN_ROLLER3_DOWN].Description = _T("Roller3 Down Sensor");

	m_IOConfig[IN_ROLLER4_UP].Usage = NO_USE;
	m_IOConfig[IN_ROLLER4_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER4_UP].IOAddr = 7003;
	m_IOConfig[IN_ROLLER4_UP].IOBit = 0;
	m_IOConfig[IN_ROLLER4_UP].Description = _T("Roller4 Up Sensor");

	m_IOConfig[IN_ROLLER4_DOWN].Usage = NO_USE;
	m_IOConfig[IN_ROLLER4_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER4_DOWN].IOAddr = 7003;
	m_IOConfig[IN_ROLLER4_DOWN].IOBit = 1;
	m_IOConfig[IN_ROLLER4_DOWN].Description = _T("Roller4 Down Sensor");

	m_IOConfig[OUT_ROLLER_FWD].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_FWD].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_FWD].IOAddr = 7002;
	m_IOConfig[OUT_ROLLER_FWD].IOBit = 0;
	m_IOConfig[OUT_ROLLER_FWD].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_FWD].Description = _T("Roller FWD Sol");

	m_IOConfig[OUT_ROLLER_BWD].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_BWD].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_BWD].IOAddr = 7002;
	m_IOConfig[OUT_ROLLER_BWD].IOBit = 1;
	m_IOConfig[OUT_ROLLER_BWD].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_BWD].Description = _T("Roller BWD Sol");

	m_IOConfig[OUT_ROLLER1_2_DOWN].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER1_2_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER1_2_DOWN].IOAddr = 7002;
	m_IOConfig[OUT_ROLLER1_2_DOWN].IOBit = 3;
	m_IOConfig[OUT_ROLLER1_2_DOWN].IsOutput = 1;
	m_IOConfig[OUT_ROLLER1_2_DOWN].Description = _T("Roller1,2 Down Sol");

	m_IOConfig[OUT_ROLLER3_4_DOWN].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER3_4_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER3_4_DOWN].IOAddr = 7002;
	m_IOConfig[OUT_ROLLER3_4_DOWN].IOBit = 5;
	m_IOConfig[OUT_ROLLER3_4_DOWN].IsOutput = 1;
	m_IOConfig[OUT_ROLLER3_4_DOWN].Description = _T("Roller3,4 Down Sol");

	// Ionizer
	m_IOConfig[IN_ROLLER_IONIZER_ON].Usage = NO_USE;
	m_IOConfig[IN_ROLLER_IONIZER_ON].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_ROLLER_IONIZER_ON].IOAddr = 7003;
	m_IOConfig[IN_ROLLER_IONIZER_ON].IOBit = 2;
	m_IOConfig[IN_ROLLER_IONIZER_ON].Description = _T("Ionizer On");

	m_IOConfig[OUT_ROLLER_IONIZER_ON].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_IONIZER_ON].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_IONIZER_ON].IOAddr = 7003;
	m_IOConfig[OUT_ROLLER_IONIZER_ON].IOBit = 0;
	m_IOConfig[OUT_ROLLER_IONIZER_ON].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_IONIZER_ON].Description = _T("Ionizer Sol");

	m_IOConfig[OUT_ROLLER_IONIZER_STOP].Usage = NO_USE;
	m_IOConfig[OUT_ROLLER_IONIZER_STOP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_ROLLER_IONIZER_STOP].IOAddr = 7003;
	m_IOConfig[OUT_ROLLER_IONIZER_STOP].IOBit = 1;
	m_IOConfig[OUT_ROLLER_IONIZER_STOP].IsOutput = 1;
	m_IOConfig[OUT_ROLLER_IONIZER_STOP].Description = _T("Ionizer Stop");

	if (GetRollerUse() == true) {
		SetUseRollerConveyor();
	}
}


void CPowerIO::SetUseRollerConveyor() {
	m_IOConfig[IN_ROLLER_ENT].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_EXIST].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_OUT].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_RAIL_STOP_UP].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_RAIL_STOP_UP].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_STOP_UP].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_STOP_UP].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_BACK_STOP_UP].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_BACK_STOP_UP].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_STOP_DOWN].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_STOP_DOWN].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_BACK_STOP_DOWN].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_BACK_STOP_DOWN].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_PUSH_UP].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_PUSH_DOWN].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_PUSH_UP].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_PUSH_DOWN].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_FRONT_DOOR].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_REAR_DOOR].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_WIDTH_SAFETY_ON].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_FWD].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_BWD].Usage = YES_USE;
	m_IOConfig[IN_ROLLER1_UP].Usage = YES_USE;
	m_IOConfig[IN_ROLLER1_DOWN].Usage = YES_USE;
	m_IOConfig[IN_ROLLER2_UP].Usage = YES_USE;
	m_IOConfig[IN_ROLLER2_DOWN].Usage = YES_USE;
	m_IOConfig[IN_ROLLER3_UP].Usage = YES_USE;
	m_IOConfig[IN_ROLLER3_DOWN].Usage = YES_USE;
	m_IOConfig[IN_ROLLER4_UP].Usage = YES_USE;
	m_IOConfig[IN_ROLLER4_DOWN].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_FWD].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_BWD].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER1_2_DOWN].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER3_4_DOWN].Usage = YES_USE;
	m_IOConfig[IN_ROLLER_IONIZER_ON].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_IONIZER_ON].Usage = YES_USE;
	m_IOConfig[OUT_ROLLER_IONIZER_STOP].Usage = YES_USE;

	TRACE("[PWR] CPowerIO::SetUseRollerConveyor Done");
}

void CPowerIO::ReadAncIO() {
	// Front Clamp Lock & Unlock
	m_IOConfig[IN_FANC_CLAMP_LOCK].Usage = YES_USE;
	m_IOConfig[IN_FANC_CLAMP_LOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FANC_CLAMP_LOCK].IOAddr = 5000;
	m_IOConfig[IN_FANC_CLAMP_LOCK].IOBit = 0;
	m_IOConfig[IN_FANC_CLAMP_LOCK].Description = _T("Front ANC Lock Sensor");

	m_IOConfig[IN_FANC_CLAMP_UNLOCK].Usage = YES_USE;
	m_IOConfig[IN_FANC_CLAMP_UNLOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FANC_CLAMP_UNLOCK].IOAddr = 5000;
	m_IOConfig[IN_FANC_CLAMP_UNLOCK].IOBit = 1;
	m_IOConfig[IN_FANC_CLAMP_UNLOCK].Description = _T("Front ANC UnLock Sensor");

	m_IOConfig[OUT_FANC_CLAMP_UNLOCK].Usage = YES_USE;
	m_IOConfig[OUT_FANC_CLAMP_UNLOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FANC_CLAMP_UNLOCK].IOAddr = 5000;
	m_IOConfig[OUT_FANC_CLAMP_UNLOCK].IOBit = 0;
	m_IOConfig[OUT_FANC_CLAMP_UNLOCK].IsOutput = 1;
	m_IOConfig[OUT_FANC_CLAMP_UNLOCK].Description = _T("Front ANC UnLock Sol");

	// Front Base Up & Down
	m_IOConfig[IN_FANC_BASE_UP].Usage = YES_USE;
	m_IOConfig[IN_FANC_BASE_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FANC_BASE_UP].IOAddr = 5000;
	m_IOConfig[IN_FANC_BASE_UP].IOBit = 2;
	m_IOConfig[IN_FANC_BASE_UP].Description = _T("Front ANC UP Sensor");

	m_IOConfig[IN_FANC_BASE_DN].Usage = YES_USE;
	m_IOConfig[IN_FANC_BASE_DN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FANC_BASE_DN].IOAddr = 5000;
	m_IOConfig[IN_FANC_BASE_DN].IOBit = 3;
	m_IOConfig[IN_FANC_BASE_DN].Description = _T("Front ANC Down Sensor");

	m_IOConfig[OUT_FANC_BASE_UP].Usage = YES_USE;
	m_IOConfig[OUT_FANC_BASE_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FANC_BASE_UP].IOAddr = 5000;
	m_IOConfig[OUT_FANC_BASE_UP].IOBit = 1;
	m_IOConfig[OUT_FANC_BASE_UP].IsOutput = 1;
	m_IOConfig[OUT_FANC_BASE_UP].Description = _T("Front ANC UP Sol");

	// Rear Clamp Lock & Unlock
	m_IOConfig[IN_RANC_CLAMP_LOCK].Usage = NO_USE;
	m_IOConfig[IN_RANC_CLAMP_LOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RANC_CLAMP_LOCK].IOAddr = 5003;
	m_IOConfig[IN_RANC_CLAMP_LOCK].IOBit = 0;
	m_IOConfig[IN_RANC_CLAMP_LOCK].Description = _T("Rear ANC Lock Sensor");

	m_IOConfig[IN_RANC_CLAMP_UNLOCK].Usage = NO_USE;
	m_IOConfig[IN_RANC_CLAMP_UNLOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RANC_CLAMP_UNLOCK].IOAddr = 5003;
	m_IOConfig[IN_RANC_CLAMP_UNLOCK].IOBit = 1;
	m_IOConfig[IN_RANC_CLAMP_UNLOCK].Description = _T("Rear ANC UnLock Sensor");

	m_IOConfig[OUT_RANC_CLAMP_UNLOCK].Usage = NO_USE;
	m_IOConfig[OUT_RANC_CLAMP_UNLOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_RANC_CLAMP_UNLOCK].IOAddr = 5000;
	m_IOConfig[OUT_RANC_CLAMP_UNLOCK].IOBit = 2;
	m_IOConfig[OUT_RANC_CLAMP_UNLOCK].IsOutput = 1;
	m_IOConfig[OUT_RANC_CLAMP_UNLOCK].Description = _T("Rear ANC UnLock Sol");

	// Rear Base Up & Down
	m_IOConfig[IN_RANC_BASE_UP].Usage = NO_USE;
	m_IOConfig[IN_RANC_BASE_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RANC_BASE_UP].IOAddr = 5003;
	m_IOConfig[IN_RANC_BASE_UP].IOBit = 2;
	m_IOConfig[IN_RANC_BASE_UP].Description = _T("Rear ANC UP Sensor");

	m_IOConfig[IN_RANC_BASE_DN].Usage = NO_USE;
	m_IOConfig[IN_RANC_BASE_DN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RANC_BASE_DN].IOAddr = 5003;
	m_IOConfig[IN_RANC_BASE_DN].IOBit = 3;
	m_IOConfig[IN_RANC_BASE_DN].Description = _T("Rear ANC Down Sensor");

	m_IOConfig[OUT_RANC_BASE_UP].Usage = NO_USE;
	m_IOConfig[OUT_RANC_BASE_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_RANC_BASE_UP].IOAddr = 5000;
	m_IOConfig[OUT_RANC_BASE_UP].IOBit = 3;
	m_IOConfig[OUT_RANC_BASE_UP].IsOutput = 1;
	m_IOConfig[OUT_RANC_BASE_UP].Description = _T("Rear ANC UP Sol");

}

void CPowerIO::ReadDoorIO() {
	// Front Door Lock
	m_IOConfig[IN_FDOOR_KEY_UNLOCK].Usage = YES_USE;
	m_IOConfig[IN_FDOOR_KEY_UNLOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FDOOR_KEY_UNLOCK].IOAddr = 5000;
	m_IOConfig[IN_FDOOR_KEY_UNLOCK].IOBit = 4;
	m_IOConfig[IN_FDOOR_KEY_UNLOCK].Description = _T("Front Door Key UnLock");

	m_IOConfig[IN_FDOOR_KEY_OUT].Usage = YES_USE;
	m_IOConfig[IN_FDOOR_KEY_OUT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FDOOR_KEY_OUT].IOAddr = 5000;
	m_IOConfig[IN_FDOOR_KEY_OUT].IOBit = 5;
	m_IOConfig[IN_FDOOR_KEY_OUT].Description = _T("Front Door Key OUT");

	m_IOConfig[OUT_FDOOR_KEY_LOCK].Usage = YES_USE;
	m_IOConfig[OUT_FDOOR_KEY_LOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FDOOR_KEY_LOCK].IOAddr = 5000;
	m_IOConfig[OUT_FDOOR_KEY_LOCK].IOBit = 4;
	m_IOConfig[OUT_FDOOR_KEY_LOCK].IsOutput = 1;
	m_IOConfig[OUT_FDOOR_KEY_LOCK].Description = _T("Front Door Lock Output");

	// Rear Door Lock
	m_IOConfig[IN_RDOOR_KEY_UNLOCK].Usage = YES_USE;
	m_IOConfig[IN_RDOOR_KEY_UNLOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RDOOR_KEY_UNLOCK].IOAddr = 5003;
	m_IOConfig[IN_RDOOR_KEY_UNLOCK].IOBit = 4;
	m_IOConfig[IN_RDOOR_KEY_UNLOCK].Description = _T("Rear Door Key UnLock");

	m_IOConfig[IN_RDOOR_KEY_OUT].Usage = YES_USE;
	m_IOConfig[IN_RDOOR_KEY_OUT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RDOOR_KEY_OUT].IOAddr = 5003;
	m_IOConfig[IN_RDOOR_KEY_OUT].IOBit = 5;
	m_IOConfig[IN_RDOOR_KEY_OUT].Description = _T("Rear Door Key OUT");

	m_IOConfig[OUT_RDOOR_KEY_LOCK].Usage = YES_USE;
	m_IOConfig[OUT_RDOOR_KEY_LOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_RDOOR_KEY_LOCK].IOAddr = 5000;
	m_IOConfig[OUT_RDOOR_KEY_LOCK].IOBit = 5;
	m_IOConfig[OUT_RDOOR_KEY_LOCK].IsOutput = 1;
	m_IOConfig[OUT_RDOOR_KEY_LOCK].Description = _T("Rear Door Lock Output");

}

void CPowerIO::ReadSafetyIO() {
	// Front Area Sensor
	m_IOConfig[IN_FRONT_AREA_SENSOR].Usage = YES_USE;
	m_IOConfig[IN_FRONT_AREA_SENSOR].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FRONT_AREA_SENSOR].IOAddr = 5000;
	m_IOConfig[IN_FRONT_AREA_SENSOR].IOBit = 6;
	m_IOConfig[IN_FRONT_AREA_SENSOR].Description = _T("Front Area Sensor");

	// Rear Area Sensor
	m_IOConfig[IN_REAR_AREA_SENSOR].Usage = YES_USE;
	m_IOConfig[IN_REAR_AREA_SENSOR].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_REAR_AREA_SENSOR].IOAddr = 5003;
	m_IOConfig[IN_REAR_AREA_SENSOR].IOBit = 6;
	m_IOConfig[IN_REAR_AREA_SENSOR].Description = _T("Rear Area Sensor");

	// Front Area Sensor
	m_IOConfig[IN_FRONT_AREA_SENSOR_2ND].Usage = NO_USE;
	m_IOConfig[IN_FRONT_AREA_SENSOR_2ND].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FRONT_AREA_SENSOR_2ND].IOAddr = 5004;
	m_IOConfig[IN_FRONT_AREA_SENSOR_2ND].IOBit = 4;
	m_IOConfig[IN_FRONT_AREA_SENSOR_2ND].Description = _T("Front Area Sensor2nd");

	// Rear Area Sensor
	m_IOConfig[IN_REAR_AREA_SENSOR_2ND].Usage = NO_USE;
	m_IOConfig[IN_REAR_AREA_SENSOR_2ND].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_REAR_AREA_SENSOR_2ND].IOAddr = 5004;
	m_IOConfig[IN_REAR_AREA_SENSOR_2ND].IOBit = 5;
	m_IOConfig[IN_REAR_AREA_SENSOR_2ND].Description = _T("Rear Area Sensor2nd");

	// Front Emergency
	m_IOConfig[IN_FEMERGENCY].Usage = YES_USE;
	m_IOConfig[IN_FEMERGENCY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FEMERGENCY].IOAddr = 5000;
	m_IOConfig[IN_FEMERGENCY].IOBit = 7;
	m_IOConfig[IN_FEMERGENCY].Description = _T("Front EMG Input");

	// Rear Emergency
	m_IOConfig[IN_REMERGENCY].Usage = YES_USE;
	m_IOConfig[IN_REMERGENCY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_REMERGENCY].IOAddr = 5003;
	m_IOConfig[IN_REMERGENCY].IOBit = 7;
	m_IOConfig[IN_REMERGENCY].Description = _T("Rear EMG Input");

	m_IOConfig[IN_SAFETY_ON].Usage = YES_USE;
	m_IOConfig[IN_SAFETY_ON].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_SAFETY_ON].IOAddr = 5001;
	m_IOConfig[IN_SAFETY_ON].IOBit = 5;
	m_IOConfig[IN_SAFETY_ON].Description = _T("Motor Power On Input");

	m_IOConfig[IN_LOTO_KEY_ON].Usage = YES_USE;
	m_IOConfig[IN_LOTO_KEY_ON].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_LOTO_KEY_ON].IOAddr = 5001;
	m_IOConfig[IN_LOTO_KEY_ON].IOBit = 6;
	m_IOConfig[IN_LOTO_KEY_ON].Description = _T("LOTO Key");

	// Motor Power IO
	m_IOConfig[OUT_MOTOR_POWER].Usage = YES_USE;
	m_IOConfig[OUT_MOTOR_POWER].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_MOTOR_POWER].IOAddr = 5001;
	m_IOConfig[OUT_MOTOR_POWER].IOBit = 6;
	m_IOConfig[OUT_MOTOR_POWER].IsOutput = 1;
	m_IOConfig[OUT_MOTOR_POWER].Description = _T("Motor Power Enable");

}

void CPowerIO::ReadUserKeyIO() {
	m_IOConfig[IN_STOP_PANEL_KEY].Usage = YES_USE;
	m_IOConfig[IN_STOP_PANEL_KEY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STOP_PANEL_KEY].IOAddr = 5001;
	m_IOConfig[IN_STOP_PANEL_KEY].IOBit = 0;
	m_IOConfig[IN_STOP_PANEL_KEY].Description = _T("f/r Stop Switch Input");

	m_IOConfig[OUT_STOP_PANEL_LED].Usage = YES_USE;
	m_IOConfig[OUT_STOP_PANEL_LED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_STOP_PANEL_LED].IOAddr = 5000;
	m_IOConfig[OUT_STOP_PANEL_LED].IOBit = 6;
	m_IOConfig[OUT_STOP_PANEL_LED].IsOutput = 1;
	m_IOConfig[OUT_STOP_PANEL_LED].Description = _T("f/r Stop SW LED On");

	m_IOConfig[IN_FDOOR_LOCK_PANEL_KEY].Usage = YES_USE;
	m_IOConfig[IN_FDOOR_LOCK_PANEL_KEY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FDOOR_LOCK_PANEL_KEY].IOAddr = 5001;
	m_IOConfig[IN_FDOOR_LOCK_PANEL_KEY].IOBit = 1;
	m_IOConfig[IN_FDOOR_LOCK_PANEL_KEY].Description = _T("f/r Door Switch Input");

	m_IOConfig[OUT_FDOOR_LOCK_PANEL_LED].Usage = YES_USE;
	m_IOConfig[OUT_FDOOR_LOCK_PANEL_LED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FDOOR_LOCK_PANEL_LED].IOAddr = 5000;
	m_IOConfig[OUT_FDOOR_LOCK_PANEL_LED].IOBit = 7;
	m_IOConfig[OUT_FDOOR_LOCK_PANEL_LED].IsOutput = 1;
	m_IOConfig[OUT_FDOOR_LOCK_PANEL_LED].Description = _T("f/r Door SW LED On");

	m_IOConfig[IN_START_PANEL_KEY].Usage = YES_USE;
	m_IOConfig[IN_START_PANEL_KEY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_START_PANEL_KEY].IOAddr = 5001;
	m_IOConfig[IN_START_PANEL_KEY].IOBit = 2;
	m_IOConfig[IN_START_PANEL_KEY].Description = _T("f/r Start Switch Input");

	m_IOConfig[OUT_START_PANEL_LED].Usage = YES_USE;
	m_IOConfig[OUT_START_PANEL_LED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_START_PANEL_LED].IOAddr = 5001;
	m_IOConfig[OUT_START_PANEL_LED].IOBit = 0;
	m_IOConfig[OUT_START_PANEL_LED].IsOutput = 1;
	m_IOConfig[OUT_START_PANEL_LED].Description = _T("f/r Start SW LED On");

	m_IOConfig[IN_RESET_PANEL_KEY].Usage = YES_USE;
	m_IOConfig[IN_RESET_PANEL_KEY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RESET_PANEL_KEY].IOAddr = 5001;
	m_IOConfig[IN_RESET_PANEL_KEY].IOBit = 3;
	m_IOConfig[IN_RESET_PANEL_KEY].Description = _T("f/r Reset Switch Input");

	m_IOConfig[OUT_RESET_PANEL_LED].Usage = YES_USE;
	m_IOConfig[OUT_RESET_PANEL_LED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_RESET_PANEL_LED].IOAddr = 5001;
	m_IOConfig[OUT_RESET_PANEL_LED].IOBit = 1;
	m_IOConfig[OUT_RESET_PANEL_LED].IsOutput = 1;
	m_IOConfig[OUT_RESET_PANEL_LED].Description = _T("f/r Reset SW LED On");

	m_IOConfig[IN_RDOOR_LOCK_PANEL_KEY].Usage = YES_USE;
	m_IOConfig[IN_RDOOR_LOCK_PANEL_KEY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RDOOR_LOCK_PANEL_KEY].IOAddr = 5001;
	m_IOConfig[IN_RDOOR_LOCK_PANEL_KEY].IOBit = 1;
	m_IOConfig[IN_RDOOR_LOCK_PANEL_KEY].Description = _T("f/r Door Switch Input");

	m_IOConfig[OUT_RDOOR_LOCK_PANEL_LED].Usage = YES_USE;
	m_IOConfig[OUT_RDOOR_LOCK_PANEL_LED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_RDOOR_LOCK_PANEL_LED].IOAddr = 5000;
	m_IOConfig[OUT_RDOOR_LOCK_PANEL_LED].IOBit = 7;
	m_IOConfig[OUT_RDOOR_LOCK_PANEL_LED].IsOutput = 1;
	m_IOConfig[OUT_RDOOR_LOCK_PANEL_LED].Description = _T("f/r Door SW LED On");

}

void CPowerIO::ReadMachineEnvironmentIO() {
	m_IOConfig[IN_AIR_PRESS_LOW].Usage = YES_USE;
	m_IOConfig[IN_AIR_PRESS_LOW].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_AIR_PRESS_LOW].IOAddr = 5001;
	m_IOConfig[IN_AIR_PRESS_LOW].IOBit = 4;
	m_IOConfig[IN_AIR_PRESS_LOW].Description = _T("Air Prssure Low");

	m_IOConfig[OUT_CLEAN_CAM_BLOW].Usage = YES_USE;
	m_IOConfig[OUT_CLEAN_CAM_BLOW].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_CLEAN_CAM_BLOW].IOAddr = 5003;
	m_IOConfig[OUT_CLEAN_CAM_BLOW].IOBit = 6;
	m_IOConfig[OUT_CLEAN_CAM_BLOW].IsOutput = 1;
	m_IOConfig[OUT_CLEAN_CAM_BLOW].Description = _T("Cam Blow");

	//m_IOConfig[OUT_F1ST_LASER_ON].Usage = YES_USE;
	//m_IOConfig[OUT_F1ST_LASER_ON].HWType = IO_WMX3_DIRECT;
	//m_IOConfig[OUT_F1ST_LASER_ON].IOAddr = 5004;
	//m_IOConfig[OUT_F1ST_LASER_ON].IOBit = 4;
	//m_IOConfig[OUT_F1ST_LASER_ON].IsOutput = 1;

	//m_IOConfig[OUT_R1ST_LASER_ON].Usage = YES_USE;
	//m_IOConfig[OUT_R1ST_LASER_ON].HWType = IO_WMX3_DIRECT;
	//m_IOConfig[OUT_R1ST_LASER_ON].IOAddr = 5004;
	//m_IOConfig[OUT_R1ST_LASER_ON].IOBit = 5;
	//m_IOConfig[OUT_R1ST_LASER_ON].IsOutput = 1;

	//m_IOConfig[IN_FX_LMTEMP_LOW].Description = _T("Front X Temperature");
	//m_IOConfig[IN_FX_LMTEMP_LOW].Description = _T("Front X Temperature");
	//m_IOConfig[IN_FY1_LMTEMP_LOW].Description = _T("Front Y1 Temperature");
	//m_IOConfig[IN_FY2_LMTEMP_LOW].Description = _T("Front Y2 Temperature");
	//m_IOConfig[IN_RX_LMTEMP_LOW].Description = _T("Rear X Temperature");
	//m_IOConfig[IN_RY1_LMTEMP_LOW].Description = _T("Rear Y1 Temperature");
	//m_IOConfig[IN_RY2_LMTEMP_LOW].Description = _T("Rear Y2 Temperature");


	//if (GetUseRTDSensorFX() == 1)
	//{
	//	m_IOConfig[IN_FX_LMTEMP_LOW].Usage = YES_USE;
	//	m_IOConfig[IN_FX_LMTEMP_LOW].HWType = IO_WMX3_ANALOG_RTD;
	//	m_IOConfig[IN_FX_LMTEMP_LOW].IOAddr = 5027;
	//}
	//else
	//{
	//	m_IOConfig[IN_FX_LMTEMP_LOW].Usage = YES_USE;
	//	m_IOConfig[IN_FX_LMTEMP_LOW].HWType = IO_WMX3_DIRECT;
	//	m_IOConfig[IN_FX_LMTEMP_LOW].IOAddr = 5004;
	//	m_IOConfig[IN_FX_LMTEMP_LOW].IOBit = 4;
	//}
	//if (GetUseRTDSensorFY1() == 1)
	//{
	//	m_IOConfig[IN_FY1_LMTEMP_LOW].Usage = YES_USE;
	//	m_IOConfig[IN_FY1_LMTEMP_LOW].HWType = IO_WMX3_ANALOG_RTD;
	//	m_IOConfig[IN_FY1_LMTEMP_LOW].IOAddr = 5029;
	//}
	//else
	//{
	//	m_IOConfig[IN_FY1_LMTEMP_LOW].Usage = YES_USE;
	//	m_IOConfig[IN_FY1_LMTEMP_LOW].HWType = IO_WMX3_DIRECT;
	//	m_IOConfig[IN_FY1_LMTEMP_LOW].IOAddr = 5004;
	//	m_IOConfig[IN_FY1_LMTEMP_LOW].IOBit = 5;
	//}
	//if (GetUseRTDSensorFY2() == 1)
	//{
	//	m_IOConfig[IN_FY2_LMTEMP_LOW].Usage = YES_USE;
	//	m_IOConfig[IN_FY2_LMTEMP_LOW].HWType = IO_WMX3_ANALOG_RTD;
	//	m_IOConfig[IN_FY2_LMTEMP_LOW].IOAddr = 5031;
	//}
	//else
	//{
	//	m_IOConfig[IN_FY2_LMTEMP_LOW].Usage = YES_USE;
	//	m_IOConfig[IN_FY2_LMTEMP_LOW].HWType = IO_WMX3_DIRECT;
	//	m_IOConfig[IN_FY2_LMTEMP_LOW].IOAddr = 5004;
	//	m_IOConfig[IN_FY2_LMTEMP_LOW].IOBit = 6;
	//}

	//m_IOConfig[IN_RX_LMTEMP_LOW].Usage = NO_USE;
	//m_IOConfig[IN_RX_LMTEMP_LOW].HWType = IO_WMX3_DIRECT;
	//m_IOConfig[IN_RX_LMTEMP_LOW].IOAddr = 5004;
	//m_IOConfig[IN_RX_LMTEMP_LOW].IOBit = 5;

	//m_IOConfig[IN_RY1_LMTEMP_LOW].Usage = NO_USE;
	//m_IOConfig[IN_RY1_LMTEMP_LOW].HWType = IO_WMX3_DIRECT;
	//m_IOConfig[IN_RY1_LMTEMP_LOW].IOAddr = 5004;
	//m_IOConfig[IN_RY1_LMTEMP_LOW].IOBit = 5;

	//m_IOConfig[IN_RY2_LMTEMP_LOW].Usage = NO_USE;
	//m_IOConfig[IN_RY2_LMTEMP_LOW].HWType = IO_WMX3_DIRECT;
	//m_IOConfig[IN_RY2_LMTEMP_LOW].IOAddr = 5004;
	//m_IOConfig[IN_RY2_LMTEMP_LOW].IOBit = 5;
}

void CPowerIO::ReadSmemaIO() {
	// Front Smema IO
	m_IOConfig[IN_FCONV_PREV_IN].Usage = YES_USE;
	m_IOConfig[IN_FCONV_PREV_IN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FCONV_PREV_IN].IOAddr = 5004;
	m_IOConfig[IN_FCONV_PREV_IN].IOBit = 0;
	m_IOConfig[IN_FCONV_PREV_IN].Description = _T("Front Previous SMEMA Input");

	m_IOConfig[OUT_FCONV_PREV_OUT].Usage = YES_USE;
	m_IOConfig[OUT_FCONV_PREV_OUT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FCONV_PREV_OUT].IOAddr = 5003;
	m_IOConfig[OUT_FCONV_PREV_OUT].IOBit = 5;
	m_IOConfig[OUT_FCONV_PREV_OUT].IsOutput = 1;
	m_IOConfig[OUT_FCONV_PREV_OUT].Description = _T("Front Previous SMEMA Output");

	m_IOConfig[IN_FCONV_NEXT_IN].Usage = YES_USE;
	m_IOConfig[IN_FCONV_NEXT_IN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FCONV_NEXT_IN].IOAddr = 5004;
	m_IOConfig[IN_FCONV_NEXT_IN].IOBit = 1;
	m_IOConfig[IN_FCONV_NEXT_IN].Description = _T("Front Next SMEMA Input");

	m_IOConfig[OUT_FCONV_NEXT_OUT].Usage = YES_USE;
	m_IOConfig[OUT_FCONV_NEXT_OUT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FCONV_NEXT_OUT].IOAddr = 5003;
	m_IOConfig[OUT_FCONV_NEXT_OUT].IOBit = 6;
	m_IOConfig[OUT_FCONV_NEXT_OUT].IsOutput = 1;
	m_IOConfig[OUT_FCONV_NEXT_OUT].Description = _T("Front Next SMEMA Output");

	// Rear Smema IO
	m_IOConfig[IN_RCONV_PREV_IN].Usage = NO_USE;
	m_IOConfig[IN_RCONV_PREV_IN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RCONV_PREV_IN].IOAddr = 5004;
	m_IOConfig[IN_RCONV_PREV_IN].IOBit = 2;
	m_IOConfig[IN_RCONV_PREV_IN].Description = _T("Rear Previous SMEMA Input");

	m_IOConfig[OUT_RCONV_PREV_OUT].Usage = NO_USE;
	m_IOConfig[OUT_RCONV_PREV_OUT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_RCONV_PREV_OUT].IOAddr = 5004;
	m_IOConfig[OUT_RCONV_PREV_OUT].IOBit = 2;
	m_IOConfig[OUT_RCONV_PREV_OUT].IsOutput = 1;
	m_IOConfig[OUT_RCONV_PREV_OUT].Description = _T("Rear Previous SMEMA Output");

	m_IOConfig[IN_RCONV_NEXT_IN].Usage = NO_USE;
	m_IOConfig[IN_RCONV_NEXT_IN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RCONV_NEXT_IN].IOAddr = 5004;
	m_IOConfig[IN_RCONV_NEXT_IN].IOBit = 3;
	m_IOConfig[IN_RCONV_NEXT_IN].Description = _T("Rear Next SMEMA Input");

	m_IOConfig[OUT_RCONV_NEXT_OUT].Usage = NO_USE;
	m_IOConfig[OUT_RCONV_NEXT_OUT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_RCONV_NEXT_OUT].IOAddr = 5004;
	m_IOConfig[OUT_RCONV_NEXT_OUT].IOBit = 3;
	m_IOConfig[OUT_RCONV_NEXT_OUT].IsOutput = 1;
	m_IOConfig[OUT_RCONV_NEXT_OUT].Description = _T("Rear Next SMEMA Output");

}

void CPowerIO::ReadTowerIO() {
	//m_IOConfig[OUT_FTOWER_LAMP].Usage = NO_USE;
	//m_IOConfig[OUT_FTOWER_LAMP].HWType = IO_WMX3_DIRECT;
	//m_IOConfig[OUT_FTOWER_LAMP].IOAddr = 5001;
	//m_IOConfig[OUT_FTOWER_LAMP].IOBit = 7;
	//m_IOConfig[OUT_FTOWER_LAMP].IsOutput = 1;

	m_IOConfig[OUT_FBUZZER].Usage = YES_USE;
	m_IOConfig[OUT_FBUZZER].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FBUZZER].IOAddr = 5001;
	m_IOConfig[OUT_FBUZZER].IOBit = 2;
	m_IOConfig[OUT_FBUZZER].IsOutput = 1;
	m_IOConfig[OUT_FBUZZER].Description = _T("Tower Lamp Buzzer");

	m_IOConfig[OUT_FLAMP_RED].Usage = YES_USE;
	m_IOConfig[OUT_FLAMP_RED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FLAMP_RED].IOAddr = 5001;
	m_IOConfig[OUT_FLAMP_RED].IOBit = 3;
	m_IOConfig[OUT_FLAMP_RED].IsOutput = 1;
	m_IOConfig[OUT_FLAMP_RED].Description = _T("Tower Lamp RED");

	m_IOConfig[OUT_FLAMP_YEL].Usage = YES_USE;
	m_IOConfig[OUT_FLAMP_YEL].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FLAMP_YEL].IOAddr = 5001;
	m_IOConfig[OUT_FLAMP_YEL].IOBit = 4;
	m_IOConfig[OUT_FLAMP_YEL].IsOutput = 1;
	m_IOConfig[OUT_FLAMP_YEL].Description = _T("Tower Lamp Yellow");

	m_IOConfig[OUT_FLAMP_GRN].Usage = YES_USE;
	m_IOConfig[OUT_FLAMP_GRN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FLAMP_GRN].IOAddr = 5001;
	m_IOConfig[OUT_FLAMP_GRN].IOBit = 5;
	m_IOConfig[OUT_FLAMP_GRN].IsOutput = 1;
	m_IOConfig[OUT_FLAMP_GRN].Description = _T("Tower Lamp Green");

	m_IOConfig[OUT_MACHINE_INSIDE_LAMP].Usage = YES_USE;
	m_IOConfig[OUT_MACHINE_INSIDE_LAMP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_MACHINE_INSIDE_LAMP].IOAddr = 5001;
	m_IOConfig[OUT_MACHINE_INSIDE_LAMP].IOBit = 7;
	m_IOConfig[OUT_MACHINE_INSIDE_LAMP].IsOutput = 1;
	m_IOConfig[OUT_MACHINE_INSIDE_LAMP].Description = _T("Inside Lamp");

}

void CPowerIO::ReadFeederIO() {
	m_IOConfig[IN_FFEEDER_READY01].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY01].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY01].IOAddr = 5036;
	m_IOConfig[IN_FFEEDER_READY01].IOBit = 0;

	m_IOConfig[IN_FFEEDER_READY02].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY02].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY02].IOAddr = 5036;
	m_IOConfig[IN_FFEEDER_READY02].IOBit = 1;

	m_IOConfig[IN_FFEEDER_READY03].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY03].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY03].IOAddr = 5036;
	m_IOConfig[IN_FFEEDER_READY03].IOBit = 2;

	m_IOConfig[IN_FFEEDER_READY04].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY04].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY04].IOAddr = 5036;
	m_IOConfig[IN_FFEEDER_READY04].IOBit = 3;

	m_IOConfig[IN_FFEEDER_READY05].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY05].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY05].IOAddr = 5036;
	m_IOConfig[IN_FFEEDER_READY05].IOBit = 4;

	m_IOConfig[IN_FFEEDER_READY06].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY06].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY06].IOAddr = 5036;
	m_IOConfig[IN_FFEEDER_READY06].IOBit = 5;

	m_IOConfig[IN_FFEEDER_READY07].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY07].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY07].IOAddr = 5036;
	m_IOConfig[IN_FFEEDER_READY07].IOBit = 6;

	m_IOConfig[IN_FFEEDER_READY08].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY08].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY08].IOAddr = 5036;
	m_IOConfig[IN_FFEEDER_READY08].IOBit = 7;

	m_IOConfig[IN_FFEEDER_READY09].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY09].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY09].IOAddr = 5037;
	m_IOConfig[IN_FFEEDER_READY09].IOBit = 0;

	m_IOConfig[IN_FFEEDER_READY10].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY10].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY10].IOAddr = 5037;
	m_IOConfig[IN_FFEEDER_READY10].IOBit = 1;

	m_IOConfig[IN_FFEEDER_READY11].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY11].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY11].IOAddr = 5037;
	m_IOConfig[IN_FFEEDER_READY11].IOBit = 2;

	m_IOConfig[IN_FFEEDER_READY12].Usage = YES_USE;
	m_IOConfig[IN_FFEEDER_READY12].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FFEEDER_READY12].IOAddr = 5037;
	m_IOConfig[IN_FFEEDER_READY12].IOBit = 3;

	m_IOConfig[IN_RFEEDER_READY01].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY01].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY01].IOAddr = 5040;
	m_IOConfig[IN_RFEEDER_READY01].IOBit = 0;

	m_IOConfig[IN_RFEEDER_READY02].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY02].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY02].IOAddr = 5040;
	m_IOConfig[IN_RFEEDER_READY02].IOBit = 1;

	m_IOConfig[IN_RFEEDER_READY03].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY03].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY03].IOAddr = 5040;
	m_IOConfig[IN_RFEEDER_READY03].IOBit = 2;

	m_IOConfig[IN_RFEEDER_READY04].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY04].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY04].IOAddr = 5040;
	m_IOConfig[IN_RFEEDER_READY04].IOBit = 3;

	m_IOConfig[IN_RFEEDER_READY05].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY05].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY05].IOAddr = 5040;
	m_IOConfig[IN_RFEEDER_READY05].IOBit = 4;

	m_IOConfig[IN_RFEEDER_READY06].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY06].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY06].IOAddr = 5040;
	m_IOConfig[IN_RFEEDER_READY06].IOBit = 5;

	m_IOConfig[IN_RFEEDER_READY07].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY07].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY07].IOAddr = 5040;
	m_IOConfig[IN_RFEEDER_READY07].IOBit = 6;

	m_IOConfig[IN_RFEEDER_READY08].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY08].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY08].IOAddr = 5040;
	m_IOConfig[IN_RFEEDER_READY08].IOBit = 7;

	m_IOConfig[IN_RFEEDER_READY09].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY09].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY09].IOAddr = 5041;
	m_IOConfig[IN_RFEEDER_READY09].IOBit = 0;

	m_IOConfig[IN_RFEEDER_READY10].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY10].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY10].IOAddr = 5041;
	m_IOConfig[IN_RFEEDER_READY10].IOBit = 1;

	m_IOConfig[IN_RFEEDER_READY11].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY11].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY11].IOAddr = 5041;
	m_IOConfig[IN_RFEEDER_READY11].IOBit = 2;

	m_IOConfig[IN_RFEEDER_READY12].Usage = YES_USE;
	m_IOConfig[IN_RFEEDER_READY12].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_RFEEDER_READY12].IOAddr = 5041;
	m_IOConfig[IN_RFEEDER_READY12].IOBit = 3;

	m_IOConfig[OUT_FFEEDER_RELEASE01].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE01].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE01].IOAddr = 5006;
	m_IOConfig[OUT_FFEEDER_RELEASE01].IOBit = 0;
	m_IOConfig[OUT_FFEEDER_RELEASE01].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE02].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE02].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE02].IOAddr = 5006;
	m_IOConfig[OUT_FFEEDER_RELEASE02].IOBit = 1;
	m_IOConfig[OUT_FFEEDER_RELEASE02].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE03].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE03].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE03].IOAddr = 5006;
	m_IOConfig[OUT_FFEEDER_RELEASE03].IOBit = 2;
	m_IOConfig[OUT_FFEEDER_RELEASE03].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE04].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE04].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE04].IOAddr = 5006;
	m_IOConfig[OUT_FFEEDER_RELEASE04].IOBit = 3;
	m_IOConfig[OUT_FFEEDER_RELEASE04].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE05].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE05].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE05].IOAddr = 5006;
	m_IOConfig[OUT_FFEEDER_RELEASE05].IOBit = 4;
	m_IOConfig[OUT_FFEEDER_RELEASE05].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE06].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE06].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE06].IOAddr = 5006;
	m_IOConfig[OUT_FFEEDER_RELEASE06].IOBit = 5;
	m_IOConfig[OUT_FFEEDER_RELEASE06].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE07].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE07].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE07].IOAddr = 5006;
	m_IOConfig[OUT_FFEEDER_RELEASE07].IOBit = 6;
	m_IOConfig[OUT_FFEEDER_RELEASE07].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE08].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE08].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE08].IOAddr = 5006;
	m_IOConfig[OUT_FFEEDER_RELEASE08].IOBit = 7;
	m_IOConfig[OUT_FFEEDER_RELEASE08].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE09].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE09].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE09].IOAddr = 5007;
	m_IOConfig[OUT_FFEEDER_RELEASE09].IOBit = 0;
	m_IOConfig[OUT_FFEEDER_RELEASE09].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE10].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE10].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE10].IOAddr = 5007;
	m_IOConfig[OUT_FFEEDER_RELEASE10].IOBit = 1;
	m_IOConfig[OUT_FFEEDER_RELEASE10].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE11].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE11].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE11].IOAddr = 5007;
	m_IOConfig[OUT_FFEEDER_RELEASE11].IOBit = 2;
	m_IOConfig[OUT_FFEEDER_RELEASE11].IsOutput = 1;

	m_IOConfig[OUT_FFEEDER_RELEASE12].Usage = YES_USE;
	m_IOConfig[OUT_FFEEDER_RELEASE12].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FFEEDER_RELEASE12].IOAddr = 5007;
	m_IOConfig[OUT_FFEEDER_RELEASE12].IOBit = 3;
	m_IOConfig[OUT_FFEEDER_RELEASE12].IsOutput = 1;

	//if (GetRearFeederUse() == 1) // Use
	{
		m_IOConfig[OUT_RFEEDER_RELEASE01].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE01].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE01].IOAddr = 5008;
		m_IOConfig[OUT_RFEEDER_RELEASE01].IOBit = 0;
		m_IOConfig[OUT_RFEEDER_RELEASE01].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE02].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE02].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE02].IOAddr = 5008;
		m_IOConfig[OUT_RFEEDER_RELEASE02].IOBit = 1;
		m_IOConfig[OUT_RFEEDER_RELEASE02].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE03].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE03].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE03].IOAddr = 5008;
		m_IOConfig[OUT_RFEEDER_RELEASE03].IOBit = 2;
		m_IOConfig[OUT_RFEEDER_RELEASE03].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE04].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE04].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE04].IOAddr = 5008;
		m_IOConfig[OUT_RFEEDER_RELEASE04].IOBit = 3;
		m_IOConfig[OUT_RFEEDER_RELEASE04].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE05].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE05].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE05].IOAddr = 5008;
		m_IOConfig[OUT_RFEEDER_RELEASE05].IOBit = 4;
		m_IOConfig[OUT_RFEEDER_RELEASE05].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE06].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE06].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE06].IOAddr = 5008;
		m_IOConfig[OUT_RFEEDER_RELEASE06].IOBit = 5;
		m_IOConfig[OUT_RFEEDER_RELEASE06].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE07].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE07].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE07].IOAddr = 5008;
		m_IOConfig[OUT_RFEEDER_RELEASE07].IOBit = 6;
		m_IOConfig[OUT_RFEEDER_RELEASE07].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE08].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE08].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE08].IOAddr = 5008;
		m_IOConfig[OUT_RFEEDER_RELEASE08].IOBit = 7;
		m_IOConfig[OUT_RFEEDER_RELEASE08].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE09].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE09].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE09].IOAddr = 5009;
		m_IOConfig[OUT_RFEEDER_RELEASE09].IOBit = 0;
		m_IOConfig[OUT_RFEEDER_RELEASE09].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE10].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE10].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE10].IOAddr = 5009;
		m_IOConfig[OUT_RFEEDER_RELEASE10].IOBit = 1;
		m_IOConfig[OUT_RFEEDER_RELEASE10].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE11].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE11].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE11].IOAddr = 5009;
		m_IOConfig[OUT_RFEEDER_RELEASE11].IOBit = 2;
		m_IOConfig[OUT_RFEEDER_RELEASE11].IsOutput = 1;

		m_IOConfig[OUT_RFEEDER_RELEASE12].Usage = YES_USE;
		m_IOConfig[OUT_RFEEDER_RELEASE12].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RFEEDER_RELEASE12].IOAddr = 5009;
		m_IOConfig[OUT_RFEEDER_RELEASE12].IOBit = 3;
		m_IOConfig[OUT_RFEEDER_RELEASE12].IsOutput = 1;
	}

	for (long i = 0; i < 12; i++) {
		m_IOConfig[IN_FFEEDER_READY01 + i].Description.Format(_T("Front Feeder%d Pickup Ready"), i + 1);
		m_IOConfig[IN_FFEEDER_READY01 + i].IsOutput = 0;

		m_IOConfig[OUT_FFEEDER_RELEASE01 + i].Description.Format(_T("Front Feeder%d Release Output"), i + 1);
		m_IOConfig[OUT_FFEEDER_RELEASE01 + i].IsOutput = 1;

		m_IOConfig[IN_RFEEDER_READY01 + i].Description.Format(_T("Rear Feeder%d Pickup Ready"), i + 1);
		m_IOConfig[IN_RFEEDER_READY01 + i].IsOutput = 0;

		m_IOConfig[OUT_RFEEDER_RELEASE01 + i].Description.Format(_T("Rear Feeder%d Release Output"), i + 1);
		m_IOConfig[OUT_RFEEDER_RELEASE01 + i].IsOutput = 1;
	}
}

void CPowerIO::ReadLaserIO() {
	m_IOConfig[OUT_F1ST_LASER_ON].Usage = YES_USE;
	m_IOConfig[OUT_F1ST_LASER_ON].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_F1ST_LASER_ON].IOAddr = 5004;
	m_IOConfig[OUT_F1ST_LASER_ON].IOBit = 4;
	m_IOConfig[OUT_F1ST_LASER_ON].IsOutput = 1;

	m_IOConfig[OUT_R1ST_LASER_ON].Usage = YES_USE;
	m_IOConfig[OUT_R1ST_LASER_ON].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_R1ST_LASER_ON].IOAddr = 5004;
	m_IOConfig[OUT_R1ST_LASER_ON].IOBit = 5;
	m_IOConfig[OUT_R1ST_LASER_ON].IsOutput = 1;

	//if (GetRearFeederUse() == NO_USE)
	{
		m_IOConfig[OUT_FCAM1_LASER_ON].Usage = YES_USE;
		m_IOConfig[OUT_FCAM1_LASER_ON].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_FCAM1_LASER_ON].IOAddr = 5004;
		m_IOConfig[OUT_FCAM1_LASER_ON].IOBit = 0;
		m_IOConfig[OUT_FCAM1_LASER_ON].IsOutput = 1;

		m_IOConfig[OUT_FCAM2_LASER_ON].Usage = YES_USE;
		m_IOConfig[OUT_FCAM2_LASER_ON].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_FCAM2_LASER_ON].IOAddr = 5004;
		m_IOConfig[OUT_FCAM2_LASER_ON].IOBit = 1;
		m_IOConfig[OUT_FCAM2_LASER_ON].IsOutput = 1;

		m_IOConfig[OUT_FCAM3_LASER_ON].Usage = YES_USE;
		m_IOConfig[OUT_FCAM3_LASER_ON].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_FCAM3_LASER_ON].IOAddr = 5004;
		m_IOConfig[OUT_FCAM3_LASER_ON].IOBit = 2;
		m_IOConfig[OUT_FCAM3_LASER_ON].IsOutput = 1;

		m_IOConfig[OUT_FCAM4_LASER_ON].Usage = YES_USE;
		m_IOConfig[OUT_FCAM4_LASER_ON].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_FCAM4_LASER_ON].IOAddr = 5004;
		m_IOConfig[OUT_FCAM4_LASER_ON].IOBit = 3;
		m_IOConfig[OUT_FCAM4_LASER_ON].IsOutput = 1;

		m_IOConfig[OUT_FCAM5_LASER_ON].Usage = YES_USE;
		m_IOConfig[OUT_FCAM5_LASER_ON].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_FCAM5_LASER_ON].IOAddr = 5004;
		m_IOConfig[OUT_FCAM5_LASER_ON].IOBit = 4;
		m_IOConfig[OUT_FCAM5_LASER_ON].IsOutput = 1;

		m_IOConfig[OUT_FCAM6_LASER_ON].Usage = YES_USE;
		m_IOConfig[OUT_FCAM6_LASER_ON].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_FCAM6_LASER_ON].IOAddr = 5004;
		m_IOConfig[OUT_FCAM6_LASER_ON].IOBit = 5;
		m_IOConfig[OUT_FCAM6_LASER_ON].IsOutput = 1;

		m_IOConfig[OUT_RCAM1_LASER_ON].Usage = YES_USE;
		m_IOConfig[OUT_RCAM1_LASER_ON].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RCAM1_LASER_ON].IOAddr = 5005;
		m_IOConfig[OUT_RCAM1_LASER_ON].IOBit = 0;
		m_IOConfig[OUT_RCAM1_LASER_ON].IsOutput = 1;

		m_IOConfig[OUT_RCAM2_LASER_ON].Usage = YES_USE;
		m_IOConfig[OUT_RCAM2_LASER_ON].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RCAM2_LASER_ON].IOAddr = 5005;
		m_IOConfig[OUT_RCAM2_LASER_ON].IOBit = 1;
		m_IOConfig[OUT_RCAM2_LASER_ON].IsOutput = 1;

		m_IOConfig[OUT_RCAM3_LASER_ON].Usage = YES_USE;
		m_IOConfig[OUT_RCAM3_LASER_ON].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RCAM3_LASER_ON].IOAddr = 5005;
		m_IOConfig[OUT_RCAM3_LASER_ON].IOBit = 2;
		m_IOConfig[OUT_RCAM3_LASER_ON].IsOutput = 1;

		m_IOConfig[OUT_RCAM4_LASER_ON].Usage = YES_USE;
		m_IOConfig[OUT_RCAM4_LASER_ON].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_RCAM4_LASER_ON].IOAddr = 5005;
		m_IOConfig[OUT_RCAM4_LASER_ON].IOBit = 3;
		m_IOConfig[OUT_RCAM4_LASER_ON].IsOutput = 1;
	}

	for (long i = 0; i < 6; i++) {
		m_IOConfig[OUT_FCAM1_LASER_ON + i].Description.Format(_T("Front Laser Vision %d On"), i + 1);
		m_IOConfig[OUT_FCAM1_LASER_ON + i].IsOutput = 1;
		m_IOConfig[OUT_RCAM1_LASER_ON + i].Description.Format(_T("Rear Laser Vision %d On"), i + 1);
		m_IOConfig[OUT_RCAM1_LASER_ON + i].IsOutput = 1;
	}
}

void CPowerIO::ReadPusherPlateIO() {
	m_IOConfig[OUT_FCONV_WORK1_PUSH_UP].Usage = YES_USE;
	m_IOConfig[OUT_FCONV_WORK1_PUSH_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FCONV_WORK1_PUSH_UP].IOAddr = 1202;
	m_IOConfig[OUT_FCONV_WORK1_PUSH_UP].IOBit = 1;
	m_IOConfig[OUT_FCONV_WORK1_PUSH_UP].IsOutput = 1;
	m_IOConfig[OUT_FCONV_WORK1_PUSH_UP].Description = _T("Front Work Pusher Plate Up Sol");

	m_IOConfig[OUT_FCONV_WORK1_PUSH_DN].Usage = YES_USE;
	m_IOConfig[OUT_FCONV_WORK1_PUSH_DN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_FCONV_WORK1_PUSH_DN].IOAddr = 1202;
	m_IOConfig[OUT_FCONV_WORK1_PUSH_DN].IOBit = 2;
	m_IOConfig[OUT_FCONV_WORK1_PUSH_DN].IsOutput = 1;
	m_IOConfig[OUT_FCONV_WORK1_PUSH_DN].Description = _T("Front Work Pusher Plate Down Sol");

	m_IOConfig[IN_FCONV_WORK1_PUSH_UP].Usage = YES_USE;
	m_IOConfig[IN_FCONV_WORK1_PUSH_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FCONV_WORK1_PUSH_UP].IOAddr = 1202;
	m_IOConfig[IN_FCONV_WORK1_PUSH_UP].IOBit = 4;
	m_IOConfig[IN_FCONV_WORK1_PUSH_UP].Description = _T("Front Work Pusher Plate Up Sensor");

	m_IOConfig[IN_FCONV_WORK1_PUSH_DN].Usage = YES_USE;
	m_IOConfig[IN_FCONV_WORK1_PUSH_DN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FCONV_WORK1_PUSH_DN].IOAddr = 1202;
	m_IOConfig[IN_FCONV_WORK1_PUSH_DN].IOBit = 5;
	m_IOConfig[IN_FCONV_WORK1_PUSH_DN].Description = _T("Front Work Pusher Plate Down Sensor");

}

void CPowerIO::ReadTurnUnitIO() {
	if (GetTunrUnitType() == TurnUnitType::PushAndTurn) {
		m_IOConfig[IN_TURNUNIT_LEFT_TRAY_EXIST] = m_IOConfig[IN_FFEEDER_READY01];
		m_IOConfig[IN_TURNUNIT_LEFT_POCKET_DOWN] = m_IOConfig[IN_FFEEDER_READY02];
		m_IOConfig[IN_TURNUNIT_LEFT_POCKET_UP] = m_IOConfig[IN_FFEEDER_READY03];
		m_IOConfig[IN_TURNUNIT_LEFT_POCKET_EXIST] = m_IOConfig[IN_FFEEDER_READY04];
		m_IOConfig[IN_TURNUNIT_RIGHT_TRAY_EXIST] = m_IOConfig[IN_FFEEDER_READY05];
		m_IOConfig[IN_TURNUNIT_RIGHT_POCKET_DOWN] = m_IOConfig[IN_FFEEDER_READY06];
		m_IOConfig[IN_TURNUNIT_RIGHT_POCKET_UP] = m_IOConfig[IN_FFEEDER_READY07];
		m_IOConfig[IN_TURNUNIT_RIGHT_POCKET_EXIST] = m_IOConfig[IN_FFEEDER_READY08];

		m_IOConfig[IN_TURNUNIT_PUSHER_FORWARD] = m_IOConfig[IN_RFEEDER_READY01];
		m_IOConfig[IN_TURNUNIT_PUSHER_BACKWARD] = m_IOConfig[IN_RFEEDER_READY02];

		m_IOConfig[OUT_TURNUNIT_POCKET_DOWN] = m_IOConfig[OUT_FFEEDER_RELEASE01];
		m_IOConfig[OUT_TURNUNIT_POCKET_UP] = m_IOConfig[OUT_FFEEDER_RELEASE02];
		m_IOConfig[OUT_TURNUNIT_PUSHER_FORWARD] = m_IOConfig[OUT_FFEEDER_RELEASE03];

		m_IOConfig[IN_TURNUNIT_LEFT_TRAY_EXIST].Description = _T("TurnUnit Left Tray Sensor");
		m_IOConfig[IN_TURNUNIT_LEFT_POCKET_DOWN].Description = _T("TurnUnit Left Pocket Down Sensor");
		m_IOConfig[IN_TURNUNIT_LEFT_POCKET_UP].Description = _T("TurnUnit Left Pocket Up Sensor");
		m_IOConfig[IN_TURNUNIT_LEFT_POCKET_EXIST].Description = _T("TurnUnit Left Pocket Sensor");
		m_IOConfig[IN_TURNUNIT_RIGHT_TRAY_EXIST].Description = _T("TurnUnit Right Tray Sensor");
		m_IOConfig[IN_TURNUNIT_RIGHT_POCKET_DOWN].Description = _T("TurnUnit Right Pocket Down Sensor");
		m_IOConfig[IN_TURNUNIT_RIGHT_POCKET_UP].Description = _T("TurnUnit Right Pocket Up Sensor");
		m_IOConfig[IN_TURNUNIT_RIGHT_POCKET_EXIST].Description = _T("TurnUnit Right Pocket Sensor");

		m_IOConfig[IN_TURNUNIT_PUSHER_FORWARD].Description = _T("TurnUnit Pusher Forward Sensor");
		m_IOConfig[IN_TURNUNIT_PUSHER_BACKWARD].Description = _T("TurnUnit Pusher Backward Sensor");

		m_IOConfig[OUT_TURNUNIT_POCKET_DOWN].Description = _T("TurnUnit Pocket Down Sol");
		m_IOConfig[OUT_TURNUNIT_POCKET_UP].Description = _T("TurnUnit Pocket Up Sol");
		m_IOConfig[OUT_TURNUNIT_PUSHER_FORWARD].Description = _T("TurnUnit Pusher Forward Sol");

		m_IOConfig[IN_FFEEDER_READY01].Usage = 0;
		m_IOConfig[IN_FFEEDER_READY02].Usage = 0;
		m_IOConfig[IN_FFEEDER_READY03].Usage = 0;
		m_IOConfig[IN_FFEEDER_READY04].Usage = 0;
		m_IOConfig[IN_FFEEDER_READY05].Usage = 0;
		m_IOConfig[IN_FFEEDER_READY06].Usage = 0;
		m_IOConfig[IN_FFEEDER_READY07].Usage = 0;
		m_IOConfig[IN_FFEEDER_READY08].Usage = 0;
		m_IOConfig[IN_RFEEDER_READY01].Usage = 0;
		m_IOConfig[IN_RFEEDER_READY02].Usage = 0;

		m_IOConfig[OUT_FFEEDER_RELEASE01].Usage = 0;
		m_IOConfig[OUT_FFEEDER_RELEASE02].Usage = 0;
		m_IOConfig[OUT_FFEEDER_RELEASE03].Usage = 0;

		m_IOConfig[IN_FFEEDER_READY01].HWType = 0;
		m_IOConfig[IN_FFEEDER_READY02].HWType = 0;
		m_IOConfig[IN_FFEEDER_READY03].HWType = 0;
		m_IOConfig[IN_FFEEDER_READY04].HWType = 0;
		m_IOConfig[IN_FFEEDER_READY05].HWType = 0;
		m_IOConfig[IN_FFEEDER_READY06].HWType = 0;
		m_IOConfig[IN_FFEEDER_READY07].HWType = 0;
		m_IOConfig[IN_FFEEDER_READY08].HWType = 0;
		m_IOConfig[IN_RFEEDER_READY01].HWType = 0;
		m_IOConfig[IN_RFEEDER_READY02].HWType = 0;

		m_IOConfig[OUT_FFEEDER_RELEASE01].HWType = 0;
		m_IOConfig[OUT_FFEEDER_RELEASE02].HWType = 0;
		m_IOConfig[OUT_FFEEDER_RELEASE03].HWType = 0;
	}
	else if (GetTunrUnitType() == TurnUnitType::FuseTurn) {
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_FORWARD].Usage = 1;
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_FORWARD].IsOutput = 0;
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_FORWARD].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_FORWARD].IOAddr = 5006;
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_FORWARD].IOBit = 0;
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_FORWARD].Description = _T("FuseTurnUnit Turn Foward Sensor");

		m_IOConfig[IN_FUSE_TURNUNIT_TURN_BACKWARD].Usage = 1;
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_BACKWARD].IsOutput = 0;
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_BACKWARD].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_BACKWARD].IOAddr = 5006;
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_BACKWARD].IOBit = 1;
		m_IOConfig[IN_FUSE_TURNUNIT_TURN_BACKWARD].Description = _T("FuseTurnUnit Turn Backward Sensor");

		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_FORWARD].Usage = 1;
		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_FORWARD].IsOutput = 0;
		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_FORWARD].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_FORWARD].IOAddr = 5006;
		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_FORWARD].IOBit = 2;
		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_FORWARD].Description = _T("FuseTurnUnit Hold Foward Sensor");

		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_BACKWARD].Usage = 1;
		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_BACKWARD].IsOutput = 0;
		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_BACKWARD].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_BACKWARD].IOAddr = 5006;
		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_BACKWARD].IOBit = 3;
		m_IOConfig[IN_FUSE_TURNUNIT_PUSHER_BACKWARD].Description = _T("FuseTurnUnit Hold Backward Sensor");

		m_IOConfig[IN_FUSE_TURNUNIT_EXIST].Usage = 1;
		m_IOConfig[IN_FUSE_TURNUNIT_EXIST].IsOutput = 0;
		m_IOConfig[IN_FUSE_TURNUNIT_EXIST].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_FUSE_TURNUNIT_EXIST].IOAddr = 5006;
		m_IOConfig[IN_FUSE_TURNUNIT_EXIST].IOBit = 4;
		m_IOConfig[IN_FUSE_TURNUNIT_EXIST].Description = _T("FuseTurnUnit Exist Sensor");

		m_IOConfig[OUT_FUSE_TURNUNIT_TURN_FORWARD].Usage = 1;
		m_IOConfig[OUT_FUSE_TURNUNIT_TURN_FORWARD].IsOutput = 1;
		m_IOConfig[OUT_FUSE_TURNUNIT_TURN_FORWARD].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_FUSE_TURNUNIT_TURN_FORWARD].IOAddr = 5002;
		m_IOConfig[OUT_FUSE_TURNUNIT_TURN_FORWARD].IOBit = 4;
		m_IOConfig[OUT_FUSE_TURNUNIT_TURN_FORWARD].Description = _T("FuseTurnUnit Turn Foward Sol");

		m_IOConfig[OUT_FUSE_TURNUNIT_HOLD_FORWARD].Usage = 1;
		m_IOConfig[OUT_FUSE_TURNUNIT_HOLD_FORWARD].IsOutput = 1;
		m_IOConfig[OUT_FUSE_TURNUNIT_HOLD_FORWARD].HWType = IO_WMX3_DIRECT;
		m_IOConfig[OUT_FUSE_TURNUNIT_HOLD_FORWARD].IOAddr = 5002;
		m_IOConfig[OUT_FUSE_TURNUNIT_HOLD_FORWARD].IOBit = 5;
		m_IOConfig[OUT_FUSE_TURNUNIT_HOLD_FORWARD].Description = _T("FuseTurnUnit Hold Foward Sol");
	}

}

void CPowerIO::ReadDumpBoxIO() {
	//if (GetTrayDumpBoxUse() == true)
	{
		m_IOConfig[IN_DUMPBOX_CHECK_1].Usage = 1;
		m_IOConfig[IN_DUMPBOX_CHECK_1].IsOutput = 0;
		m_IOConfig[IN_DUMPBOX_CHECK_1].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_DUMPBOX_CHECK_1].IOAddr = 5003;
		m_IOConfig[IN_DUMPBOX_CHECK_1].IOBit = 0;
		m_IOConfig[IN_DUMPBOX_CHECK_1].Description = _T("DumpBox 1 Check Sensor");

		m_IOConfig[IN_DUMPBOX_CHECK_2].Usage = 1;
		m_IOConfig[IN_DUMPBOX_CHECK_2].IsOutput = 0;
		m_IOConfig[IN_DUMPBOX_CHECK_2].HWType = IO_WMX3_DIRECT;
		m_IOConfig[IN_DUMPBOX_CHECK_2].IOAddr = 5003;
		m_IOConfig[IN_DUMPBOX_CHECK_2].IOBit = 1;
		m_IOConfig[IN_DUMPBOX_CHECK_2].Description = _T("DumpBox 2 Check Sensor");
	}
}

void CPowerIO::ReadFanStateIO() {
	m_IOConfig[IN_FANSTATE_LEFT_FRONT].Usage = 1;
	m_IOConfig[IN_FANSTATE_LEFT_FRONT].IsOutput = 0;
	m_IOConfig[IN_FANSTATE_LEFT_FRONT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FANSTATE_LEFT_FRONT].IOAddr = 5003;
	m_IOConfig[IN_FANSTATE_LEFT_FRONT].IOBit = 2;
	m_IOConfig[IN_FANSTATE_LEFT_FRONT].Description = _T("Left Front Fan State");

	m_IOConfig[IN_FANSTATE_LEFT_REAR].Usage = 1;
	m_IOConfig[IN_FANSTATE_LEFT_REAR].IsOutput = 0;
	m_IOConfig[IN_FANSTATE_LEFT_REAR].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FANSTATE_LEFT_REAR].IOAddr = 5003;
	m_IOConfig[IN_FANSTATE_LEFT_REAR].IOBit = 3;
	m_IOConfig[IN_FANSTATE_LEFT_REAR].Description = _T("Left Rear Fan State");

	m_IOConfig[IN_FANSTATE_RIGHT_FRONT].Usage = 1;
	m_IOConfig[IN_FANSTATE_RIGHT_FRONT].IsOutput = 0;
	m_IOConfig[IN_FANSTATE_RIGHT_FRONT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FANSTATE_RIGHT_FRONT].IOAddr = 5003;
	m_IOConfig[IN_FANSTATE_RIGHT_FRONT].IOBit = 4;
	m_IOConfig[IN_FANSTATE_RIGHT_FRONT].Description = _T("Right Front Fan State");

	m_IOConfig[IN_FANSTATE_RIGHT_REAR].Usage = 1;
	m_IOConfig[IN_FANSTATE_RIGHT_REAR].IsOutput = 0;
	m_IOConfig[IN_FANSTATE_RIGHT_REAR].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FANSTATE_RIGHT_REAR].IOAddr = 5003;
	m_IOConfig[IN_FANSTATE_RIGHT_REAR].IOBit = 5;
	m_IOConfig[IN_FANSTATE_RIGHT_REAR].Description = _T("Right Rear Fan State");
}

void CPowerIO::ReadFeederFloatingIO() {
	// Front Feeder Floating Sensor
	m_IOConfig[IN_FRONT_FLOATING_SENSOR].Usage = YES_USE;
	m_IOConfig[IN_FRONT_FLOATING_SENSOR].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_FRONT_FLOATING_SENSOR].IOAddr = 5000;
	m_IOConfig[IN_FRONT_FLOATING_SENSOR].IOBit = 6;
	m_IOConfig[IN_FRONT_FLOATING_SENSOR].Description = _T("Front Feeder Floating Sensor");

	// Rear Feeder Floating Sensor
	m_IOConfig[IN_REAR_FLOATING_SENSOR].Usage = YES_USE;
	m_IOConfig[IN_REAR_FLOATING_SENSOR].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_REAR_FLOATING_SENSOR].IOAddr = 5003;
	m_IOConfig[IN_REAR_FLOATING_SENSOR].IOBit = 6;
	m_IOConfig[IN_REAR_FLOATING_SENSOR].Description = _T("Rear Feeder Floating Sensor");
}

void CPowerIO::ReadJigClampIO() {
	if (GetJigClampUse() == false) {
		return;
	}

	m_IOConfig[IN_JIG_CLAMP_FORWARD].Usage = YES_USE;
	m_IOConfig[IN_JIG_CLAMP_FORWARD].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_JIG_CLAMP_FORWARD].IOAddr = 5006;
	m_IOConfig[IN_JIG_CLAMP_FORWARD].IOBit = 5;
	m_IOConfig[IN_JIG_CLAMP_FORWARD].Description = _T("Jig Clamp Forward Sensor");

	m_IOConfig[IN_JIG_CLAMP_BACKWARD].Usage = YES_USE;
	m_IOConfig[IN_JIG_CLAMP_BACKWARD].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_JIG_CLAMP_BACKWARD].IOAddr = 5006;
	m_IOConfig[IN_JIG_CLAMP_BACKWARD].IOBit = 6;
	m_IOConfig[IN_JIG_CLAMP_BACKWARD].Description = _T("Jig Clamp Backward Sensor");

	m_IOConfig[IN_JIG_STOPPER_UP].Usage = YES_USE;
	m_IOConfig[IN_JIG_STOPPER_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_JIG_STOPPER_UP].IOAddr = 5006;
	m_IOConfig[IN_JIG_STOPPER_UP].IOBit = 7;
	m_IOConfig[IN_JIG_STOPPER_UP].Description = _T("Jig Stopper Forward Sensor");

	m_IOConfig[IN_JIG_STOPPER_DOWN].Usage = YES_USE;
	m_IOConfig[IN_JIG_STOPPER_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_JIG_STOPPER_DOWN].IOAddr = 5006;
	m_IOConfig[IN_JIG_STOPPER_DOWN].IOBit = 8;
	m_IOConfig[IN_JIG_STOPPER_DOWN].Description = _T("Jig Stopper Backward Sensor");

	//
	m_IOConfig[OUT_JIG_CLAMP_FORWARD].Usage = YES_USE;
	m_IOConfig[OUT_JIG_CLAMP_FORWARD].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_JIG_CLAMP_FORWARD].IOAddr = 5003;
	m_IOConfig[OUT_JIG_CLAMP_FORWARD].IOBit = 4;
	m_IOConfig[OUT_JIG_CLAMP_FORWARD].IsOutput = 1;
	m_IOConfig[OUT_JIG_CLAMP_FORWARD].Description = _T("Jig Clamp Forward Sol");

	m_IOConfig[OUT_JIG_CLAMP_BACKWARD].Usage = YES_USE;
	m_IOConfig[OUT_JIG_CLAMP_BACKWARD].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_JIG_CLAMP_BACKWARD].IOAddr = 5003;
	m_IOConfig[OUT_JIG_CLAMP_BACKWARD].IOBit = 5;
	m_IOConfig[OUT_JIG_CLAMP_BACKWARD].IsOutput = 1;
	m_IOConfig[OUT_JIG_CLAMP_BACKWARD].Description = _T("Jig Clamp Backward Sol");

	m_IOConfig[OUT_JIG_STOPPER_UP].Usage = YES_USE;
	m_IOConfig[OUT_JIG_STOPPER_UP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_JIG_STOPPER_UP].IOAddr = 5003;
	m_IOConfig[OUT_JIG_STOPPER_UP].IOBit = 6;
	m_IOConfig[OUT_JIG_STOPPER_UP].IsOutput = 1;
	m_IOConfig[OUT_JIG_STOPPER_UP].Description = _T("Jig Stopper Forward Sol");

	m_IOConfig[OUT_JIG_STOPPER_DOWN].Usage = YES_USE;
	m_IOConfig[OUT_JIG_STOPPER_DOWN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_JIG_STOPPER_DOWN].IOAddr = 5003;
	m_IOConfig[OUT_JIG_STOPPER_DOWN].IOBit = 7;
	m_IOConfig[OUT_JIG_STOPPER_DOWN].IsOutput = 1;
	m_IOConfig[OUT_JIG_STOPPER_DOWN].Description = _T("Jig Stopper Backward Sol");
}

void CPowerIO::ReadIOMapRSA1st() {

	EditIOAddress(1102, 2, IN_FCONV_PREV_IN);
	EditIOAddress(1102, 3, IN_FCONV_NEXT_IN);
	EditIOAddress(1102, 0, OUT_FCONV_PREV_OUT);
	EditIOAddress(1102, 1, OUT_FCONV_NEXT_OUT);

	// input 1
	EditIOAddress(5000, 0, IN_FANC_CLAMP_LOCK);
	EditIOAddress(5000, 1, IN_FANC_CLAMP_UNLOCK);
	EditIOAddress(5000, 2, IN_FANC_BASE_UP);
	EditIOAddress(5000, 3, IN_FANC_BASE_DN);
	EditIOAddress(5000, 4, IN_FDOOR_KEY_UNLOCK);
	EditIOAddress(5000, 5, IN_FDOOR_KEY_OUT);
	EditIOAddress(5000, 6, IN_FRONT_AREA_SENSOR);
	EditIOAddress(5000, 7, IN_FEMERGENCY);

	EditIOAddress(5001, 0, IN_STOP_PANEL_KEY);
	EditIOAddress(5001, 1, IN_FDOOR_LOCK_PANEL_KEY);
	EditIOAddress(5001, 2, IN_START_PANEL_KEY);
	EditIOAddress(5001, 3, IN_RESET_PANEL_KEY);
	EditIOAddress(5001, 4, IN_AIR_PRESS_LOW);
	EditIOAddress(5001, 5, IN_SAFETY_ON);
	EditIOAddress(5001, 6, IN_LOTO_KEY_ON);
	//EditIOAddress(5001, 7, );

	// input 2
	EditIOAddress(5002, 0, IN_RANC_CLAMP_LOCK);
	EditIOAddress(5002, 1, IN_RANC_CLAMP_UNLOCK);
	EditIOAddress(5002, 2, IN_RANC_BASE_UP);
	EditIOAddress(5002, 3, IN_RANC_BASE_DN);
	EditIOAddress(5002, 4, IN_RDOOR_KEY_UNLOCK);
	EditIOAddress(5002, 5, IN_RDOOR_KEY_OUT);
	EditIOAddress(5002, 6, IN_REAR_AREA_SENSOR);
	EditIOAddress(5002, 7, IN_REMERGENCY);


	EditIOAddress(5004, 0, IN_FFEEDER_READY01);
	EditIOAddress(5004, 1, IN_FFEEDER_READY02);
	EditIOAddress(5004, 2, IN_FFEEDER_READY03);
	EditIOAddress(5004, 3, IN_FFEEDER_READY04);
	EditIOAddress(5004, 4, IN_FFEEDER_READY05);
	EditIOAddress(5004, 5, IN_FFEEDER_READY06);
	EditIOAddress(5004, 6, IN_FFEEDER_READY07);
	EditIOAddress(5004, 7, IN_FFEEDER_READY08);

	EditIOAddress(5005, 0, IN_RFEEDER_READY01);
	EditIOAddress(5005, 1, IN_RFEEDER_READY02);
	EditIOAddress(5005, 2, IN_RFEEDER_READY03);
	EditIOAddress(5005, 3, IN_RFEEDER_READY04);
	EditIOAddress(5005, 4, IN_RFEEDER_READY05);
	EditIOAddress(5005, 5, IN_RFEEDER_READY06);
	EditIOAddress(5005, 6, IN_RFEEDER_READY07);
	EditIOAddress(5005, 7, IN_RFEEDER_READY08);

	// output 1
	EditIOAddress(5000, 0, OUT_FANC_CLAMP_UNLOCK);
	EditIOAddress(5000, 1, OUT_FANC_BASE_UP);
	EditIOAddress(5000, 2, OUT_RANC_CLAMP_UNLOCK);
	EditIOAddress(5000, 3, OUT_RANC_BASE_UP);
	EditIOAddress(5000, 4, OUT_FDOOR_KEY_LOCK);
	EditIOAddress(5000, 5, OUT_RDOOR_KEY_LOCK);
	EditIOAddress(5000, 6, OUT_STOP_PANEL_LED);
	EditIOAddress(5000, 7, OUT_FDOOR_LOCK_PANEL_LED);

	EditIOAddress(5001, 0, OUT_START_PANEL_LED);
	EditIOAddress(5001, 1, OUT_RESET_PANEL_LED);
	EditIOAddress(5001, 2, OUT_FBUZZER);
	EditIOAddress(5001, 3, OUT_FLAMP_RED);
	EditIOAddress(5001, 4, OUT_FLAMP_YEL);
	EditIOAddress(5001, 5, OUT_FLAMP_GRN);
	EditIOAddress(5001, 6, OUT_MOTOR_POWER);
	EditIOAddress(5001, 7, OUT_MACHINE_INSIDE_LAMP);


	EditIOAddress(5002, 0, OUT_FCAM1_LASER_ON);
	EditIOAddress(5002, 1, OUT_FCAM2_LASER_ON);
	EditIOAddress(5002, 2, OUT_FCAM3_LASER_ON);
	EditIOAddress(5002, 3, OUT_FCAM4_LASER_ON);

	EditIOAddress(5003, 0, OUT_RCAM1_LASER_ON);
	EditIOAddress(5003, 1, OUT_RCAM2_LASER_ON);
	EditIOAddress(5003, 2, OUT_RCAM3_LASER_ON);
	EditIOAddress(5003, 3, OUT_RCAM4_LASER_ON);

	EditIOAddress(5004, 0, OUT_FFEEDER_RELEASE01);
	EditIOAddress(5004, 1, OUT_FFEEDER_RELEASE02);
	EditIOAddress(5004, 2, OUT_FFEEDER_RELEASE03);
	EditIOAddress(5004, 3, OUT_FFEEDER_RELEASE04);
	EditIOAddress(5004, 4, OUT_FFEEDER_RELEASE05);
	EditIOAddress(5004, 5, OUT_FFEEDER_RELEASE06);
	EditIOAddress(5004, 6, OUT_FFEEDER_RELEASE07);
	EditIOAddress(5004, 7, OUT_FFEEDER_RELEASE08);

	EditIOAddress(5005, 0, OUT_RFEEDER_RELEASE01);
	EditIOAddress(5005, 1, OUT_RFEEDER_RELEASE02);
	EditIOAddress(5005, 2, OUT_RFEEDER_RELEASE03);
	EditIOAddress(5005, 3, OUT_RFEEDER_RELEASE04);
	EditIOAddress(5005, 4, OUT_RFEEDER_RELEASE05);
	EditIOAddress(5005, 5, OUT_RFEEDER_RELEASE06);
	EditIOAddress(5005, 6, OUT_RFEEDER_RELEASE07);
	EditIOAddress(5005, 7, OUT_RFEEDER_RELEASE08);

	// output 2
	EditIOAddress(300, 0, OUT_FHEAD1_BLO);
	EditIOAddress(300, 1, OUT_FHEAD1_SUC);
	EditIOAddress(500, 0, OUT_FHEAD2_BLO);
	EditIOAddress(500, 1, OUT_FHEAD2_SUC);
	EditIOAddress(700, 0, OUT_FHEAD3_BLO);
	EditIOAddress(700, 1, OUT_FHEAD3_SUC);
	EditIOAddress(900, 0, OUT_FHEAD4_BLO);
	EditIOAddress(900, 1, OUT_FHEAD4_SUC);

	EditIOAddress(400, 0, OUT_FHEAD_ZHMD_OFF);

	//EditIOAddress(5003, 7, );

		// analogue 1
	//EditIOAddress(5004, 0, IN_FHEAD1_ANALOG);
	//EditIOAddress(5006, 0, IN_FHEAD2_ANALOG);
	//EditIOAddress(5008, 0, IN_FHEAD3_ANALOG);
	////EditIOAddress(5010, 0, main air level);
	//EditIOAddress(5012, 0, IN_FHEAD4_ANALOG);

	//EditIOAddress(5018, 0, IN_FHEAD_ZHMD_HEIGHT);

	CString strFunc(__func__);
	TRACE(_T("[PWR]  %s complete.\n"), strFunc);
}

void CPowerIO::EditIOAddress(long addr, unsigned char bit, long ioNum) {
	if (0 <= ioNum && ioNum < MAXIODEFINE) {
		m_IOConfig[ioNum].IOAddr = addr;
		m_IOConfig[ioNum].IOBit = bit;
	}
}

void CPowerIO::ReadIOMapi60A1st() {
	if (m_ReverseConveyor == false) {
		// Entry
		EditIOAddress(1502, 0, IN_FCONV_ENTRY_ENT);
		EditIOAddress(1502, 1, IN_FCONV_ENTRY_EXIST);
		EditIOAddress(1502, 2, IN_FCONV_PREV_IN);
		EditIOAddress(1502, 3, IN_FCONV_NEXT_IN);

		EditIOAddress(1502, 0, OUT_FCONV_PREV_OUT);
		EditIOAddress(1502, 1, OUT_FCONV_NEXT_OUT);

		// Work
		EditIOAddress(1602, 0, IN_FCONV_WORK1_EXIST);
		EditIOAddress(1602, 1, IN_FCONV_WORK1_LOW);
		EditIOAddress(1602, 2, IN_FCONV_WORK1_STOP_DOWN);
		EditIOAddress(1602, 3, IN_FCONV_WORK1_STOP_UP);
		EditIOAddress(1602, 4, IN_FCONV_WORK1_PUSH_UP);
		EditIOAddress(1602, 5, IN_FCONV_WORK1_PUSH_DN);

		EditIOAddress(1602, 0, OUT_FCONV_WORK1_STOP_UP);
		EditIOAddress(1602, 1, OUT_FCONV_WORK1_PUSH_UP);
		EditIOAddress(1602, 2, OUT_FCONV_WORK1_PUSH_DN);

		// Exit
		EditIOAddress(1702, 0, IN_FCONV_WORK1_OUT);
		EditIOAddress(1702, 1, IN_FCONV_EXIT_EXIST);
	}
	else {
		// Entry
		EditIOAddress(1502, 0, IN_FCONV_EXIT_EXIST);
		EditIOAddress(1502, 1, IN_FCONV_WORK1_OUT);
		EditIOAddress(1502, 2, IN_FCONV_PREV_IN);
		EditIOAddress(1502, 3, IN_FCONV_NEXT_IN);

		EditIOAddress(1502, 0, OUT_FCONV_PREV_OUT);
		EditIOAddress(1502, 1, OUT_FCONV_NEXT_OUT);

		// Work
		EditIOAddress(1602, 0, IN_FCONV_WORK1_EXIST);
		EditIOAddress(1602, 1, IN_FCONV_WORK1_LOW);
		EditIOAddress(1602, 2, IN_FCONV_WORK1_STOP_DOWN);
		EditIOAddress(1602, 3, IN_FCONV_WORK1_STOP_UP);
		EditIOAddress(1602, 4, IN_FCONV_WORK1_PUSH_UP);
		EditIOAddress(1602, 5, IN_FCONV_WORK1_PUSH_DN);

		EditIOAddress(1602, 0, OUT_FCONV_WORK1_STOP_UP);
		EditIOAddress(1602, 1, OUT_FCONV_WORK1_PUSH_UP);
		EditIOAddress(1602, 2, OUT_FCONV_WORK1_PUSH_DN);

		// Exit
		EditIOAddress(1702, 0, IN_FCONV_ENTRY_EXIST);
		EditIOAddress(1702, 1, IN_FCONV_ENTRY_ENT);
	}

	SetInputReverse(IN_FCONV_WORK1_OUT, true);
	SetInputReverse(IN_FCONV_WORK1_EXIST, true);
	SetInputReverse(IN_FCONV_WORK1_LOW, true);



	// input 1
	EditIOAddress(5000, 0, IN_FANC_CLAMP_LOCK);
	EditIOAddress(5000, 1, IN_FANC_CLAMP_UNLOCK);
	EditIOAddress(5000, 2, IN_FANC_BASE_UP);
	EditIOAddress(5000, 3, IN_FANC_BASE_DN);
	EditIOAddress(5000, 4, IN_FDOOR_KEY_UNLOCK);
	EditIOAddress(5000, 5, IN_FDOOR_KEY_OUT);
	EditIOAddress(5000, 6, IN_FRONT_AREA_SENSOR);
	EditIOAddress(5000, 7, IN_FEMERGENCY);

	EditIOAddress(5001, 0, IN_STOP_PANEL_KEY);
	EditIOAddress(5001, 1, IN_FDOOR_LOCK_PANEL_KEY);
	EditIOAddress(5001, 2, IN_START_PANEL_KEY);
	EditIOAddress(5001, 3, IN_RESET_PANEL_KEY);
	EditIOAddress(5001, 4, IN_AIR_PRESS_LOW);
	EditIOAddress(5001, 5, IN_SAFETY_ON);
	EditIOAddress(5001, 6, IN_LOTO_KEY_ON);
	EditIOAddress(5001, 7, IN_FRONT_AREA_SENSOR_2ND);

	// input 2
	EditIOAddress(5002, 0, IN_RANC_CLAMP_LOCK);
	EditIOAddress(5002, 1, IN_RANC_CLAMP_UNLOCK);
	EditIOAddress(5002, 2, IN_RANC_BASE_UP);
	EditIOAddress(5002, 3, IN_RANC_BASE_DN);
	EditIOAddress(5002, 4, IN_RDOOR_KEY_UNLOCK);
	EditIOAddress(5002, 5, IN_RDOOR_KEY_OUT);
	EditIOAddress(5002, 6, IN_REAR_AREA_SENSOR);
	EditIOAddress(5002, 7, IN_REMERGENCY);

	//EditIOAddress(5003, 0, );
	//EditIOAddress(5003, 1, );
	EditIOAddress(5003, 2, IN_FANSTATE_LEFT_FRONT);
	EditIOAddress(5003, 3, IN_FANSTATE_LEFT_REAR);
	EditIOAddress(5003, 4, IN_FANSTATE_RIGHT_FRONT);
	EditIOAddress(5003, 5, IN_FANSTATE_RIGHT_REAR);
	//EditIOAddress(5003, 6, );
	EditIOAddress(5003, 7, IN_REAR_AREA_SENSOR_2ND);

	// f feeder input
	EditIOAddress(5004, 0, IN_FFEEDER_READY01);
	EditIOAddress(5004, 1, IN_FFEEDER_READY02);
	EditIOAddress(5004, 2, IN_FFEEDER_READY03);
	EditIOAddress(5004, 3, IN_FFEEDER_READY04);
	EditIOAddress(5004, 4, IN_FFEEDER_READY05);
	EditIOAddress(5004, 5, IN_FFEEDER_READY06);
	EditIOAddress(5004, 6, IN_FFEEDER_READY07);
	EditIOAddress(5004, 7, IN_FFEEDER_READY08);
	EditIOAddress(5005, 0, IN_FFEEDER_READY09);
	EditIOAddress(5005, 1, IN_FFEEDER_READY10);
	EditIOAddress(5005, 2, IN_FFEEDER_READY11);
	EditIOAddress(5005, 3, IN_FFEEDER_READY12);

	// r feeder input
	EditIOAddress(5006, 0, IN_RFEEDER_READY01);
	EditIOAddress(5006, 1, IN_RFEEDER_READY02);
	EditIOAddress(5006, 2, IN_RFEEDER_READY03);
	EditIOAddress(5006, 3, IN_RFEEDER_READY04);
	EditIOAddress(5006, 4, IN_RFEEDER_READY05);
	EditIOAddress(5006, 5, IN_RFEEDER_READY06);
	EditIOAddress(5006, 6, IN_RFEEDER_READY07);
	EditIOAddress(5006, 7, IN_RFEEDER_READY08);
	EditIOAddress(5007, 0, IN_RFEEDER_READY09);
	EditIOAddress(5007, 1, IN_RFEEDER_READY10);
	EditIOAddress(5007, 2, IN_RFEEDER_READY11);
	EditIOAddress(5007, 3, IN_RFEEDER_READY12);

	// output 1
	EditIOAddress(5000, 0, OUT_FANC_CLAMP_UNLOCK);
	EditIOAddress(5000, 1, OUT_FANC_BASE_UP);
	EditIOAddress(5000, 2, OUT_RANC_CLAMP_UNLOCK);
	EditIOAddress(5000, 3, OUT_RANC_BASE_UP);
	EditIOAddress(5000, 4, OUT_FDOOR_KEY_LOCK);
	EditIOAddress(5000, 5, OUT_RDOOR_KEY_LOCK);
	EditIOAddress(5000, 6, OUT_STOP_PANEL_LED);
	EditIOAddress(5000, 7, OUT_FDOOR_LOCK_PANEL_LED);

	EditIOAddress(5001, 0, OUT_START_PANEL_LED);
	EditIOAddress(5001, 1, OUT_RESET_PANEL_LED);
	EditIOAddress(5001, 2, OUT_FBUZZER);
	EditIOAddress(5001, 3, OUT_FLAMP_RED);
	EditIOAddress(5001, 4, OUT_FLAMP_YEL);
	EditIOAddress(5001, 5, OUT_FLAMP_GRN);
	EditIOAddress(5001, 6, OUT_MOTOR_POWER);
	EditIOAddress(5001, 7, OUT_MACHINE_INSIDE_LAMP);

	// output 2
	EditIOAddress(5002, 0, OUT_FCAM1_LASER_ON);
	EditIOAddress(5002, 1, OUT_FCAM2_LASER_ON);
	EditIOAddress(5002, 2, OUT_FCAM3_LASER_ON);
	EditIOAddress(5002, 3, OUT_FCAM4_LASER_ON);

	EditIOAddress(5003, 0, OUT_RCAM1_LASER_ON);
	EditIOAddress(5003, 1, OUT_RCAM2_LASER_ON);
	EditIOAddress(5003, 2, OUT_RCAM3_LASER_ON);
	EditIOAddress(5003, 3, OUT_RCAM4_LASER_ON);


	// f feeder output
	EditIOAddress(5004, 0, OUT_FFEEDER_RELEASE01);
	EditIOAddress(5004, 1, OUT_FFEEDER_RELEASE02);
	EditIOAddress(5004, 2, OUT_FFEEDER_RELEASE03);
	EditIOAddress(5004, 3, OUT_FFEEDER_RELEASE04);
	EditIOAddress(5004, 4, OUT_FFEEDER_RELEASE05);
	EditIOAddress(5004, 5, OUT_FFEEDER_RELEASE06);
	EditIOAddress(5004, 6, OUT_FFEEDER_RELEASE07);
	EditIOAddress(5004, 7, OUT_FFEEDER_RELEASE08);
	EditIOAddress(5005, 0, OUT_FFEEDER_RELEASE09);
	EditIOAddress(5005, 1, OUT_FFEEDER_RELEASE10);
	EditIOAddress(5005, 2, OUT_FFEEDER_RELEASE11);
	EditIOAddress(5005, 3, OUT_FFEEDER_RELEASE12);

	// f feeder output
	EditIOAddress(5006, 0, OUT_RFEEDER_RELEASE01);
	EditIOAddress(5006, 1, OUT_RFEEDER_RELEASE02);
	EditIOAddress(5006, 2, OUT_RFEEDER_RELEASE03);
	EditIOAddress(5006, 3, OUT_RFEEDER_RELEASE04);
	EditIOAddress(5006, 4, OUT_RFEEDER_RELEASE05);
	EditIOAddress(5006, 5, OUT_RFEEDER_RELEASE06);
	EditIOAddress(5006, 6, OUT_RFEEDER_RELEASE07);
	EditIOAddress(5006, 7, OUT_RFEEDER_RELEASE08);
	EditIOAddress(5007, 0, OUT_RFEEDER_RELEASE09);
	EditIOAddress(5007, 1, OUT_RFEEDER_RELEASE10);
	EditIOAddress(5007, 2, OUT_RFEEDER_RELEASE11);
	EditIOAddress(5007, 3, OUT_RFEEDER_RELEASE12);

	EditIOAddress(5008, 0, OUT_FHEAD1_BLO);
	EditIOAddress(5008, 1, OUT_FHEAD1_SUC);
	EditIOAddress(5008, 2, OUT_FHEAD2_BLO);
	EditIOAddress(5008, 3, OUT_FHEAD2_SUC);
	EditIOAddress(5008, 4, OUT_FHEAD3_BLO);
	EditIOAddress(5008, 5, OUT_FHEAD3_SUC);
	EditIOAddress(5008, 6, OUT_FHEAD4_BLO);
	EditIOAddress(5008, 7, OUT_FHEAD4_SUC);
	EditIOAddress(5009, 0, OUT_FHEAD5_BLO);
	m_IOConfig[OUT_FHEAD5_BLO].Usage = YES_USE;
	EditIOAddress(5009, 1, OUT_FHEAD5_SUC);
	m_IOConfig[OUT_FHEAD5_SUC].Usage = YES_USE;
	EditIOAddress(5009, 2, OUT_FHEAD6_BLO);
	m_IOConfig[OUT_FHEAD6_BLO].Usage = YES_USE;
	EditIOAddress(5009, 3, OUT_FHEAD6_SUC);
	m_IOConfig[OUT_FHEAD6_SUC].Usage = YES_USE;

	EditIOAddress(5009, 4, OUT_FHEAD_ZHMD_OFF);

	// Analogue 1
	m_IOConfig[IN_FHEAD1_ANALOG].HWType = IO_WMX3_ANALOG_EJECTOR;
	EditIOAddress(5008, 0, IN_FHEAD1_ANALOG);
	m_IOConfig[IN_FHEAD2_ANALOG].HWType = IO_WMX3_ANALOG_EJECTOR;
	EditIOAddress(5010, 0, IN_FHEAD2_ANALOG);
	m_IOConfig[IN_FHEAD3_ANALOG].HWType = IO_WMX3_ANALOG_EJECTOR;
	EditIOAddress(5012, 0, IN_FHEAD3_ANALOG);

	EditIOAddress(5014, 0, IN_FHEAD_ZHMD_HEIGHT);

	m_IOConfig[IN_FHEAD4_ANALOG].HWType = IO_WMX3_ANALOG_EJECTOR;
	EditIOAddress(5016, 0, IN_FHEAD4_ANALOG);
	m_IOConfig[IN_FHEAD5_ANALOG].HWType = IO_WMX3_ANALOG_EJECTOR;
	EditIOAddress(5018, 0, IN_FHEAD5_ANALOG);
	m_IOConfig[IN_FHEAD5_ANALOG].Usage = YES_USE;
	m_IOConfig[IN_FHEAD6_ANALOG].HWType = IO_WMX3_ANALOG_EJECTOR;
	EditIOAddress(5020, 0, IN_FHEAD6_ANALOG);
	m_IOConfig[IN_FHEAD6_ANALOG].Usage = YES_USE;
}

void CPowerIO::SetInputReverse(long PortNo, bool reverse) {
	long addr = m_IOConfig[PortNo].IOAddr;
	unsigned char bit = m_IOConfig[PortNo].IOBit;
	if (addr >= 0 && addr < WMX3IO_MAX_MODULE && bit >= 0 && bit < WMX3IO_MODULE_IO_NUM) {
		if (gioMapStruct.InvertInput[addr][bit] != reverse) {
			TRACE(_T("[PWR] SetInputReverse No:%d Addr:%d Bit:%d Set:%d\n"), PortNo, addr, bit, reverse);
		}

		gioMapStruct.InvertInput[addr][bit] = reverse;

	}

}

void CPowerIO::ReadTwinTrayFeederIO()
{
	//Input
	//TTF1
	m_IOConfig[IN_TTF1_DOOR_UNLOCK].Usage = NO_USE;
	m_IOConfig[IN_TTF1_DOOR_UNLOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF1_DOOR_UNLOCK].IOAddr = 6000;
	m_IOConfig[IN_TTF1_DOOR_UNLOCK].IOBit = 0;
	m_IOConfig[IN_TTF1_DOOR_UNLOCK].Description = _T("IN_TTF1_DOOR_UNLOCK");

	m_IOConfig[IN_TTF1_DOOR_BUTTON].Usage = NO_USE;
	m_IOConfig[IN_TTF1_DOOR_BUTTON].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF1_DOOR_BUTTON].IOAddr = 6000;
	m_IOConfig[IN_TTF1_DOOR_BUTTON].IOBit = 1;
	m_IOConfig[IN_TTF1_DOOR_BUTTON].Description = _T("IN_TTF1_DOOR_BUTTON");

	m_IOConfig[IN_TTF1_Y_PALLET_CHECK].Usage = NO_USE;
	m_IOConfig[IN_TTF1_Y_PALLET_CHECK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF1_Y_PALLET_CHECK].IOAddr = 6000;
	m_IOConfig[IN_TTF1_Y_PALLET_CHECK].IOBit = 2;
	m_IOConfig[IN_TTF1_Y_PALLET_CHECK].Description = _T("IN_TTF1_Y_PALLET_CHECK");

	m_IOConfig[IN_TTF1_Y2_PALLET_CHECK].Usage = NO_USE;
	m_IOConfig[IN_TTF1_Y2_PALLET_CHECK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF1_Y2_PALLET_CHECK].IOAddr = 6000;
	m_IOConfig[IN_TTF1_Y2_PALLET_CHECK].IOBit = 3;
	m_IOConfig[IN_TTF1_Y2_PALLET_CHECK].Description = _T("IN_TTF1_Y2_PALLET_CHECK");

	//clamp sensor1 IO 대체
	m_IOConfig[IN_TTF1_FCLAMP_OPEN].Usage = NO_USE;
	m_IOConfig[IN_TTF1_FCLAMP_OPEN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF1_FCLAMP_OPEN].IOAddr = 6000;
	m_IOConfig[IN_TTF1_FCLAMP_OPEN].IOBit = 4;
	m_IOConfig[IN_TTF1_FCLAMP_OPEN].Description = _T("IN_TTF1_FCLAMP_OPEN");

	//clamp sensor2 IO 대체
	m_IOConfig[IN_TTF1_FCLAMP_CLOSE].Usage = NO_USE;
	m_IOConfig[IN_TTF1_FCLAMP_CLOSE].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF1_FCLAMP_CLOSE].IOAddr = 1902;
	m_IOConfig[IN_TTF1_FCLAMP_CLOSE].IOBit = 5;
	m_IOConfig[IN_TTF1_FCLAMP_CLOSE].Description = _T("IN_TTF1_FCLAMP_CLOSE");

	m_IOConfig[IN_TTF1_Z_PALLET_CHECK].Usage = NO_USE;
	m_IOConfig[IN_TTF1_Z_PALLET_CHECK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF1_Z_PALLET_CHECK].IOAddr = 6000;
	m_IOConfig[IN_TTF1_Z_PALLET_CHECK].IOBit = 5;
	m_IOConfig[IN_TTF1_Z_PALLET_CHECK].Description = _T("IN_TTF1_Z_PALLET_CHECK");

	m_IOConfig[IN_TTF1_PALLET_SAFETY].Usage = NO_USE;
	m_IOConfig[IN_TTF1_PALLET_SAFETY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF1_PALLET_SAFETY].IOAddr = 6000;
	m_IOConfig[IN_TTF1_PALLET_SAFETY].IOBit = 6;
	m_IOConfig[IN_TTF1_PALLET_SAFETY].Description = _T("IN_TTF1_PALLET_SAFETY");

	//Pallet Stopper IO 대체
	m_IOConfig[IN_TTF1_PALLET_LOCK].Usage = NO_USE;
	m_IOConfig[IN_TTF1_PALLET_LOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF1_PALLET_LOCK].IOAddr = 6000;
	m_IOConfig[IN_TTF1_PALLET_LOCK].IOBit = 7;
	m_IOConfig[IN_TTF1_PALLET_LOCK].Description = _T("IN_TTF1_PALLET_LOCK");

	//TTF2
	m_IOConfig[IN_TTF2_DOOR_UNLOCK].Usage = NO_USE;
	m_IOConfig[IN_TTF2_DOOR_UNLOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF2_DOOR_UNLOCK].IOAddr = 6001;
	m_IOConfig[IN_TTF2_DOOR_UNLOCK].IOBit = 0;
	m_IOConfig[IN_TTF2_DOOR_UNLOCK].Description = _T("IN_TTF2_DOOR_UNLOCK");

	m_IOConfig[IN_TTF2_DOOR_BUTTON].Usage = NO_USE;
	m_IOConfig[IN_TTF2_DOOR_BUTTON].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF2_DOOR_BUTTON].IOAddr = 6001;
	m_IOConfig[IN_TTF2_DOOR_BUTTON].IOBit = 1;
	m_IOConfig[IN_TTF2_DOOR_BUTTON].Description = _T("IN_TTF2_DOOR_BUTTON");

	m_IOConfig[IN_TTF2_Y_PALLET_CHECK].Usage = NO_USE;
	m_IOConfig[IN_TTF2_Y_PALLET_CHECK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF2_Y_PALLET_CHECK].IOAddr = 6001;
	m_IOConfig[IN_TTF2_Y_PALLET_CHECK].IOBit = 2;
	m_IOConfig[IN_TTF2_Y_PALLET_CHECK].Description = _T("IN_TTF2_Y_PALLET_CHECK");

	m_IOConfig[IN_TTF2_Y2_PALLET_CHECK].Usage = NO_USE;
	m_IOConfig[IN_TTF2_Y2_PALLET_CHECK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF2_Y2_PALLET_CHECK].IOAddr = 6001;
	m_IOConfig[IN_TTF2_Y2_PALLET_CHECK].IOBit = 3;
	m_IOConfig[IN_TTF2_Y2_PALLET_CHECK].Description = _T("IN_TTF2_Y2_PALLET_CHECK");

	//clamp sensor1 IO 대체
	m_IOConfig[IN_TTF2_FCLAMP_OPEN].Usage = NO_USE;
	m_IOConfig[IN_TTF2_FCLAMP_OPEN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF2_FCLAMP_OPEN].IOAddr = 6001;
	m_IOConfig[IN_TTF2_FCLAMP_OPEN].IOBit = 4;
	m_IOConfig[IN_TTF2_FCLAMP_OPEN].Description = _T("IN_TTF2_FCLAMP_OPEN");

	//clamp sensor2 IO 대체
	m_IOConfig[IN_TTF2_FCLAMP_CLOSE].Usage = NO_USE;
	m_IOConfig[IN_TTF2_FCLAMP_CLOSE].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF2_FCLAMP_CLOSE].IOAddr = 2102;
	m_IOConfig[IN_TTF2_FCLAMP_CLOSE].IOBit = 5;
	m_IOConfig[IN_TTF2_FCLAMP_CLOSE].Description = _T("IN_TTF2_FCLAMP_CLOSE");

	m_IOConfig[IN_TTF2_Z_PALLET_CHECK].Usage = NO_USE;
	m_IOConfig[IN_TTF2_Z_PALLET_CHECK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF2_Z_PALLET_CHECK].IOAddr = 6001;
	m_IOConfig[IN_TTF2_Z_PALLET_CHECK].IOBit = 5;
	m_IOConfig[IN_TTF2_Z_PALLET_CHECK].Description = _T("IN_TTF2_Z_PALLET_CHECK");

	m_IOConfig[IN_TTF2_PALLET_SAFETY].Usage = NO_USE;
	m_IOConfig[IN_TTF2_PALLET_SAFETY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF2_PALLET_SAFETY].IOAddr = 6001;
	m_IOConfig[IN_TTF2_PALLET_SAFETY].IOBit = 6;
	m_IOConfig[IN_TTF2_PALLET_SAFETY].Description = _T("IN_TTF2_PALLET_SAFETY");

	//Pallet Stopper IO 대체
	m_IOConfig[IN_TTF2_PALLET_LOCK].Usage = NO_USE;
	m_IOConfig[IN_TTF2_PALLET_LOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_TTF2_PALLET_LOCK].IOAddr = 6001;
	m_IOConfig[IN_TTF2_PALLET_LOCK].IOBit = 7;
	m_IOConfig[IN_TTF2_PALLET_LOCK].Description = _T("IN_TTF2_PALLET_LOCK");


	//Output
	//TTF1
	m_IOConfig[OUT_TTF1_DOOR_LOCK].Usage = NO_USE;
	m_IOConfig[OUT_TTF1_DOOR_LOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_TTF1_DOOR_LOCK].IOAddr = 6000;
	m_IOConfig[OUT_TTF1_DOOR_LOCK].IOBit = 0;
	m_IOConfig[OUT_TTF1_DOOR_LOCK].Description = _T("OUT_TTF1_DOOR_LOCK");
	m_IOConfig[OUT_TTF1_DOOR_LOCK].IsOutput = 1;

	m_IOConfig[OUT_TTF1_DOOR_LED].Usage = NO_USE;
	m_IOConfig[OUT_TTF1_DOOR_LED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_TTF1_DOOR_LED].IOAddr = 6000;
	m_IOConfig[OUT_TTF1_DOOR_LED].IOBit = 1;
	m_IOConfig[OUT_TTF1_DOOR_LED].Description = _T("OUT_TTF1_DOOR_LED");
	m_IOConfig[OUT_TTF1_DOOR_LED].IsOutput = 1;

	m_IOConfig[OUT_TTF1_TOWER_LAMP].Usage = NO_USE;
	m_IOConfig[OUT_TTF1_TOWER_LAMP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_TTF1_TOWER_LAMP].IOAddr = 6000;
	m_IOConfig[OUT_TTF1_TOWER_LAMP].IOBit = 2;
	m_IOConfig[OUT_TTF1_TOWER_LAMP].Description = _T("OUT_TTF1_TOWER_LAMP");
	m_IOConfig[OUT_TTF1_TOWER_LAMP].IsOutput = 1;
	//TTF2
	m_IOConfig[OUT_TTF2_DOOR_LOCK].Usage = NO_USE;
	m_IOConfig[OUT_TTF2_DOOR_LOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_TTF2_DOOR_LOCK].IOAddr = 6001;
	m_IOConfig[OUT_TTF2_DOOR_LOCK].IOBit = 0;
	m_IOConfig[OUT_TTF2_DOOR_LOCK].Description = _T("OUT_TTF2_DOOR_LOCK");
	m_IOConfig[OUT_TTF2_DOOR_LOCK].IsOutput = 1;

	m_IOConfig[OUT_TTF2_DOOR_LED].Usage = NO_USE;
	m_IOConfig[OUT_TTF2_DOOR_LED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_TTF2_DOOR_LED].IOAddr = 6001;
	m_IOConfig[OUT_TTF2_DOOR_LED].IOBit = 1;
	m_IOConfig[OUT_TTF2_DOOR_LED].Description = _T("OUT_TTF2_DOOR_LED");
	m_IOConfig[OUT_TTF2_DOOR_LED].IsOutput = 1;

	m_IOConfig[OUT_TTF2_TOWER_LAMP].Usage = NO_USE;
	m_IOConfig[OUT_TTF2_TOWER_LAMP].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_TTF2_TOWER_LAMP].IOAddr = 6001;
	m_IOConfig[OUT_TTF2_TOWER_LAMP].IOBit = 2;
	m_IOConfig[OUT_TTF2_TOWER_LAMP].Description = _T("OUT_TTF2_TOWER_LAMP");
	m_IOConfig[OUT_TTF2_TOWER_LAMP].IsOutput = 1;

	if (GetTTFUse() == true) {
		SetUseTwinTrayFeeder();
	}
}

void CPowerIO::SetUseTwinTrayFeeder()
{
	m_IOConfig[IN_TTF1_DOOR_UNLOCK].Usage = YES_USE;
	m_IOConfig[IN_TTF1_DOOR_BUTTON].Usage = YES_USE;
	m_IOConfig[IN_TTF1_Y_PALLET_CHECK].Usage = YES_USE;
	m_IOConfig[IN_TTF1_Y2_PALLET_CHECK].Usage = YES_USE;
	m_IOConfig[IN_TTF1_FCLAMP_OPEN].Usage = YES_USE;
	m_IOConfig[IN_TTF1_FCLAMP_CLOSE].Usage = YES_USE;
	m_IOConfig[IN_TTF1_Z_PALLET_CHECK].Usage = YES_USE;
	m_IOConfig[IN_TTF1_PALLET_SAFETY].Usage = YES_USE;
	m_IOConfig[IN_TTF1_PALLET_LOCK].Usage = YES_USE;

	m_IOConfig[IN_TTF2_DOOR_UNLOCK].Usage = YES_USE;
	m_IOConfig[IN_TTF2_DOOR_BUTTON].Usage = YES_USE;
	m_IOConfig[IN_TTF2_Y_PALLET_CHECK].Usage = YES_USE;
	m_IOConfig[IN_TTF2_Y2_PALLET_CHECK].Usage = YES_USE;
	m_IOConfig[IN_TTF2_FCLAMP_OPEN].Usage = YES_USE;
	m_IOConfig[IN_TTF2_FCLAMP_CLOSE].Usage = YES_USE;
	m_IOConfig[IN_TTF2_Z_PALLET_CHECK].Usage = YES_USE;
	m_IOConfig[IN_TTF2_PALLET_SAFETY].Usage = YES_USE;
	m_IOConfig[IN_TTF2_PALLET_LOCK].Usage = YES_USE;

	m_IOConfig[OUT_TTF1_DOOR_LOCK].Usage = YES_USE;
	m_IOConfig[OUT_TTF1_DOOR_LED].Usage = YES_USE;
	m_IOConfig[OUT_TTF1_TOWER_LAMP].Usage = YES_USE;
	m_IOConfig[OUT_TTF2_DOOR_LOCK].Usage = YES_USE;
	m_IOConfig[OUT_TTF2_DOOR_LED].Usage = YES_USE;
	m_IOConfig[OUT_TTF2_TOWER_LAMP].Usage = YES_USE;

	TRACE("[PWR] CPowerIO::SetUseTwinTrayFeeder Done.");
}

void CPowerIO::ReadSingleTrayFeederIO() {
	//input
	m_IOConfig[IN_STF_PALLET_SAFETY].Usage = NO_USE;
	m_IOConfig[IN_STF_PALLET_SAFETY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_PALLET_SAFETY].IOAddr = 6000;
	m_IOConfig[IN_STF_PALLET_SAFETY].IOBit = 0;
	m_IOConfig[IN_STF_PALLET_SAFETY].Description = _T("IN_STF_PALLET_SAFETY");

	m_IOConfig[IN_STF_TRAY_DETECT].Usage = NO_USE;
	m_IOConfig[IN_STF_TRAY_DETECT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_TRAY_DETECT].IOAddr = 6000;
	m_IOConfig[IN_STF_TRAY_DETECT].IOBit = 1;
	m_IOConfig[IN_STF_TRAY_DETECT].Description = _T("IN_STF_TRAY_DETECT");

	m_IOConfig[IN_STF_PALLET_DETECT].Usage = NO_USE;
	m_IOConfig[IN_STF_PALLET_DETECT].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_PALLET_DETECT].IOAddr = 6000;
	m_IOConfig[IN_STF_PALLET_DETECT].IOBit = 2;
	m_IOConfig[IN_STF_PALLET_DETECT].Description = _T("IN_STF_PALLET_DETECT");

	m_IOConfig[IN_STF_UPPER_REFILL].Usage = NO_USE;
	m_IOConfig[IN_STF_UPPER_REFILL].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_UPPER_REFILL].IOAddr = 6000;
	m_IOConfig[IN_STF_UPPER_REFILL].IOBit = 4;
	m_IOConfig[IN_STF_UPPER_REFILL].Description = _T("IN_STF_UPPER_REFILL");

	m_IOConfig[IN_STF_STANDBY].Usage = NO_USE;
	m_IOConfig[IN_STF_STANDBY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_STANDBY].IOAddr = 6000;
	m_IOConfig[IN_STF_STANDBY].IOBit = 5;
	m_IOConfig[IN_STF_STANDBY].Description = _T("IN_STF_STANDBY");

	m_IOConfig[IN_STF_LOWER_REFILL].Usage = NO_USE;
	m_IOConfig[IN_STF_LOWER_REFILL].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_LOWER_REFILL].IOAddr = 6000;
	m_IOConfig[IN_STF_LOWER_REFILL].IOBit = 6;
	m_IOConfig[IN_STF_LOWER_REFILL].Description = _T("IN_STF_LOWER_REFILL");

	m_IOConfig[IN_STF_EMERGENCY].Usage = NO_USE;
	m_IOConfig[IN_STF_EMERGENCY].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_EMERGENCY].IOAddr = 6000;
	m_IOConfig[IN_STF_EMERGENCY].IOBit = 7;
	m_IOConfig[IN_STF_EMERGENCY].Description = _T("IN_STF_EMERGENCY");

	m_IOConfig[IN_STF_UPPER_DOOR_CLOSE].Usage = NO_USE;
	m_IOConfig[IN_STF_UPPER_DOOR_CLOSE].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_UPPER_DOOR_CLOSE].IOAddr = 6001;
	m_IOConfig[IN_STF_UPPER_DOOR_CLOSE].IOBit = 0;
	m_IOConfig[IN_STF_UPPER_DOOR_CLOSE].Description = _T("IN_STF_UPPER_DOOR_CLOSE");

	m_IOConfig[IN_STF_LOWER_DOOR_CLOSE].Usage = NO_USE;
	m_IOConfig[IN_STF_LOWER_DOOR_CLOSE].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_LOWER_DOOR_CLOSE].IOAddr = 6001;
	m_IOConfig[IN_STF_LOWER_DOOR_CLOSE].IOBit = 1;
	m_IOConfig[IN_STF_LOWER_DOOR_CLOSE].Description = _T("IN_STF_LOWER_DOOR_CLOSE");

	m_IOConfig[IN_STF_CLAMP_OPEN].Usage = NO_USE;
	m_IOConfig[IN_STF_CLAMP_OPEN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_CLAMP_OPEN].IOAddr = 6000;
	m_IOConfig[IN_STF_CLAMP_OPEN].IOBit = 3;
	m_IOConfig[IN_STF_CLAMP_OPEN].Description = _T("IN_STF_CLAMP_OPEN");

	//output
	m_IOConfig[OUT_STF_TOWER_LAMP_BUZZER].Usage = NO_USE;
	m_IOConfig[OUT_STF_TOWER_LAMP_BUZZER].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_STF_TOWER_LAMP_BUZZER].IOAddr = 6000;
	m_IOConfig[OUT_STF_TOWER_LAMP_BUZZER].IOBit = 0;
	m_IOConfig[OUT_STF_TOWER_LAMP_BUZZER].Description = _T("OUT_STF_TOWER_LAMP_BUZZER");
	m_IOConfig[OUT_STF_TOWER_LAMP_BUZZER].IsOutput = 1;

	m_IOConfig[OUT_STF_TOWER_LAMP_RED].Usage = NO_USE;
	m_IOConfig[OUT_STF_TOWER_LAMP_RED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_STF_TOWER_LAMP_RED].IOAddr = 6000;
	m_IOConfig[OUT_STF_TOWER_LAMP_RED].IOBit = 1;
	m_IOConfig[OUT_STF_TOWER_LAMP_RED].Description = _T("OUT_STF_TOWER_LAMP_RED");
	m_IOConfig[OUT_STF_TOWER_LAMP_RED].IsOutput = 1;

	m_IOConfig[OUT_STF_TOWER_LAMP_YELLOW].Usage = NO_USE;
	m_IOConfig[OUT_STF_TOWER_LAMP_YELLOW].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_STF_TOWER_LAMP_YELLOW].IOAddr = 6000;
	m_IOConfig[OUT_STF_TOWER_LAMP_YELLOW].IOBit = 2;
	m_IOConfig[OUT_STF_TOWER_LAMP_YELLOW].Description = _T("OUT_STF_TOWER_LAMP_YELLOW");
	m_IOConfig[OUT_STF_TOWER_LAMP_YELLOW].IsOutput = 1;

	m_IOConfig[OUT_STF_TOWER_LAMP_GREEN].Usage = NO_USE;
	m_IOConfig[OUT_STF_TOWER_LAMP_GREEN].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_STF_TOWER_LAMP_GREEN].IOAddr = 6000;
	m_IOConfig[OUT_STF_TOWER_LAMP_GREEN].IOBit = 3;
	m_IOConfig[OUT_STF_TOWER_LAMP_GREEN].Description = _T("OUT_STF_TOWER_LAMP_GREEN");
	m_IOConfig[OUT_STF_TOWER_LAMP_GREEN].IsOutput = 1;

	m_IOConfig[IN_STF_UPPER_REFILL_LED].Usage = NO_USE;
	m_IOConfig[IN_STF_UPPER_REFILL_LED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_UPPER_REFILL_LED].IOAddr = 6000;
	m_IOConfig[IN_STF_UPPER_REFILL_LED].IOBit = 4;
	m_IOConfig[IN_STF_UPPER_REFILL_LED].Description = _T("IN_STF_UPPER_REFILL_LED");
	m_IOConfig[IN_STF_UPPER_REFILL_LED].IsOutput = 1;

	m_IOConfig[IN_STF_STANDBY_LED].Usage = NO_USE;
	m_IOConfig[IN_STF_STANDBY_LED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_STANDBY_LED].IOAddr = 6000;
	m_IOConfig[IN_STF_STANDBY_LED].IOBit = 5;
	m_IOConfig[IN_STF_STANDBY_LED].Description = _T("IN_STF_STANDBY_LED");
	m_IOConfig[IN_STF_STANDBY_LED].IsOutput = 1;

	m_IOConfig[IN_STF_LOWER_REFILL_LED].Usage = NO_USE;
	m_IOConfig[IN_STF_LOWER_REFILL_LED].HWType = IO_WMX3_DIRECT;
	m_IOConfig[IN_STF_LOWER_REFILL_LED].IOAddr = 6000;
	m_IOConfig[IN_STF_LOWER_REFILL_LED].IOBit = 6;
	m_IOConfig[IN_STF_LOWER_REFILL_LED].Description = _T("IN_STF_LOWER_REFILL_LED");
	m_IOConfig[IN_STF_LOWER_REFILL_LED].IsOutput = 1;

	m_IOConfig[OUT_STF_UPPER_DOOR_LOCK].Usage = NO_USE;
	m_IOConfig[OUT_STF_UPPER_DOOR_LOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_STF_UPPER_DOOR_LOCK].IOAddr = 6001;
	m_IOConfig[OUT_STF_UPPER_DOOR_LOCK].IOBit = 0;
	m_IOConfig[OUT_STF_UPPER_DOOR_LOCK].Description = _T("OUT_STF_UPPER_DOOR_LOCK");
	m_IOConfig[OUT_STF_UPPER_DOOR_LOCK].IsOutput = 1;

	m_IOConfig[OUT_STF_LOWER_DOOR_LOCK].Usage = NO_USE;
	m_IOConfig[OUT_STF_LOWER_DOOR_LOCK].HWType = IO_WMX3_DIRECT;
	m_IOConfig[OUT_STF_LOWER_DOOR_LOCK].IOAddr = 6001;
	m_IOConfig[OUT_STF_LOWER_DOOR_LOCK].IOBit = 1;
	m_IOConfig[OUT_STF_LOWER_DOOR_LOCK].Description = _T("OUT_STF_LOWER_DOOR_LOCK");
	m_IOConfig[OUT_STF_LOWER_DOOR_LOCK].IsOutput = 1;

	if (GetUseSingleTrayFeeder() == true) {
		SetUseSingleTrayFeeder();
	}
}

long CPowerIO::GetIOUsage(long No) {
	long Usage = NO_USE;
	if (No < MAXIODEFINE) {
		Usage = m_IOConfig[No].Usage;
	}
	return Usage;
}

long CPowerIO::GetIOType(long No) {
	long Type = IO_UNKNOWN;
	if (No < MAXIODEFINE) {
		Type = m_IOConfig[No].HWType;
	}
	return Type;
}

long CPowerIO::GetIOAddr(long No) {
	long Addr = IO_NOUSE;
	if (No < MAXIODEFINE) {
		Addr = m_IOConfig[No].IOAddr;
	}
	return Addr;
}

char CPowerIO::GetIOBit(long No) {
	char IOBit = 0;
	if (No < MAXIODEFINE) {
		IOBit = m_IOConfig[No].IOBit;
	}
	return IOBit;
}
long CPowerIO::IsOutput(long No) {
	long IsOutput = NO_USE;
	if (No < MAXIODEFINE) {
		IsOutput = m_IOConfig[No].IsOutput;
	}
	return IsOutput;
}

void CPowerIO::SetAnalogInput(long No, long Level) {
	//	long HeightMeasurement = 25470;
	LONGLONG zerolevel;
	double temp;
	IOStruct oldIO = m_IOConfig[No];

	double volt;
	double ValPerVoltWelcon;
	double kpascal;
	double kpascalCorrect;

	std::lock_guard<std::mutex> lock(m_Mutex);

	if (No < MAXIODEFINE) {
		if (GetIOUsage(No) == YES_USE) {
			m_IOConfig[No].AnalogInput = Level;
			//if (GetIOType(No) == IO_WMX3_ANALOG_RTD)
			//{
			//	m_IOConfig[No].Temperature = m_IOConfig[No].AnalogInput / 10.0;
			//	if (gcPowerLog->IsShowIoLog() == true)
			//	{
			//		TRACE(_T("[PWR] SetAnalogInput No:%d Type:%d Input:%d Convert to Temperature:%.3f\n"),
			//			No, GetIOType(No),
			//			m_IOConfig[No].AnalogInput, m_IOConfig[No].Temperature);
			//	}
			//}
			//else if (GetIOType(No) == IO_WMX3_ANALOG_SICK)
			//{

			//	if (No == IN_FHEAD_ZHMD_HEIGHT)
			//	{
			//		zerolevel = gcPowerCalibrationData->GetHMZero(FRONT_GANTRY);
			//	}
			//	else
			//	{
			//		zerolevel = gcPowerCalibrationData->GetHMZero(REAR_GANTRY);
			//	}

			//	//m_IOConfig[No].Height = (double)((zerolevel - m_IOConfig[No].AnalogInput) / 27648) * MAX_SICK_RANGE;
			//	temp = (double)(zerolevel - m_IOConfig[No].AnalogInput);

			//	if (m_IOVer == 2)
			//	{
			//		m_IOConfig[No].Height = temp / 100.0;
			//	}
			//	else
			//	{
			//		m_IOConfig[No].Height = (temp * MAX_SICK_RANGE) / 27648.0;
			//	}

			//	if (gcPowerLog->IsShowIoLog() == true)
			//	{
			//		TRACE(_T("[PWR] SetAnalogInput No:%d Type:%d Input:%d Convert to Height:%.3f\n"),
			//			No, GetIOType(No),
			//			m_IOConfig[No].AnalogInput, m_IOConfig[No].Height);
			//	}
			//}
			if (GetIOType(No) == IO_WMX3_ANALOG_EJECTOR) {
				m_IOConfig[No].Level = (m_IOConfig[No].AnalogInput * 256) / MAX_EJECTOR_RANGE;
				if (gcPowerLog->IsShowIoLog() == true) {
					TRACE(_T("[PWR] SetAnalogInput No:%d Type:%d Input:%d Convert to Level:%d\n"),
						No, GetIOType(No),
						m_IOConfig[No].AnalogInput, m_IOConfig[No].Level);
				}
			}
			else if (GetIOType(No) == IO_WMX3_ANALOG_WELCON) {
				ValPerVoltWelcon = 20.0 / 16384.0;

				if (No == IN_FHEAD_ZHMD_HEIGHT) {
					zerolevel = gcPowerCalibrationData->GetHMZero(FRONT_GANTRY);
					temp = (double)(zerolevel - m_IOConfig[No].AnalogInput);
					//m_IOConfig[No].Height = temp / 100.0;
					m_IOConfig[No].Height = temp * ValPerVoltWelcon * 10.0;
					if (gcPowerLog->IsShowIoLog() == true) {
						TRACE(_T("[PWR] SetAnalogInput No:%d Type:%d Input:%d Convert to Height:%.3f\n"),
							No, GetIOType(No),
							m_IOConfig[No].AnalogInput, m_IOConfig[No].Height);
					}
				}
				else {
					volt = m_IOConfig[No].AnalogInput - 8192;
					volt = ValPerVoltWelcon * volt;
					kpascal = (volt - 1.0) * 25.325;

					//kpascalCorrect = 1.119 * kpascal - 0.0732;
					kpascalCorrect = 1.113 * kpascal + 1.5723;

					m_IOConfig[No].Level = (long)(kpascalCorrect * 10.0);

					if (gcPowerLog->IsShowIoLog() == true) {
						TRACE(_T("[PWR] SetAnalogInput No:%d Type:%d Input:%d Convert to Level:%d\n"),
							No, GetIOType(No),
							m_IOConfig[No].AnalogInput, m_IOConfig[No].Level);
					}
				}

				if (GetGlobalSimulationMode() == true) {
					m_IOConfig[No].Height = 10.0;
				}

				//m_IOConfig[No].Level = m_IOConfig[No].AnalogInput;
			}
			else {
				m_IOConfig[No].Height = 0.0;
				m_IOConfig[No].Level = 0;
			}
		}
	}
}

long CPowerIO::GetAnalogLevel(long IONum) {
	long Level = 0;

	if (IONum != IO_NOUSE) {
		Level = m_IOConfig[IONum].Level;
	}
	return Level;
}

long CPowerIO::GetAnalogInput(long No) {
	long input = 0;
	if (No < MAXIODEFINE) {
		input = m_IOConfig[No].AnalogInput;
	}

	return input;
}

long CPowerIO::GetAnalogLevel(long Gantry, long HeadNo) {
	long Level = 0, IONum = IO_NOUSE;
	if (Gantry == FRONT_GANTRY) {
		switch (HeadNo) {
			case TBL_HEAD1:
				IONum = IN_FHEAD1_ANALOG;
				break;
			case TBL_HEAD2:
				IONum = IN_FHEAD2_ANALOG;
				break;
			case TBL_HEAD3:
				IONum = IN_FHEAD3_ANALOG;
				break;
			case TBL_HEAD4:
				IONum = IN_FHEAD4_ANALOG;
				break;
			case TBL_HEAD5:
				IONum = IN_FHEAD5_ANALOG;
				break;
			case TBL_HEAD6:
				IONum = IN_FHEAD6_ANALOG;
				break;
		}
		if (IONum != IO_NOUSE) {
			Level = m_IOConfig[IONum].Level;
		}
	}
	else if (Gantry == REAR_GANTRY) {
		switch (HeadNo) {
			case TBL_HEAD1:
				IONum = IN_RHEAD1_ANALOG;
				break;
			case TBL_HEAD2:
				IONum = IN_RHEAD2_ANALOG;
				break;
			case TBL_HEAD3:
				IONum = IN_RHEAD3_ANALOG;
				break;
			case TBL_HEAD4:
				IONum = IN_RHEAD4_ANALOG;
				break;
			case TBL_HEAD5:
				IONum = IN_RHEAD5_ANALOG;
				break;
			case TBL_HEAD6:
				IONum = IN_RHEAD6_ANALOG;
				break;
		}
		if (IONum != IO_NOUSE) {
			Level = m_IOConfig[IONum].Level;
		}
	}
	return Level;
}

double CPowerIO::GetHeight(long Gantry) {
	std::lock_guard<std::mutex> lock(m_Mutex);

	double HeightMeasurement = 0.0;
	if (Gantry == FRONT_GANTRY) {
		HeightMeasurement = m_IOConfig[IN_FHEAD_ZHMD_HEIGHT].Height;
		if (abs(HeightMeasurement) > MAX_SICK_RANGE) {
			HeightMeasurement = 9999.0;
		}
	}
	else if (Gantry == REAR_GANTRY) {
		HeightMeasurement = m_IOConfig[IN_RHEAD_ZHMD_HEIGHT].Height;
		if (abs(HeightMeasurement) > MAX_SICK_RANGE) {
			HeightMeasurement = 9999.0;
		}
	}
	return HeightMeasurement;
}

double CPowerIO::GetTemperature(CString strAxis) {
	double Temperature = 25.0;
	if (strAxis.CompareNoCase(_T("FX")) == 0) {
		Temperature = m_IOConfig[IN_FX_LMTEMP_LOW].Temperature;
	}
	else if (strAxis.CompareNoCase(_T("FY1")) == 0) {
		Temperature = m_IOConfig[IN_FY1_LMTEMP_LOW].Temperature;
	}
	else if (strAxis.CompareNoCase(_T("FY2")) == 0) {
		Temperature = m_IOConfig[IN_FY2_LMTEMP_LOW].Temperature;
	}
	else if (strAxis.CompareNoCase(_T("RX")) == 0) {
		Temperature = m_IOConfig[IN_RX_LMTEMP_LOW].Temperature;
	}
	else if (strAxis.CompareNoCase(_T("RY1")) == 0) {
		Temperature = m_IOConfig[IN_RY1_LMTEMP_LOW].Temperature;
	}
	else if (strAxis.CompareNoCase(_T("RY2")) == 0) {
		Temperature = m_IOConfig[IN_RY2_LMTEMP_LOW].Temperature;
	}
	return Temperature;
}

UBYTE CPowerIO::di1(long no) {
	UBYTE bStatus = INOFF;
	if (no == IO_NOUSE) {
		return INOFF;
	}
	if (no >= MAXIODEFINE) {
		return INOFF;
	}
	if (m_IOConfig[no].HWType == IO_UNKNOWN) // IO No Use
	{
		return INOFF;
	}

	if (m_IOConfig[no].Usage == NO_USE) // IO No Use
	{
		return INOFF;
	}

	else if (m_IOConfig[no].HWType == IO_WMX3_DIRECT) // WMX3 IO
	{
		if (gioMapStruct.input[m_IOConfig[no].IOAddr][m_IOConfig[no].IOBit] == true) {
			bStatus = INON;
		}
		else {
			bStatus = INOFF;
		}

		if (GetWorkExistSkip() == 1) {
			if (no == IN_FCONV_WORK1_EXIST || no == IN_FCONV_EXIT_EXIST || no == IN_FCONV_ENTRY_EXIST)
				//if (no == IN_FCONV_WORK1_EXIST || no == IN_FCONV_ENTRY_EXIST || no == IN_FCONV_EXIT_EXIST)
				//if (no == IN_FCONV_WORK1_EXIST || no == IN_FCONV_ENTRY_EXIST)
			{
				bStatus = INON;
			}
		}
		//if (GetFirstPickup() == 1 && no == IN_FCONV_PREV_IN)
		//{
		//	bStatus = INON;
		//}
		//if (GetFirstPickup() == 1)
		//{
		//	if (no >= IN_FFEEDER_READY01 && no <= IN_FFEEDER_READY16)
		//	{
		//		bStatus = INON;
		//	}
		//}

		//if (gcPowerLog->IsShowIoLog() == true)
		//{
		//	TRACE(_T("[PWR] di1 No:%04d IOAddr:%04d IOBit:%02d Status:%d\n"), no, m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, bStatus);
		//}
	}
	else if (m_IOConfig[no].HWType == IO_SIMULATION) // Simulation IO
	{
		if (m_Simulation[no] == true) {
			bStatus = INON;
		}
		else {
			bStatus = INOFF;
		}
		//if (gcPowerLog->IsShowIoLog() == true)
		//{
		//	TRACE(_T("[PWR] Simulation di1 No:%04d Status:%d\n"), no, bStatus);
		//}
	}
	return bStatus;
}

ULONGLONG CPowerIO::di1ElapsedTime(long no, long onoff) {
	ULONGLONG time = 0;
	if (no == IO_NOUSE) {
		return 0;
	}
	if (no >= MAXIODEFINE) {
		return 0;
	}
	if (m_IOConfig[no].HWType == IO_UNKNOWN) // IO No Use
	{
		return 0;
	}

	if (m_IOConfig[no].Usage == NO_USE) // IO No Use
	{
		return 0;
	}

	else if (m_IOConfig[no].HWType == IO_WMX3_DIRECT) // WMX3 IO
	{
		if (onoff == INON && di1(no) == INON) {
			time = _time_elapsed(gioMapStruct.changedTimeInOn[m_IOConfig[no].IOAddr][m_IOConfig[no].IOBit]);
		}
		else if (onoff == INOFF && di1(no) == INOFF) {
			time = _time_elapsed(gioMapStruct.changedTimeInOff[m_IOConfig[no].IOAddr][m_IOConfig[no].IOBit]);
		}

		if (GetWorkExistSkip() == 1) {
			if (no == IN_FCONV_WORK1_EXIST || no == IN_FCONV_ENTRY_EXIST || no == IN_FCONV_EXIT_EXIST)
				//if (no == IN_FCONV_WORK1_EXIST || no == IN_FCONV_ENTRY_EXIST)
			{
				time = TIME10000MS;
			}
		}

		//if (onoff == INON && GetFirstPickup() == 1)
		//{
		//	if (no >= IN_FFEEDER_READY01 && no <= IN_FFEEDER_READY16)
		//	{
		//		time = TIME10000MS;
		//	}
		//}
		//if (gcPowerLog->IsShowIoLog() == true)
		//{
		//	TRACE(_T("[PWR] di1ElapsedTime No:%04d IOAddr:%04d IOBit:%02d Time:%d\n"), no, m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, time);
		//}

	}
	else if (m_IOConfig[no].HWType == IO_SIMULATION) // Simulation IO
	{
		if (m_Simulation[no] == true) {
			time = TIME1000MS;
		}
		else {
			time = -TIME1000MS;
		}
		//if (gcPowerLog->IsShowIoLog() == true)
		//{
		//	TRACE(_T("[PWR] Simulation di1 No:%04d Status:%d\n"), no, time);
		//}
	}
	return time;
}

UBYTE CPowerIO::Getdo1(long no) {
	unsigned char outData = 0x00, setData = 0x00;
	UBYTE bStatus = INOFF;
	if (no == IO_NOUSE) {
		return bStatus;
	}
	if (no >= MAXIODEFINE) {
		return bStatus;
	}
	if (m_IOConfig[no].HWType == IO_UNKNOWN) // IO No Use
	{
		return bStatus;
	}
	else if (m_IOConfig[no].HWType == IO_WMX3_DIRECT) // WMX3 IO
	{
		GetIO()->GetOutByte(m_IOConfig[no].IOAddr, (unsigned char*)&outData);
		//if (gcPowerLog->IsShowIoLog() == true)
		//{
		//	TRACE(_T("[PWR] Getdo1 No:%d IOAddr:%d IOBit:%d outData:%d\n"), no, m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, outData);
		//}
		for (unsigned bit = 0; bit < WMX3IO_MODULE_BYTE; ++bit) {
			if (bit == m_IOConfig[no].IOBit) {
				SET_BIT(setData, bit);
			}
		}
		//if (gcPowerLog->IsShowIoLog() == true)
		//{
		//	TRACE(_T("[PWR] Getdo1 No:%d IOAddr:%d IOBit:%d setData:%d\n"), no, m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, setData);
		//}
		if ((outData & setData) == setData)
			bStatus = OUTON;
		else
			bStatus = OUTOFF;
		//if (gcPowerLog->IsShowIoLog() == true)
		//{
		//	TRACE(_T("[PWR] Getdo1 No:%d IOAddr:%d IOBit:%d bStatus:%d\n"), no, m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, bStatus);
		//}
	}
	else if (m_IOConfig[no].HWType == IO_SIMULATION) // Simulation IO
	{
		if (m_Simulation[no] == true) {
			bStatus = OUTON;
		}
		else {
			bStatus = OUTOFF;
		}
		//if (gcPowerLog->IsShowIoLog() == true)
		//{
		//	TRACE(_T("[PWR] Simulation Getdo1 No:%04d Status:%d\n"), no, bStatus);
		//}
	}
	return bStatus;
}

//
//void CPowerIO::do1(long no, long onoff)
//{
//	unsigned char outData = 0x00, setData = 0x00;
//	if (no == IO_NOUSE)
//	{
//		return;
//	}
//	if (no >= MAXIODEFINE)
//	{
//		return ;
//	}
//	if (m_IOConfig[no].HWType == IO_UNKNOWN) // IO No Use
//	{
//		return ;
//	}
//	else if (m_IOConfig[no].HWType == IO_WMX3_DIRECT) // WMX3 IO
//	{
//		SEM_LOCK(m_MessageLock, INFINITE);
//		if (onoff == OUTON)
//		{
//			GetIO()->GetOutByte(m_IOConfig[no].IOAddr, (unsigned char*)&outData);
//			if (gcPowerLog->IsShowIoLog() == true)
//			{
//				TRACE(_T("[PWR] do1 No:%d IOAddr:%d IOBit:%d Old outData:%d\n"), no, m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, outData);
//			}
//			for (unsigned bit = 0; bit < WMX3IO_MODULE_BYTE; ++bit)
//			{
//				if (bit == m_IOConfig[no].IOBit)
//				{
//					SET_BIT(setData, bit);
//				}
//			}
//			outData = outData | setData;
//			GetIO()->SetOutByte(m_IOConfig[no].IOAddr, (unsigned char)outData);
//			if (gcPowerLog->IsShowIoLog() == true)
//			{
//				TRACE(_T("[PWR] do1 No:%d IOAddr:%d IOBit:%d New outData:%d\n"), no, m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, outData);
//			}
//		}
//		else
//		{
//			GetIO()->GetOutByte(m_IOConfig[no].IOAddr, (unsigned char*)&outData);
//			if (gcPowerLog->IsShowIoLog() == true)
//			{
//				TRACE(_T("[PWR] do1 No:%d IOAddr:%d IOBit:%d Old outData:%d\n"), no, m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, outData);
//			}
//			for (unsigned bit = 0; bit < WMX3IO_MODULE_BYTE; ++bit)
//			{
//				if (bit == m_IOConfig[no].IOBit)
//				{
//					CLR_BIT(outData, bit);
//				}
//			}
//			GetIO()->SetOutByte(m_IOConfig[no].IOAddr, (unsigned char)outData);
//			if (gcPowerLog->IsShowIoLog() == true)
//			{
//				TRACE(_T("[PWR] do1 No:%d IOAddr:%d IOBit:%d New outData:%d\n"), no, m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, outData);
//			}
//		}
//		SEM_UNLOCK(m_MessageLock);
//	}
//	else if (m_IOConfig[no].HWType == IO_SIMULATION) // Simulation IO
//	{
//		if (onoff == OUTON)
//		{
//			m_Simulation[no] = true;
//		}
//		else
//		{
//			m_Simulation[no] = false;
//		}
//		TRACE(_T("[PWR] Simulation do1 No:%d onoff:%d\n"), no, onoff);
//	}
//}

void CPowerIO::do1(long no, long onoff) {
	unsigned char outDataOld = 0x00, setData = 0x00, outDataNew = 0x00;
	if (no == IO_NOUSE) {
		return;
	}
	if (no >= MAXIODEFINE) {
		return;
	}
	if (m_IOConfig[no].HWType == IO_UNKNOWN) // IO No Use
	{
		return;
	}

	if (m_IOConfig[no].Usage == NO_USE) // IO No Use
	{
		return;
	}

	else if (m_IOConfig[no].HWType == IO_WMX3_DIRECT) // WMX3 IO
	{
		if (onoff == OUTON) {
			outDataNew = 0x01;
		}
		else {
			outDataNew = 0x00;
		}
		GetIO()->GetOutBit(m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, (unsigned char*)&outDataOld);
		GetIO()->SetOutBit(m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, (unsigned char)outDataNew);
		//if (gcPowerLog->IsShowIoLog() == true)
		//{
		//	TRACE(_T("[PWR] do1 No:%d IOAddr:%d IOBit:%d Old:%d New:%d\n"), no, m_IOConfig[no].IOAddr, m_IOConfig[no].IOBit, outDataOld, outDataNew);
		//}
	}
	else if (m_IOConfig[no].HWType == IO_SIMULATION) // Simulation IO
	{
		if (onoff == OUTON) {
			m_Simulation[no] = true;
		}
		else {
			m_Simulation[no] = false;
		}
		TRACE(_T("[PWR] Simulation do1 No:%d onoff:%d\n"), no, onoff);
	}
}

ULONGLONG CPowerIO::do1ElapsedTime(long no, long onoff) {
	ULONGLONG time = 0;
	if (no == IO_NOUSE) {
		return 0;
	}
	if (no >= MAXIODEFINE) {
		return 0;
	}
	if (m_IOConfig[no].HWType == IO_UNKNOWN) // IO No Use
	{
		return 0;
	}

	if (m_IOConfig[no].Usage == NO_USE) // IO No Use
	{
		return 0;
	}

	else if (m_IOConfig[no].HWType == IO_WMX3_DIRECT) // WMX3 IO
	{
		if (onoff == OUTON && Getdo1(no) == INON) {
			time = _time_elapsed(gioMapStruct.changedTimeOutOn[m_IOConfig[no].IOAddr][m_IOConfig[no].IOBit]);
		}
		else if (onoff == OUTOFF && Getdo1(no) == OUTOFF) {
			time = _time_elapsed(gioMapStruct.changedTimeOutOff[m_IOConfig[no].IOAddr][m_IOConfig[no].IOBit]);
		}
	}
	else if (m_IOConfig[no].HWType == IO_SIMULATION) // Simulation IO
	{
		if (m_Simulation[no] == true) {
			time = TIME1000MS;
		}
		else {
			time = -TIME1000MS;
		}
	}
	return time;
}

bool CPowerIO::dit1(long port, long onoff, long dwTime) {
	if (di1(port) == onoff) {
		ThreadSleep(dwTime);
		if (di1(port) == onoff)
			return true;
		else
			return false;
	}
	return false;
}

bool CPowerIO::Getdot1(long port, long onoff, long dwTime) {
	if (Getdo1(port) == onoff) {
		ThreadSleep(dwTime);
		if (Getdo1(port) == onoff)
			return true;
		else
			return false;
	}
	return false;
}

long CPowerIO::GetReadyIONoFromReadyNo(long ReadyNo) {
	long ReadyIONo = IO_NOUSE;
	long Table = 0;
	if (ReadyNo > MAX_FEEDER_READY_NO) {
		Table = 1;
	}
	switch (ReadyNo % MAX_FEEDER_READY_NO) {
		case 1:
			ReadyIONo = IN_FFEEDER_READY01 + (Table * FEEDER_IO_PITCH);
			break;
		case 2:
			ReadyIONo = IN_FFEEDER_READY02 + (Table * FEEDER_IO_PITCH);
			break;
		case 3:
			ReadyIONo = IN_FFEEDER_READY03 + (Table * FEEDER_IO_PITCH);
			break;
		case 4:
			ReadyIONo = IN_FFEEDER_READY04 + (Table * FEEDER_IO_PITCH);
			break;
		case 5:
			ReadyIONo = IN_FFEEDER_READY05 + (Table * FEEDER_IO_PITCH);
			break;
		case 6:
			ReadyIONo = IN_FFEEDER_READY06 + (Table * FEEDER_IO_PITCH);
			break;
		case 7:
			ReadyIONo = IN_FFEEDER_READY07 + (Table * FEEDER_IO_PITCH);
			break;
		case 8:
			ReadyIONo = IN_FFEEDER_READY08 + (Table * FEEDER_IO_PITCH);
			break;
		case 9:
			ReadyIONo = IN_FFEEDER_READY09 + (Table * FEEDER_IO_PITCH);
			break;
		case 10:
			ReadyIONo = IN_FFEEDER_READY10 + (Table * FEEDER_IO_PITCH);
			break;
		case 11:
			ReadyIONo = IN_FFEEDER_READY11 + (Table * FEEDER_IO_PITCH);
			break;
		case 12:
			ReadyIONo = IN_FFEEDER_READY12 + (Table * FEEDER_IO_PITCH);
			break;
		default:
			break;
	}
	return ReadyIONo;
}

long CPowerIO::GetReleaseIONoFromReleaseNo(long ReleaseNo) {
	long ReleaseIONo = IO_NOUSE;
	long Table = 0;
	if (ReleaseNo > MAX_FEEDER_READY_NO)
		Table = 1;
	switch (ReleaseNo % MAX_FEEDER_READY_NO) {
		case 1:
			ReleaseIONo = OUT_FFEEDER_RELEASE01 + (Table * FEEDER_IO_PITCH);
			break;
		case 2:
			ReleaseIONo = OUT_FFEEDER_RELEASE02 + (Table * FEEDER_IO_PITCH);
			break;
		case 3:
			ReleaseIONo = OUT_FFEEDER_RELEASE03 + (Table * FEEDER_IO_PITCH);
			break;
		case 4:
			ReleaseIONo = OUT_FFEEDER_RELEASE04 + (Table * FEEDER_IO_PITCH);
			break;
		case 5:
			ReleaseIONo = OUT_FFEEDER_RELEASE05 + (Table * FEEDER_IO_PITCH);
			break;
		case 6:
			ReleaseIONo = OUT_FFEEDER_RELEASE06 + (Table * FEEDER_IO_PITCH);
			break;
		case 7:
			ReleaseIONo = OUT_FFEEDER_RELEASE07 + (Table * FEEDER_IO_PITCH);
			break;
		case 8:
			ReleaseIONo = OUT_FFEEDER_RELEASE08 + (Table * FEEDER_IO_PITCH);
			break;
		case 9:
			ReleaseIONo = OUT_FFEEDER_RELEASE09 + (Table * FEEDER_IO_PITCH);
			break;
		case 10:
			ReleaseIONo = OUT_FFEEDER_RELEASE10 + (Table * FEEDER_IO_PITCH);
			break;
		case 11:
			ReleaseIONo = OUT_FFEEDER_RELEASE11 + (Table * FEEDER_IO_PITCH);
			break;
		case 12:
			ReleaseIONo = OUT_FFEEDER_RELEASE12 + (Table * FEEDER_IO_PITCH);
			break;
		default:
			break;
	}
	return ReleaseIONo;
}

long CPowerIO::GetInOutType(long PortNo) {
	long ret = 0;
	if (PortNo < MAXIODEFINE) {
		ret = m_IOConfig[PortNo].IsOutput;
	}

	return ret;
}

bool CPowerIO::IsUsedIO(long inout, long addr, unsigned char bit, CString* description) {
	for (long i = 0; i < MAXIODEFINE; i++) {
		if (m_IOConfig[i].IOAddr == addr && m_IOConfig[i].IOBit == bit && m_IOConfig[i].HWType == IO_WMX3_DIRECT && m_IOConfig[i].IsOutput == inout) {
			if (m_IOConfig[i].Usage == YES_USE) {
				*description = m_IOConfig[i].Description;
				return true;
			}
			//else
			//{
			//	return false;
			//}
		}
	}

	return false;
}

bool CPowerIO::IsUsedIO(const int IONUMBER_ON_IODEFINE_HEADER) const {
	if (IONUMBER_ON_IODEFINE_HEADER < 0 || MAXIODEFINE <= IONUMBER_ON_IODEFINE_HEADER) {
		return false;
	}
	if (this->m_IOConfig[IONUMBER_ON_IODEFINE_HEADER].Usage == YES_USE) {
		return true;
	}
	else {
		return false;
	}
}

void CPowerIO::ShowIOInfo(long ionum) {
	TRACE(_T("[PWR] ShowIOInfo No:%d Use:%d Addr:%d.%d Type:%d Out:%d %s\n"),
		ionum, m_IOConfig[ionum].Usage, m_IOConfig[ionum].IOAddr, m_IOConfig[ionum].IOBit, m_IOConfig[ionum].HWType, m_IOConfig[ionum].IsOutput, m_IOConfig[ionum].Description);
}

void CPowerIO::SetUseSingleTrayFeeder() {
	m_IOConfig[IN_STF_PALLET_SAFETY].Usage = YES_USE;
	m_IOConfig[IN_STF_TRAY_DETECT].Usage = YES_USE;
	m_IOConfig[IN_STF_PALLET_DETECT].Usage = YES_USE;
	m_IOConfig[IN_STF_UPPER_REFILL].Usage = YES_USE;
	m_IOConfig[IN_STF_STANDBY].Usage = YES_USE;
	m_IOConfig[IN_STF_LOWER_REFILL].Usage = YES_USE;
	m_IOConfig[IN_STF_EMERGENCY].Usage = YES_USE;
	m_IOConfig[IN_STF_UPPER_DOOR_CLOSE].Usage = YES_USE;
	m_IOConfig[IN_STF_LOWER_DOOR_CLOSE].Usage = YES_USE;

	m_IOConfig[IN_STF_CLAMP_OPEN].Usage = YES_USE;

	m_IOConfig[OUT_STF_TOWER_LAMP_BUZZER].Usage = YES_USE;
	m_IOConfig[OUT_STF_TOWER_LAMP_RED].Usage = YES_USE;
	m_IOConfig[OUT_STF_TOWER_LAMP_YELLOW].Usage = YES_USE;
	m_IOConfig[OUT_STF_TOWER_LAMP_GREEN].Usage = YES_USE;
	m_IOConfig[IN_STF_UPPER_REFILL_LED].Usage = YES_USE;
	m_IOConfig[IN_STF_STANDBY_LED].Usage = YES_USE;
	m_IOConfig[IN_STF_LOWER_REFILL_LED].Usage = YES_USE;
	m_IOConfig[OUT_STF_UPPER_DOOR_LOCK].Usage = YES_USE;
	m_IOConfig[OUT_STF_LOWER_DOOR_LOCK].Usage = YES_USE;

	TRACE("[PWR] CPowerIO::SetUseSingleTrayFeeder Done.");
}