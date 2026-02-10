#include "pch.h"
#include "TwinTrayFeederUnitDataHandle.h"

#include "Trace.h"
#include "GlobalIODefine.h"
#include "GlobalDefine.h"
#include "GlobalData.h"
#include "AxisInformation.h"


TwinTrayFeederUnitDataHandle::TwinTrayFeederUnitDataHandle(const long type) :
	TTFType(type),
	TTFName(type == TTF1 ? _T("TTF1") : _T("TTF2"))
{
}

TwinTrayFeederUnitDataHandle::~TwinTrayFeederUnitDataHandle()
{
}

CString TwinTrayFeederUnitDataHandle::getTTFName() {
	CString name = TTFName;
	return name;
}

long TwinTrayFeederUnitDataHandle::getTTFType() {
	long type = TTFType;
	return type;
}

void TwinTrayFeederUnitDataHandle::setHookInOutPos(const bool in, const double pos) {
	if (in == true) {
		data.hookInPos = pos;
	}
	else {
		data.hookOutPos = pos;
	}
	TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder setHookPos, In : %d, pos : %.2f"), in, pos);
	return;
}

double TwinTrayFeederUnitDataHandle::getHookInOutPos(const bool in) {
	double retPos = data.hookInPos;
	if (in == true) {
		retPos = data.hookInPos;
	}
	else {
		retPos = data.hookOutPos;
	}
	return retPos;
}

void TwinTrayFeederUnitDataHandle::setHookStanbyPos(const double pos) {
	data.hookStanbyPos = pos;
	TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder setHookStanbyPos, pos : %.2f"), pos);
	return;
}

double TwinTrayFeederUnitDataHandle::getHookStanbyPos() {
	double retPos = data.hookInPos;
	retPos = data.hookStanbyPos;
	return retPos;
}

void TwinTrayFeederUnitDataHandle::setMagazineRefillPos(const double pos) {
	data.magazineRefillPos = pos;
	TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder %s setMagazineRefillPos, pos : %.2f"), getTTFName(), pos);
	return;
}

double TwinTrayFeederUnitDataHandle::getMagazineRefillPos() {
	double retPos = data.magazineRefillPos;
	return retPos;
}

double TwinTrayFeederUnitDataHandle::getMagazinePalletNumPos(const int palletNum) {
	double retPos = TTF_MAGAZINE_POS_DEFAULT;
	if (isPalletNumValid(palletNum) == true) {
		retPos = (double)(palletNum - 1) * TTF_PALLET_STEP;
	}
	else if (palletNum == TTF_PALLET_NUM_STANBY) {
		retPos = getMagazineRefillPos();
	}
	return retPos;
}

void TwinTrayFeederUnitDataHandle::setMagazineSpeed(const int speed) {
	double ratio = speed / 100.0;
	if (ratio < 0.0 || ratio > 1.05) {
		ratio = TTF_MAGAZINE_RATIO_DEFAULT;
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder setMagazineSpeed Err, speed : %d"), speed);
	}
	data.magazinePalletRatio = ratio;
	return;
}

double TwinTrayFeederUnitDataHandle::getMagazineSpeed() {
	double ratio = data.magazinePalletRatio;
	return ratio;
}

void TwinTrayFeederUnitDataHandle::setHookSpeed(const int palletNum, const int speed) {
	double ratio = speed / 100.0;

	if (ratio < 0.0 || ratio > 1.05) {
		ratio = TTF_HOOK_RATIO_DEFAULT;
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder setHookSpeed Err!, palletNum : %d, speed : %d"), palletNum, speed);
	}
	if (TTF_PALLET_NUM_MIN <= palletNum && palletNum <= TTF_PALLET_NUM_MAX) {
		data.hookPalletRatio[palletNum - 1] = ratio;
	}
	else {
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder setHookSpeed Err!, palletNum : %d, speed : %d"), palletNum, speed);
	}
	return;
}

double TwinTrayFeederUnitDataHandle::getHookSpeed(const int palletNum) {
	double ratio = TTF_HOOK_RATIO_DEFAULT;

	if (isPalletNumValid(palletNum) == true) {
		ratio = data.hookPalletRatio[palletNum - 1];
	}
	return ratio;
}

void TwinTrayFeederUnitDataHandle::setStanbyPalletNum(const int palletNum) {
	if (isPalletNumValid(palletNum) == true) {
		data.magazineStanbyPalletNum = TTF_PALLET_NUM_MIN;
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder setStanbyPalletNum Err, palletNum : %d"), palletNum);
	}
	else {
		data.magazineStanbyPalletNum = palletNum;
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder setStanbyPalletNum Sucess, palletNum : %d"), palletNum);
	}
	return;
}

int TwinTrayFeederUnitDataHandle::getStanbyPalletNum()
{
	int num = TTF_PALLET_NUM_MIN;

	num = data.magazineStanbyPalletNum;
	return num;
}

void TwinTrayFeederUnitDataHandle::setHookTorqueLimit(const double torque)
{
	if (torque > 0.0 && torque < 200.0) {
		data.hookTorqueLimit = torque;
	}
	else {
		data.hookTorqueLimit = TTF_TORQUE_LIMIT_DEFAULT;
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder setHoohTorqueLimit Err!, Unit : %s, Torque : %.2f"), getTTFName(), torque);
	}
	return;
}

double TwinTrayFeederUnitDataHandle::getHookTorqueLimit()
{
	double torque = TTF_TORQUE_LIMIT_DEFAULT;

	torque = data.hookTorqueLimit;
	return torque;
}

void TwinTrayFeederUnitDataHandle::setMagazineTorqueLimit(const double torque) {
	if (torque > 0.0 && torque < 200.0) {
		data.magazineTorqueLimit = torque;
	}
	else {
		data.magazineTorqueLimit = TTF_TORQUE_LIMIT_DEFAULT;
		TRACE(_T("[PWR][NEW TTF] TwinTrayFeeder setMagazineTorqueLimit Err!, Unit : %s, Torque : %.2f"), getTTFName(), torque);
	}
	return;
}

double TwinTrayFeederUnitDataHandle::getMagazineTorqueLimit() {
	double torque = TTF_TORQUE_LIMIT_DEFAULT;

	torque = data.magazineTorqueLimit;
	return torque;
}

void TwinTrayFeederUnitDataHandle::setUnitRunMode(const UnitRunMode mode) {
	status.unitRunMode.store(mode);
	return;
}

UnitRunMode TwinTrayFeederUnitDataHandle::getUnitRunMode() {
	UnitRunMode mode = status.unitRunMode.load();
	return mode;
}

void TwinTrayFeederUnitDataHandle::setUnitAction(const UnitAction action) {
	status.unitCurrAction.store(action);
	return;
}

UnitAction TwinTrayFeederUnitDataHandle::getUnitAction() {
	UnitAction action = status.unitCurrAction.load();
	return action;
}

void TwinTrayFeederUnitDataHandle::setUnitServoAction(const UnitServoAction action) {
	status.unitCurrServoAction.store(action);
	return;
}

UnitServoAction TwinTrayFeederUnitDataHandle::getUnitServoAction() {
	UnitServoAction action = status.unitCurrServoAction.load();
	return action;
}

void TwinTrayFeederUnitDataHandle::setCurrPalletNum(const int palletNum) {
	int pallet = palletNum;

	if (isPalletNumValid(palletNum) == false) {
		pallet = TTF_PALLET_NUM_DEFAULT;
	}
	status.unitCurrPalletNum.store(pallet);
	return;
}

int TwinTrayFeederUnitDataHandle::getCurrPalletNum() {
	int palletNum = status.unitCurrPalletNum.load();
	return palletNum;
}

void TwinTrayFeederUnitDataHandle::setLastOrderPalletNum(const int palletNum) {
	int pallet = palletNum;

	if (isPalletNumValid(palletNum) == false) {
		pallet = TTF_PALLET_NUM_DEFAULT;
	}
	status.unitLastOrderPalletNum.store(pallet);
	return;
}

int TwinTrayFeederUnitDataHandle::getLastOrderPalletNum() {
	int palletNum = status.unitLastOrderPalletNum.load();
	return palletNum;
}

void TwinTrayFeederUnitDataHandle::setNewTTFMessage(const TTFRunMessage cmd) {
	TRACE(_T("[PWR][NEW TTF] %s setNewTTFMessage Action:%d Pallet:%d Id:%d"), getTTFName(), cmd.action, cmd.palletNum, cmd.commandID);
	runData.newMessage.store(cmd);
	return;
}

TTFRunMessage TwinTrayFeederUnitDataHandle::getNewTTFMessage() {
	TTFRunMessage cmd = runData.newMessage.load();
	return cmd;
}

void TwinTrayFeederUnitDataHandle::setCompleteTTFMessage(const TTFRunMessage cmd) {
	TRACE(_T("[PWR][NEW TTF] %s setCompleteTTFMessage Action:%d Pallet:%d Id:%d"), getTTFName(), cmd.action, cmd.palletNum, cmd.commandID);

	runData.completeMessage.store(cmd);
	return;
}

TTFRunMessage TwinTrayFeederUnitDataHandle::getCompleteTTFMessage() {
	TTFRunMessage cmd = runData.completeMessage.load();
	return cmd;
}

void TwinTrayFeederUnitDataHandle::setRunStep(TTFUnitStep step) {
	runData.runStep.store(step);
	return;
}

TTFUnitStep TwinTrayFeederUnitDataHandle::getRunStep() {
	TTFUnitStep step = runData.runStep.load();
	return step;
}

void TwinTrayFeederUnitDataHandle::setTaskId(const long id) {
	runData.showThreadId = id;
	return;
}

long TwinTrayFeederUnitDataHandle::getTaskId() {
	long id = runData.showThreadId;
	return id;
}

unsigned long TwinTrayFeederUnitDataHandle::getCommandId() {
	unsigned long tumCmdId = runData.commandIdSalt.load();

	tumCmdId++;
	if (tumCmdId > 999999999) {
		tumCmdId = 0;
	}
	runData.commandIdSalt.store(tumCmdId);
	return tumCmdId;
}

void TwinTrayFeederUnitDataHandle::requestTTFRefillAction() {
	TTFRunMessage msg;

	msg.action = UnitAction::REFILL_RUN_INREALRUN;
	msg.commandID = getCommandId();

	setNewTTFMessage(msg);
	return;
}

TTFRunMessage TwinTrayFeederUnitDataHandle::requestTTFPallet(const long feederNum, const long palletNum) {
	TTFRunMessage msg;
	
	msg.action = UnitAction::PALLET_OUT;
	msg.feederNum = feederNum;
	msg.palletNum = palletNum;
	msg.commandID = getCommandId();

	setNewTTFMessage(msg);
	return msg;
}

bool TwinTrayFeederUnitDataHandle::checkTTFComplete(TTFRunMessage msg) {
	TTFRunMessage currComplete = getCompleteTTFMessage();

	if (msg.action != currComplete.action) {
		return false;
	}
	if (msg.palletNum != currComplete.palletNum) {
		return false;
	}
	if (msg.commandID != currComplete.commandID) {
		return false;
	}
	return true;
}

void TwinTrayFeederUnitDataHandle::setRealRunRefillStartSign(const bool start) {
	runData.unitRealRunRefillActionStartSign.store(start);
	return;
}

bool TwinTrayFeederUnitDataHandle::getRealRunRefillStartSign() {
	bool result = runData.unitRealRunRefillActionStartSign.load();
	return result;
}

bool TwinTrayFeederUnitDataHandle::isPalletNumValid(const int palletNum) {
	bool result = true;

	if (palletNum < TTF_PALLET_NUM_MIN || palletNum > TTF_PALLET_NUM_MAX) {
		result = false;
	}
	return result;
}
