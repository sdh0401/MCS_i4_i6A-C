#pragma once
#include "TwinTrayFeederIOControl.h"

#include "GlobalDefine.h"
#include <atomic>
#include <thread>


typedef struct _UnitStatus
{
	std::atomic<UnitRunMode> unitRunMode;
	std::atomic<UnitAction> unitCurrAction;
	std::atomic<UnitServoAction> unitCurrServoAction;
	std::atomic<int> unitCurrPalletNum;
	std::atomic<int> unitLastOrderPalletNum;

	_UnitStatus() {
		unitRunMode.store(UnitRunMode::TTF_MANUAL_RUN);
		unitCurrAction.store(UnitAction::STOP);
		unitCurrServoAction.store(UnitServoAction::STOP);
		unitCurrPalletNum.store(TTF_PALLET_NUM_DEFAULT);
		unitLastOrderPalletNum.store(TTF_PALLET_NUM_DEFAULT);
	}
} UnitStatus;

typedef struct _UnitData
{
	int magazineStanbyPalletNum;
	double magazineRefillPos;
	double hookInPos;
	double hookOutPos;
	double hookStanbyPos;
	double hookTorqueLimit;
	double magazineTorqueLimit;
	double magazinePalletRatio;
	double hookPalletRatio[TTF_PALLET_NUM_MAX];

	_UnitData() {
		magazineStanbyPalletNum = TTF_PALLET_NUM_MIN;
		magazineRefillPos = TTF_MAGAZINE_POS_DEFAULT;
		hookInPos = TTF_HOOK_IN_POS_DEFAULT;
		hookOutPos = TTF_HOOK_OUT_POS_DEFAULT;
		hookStanbyPos = TTF_HOOK_OUT_POS_DEFAULT;
		hookTorqueLimit = magazineTorqueLimit = TTF_TORQUE_LIMIT_DEFAULT;
		magazinePalletRatio = TTF_MAGAZINE_RATIO_DEFAULT;
		for (int i = 0; i < TTF_PALLET_NUM_MAX; i++) {
			hookPalletRatio[i] = TTF_HOOK_RATIO_DEFAULT;
		}
	}
} UnitData;

typedef struct _UnitRunData
{
	std::atomic<TTFRunMessage> newMessage;
	std::atomic<TTFRunMessage> completeMessage;
	std::atomic<unsigned long> commandIdSalt;
	std::atomic<TTFUnitStep> runStep;
	std::atomic<bool> unitRealRunRefillActionStartSign;
	long showThreadId;

	_UnitRunData() {
		commandIdSalt.store(0);
		runStep.store(TTFUnitStep::QUIT);
		showThreadId = 0;
		unitRealRunRefillActionStartSign.store(false);
	}
} UnitRunData;

class TwinTrayFeederUnitDataHandle
{
private:
	long TTFType;
	CString TTFName;
	UnitData data;
	UnitStatus status;
	UnitRunData runData;

public:
	TwinTrayFeederUnitDataHandle(const long type);
	~TwinTrayFeederUnitDataHandle();
	CString getTTFName();
	long getTTFType();

	// ========= data Control =========	
	void setHookInOutPos(const bool in, const double pos);
	double getHookInOutPos(const bool in);

	void setHookStanbyPos(const double pos);
	double getHookStanbyPos();

	void setMagazineRefillPos(const double pos);
	double getMagazineRefillPos();

	double getMagazinePalletNumPos(const int palletNum);

	void setMagazineSpeed(const int speed);
	double getMagazineSpeed();

	void setHookSpeed(const int palletNum, const int speed);
	double getHookSpeed(const int palletNum);

	void setStanbyPalletNum(const int palletNum);
	int getStanbyPalletNum();

	void setHookTorqueLimit(const double torque);
	double getHookTorqueLimit();

	void setMagazineTorqueLimit(const double torque);
	double getMagazineTorqueLimit();

	// ========= status Control =========
	void setUnitRunMode(const UnitRunMode mode);
	UnitRunMode getUnitRunMode();

	void setUnitAction(const UnitAction action);
	UnitAction getUnitAction();

	void setUnitServoAction(const UnitServoAction action);
	UnitServoAction getUnitServoAction();

	void setCurrPalletNum(const int palletNum);
	int getCurrPalletNum();

	void setLastOrderPalletNum(const int palletNum);
	int getLastOrderPalletNum();

	// ========= RunData =========
	void setNewTTFMessage(const TTFRunMessage cmd);
	TTFRunMessage getNewTTFMessage();

	void setCompleteTTFMessage(const TTFRunMessage cmd);
	TTFRunMessage getCompleteTTFMessage();

	void setRunStep(TTFUnitStep step);
	TTFUnitStep getRunStep();

	void setTaskId(const long id);
	long getTaskId();

	unsigned long getCommandId();

	void requestTTFRefillAction();
	TTFRunMessage requestTTFPallet(const long feederNum, const long palletNum);
	bool checkTTFComplete(TTFRunMessage msg);

	void setRealRunRefillStartSign(const bool start);
	bool getRealRunRefillStartSign();

	// ===================================
	bool isPalletNumValid(const int palletNum);

};

