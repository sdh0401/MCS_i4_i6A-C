#include "pch.h"
#include "SingleTrayFeederDB.h"
#include "Trace.h"
#include "tinyxml2.h"
#include <filesystem>
#include <array>
#include "sqlite3.h"
#include "CSqlite3File.h"
#include "STFMagazine.h"
#include <fstream>
#include "SingleTrayFeeder.h"
#include "CPowerCalibrationData.h"
#include <typeinfo>
#include "CTokenizer.h"
#include "AxisInformation.h"

#define CLASSNAME                           SingleTrayFeederDB
#define TRACE_CLASS_AND_METHOD              TRACE("[PWR] %s::%s", typeid(CLASSNAME).name(), __func__)
#define TRACE_CLASS_AND_METHOD_AND_THIS_    TRACE("[PWR] %s::%s -> %s", typeid(CLASSNAME).name(), __func__, 

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeederDB::UpdateDB() {
	if (gcPowerCalibrationData == NULL) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"gcPowerCalibrationData is NULL..");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeederDB UpdateDB."));
		return false;
	}

	const std::deque<double> setValues = {
		gcPowerCalibrationData->GetSTFYEndPos(),
		gcPowerCalibrationData->GetSTFYMagazinePos(),
		gcPowerCalibrationData->GetSTFUpperZRefillPos(),
		gcPowerCalibrationData->GetSTFUpperZTopPalletWorkPos(),
		gcPowerCalibrationData->GetSTFLowerZRefillPos(),
		gcPowerCalibrationData->GetSTFLowerZTopPalletWorkPos(),//6개.

		gcPowerCalibrationData->GetSTFPalletOffset(0),
		gcPowerCalibrationData->GetSTFPalletOffset(1),
		gcPowerCalibrationData->GetSTFPalletOffset(2),
		gcPowerCalibrationData->GetSTFPalletOffset(3),
		gcPowerCalibrationData->GetSTFPalletOffset(4),
		gcPowerCalibrationData->GetSTFPalletOffset(5),
		gcPowerCalibrationData->GetSTFPalletOffset(6),
		gcPowerCalibrationData->GetSTFPalletOffset(7),
		gcPowerCalibrationData->GetSTFPalletOffset(8),
		gcPowerCalibrationData->GetSTFPalletOffset(9),
		gcPowerCalibrationData->GetSTFPalletOffset(10),
		gcPowerCalibrationData->GetSTFPalletOffset(11),
		gcPowerCalibrationData->GetSTFPalletOffset(12),
		gcPowerCalibrationData->GetSTFPalletOffset(13),
		gcPowerCalibrationData->GetSTFPalletOffset(14),
		gcPowerCalibrationData->GetSTFPalletOffset(15),
		gcPowerCalibrationData->GetSTFPalletOffset(16),
		gcPowerCalibrationData->GetSTFPalletOffset(17),
		gcPowerCalibrationData->GetSTFPalletOffset(18),
		gcPowerCalibrationData->GetSTFPalletOffset(19),
		gcPowerCalibrationData->GetSTFPalletOffset(20),
		gcPowerCalibrationData->GetSTFPalletOffset(21),
		gcPowerCalibrationData->GetSTFPalletOffset(22),
		gcPowerCalibrationData->GetSTFPalletOffset(23),
		gcPowerCalibrationData->GetSTFPalletOffset(24),
		gcPowerCalibrationData->GetSTFPalletOffset(25),
		gcPowerCalibrationData->GetSTFPalletOffset(26),
		gcPowerCalibrationData->GetSTFPalletOffset(27),
		gcPowerCalibrationData->GetSTFPalletOffset(28),
		gcPowerCalibrationData->GetSTFPalletOffset(29),
		gcPowerCalibrationData->GetSTFPalletOffset(30),
		gcPowerCalibrationData->GetSTFPalletOffset(31),
		gcPowerCalibrationData->GetSTFPalletOffset(32),
		gcPowerCalibrationData->GetSTFPalletOffset(33),
		gcPowerCalibrationData->GetSTFPalletOffset(34),
		gcPowerCalibrationData->GetSTFPalletOffset(35),
		gcPowerCalibrationData->GetSTFPalletOffset(36),
		gcPowerCalibrationData->GetSTFPalletOffset(37),
		gcPowerCalibrationData->GetSTFPalletOffset(38),
		gcPowerCalibrationData->GetSTFPalletOffset(39),//46개

		gcPowerCalibrationData->GetSTFYTorqueLimit(),
		gcPowerCalibrationData->GetSTFZTorqueLimit(),//48개

		gcPowerCalibrationData->GetSTFUpperZBottomPalletWorkPos(),
		gcPowerCalibrationData->GetSTFLowerZBottomPalletWorkPos(),
		gcPowerCalibrationData->GetSTFUpperZUse2PointTeach(),
		gcPowerCalibrationData->GetSTFLowerZUse2PointTeach(),//52
	};

	const std::deque<const char*> tupleIDs = {
		y_transfer_end_position,
		y_transfer_magazine_position,
		z_upper_refill_position,
		z_upper_top_pallet_work_position,
		z_lower_refill_position,
		z_lower_top_pallet_work_position,//6개.

		"pallet_offset_01",
		"pallet_offset_02",
		"pallet_offset_03",
		"pallet_offset_04",
		"pallet_offset_05",
		"pallet_offset_06",
		"pallet_offset_07",
		"pallet_offset_08",
		"pallet_offset_09",
		"pallet_offset_10",
		"pallet_offset_11",
		"pallet_offset_12",
		"pallet_offset_13",
		"pallet_offset_14",
		"pallet_offset_15",
		"pallet_offset_16",
		"pallet_offset_17",
		"pallet_offset_18",
		"pallet_offset_19",
		"pallet_offset_20",
		"pallet_offset_21",
		"pallet_offset_22",
		"pallet_offset_23",
		"pallet_offset_24",
		"pallet_offset_25",
		"pallet_offset_26",
		"pallet_offset_27",
		"pallet_offset_28",
		"pallet_offset_29",
		"pallet_offset_30",
		"pallet_offset_31",
		"pallet_offset_32",
		"pallet_offset_33",
		"pallet_offset_34",
		"pallet_offset_35",
		"pallet_offset_36",
		"pallet_offset_37",
		"pallet_offset_38",
		"pallet_offset_39",
		"pallet_offset_40",//46

		y_torque_limit,
		z_torque_limit,//48

		z_upper_bottom_pallet_work_position,
		z_lower_bottom_pallet_work_position,
		z_upper_use_2point_teach,
		z_lower_use_2point_teach,//52
	};

	if (setValues.size() != tupleIDs.size() || setValues.size() != DB_ROW_COUNT) {
		SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeederDB UpdateDB."));
		return false;
	}

	CString failMessage = CString();
	const CString currentDateTime = getCurrentDateTime();

	bool result;
	sqlite3* db = OpenDB(CString(db_file_path), &result);
	if (result == false) {
		failMessage.Format(L"OpenDB failed.");
		goto DB_ACTION_FAILED;
	}

	BeginTransaction(db);
	for (int i = 0; i < setValues.size(); i++) {
		CString resultMessage = CString();
		double oldValue = DBL_MIN;
		if (SearchValue(*db, db_table, db_id_column, tupleIDs.at(i), db_value_column, oldValue) == false) {
			failMessage.Format(L"SearchValue (oldValue) failed.");
			goto DB_ACTION_FAILED;
		}

		CString oldLastUpdate = CString();
		if (SearchValue(*db, db_table, db_id_column, tupleIDs.at(i), db_last_update_column, oldLastUpdate) == false) {
			failMessage.Format(L"SearchValue (oldLastUpdate) failed.");
			goto DB_ACTION_FAILED;
		}

		//다르면 업데이트 하기.
		if (oldValue != setValues.at(i) && SqlupdateValue(db, CString(db_table), CString(db_value_column), (setValues.at(i) == DBL_MIN) ? CString(DBL_MIN_in_string) : ToStringDouble(setValues.at(i)), CString(db_id_column), CString(tupleIDs.at(i))) != SQLITE_OK) {
			failMessage.Format(L"SqlupdateValue (value) failed.");
			goto DB_ACTION_FAILED;
		}

		//업데이트 할 때 업데이트시간도 갱신
		if (oldValue != setValues.at(i) && SqlupdateValue(db, CString(db_table), CString(db_last_update_column), currentDateTime, CString(db_id_column), CString(tupleIDs.at(i))) != SQLITE_OK) {
			failMessage.Format(L"SqlupdateValue (currentDateTime) failed.");
			goto DB_ACTION_FAILED;
		}

		//업데이트 했다고 알려주기 (로그 출력)
		if (oldValue != setValues.at(i)) {
			resultMessage.Format(L"updated from %s(%s) -> %s(%s).", (oldValue == DBL_MIN) ? L"DBL_MIN" : ToStringDouble(oldValue), (LPCTSTR)oldLastUpdate, (setValues.at(i) == DBL_MIN) ? L"DBL_MIN" : (LPCTSTR)ToStringDouble(setValues.at(i)), (LPCTSTR)currentDateTime);
			TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)resultMessage);
		}

	}
	EndTransaction(db);
	sqlite3_close(db);
	printDBData();

	bool DBL_MIN_found = false;
	for (size_t i = 0; i < setValues.size(); i++) {
		if (i < DB_ROW_COUNT - 4 && setValues.at(i) == DBL_MIN)//뒤에 4개는 (BOTTOM_PALLET_WORK_POS, 2PointTeachUse) runnable에 영향 없어야 해.
		{
			DBL_MIN_found = true;
			break;
		}
	}
	if (DBL_MIN_found == false) {
		setRunnable(true);
		TRACE_CLASS_AND_METHOD_AND_THIS_"returns true.");
		return true;
	}

	if (setValues.at(0) != DBL_MIN && setValues.at(1) != DBL_MIN) {
		if (getYRunnable() == false) {
			setYRunnable(true);
		}
	}
	else {
		if (getYRunnable() == true) {
			setYRunnable(false);
		}
	}
	if (setValues.at(2) != DBL_MIN && setValues.at(3) != DBL_MIN) {
		if (getUpperZRunnable() == false) {
			setUpperZRunnable(true);
		}
	}
	else {
		if (getUpperZRunnable() == true) {
			setUpperZRunnable(false);
		}
	}
	if (setValues.at(4) != DBL_MIN && setValues.at(5) != DBL_MIN) {
		if (getLowerZRunnable() == false) {
			setLowerZRunnable(true);
		}
	}
	else {
		if (getLowerZRunnable() == true) {
			setLowerZRunnable(false);
		}
	}
	TRACE_CLASS_AND_METHOD_AND_THIS_"returns true.");
	return true;

DB_ACTION_FAILED:
	TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)failMessage);
	SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeederDB UpdateDB."));
	EndTransaction(db);
	sqlite3_close(db);
	return false;
}

bool SingleTrayFeederDB::LoadFromTable() {
	if (gcPowerCalibrationData == NULL) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"gcPowerCalibrationData is NULL.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_STATUS, _T("SingleTrayFeederDB LoadFromTable."));
		return false;
	}

	if (isDBValid() == false) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"isDBValid is false.. returns false.");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeederDB LoadFromTable."));
		return false;
	}

	bool result;
	sqlite3* db = OpenDB(CString(db_file_path), &result);

	const std::deque<const char*> tupleIDs = {
		y_transfer_end_position,//1
		y_transfer_magazine_position,
		z_upper_refill_position,
		z_upper_top_pallet_work_position,
		z_lower_refill_position,//5
		z_lower_top_pallet_work_position,//6

		"pallet_offset_01",
		"pallet_offset_02",
		"pallet_offset_03",
		"pallet_offset_04",
		"pallet_offset_05",
		"pallet_offset_06",
		"pallet_offset_07",
		"pallet_offset_08",
		"pallet_offset_09",
		"pallet_offset_10",
		"pallet_offset_11",
		"pallet_offset_12",
		"pallet_offset_13",
		"pallet_offset_14",
		"pallet_offset_15",
		"pallet_offset_16",
		"pallet_offset_17",
		"pallet_offset_18",
		"pallet_offset_19",
		"pallet_offset_20",
		"pallet_offset_21",
		"pallet_offset_22",
		"pallet_offset_23",
		"pallet_offset_24",
		"pallet_offset_25",
		"pallet_offset_26",
		"pallet_offset_27",
		"pallet_offset_28",
		"pallet_offset_29",
		"pallet_offset_30",
		"pallet_offset_31",
		"pallet_offset_32",
		"pallet_offset_33",
		"pallet_offset_34",
		"pallet_offset_35",
		"pallet_offset_36",
		"pallet_offset_37",
		"pallet_offset_38",
		"pallet_offset_39",
		"pallet_offset_40",//46

		y_torque_limit,
		z_torque_limit,//48

		z_upper_bottom_pallet_work_position,
		z_lower_bottom_pallet_work_position,
		z_upper_use_2point_teach,
		z_lower_use_2point_teach,//52
	};

	//DBL_MIN 으로 초기화되는 행이 있을 경우 runnable 조건에 영향이 있을 수 있다. 이 함수 맨 아래 확인.
	std::deque<double> loadValues = {
		DBL_MIN,//1
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,//6

		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,//
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,//16
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,//
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,//26
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,//
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,//36
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,//
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,//46

		DBL_MIN,
		DBL_MIN,//48

		DBL_MIN,
		DBL_MIN,
		DBL_MIN,
		DBL_MIN,//52
	};

	if (tupleIDs.size() != loadValues.size() || tupleIDs.size() != DB_ROW_COUNT)//human error 방지
	{
		CString temp;
		temp.Format(L"deque size is wrong (must be %d).", DB_ROW_COUNT);
		TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
		SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeederDB LoadFromTable."));
		sqlite3_close(db);
		return false;
	}

	for (size_t i = 0; i < tupleIDs.size(); i++)//i = 0, 1, .., DB_ROW_COUNT - 1
	{
		double searchResult = DBL_MIN;
		SearchValue(*db, db_table, db_id_column, tupleIDs.at(i), db_value_column, searchResult);
		loadValues.at(i) = searchResult;
	}

	gcPowerCalibrationData->SetSTFYEndPos(loadValues.at(0));
	gcPowerCalibrationData->SetSTFYMagazinePos(loadValues.at(1));
	gcPowerCalibrationData->SetSTFUpperZRefillPos(loadValues.at(2));
	gcPowerCalibrationData->SetSTFUpperZTopPalletWorkPos(loadValues.at(3));
	gcPowerCalibrationData->SetSTFLowerZRefillPos(loadValues.at(4));
	gcPowerCalibrationData->SetSTFLowerZTopPalletWorkPos(loadValues.at(5));

	for (int i = 6; i < tupleIDs.size() - 6; i++)//i = 6, 7, .., DB_ROW_COUNT - 6
	{
		const int j = i - 6;//j = 0, 1, ..
		if (gcPowerCalibrationData->SetSTFPalletOffset(j, loadValues.at(i)) == false) {
			TRACE_CLASS_AND_METHOD_AND_THIS_"gcPowerCalibrationData->SetSTFPalletOffset(j, loadValues.at(i)) == false.");
			SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeederDB LoadFromTable."));
			sqlite3_close(db);
			return false;
		}
	}

	gcPowerCalibrationData->SetSTFYTorqueLimit(loadValues.at(46));//46
	gcPowerCalibrationData->SetSTFZTorqueLimit(loadValues.at(47));//47

	gcPowerCalibrationData->SetSTFUpperZBottomPalletWorkPos(loadValues.at(48));
	gcPowerCalibrationData->SetSTFLowerZBottomPalletWorkPos(loadValues.at(49));
	gcPowerCalibrationData->SetSTFUpperZUse2PointTeach(loadValues.at(50));
	gcPowerCalibrationData->SetSTFLowerZUse2PointTeach(loadValues.at(51));//51

	printDBData();

	bool DBL_MIN_found = false;
	for (size_t i = 0; i < loadValues.size(); i++) {
		if (i < (DB_ROW_COUNT - 4) && loadValues.at(i) == DBL_MIN) {
			DBL_MIN_found = true;
			break;
		}
	}
	if (DBL_MIN_found == true) {
		setRunnable(false);
	}
	else {
		setRunnable(true);
	}

	if (getRunnable() == true) {
		sqlite3_close(db);
		return true;
	}

	if (loadValues.at(0) != DBL_MIN && loadValues.at(1) != DBL_MIN) {
		setYRunnable(true);
	}
	else {
		setYRunnable(false);
	}
	if (loadValues.at(2) != DBL_MIN && loadValues.at(3) != DBL_MIN) {
		setUpperZRunnable(true);
	}
	else {
		setUpperZRunnable(false);
	}
	if (loadValues.at(4) != DBL_MIN && loadValues.at(5) != DBL_MIN) {
		setLowerZRunnable(true);
	}
	else {
		setLowerZRunnable(false);
	}

	sqlite3_close(db);
	return true;
}

bool SingleTrayFeederDB::InitialTable() {
	sqlite3* db = nullptr;
	bool result = false;
	//없으면 실패. CalibrationData.db 니까..있긴 할건데..
	db = OpenDB(CString(db_file_path), &result);
	if (result == false) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"OpenDB failed..");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeederDB InitialTable."));
		sqlite3_close(db);
		return false;
	}

	//check table exist
	bool tableExist = false;
	if (CheckTableExist(db, CString(db_table), &tableExist) == false) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"table exist check not okay..");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeederDB InitialTable."));
		sqlite3_close(db);
		return false;
	}

	if (tableExist == true) {
		if (fillTable() == false) {
			SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeederDB InitialTable."));
			return false;
		}
		if (isDBValid() == true)//initial을 위한 작업할 게 없다. 이미 유효한 db를 가지고 있으니까
		{
			//바로 리턴 가능.
			TRACE_CLASS_AND_METHOD_AND_THIS_"returns true.");
			sqlite3_close(db);
			return true;
		}
		else//테이블은 있는데 불완전한 테이블이 있을 때. (이런 경우 거의 없지만.. 0.0001%) -> 이제 위에서 filltable 했기 때문에 걸릴 일 없다.
		{
			//백업 후 테이블 지우고 다시 테이블 생성하고 리턴 가능.
			{//백업하기.
				std::ifstream src(db_file_path, std::ios::binary);
				std::ofstream dst(db_backup_file_path, std::ios::binary);
				dst << src.rdbuf();
			}
			const int dropTableResult = sqlite3_exec(db, sql_drop_table, 0, 0, NULL);//테이블 자체를 지우기.
			if (dropTableResult != SQLITE_OK) {
				TRACE_CLASS_AND_METHOD_AND_THIS_"drop table failed..");//
				SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeederDB InitialTable."));
				sqlite3_close(db);
				return false;
			}
		}
	}
	//여기서부터는 테이블이 없다. 처음부터 만들면 돼.
	const int createTableResult = sqlite3_exec(db, sql_create_table, 0, 0, NULL);//테이블 자체를 새로 만들기.
	if (createTableResult != SQLITE_OK) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"create table failed..");//
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeederDB InitialTable."));
		sqlite3_close(db);
		return false;
	}

	BeginTransaction(db);

	const std::deque<const char*> sqlStrings = {
		sql_y_transfer_end_position,//1
		sql_y_transfer_magazine_position,
		sql_z_upper_refill_position,
		sql_z_upper_top_pallet_work_position,
		sql_z_lower_refill_position,//5
		sql_z_lower_top_pallet_work_position,//6
		sql_y_torque_limit,
		sql_z_torque_limit,//
		sql_z_upper_bottom_pallet_work_position,
		sql_z_lower_bottom_pallet_work_position,//
		sql_z_upper_use_2point_teach,
		sql_z_lower_use_2point_teach,//12
	};

	const std::deque<const char*> sqlPalletOffsetNumbersStrings = {
		"01",
		"02",
		"03",
		"04",
		"05",
		"06",
		"07",
		"08",
		"09",
		"10",
		"11",
		"12",
		"13",
		"14",
		"15",
		"16",
		"17",
		"18",
		"19",
		"20",
		"21",
		"22",
		"23",
		"24",
		"25",
		"26",
		"27",
		"28",
		"29",
		"30",
		"31",
		"32",
		"33",
		"34",
		"35",
		"36",
		"37",
		"38",
		"39",
		"40",
	};

	if ((sqlStrings.size() + sqlPalletOffsetNumbersStrings.size()) != DB_ROW_COUNT)//human error 방지
	{
		TRACE_CLASS_AND_METHOD_AND_THIS_"DB_ROW_COUNT not match..");
		SendAlarm(ERR_TRAY_FEEDER_INVALID_DATABASE, _T("SingleTrayFeederDB InitialTable."));
		EndTransaction(db);
		sqlite3_close(db);
		return false;
	}

	for (size_t i = 0; i < sqlStrings.size(); i++) {
		const std::string sqlStr = std::string(sql_insert_into) + std::string(sqlStrings.at(i));
		const int sqlite3ExecResult = sqlite3_exec(db, sqlStr.c_str(), 0, 0, NULL);
		if (sqlite3ExecResult != SQLITE_OK) {
			TRACE_CLASS_AND_METHOD_AND_THIS_"create row result is not SQLITE_OK..");
			SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeederDB InitialTable."));
			EndTransaction(db);
			sqlite3_close(db);
			return false;
		}
	}

	for (size_t i = 0; i < sqlPalletOffsetNumbersStrings.size(); i++) {
		const std::string sqlStr = std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string(sqlPalletOffsetNumbersStrings.at(i)) + std::string(sql_pallet_offset_tail);
		const int sqlite3ExecResult = sqlite3_exec(db, sqlStr.c_str(), 0, 0, NULL);
		if (sqlite3ExecResult != SQLITE_OK) {
			TRACE_CLASS_AND_METHOD_AND_THIS_"create row result is not SQLITE_OK..");
			SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeederDB InitialTable."));
			EndTransaction(db);
			sqlite3_close(db);
			return false;
		}
	}

	EndTransaction(db);

	sqlite3_close(db);

	if (isDBValid() == false) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"isDBValid == false after InitialTable. human error. ■");
		SendAlarm(ERR_TRAY_FEEDER_BAD_REQUEST, _T("SingleTrayFeederDB InitialTable."));
		return false;
	}

	TRACE_CLASS_AND_METHOD_AND_THIS_"returns true.");
	return true;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeederDB::isDBValid(bool& columnExist)//false 리턴할때는 runnable도 false로 바꿔야한다? 글쎄
{
	columnExist = false;
	//how?
	bool result = false;

	sqlite3* db = OpenDB(CString(db_file_path), &result);

	if (result == false) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"file doesn't exist. returns false.");
		sqlite3_close(db);
		return false;
	}

	//check table exist
	bool tableExist = false;
	if (CheckTableExist(db, CString(db_table), &tableExist) == false) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"table exist check not okay..");
		sqlite3_close(db);
		return false;
	}

	//TRACE_CLASS_AND_METHOD_AND_THIS_"file exists.");

	if (
		CheckColumnExist(db, CString(db_table), CString(db_id_column)) == false
		||
		CheckColumnExist(db, CString(db_table), CString(db_value_column)) == false
		||
		CheckColumnExist(db, CString(db_table), CString(db_last_update_column)) == false
		) {
		columnExist = false;
		TRACE_CLASS_AND_METHOD_AND_THIS_"column doesn't exist. returns false.");
		sqlite3_close(db);
		return false;
	}

	columnExist = true;
	BeginTransaction(db);

	const std::deque<const char*> conditionValues = {
		y_transfer_end_position,//1
		y_transfer_magazine_position,
		z_upper_refill_position,
		z_upper_top_pallet_work_position,
		z_lower_refill_position,//5
		z_lower_top_pallet_work_position,//6

		y_torque_limit,
		z_torque_limit,

		z_upper_bottom_pallet_work_position,
		z_lower_bottom_pallet_work_position,
		z_upper_use_2point_teach,
		z_lower_use_2point_teach,//12
	};

	const std::deque<const char*> sqlPalletOffsetNumbersStrings = {
		"pallet_offset_01",
		"pallet_offset_02",
		"pallet_offset_03",
		"pallet_offset_04",
		"pallet_offset_05",
		"pallet_offset_06",
		"pallet_offset_07",
		"pallet_offset_08",
		"pallet_offset_09",
		"pallet_offset_10",
		"pallet_offset_11",
		"pallet_offset_12",
		"pallet_offset_13",
		"pallet_offset_14",
		"pallet_offset_15",
		"pallet_offset_16",
		"pallet_offset_17",
		"pallet_offset_18",
		"pallet_offset_19",
		"pallet_offset_20",
		"pallet_offset_21",
		"pallet_offset_22",
		"pallet_offset_23",
		"pallet_offset_24",
		"pallet_offset_25",
		"pallet_offset_26",
		"pallet_offset_27",
		"pallet_offset_28",
		"pallet_offset_29",
		"pallet_offset_30",
		"pallet_offset_31",
		"pallet_offset_32",
		"pallet_offset_33",
		"pallet_offset_34",
		"pallet_offset_35",
		"pallet_offset_36",
		"pallet_offset_37",
		"pallet_offset_38",
		"pallet_offset_39",
		"pallet_offset_40",
	};

	if (conditionValues.size() + sqlPalletOffsetNumbersStrings.size() != DB_ROW_COUNT) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"deque size is wrong. human error..");
		EndTransaction(db);
		sqlite3_close(db);
		return false;
	}

	std::deque<double> searchResults = std::deque<double>();

	for (size_t i = 0; i < conditionValues.size(); i++) {
		double searchResult;
		if (SearchValue(*db, db_table, db_id_column, conditionValues.at(i), db_value_column, searchResult) == true) {
			searchResults.push_back(searchResult);
		}
		else {
			break;
		}
	}

	if (searchResults.size() != conditionValues.size()) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"searchValue failed. returns false.");
		EndTransaction(db);
		sqlite3_close(db);
		return false;
	}

	for (size_t i = 0; i < sqlPalletOffsetNumbersStrings.size(); i++) {
		double searchResult;
		if (SearchValue(*db, db_table, db_id_column, sqlPalletOffsetNumbersStrings.at(i), db_value_column, searchResult) == true) {
			searchResults.push_back(searchResult);
		}
		else {
			break;
		}
	}

	if (searchResults.size() != DB_ROW_COUNT) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"searchValue failed (pallet offset). returns false.");
		EndTransaction(db);
		sqlite3_close(db);
		return false;
	}

	EndTransaction(db);
	sqlite3_close(db);
	TRACE_CLASS_AND_METHOD_AND_THIS_"returns true.");
	return true;
}

bool SingleTrayFeederDB::isDBValid() {
	bool columnExist;
	return isDBValid(columnExist);
}

bool SingleTrayFeederDB::fillTable() {
	bool result = false;
	sqlite3* db = OpenDB(CString(db_file_path), &result);

	if (result == false) {
		TRACE_CLASS_AND_METHOD_AND_THIS_"openDB result is false. returns false.");
		sqlite3_close(db);
		return false;
	}

	int rc = INT_MAX;
	const char* sql = "SELECT * FROM SingleTrayFeederConfig";
	char** results;
	char* error;
	int row = INT_MAX;
	int column = INT_MAX;
	rc = sqlite3_get_table(db, sql, &results, &row, &column, &error);

	CString temp;
	temp.Format(L"rc : %d, row : %d, column : %d", rc, row, column);
	//TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);

	for (int i = 0; i < row; i++) {
		for (int j = 0; j < column; j++) {
			if (j != 0) {
				continue;
			}
			const char* data = &results[i][j];
			CString temp1;
			temp1.Format(L"data : %s", (LPCTSTR)CString(data));
			//TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp1);
		}
	}

	if (column != DB_COLUMN_COUNT) {
		temp.Format(L"column count is not DB_COLUMN_COUNT(%d)! returns false.", DB_COLUMN_COUNT);
		TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
		sqlite3_free_table(results);
		sqlite3_close(db);
		return false;
	}
	//반드시 id 열이 맨 왼쪽 이라고 가정하고 코드 작성함. 옆에 있어도 찾을 방법 있긴 한데 귀찮아서 일단 생략.

	const std::deque<const char*> tupleIDs = {
		y_transfer_end_position,//1
		y_transfer_magazine_position,
		z_upper_refill_position,
		z_upper_top_pallet_work_position,
		z_lower_refill_position,//5
		z_lower_top_pallet_work_position,//6

		"pallet_offset_01",
		"pallet_offset_02",
		"pallet_offset_03",
		"pallet_offset_04",
		"pallet_offset_05",
		"pallet_offset_06",
		"pallet_offset_07",
		"pallet_offset_08",
		"pallet_offset_09",
		"pallet_offset_10",
		"pallet_offset_11",
		"pallet_offset_12",
		"pallet_offset_13",
		"pallet_offset_14",
		"pallet_offset_15",
		"pallet_offset_16",
		"pallet_offset_17",
		"pallet_offset_18",
		"pallet_offset_19",
		"pallet_offset_20",
		"pallet_offset_21",
		"pallet_offset_22",
		"pallet_offset_23",
		"pallet_offset_24",
		"pallet_offset_25",
		"pallet_offset_26",
		"pallet_offset_27",
		"pallet_offset_28",
		"pallet_offset_29",
		"pallet_offset_30",
		"pallet_offset_31",
		"pallet_offset_32",
		"pallet_offset_33",
		"pallet_offset_34",
		"pallet_offset_35",
		"pallet_offset_36",
		"pallet_offset_37",
		"pallet_offset_38",
		"pallet_offset_39",
		"pallet_offset_40",//46

		y_torque_limit,
		z_torque_limit,//48

		z_upper_bottom_pallet_work_position,
		z_lower_bottom_pallet_work_position,
		z_upper_use_2point_teach,
		z_lower_use_2point_teach,//52
	};

	const std::deque<std::string> sqlStrings = {
		std::string(sql_insert_into) + std::string(sql_y_transfer_end_position),
		std::string(sql_insert_into) + std::string(sql_y_transfer_magazine_position),
		std::string(sql_insert_into) + std::string(sql_z_upper_refill_position),
		std::string(sql_insert_into) + std::string(sql_z_upper_top_pallet_work_position),
		std::string(sql_insert_into) + std::string(sql_z_lower_refill_position),
		std::string(sql_insert_into) + std::string(sql_z_lower_top_pallet_work_position),//6

		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("01") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("02") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("03") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("04") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("05") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("06") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("07") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("08") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("09") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("10") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("11") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("12") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("13") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("14") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("15") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("16") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("17") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("18") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("19") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("20") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("21") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("22") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("23") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("24") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("25") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("26") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("27") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("28") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("29") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("30") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("31") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("32") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("33") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("34") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("35") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("36") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("37") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("38") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("39") + std::string(sql_pallet_offset_tail),
		std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("40") + std::string(sql_pallet_offset_tail),//46

		std::string(sql_insert_into) + std::string(sql_y_torque_limit),
		std::string(sql_insert_into) + std::string(sql_z_torque_limit),//48

		std::string(sql_insert_into) + std::string(sql_z_upper_bottom_pallet_work_position),//49
		std::string(sql_insert_into) + std::string(sql_z_lower_bottom_pallet_work_position),//50
		std::string(sql_insert_into) + std::string(sql_z_upper_use_2point_teach),//51
		std::string(sql_insert_into) + std::string(sql_z_lower_use_2point_teach),//52
	};

	//찾았으면 그 인덱스의 bool 값을 true로 바꿀용도.
	std::deque<bool> findList = {
		false, false, false, false, false, false, false, false, false, false,   //10
		false, false, false, false, false, false, false, false, false, false,   //20
		false, false, false, false, false, false, false, false, false, false,   //30
		false, false, false, false, false, false, false, false, false, false,   //40
		false, false, false, false, false, false, false, false, //48
		false, false, false, false, //52
	};

	if (tupleIDs.size() != DB_ROW_COUNT || sqlStrings.size() != DB_ROW_COUNT || findList.size() != DB_ROW_COUNT) {
		temp.Format(L"deque size is not DB_ROW_COUNT(%d).. returns false.", DB_ROW_COUNT);
		TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
		return false;
	}

	//첫줄은 column 이름 3개 알려주고, 아래에 쭉 한개씩 const char* 로 저장 가능하다. 개꿀.
	for (int i = 0; i < column; i++) {
		const char* data = &results[i][0];
		temp.Format(L"column : %s", (LPCTSTR)CString(data));
		//TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
	}

	for (int i = column; i < (row + 1) * column; i++)//처음 3개는 열이름이라서 넘어가야돼.
	{
		if (i % column != 0)//첫번째 열에 해당하는 id 만 보겠다는 뜻.
		{
			continue;
		}

		const char* data = &results[i][0];
		temp.Format(L"data : %s", (LPCTSTR)CString(data));
		//TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);

		for (size_t j = 0; j < tupleIDs.size(); j++)//튜플 전체 루프 돌려서 아이디 일치하는거 찾기.
		{
			if (CString(data).Compare((LPCTSTR)CString(tupleIDs.at(j))) == 0)//일치하면
			{
				findList.at(j) = true;//이 인덱스는 찾았다고 표시.
				temp.Format(L"%llu index on findList found!", j);
				//TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
				break;//브레이크
			}
			if (j == tupleIDs.size() - 1) {
				temp.Format(L"%s not found on db..", (LPCTSTR)CString(data));
				TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
			}
			//TRACE_CLASS_AND_METHOD_AND_THIS_"finding..");
		}
	}

	if (findList.size() != DB_ROW_COUNT)//휴먼에러 방지.
	{
		TRACE_CLASS_AND_METHOD_AND_THIS_"findList size is wrong.. returns false.");
		return false;
	}

	BeginTransaction(db);
	int fillCount = 0;
	for (int i = 0; i < DB_ROW_COUNT; i++) {
		if (findList.at(i) == false)//없었던 것 여기서 한번에 추가!
		{
			//일치 안했으면 행 추가해야함. 여기서.?
			temp.Format(L"trying this : %s", (LPCTSTR)CString(sqlStrings.at(i).c_str()));
			//TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);

			const int sqlite3ExecResult = sqlite3_exec(db, sqlStrings.at(i).c_str(), 0, 0, NULL);
			if (sqlite3ExecResult != SQLITE_OK) {
				temp.Format(L"create row result is not SQLITE_OK.. returns false. (%s)", (LPCTSTR)CString(sqlStrings.at(i).c_str()));
				TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
				temp.Format(L"fill count is %d", fillCount);
				TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
				EndTransaction(db);
				sqlite3_free_table(results);
				sqlite3_close(db);
				return false;
			}
			fillCount++;
		}
	}
	EndTransaction(db);

	sqlite3_free_table(results);
	sqlite3_close(db);

	temp.Format(L"fill count is %d", fillCount);
	TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
	return true;
}

void SingleTrayFeederDB::printDBData() {
	std::deque<const char*> tupleIDs = {
		y_transfer_end_position,
		y_transfer_magazine_position,
		z_upper_refill_position,
		z_upper_top_pallet_work_position,
		z_lower_refill_position,
		z_lower_top_pallet_work_position,

		"pallet_offset_01",
		"pallet_offset_02",
		"pallet_offset_03",
		"pallet_offset_04",
		"pallet_offset_05",
		"pallet_offset_06",
		"pallet_offset_07",
		"pallet_offset_08",
		"pallet_offset_09",
		"pallet_offset_10",
		"pallet_offset_11",
		"pallet_offset_12",
		"pallet_offset_13",
		"pallet_offset_14",
		"pallet_offset_15",
		"pallet_offset_16",
		"pallet_offset_17",
		"pallet_offset_18",
		"pallet_offset_19",
		"pallet_offset_20",
		"pallet_offset_21",
		"pallet_offset_22",
		"pallet_offset_23",
		"pallet_offset_24",
		"pallet_offset_25",
		"pallet_offset_26",
		"pallet_offset_27",
		"pallet_offset_28",
		"pallet_offset_29",
		"pallet_offset_30",
		"pallet_offset_31",
		"pallet_offset_32",
		"pallet_offset_33",
		"pallet_offset_34",
		"pallet_offset_35",
		"pallet_offset_36",
		"pallet_offset_37",
		"pallet_offset_38",
		"pallet_offset_39",
		"pallet_offset_40",//46

		y_torque_limit,
		z_torque_limit,//48

		z_upper_bottom_pallet_work_position,
		z_lower_bottom_pallet_work_position,
		z_upper_use_2point_teach,
		z_lower_use_2point_teach,//52
	};

	std::deque<double> tupleValues = {
		gcPowerCalibrationData->GetSTFYEndPos(),
		gcPowerCalibrationData->GetSTFYMagazinePos(),
		gcPowerCalibrationData->GetSTFUpperZRefillPos(),
		gcPowerCalibrationData->GetSTFUpperZTopPalletWorkPos(),
		gcPowerCalibrationData->GetSTFLowerZRefillPos(),
		gcPowerCalibrationData->GetSTFLowerZTopPalletWorkPos(),

		gcPowerCalibrationData->GetSTFPalletOffset(0),
		gcPowerCalibrationData->GetSTFPalletOffset(1),
		gcPowerCalibrationData->GetSTFPalletOffset(2),
		gcPowerCalibrationData->GetSTFPalletOffset(3),
		gcPowerCalibrationData->GetSTFPalletOffset(4),
		gcPowerCalibrationData->GetSTFPalletOffset(5),
		gcPowerCalibrationData->GetSTFPalletOffset(6),
		gcPowerCalibrationData->GetSTFPalletOffset(7),
		gcPowerCalibrationData->GetSTFPalletOffset(8),
		gcPowerCalibrationData->GetSTFPalletOffset(9),
		gcPowerCalibrationData->GetSTFPalletOffset(10),
		gcPowerCalibrationData->GetSTFPalletOffset(11),
		gcPowerCalibrationData->GetSTFPalletOffset(12),
		gcPowerCalibrationData->GetSTFPalletOffset(13),
		gcPowerCalibrationData->GetSTFPalletOffset(14),
		gcPowerCalibrationData->GetSTFPalletOffset(15),
		gcPowerCalibrationData->GetSTFPalletOffset(16),
		gcPowerCalibrationData->GetSTFPalletOffset(17),
		gcPowerCalibrationData->GetSTFPalletOffset(18),
		gcPowerCalibrationData->GetSTFPalletOffset(19),
		gcPowerCalibrationData->GetSTFPalletOffset(20),
		gcPowerCalibrationData->GetSTFPalletOffset(21),
		gcPowerCalibrationData->GetSTFPalletOffset(22),
		gcPowerCalibrationData->GetSTFPalletOffset(23),
		gcPowerCalibrationData->GetSTFPalletOffset(24),
		gcPowerCalibrationData->GetSTFPalletOffset(25),
		gcPowerCalibrationData->GetSTFPalletOffset(26),
		gcPowerCalibrationData->GetSTFPalletOffset(27),
		gcPowerCalibrationData->GetSTFPalletOffset(28),
		gcPowerCalibrationData->GetSTFPalletOffset(29),
		gcPowerCalibrationData->GetSTFPalletOffset(30),
		gcPowerCalibrationData->GetSTFPalletOffset(31),
		gcPowerCalibrationData->GetSTFPalletOffset(32),
		gcPowerCalibrationData->GetSTFPalletOffset(33),
		gcPowerCalibrationData->GetSTFPalletOffset(34),
		gcPowerCalibrationData->GetSTFPalletOffset(35),
		gcPowerCalibrationData->GetSTFPalletOffset(36),
		gcPowerCalibrationData->GetSTFPalletOffset(37),
		gcPowerCalibrationData->GetSTFPalletOffset(38),
		gcPowerCalibrationData->GetSTFPalletOffset(39),

		gcPowerCalibrationData->GetSTFYTorqueLimit(),
		gcPowerCalibrationData->GetSTFZTorqueLimit(),//48개

		gcPowerCalibrationData->GetSTFUpperZBottomPalletWorkPos(),
		gcPowerCalibrationData->GetSTFLowerZBottomPalletWorkPos(),
		gcPowerCalibrationData->GetSTFUpperZUse2PointTeach(),
		gcPowerCalibrationData->GetSTFLowerZUse2PointTeach(),
	};

	for (size_t i = 0; i < tupleIDs.size(); i++) {
		CString temp;
		temp.Format(L"%-*s : %*.*lf%s", 34, (LPCTSTR)CString(tupleIDs.at(i)), 13, 3, tupleValues.at(i), (tupleValues.at(i) == DBL_MIN) ? L"(=DBL_MIN)" : L"");
		TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
	}

	return;
}

//-------------------------------------------------------------------------------------------------------------

bool SingleTrayFeederDB::SearchValue(sqlite3& db, const char* searchTable, const char* conditionColumn, const char* conditionValue, const char* searchColumn) {
	double searchResult;
	return SearchValue(db, searchTable, conditionColumn, conditionValue, searchColumn, searchResult);
}

bool SingleTrayFeederDB::SearchValue(sqlite3& db, const char* searchTable, const char* conditionColumn, const char* conditionValue, const char* searchColumn, double& searchResult) {
	return SqlSearchValue(&db, CString(searchTable), CString(searchColumn), CString(conditionColumn), CString(conditionValue), &searchResult);

	//int rc = INT_MAX;
	//const char* sql = "SELECT * FROM table";
	//char** results;
	//char* error;
	//int row = INT_MAX;
	//int column = INT_MAX;

	//int rc = sqlite3_get_table(&db, sql, &results, &row, &column, &error);

	//CString temp;
	//temp.Format(L"rc : %d, row : %d, column : %d", rc, row, column);

	//sqlite3_free_table(results);

	//return true;
}

bool SingleTrayFeederDB::SearchValue(sqlite3& db, const char* searchTable, const char* conditionColumn, const char* conditionValue, const char* searchColumn, CString& searchResult) {
	return SqlSearchValue(&db, CString(searchTable), CString(searchColumn), CString(conditionColumn), CString(conditionValue), &searchResult);
}

//-------------------------------------------------------------------------------------------------------------

SingleTrayFeederDB& SingleTrayFeederDB::GetInstance() {
	static CLASSNAME pThis;
	return pThis;
}

//-------------------------------------------------------------------------------------------------------------

SingleTrayFeederDB::SingleTrayFeederDB()
	: isRunnable(false)
	, yRunnable(false)
	, upperZRunnable(false)
	, lowerZRunnable(false) {
	return;
}

SingleTrayFeederDB::~SingleTrayFeederDB() {
	return;
}

SingleTrayFeederDB& SingleTrayFeederDB::operator=(const SingleTrayFeederDB& ref) {
	TRACE_CLASS_AND_METHOD;
	return *this;
}

//-------------------------------------------------------------------------------------------------------------

CString SingleTrayFeederDB::getCurrentDateTime() {
	struct tm newTime;
	const time_t now = time(0);
	localtime_s(&newTime, &now);

	const int year = 1900 + newTime.tm_year;
	const int month = newTime.tm_mon + 1;
	const int date = newTime.tm_mday;
	const int hour = newTime.tm_hour;
	const int minute = newTime.tm_min;
	const int seconds = newTime.tm_sec;

	CString temp = CString();
	temp.Format(L"%04d%02d%02d_%02d%02d%02d", year, month, date, hour, minute, seconds);
	return temp;
}

//-------------------------------------------------------------------------------------------------------------

void SingleTrayFeederDB::setRunnable(const bool isRunnable) {
	CString temp = CString();
	temp.Format(L"is set to %s.", isRunnable ? L"true" : L"false");
	TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
	this->isRunnable = isRunnable;
	if (isRunnable == true) {
		if (getYRunnable() == false) {
			setYRunnable(true);
		}
		if (getUpperZRunnable() == false) {
			setUpperZRunnable(true);
		}
		if (getLowerZRunnable() == false) {
			setLowerZRunnable(true);
		}
	}
}

void SingleTrayFeederDB::setYRunnable(const bool yRunnable) {
	CString temp;
	temp.Format(L"%s", yRunnable ? L"true" : L"false");
	TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
	this->yRunnable = yRunnable;
	if (yRunnable == false && getRunnable() == true) {
		setRunnable(false);
	}
}

void SingleTrayFeederDB::setUpperZRunnable(const bool upperZRunnable) {
	CString temp;
	temp.Format(L"%s", upperZRunnable ? L"true" : L"false");
	TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
	this->upperZRunnable = upperZRunnable;
	if (upperZRunnable == false && getRunnable() == true) {
		setRunnable(false);
	}
}

void SingleTrayFeederDB::setLowerZRunnable(const bool lowerZRunnable) {
	CString temp;
	temp.Format(L"%s", lowerZRunnable ? L"true" : L"false");
	TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
	this->lowerZRunnable = lowerZRunnable;
	if (lowerZRunnable == false && getRunnable() == true) {
		setRunnable(false);
	}
}

bool SingleTrayFeederDB::getRunnable() const {
	return isRunnable;
}

bool SingleTrayFeederDB::getYRunnable() const {
	return yRunnable;
}

bool SingleTrayFeederDB::getUpperZRunnable() const {
	return upperZRunnable;
}

bool SingleTrayFeederDB::getLowerZRunnable() const {
	return lowerZRunnable;
}

bool SingleTrayFeederDB::getBothZRunnable() const {
	return getUpperZRunnable() && getLowerZRunnable();
}

//-------------------------------------------------------------------------------------------------------------

//bool SingleTrayFeederDB::getDB()
//{
//    bool result = false;
//    sqlite3* db = OpenDB(CString(db_file_path), &result);
//
//    if (result == false)
//    {
//        TRACE_CLASS_AND_METHOD_AND_THIS_"openDB result is false.");
//        sqlite3_close(db);
//        return false;
//    }
//
//    int rc = INT_MAX;
//    const char* sql = "SELECT * FROM SingleTrayFeederConfig";
//    char** results;
//    char* error;
//    int row = INT_MAX;
//    int column = INT_MAX;
//
//    rc = sqlite3_get_table(db, sql, &results, &row, &column, &error);
//
//    CString temp;
//    temp.Format(L"rc : %d, row : %d, column : %d", rc, row, column);
//    TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
//
//    for (int i = 0; i < row; i++)
//    {
//        for (int j = 0; j < column; j++)
//        {
//            if (j != 0)
//            {
//                continue;
//            }
//            const char* data = &results[i][j];
//            CString temp1;
//            temp1.Format(L"data : %s", (LPCTSTR)CString(data));
//            //TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp1);
//        }
//    }
//
//    if (column != 3)
//    {
//        TRACE_CLASS_AND_METHOD_AND_THIS_"column count is not 3! how?");
//        sqlite3_free_table(results);
//        sqlite3_close(db);
//        return false;
//    }
//    //반드시 id 열이 맨 왼쪽 이라고 가정하고 코드 작성함. 옆에 있어도 찾을 방법 있긴 한데 귀찮아서 일단 생략.
//
//    const std::deque<const char*> tupleIDs = {
//        y_transfer_end_position             ,//1
//        y_transfer_magazine_position        ,
//        z_upper_refill_position             ,
//        z_upper_top_pallet_work_position    ,
//        z_lower_refill_position             ,//5
//        z_lower_top_pallet_work_position    ,//6
//
//        "pallet_offset_01"                  ,
//        "pallet_offset_02"                  ,
//        "pallet_offset_03"                  ,
//        "pallet_offset_04"                  ,
//        "pallet_offset_05"                  ,
//        "pallet_offset_06"                  ,
//        "pallet_offset_07"                  ,
//        "pallet_offset_08"                  ,
//        "pallet_offset_09"                  ,
//        "pallet_offset_10"                  ,
//        "pallet_offset_11"                  ,
//        "pallet_offset_12"                  ,
//        "pallet_offset_13"                  ,
//        "pallet_offset_14"                  ,
//        "pallet_offset_15"                  ,
//        "pallet_offset_16"                  ,
//        "pallet_offset_17"                  ,
//        "pallet_offset_18"                  ,
//        "pallet_offset_19"                  ,
//        "pallet_offset_20"                  ,
//        "pallet_offset_21"                  ,
//        "pallet_offset_22"                  ,
//        "pallet_offset_23"                  ,
//        "pallet_offset_24"                  ,
//        "pallet_offset_25"                  ,
//        "pallet_offset_26"                  ,
//        "pallet_offset_27"                  ,
//        "pallet_offset_28"                  ,
//        "pallet_offset_29"                  ,
//        "pallet_offset_30"                  ,
//        "pallet_offset_31"                  ,
//        "pallet_offset_32"                  ,
//        "pallet_offset_33"                  ,
//        "pallet_offset_34"                  ,
//        "pallet_offset_35"                  ,
//        "pallet_offset_36"                  ,
//        "pallet_offset_37"                  ,
//        "pallet_offset_38"                  ,
//        "pallet_offset_39"                  ,
//        "pallet_offset_40"                  ,//46
//
//        y_torque_limit                      ,
//        z_torque_limit                      ,//48
//    };
//
//    const std::deque<std::string> sqlStrings = {
//        std::string(sql_insert_into) + std::string(sql_y_transfer_end_position)                                                     ,
//        std::string(sql_insert_into) + std::string(sql_y_transfer_magazine_position)                                                ,
//        std::string(sql_insert_into) + std::string(sql_z_upper_refill_position)                                                     ,
//        std::string(sql_insert_into) + std::string(sql_z_upper_top_pallet_work_position)                                            ,
//        std::string(sql_insert_into) + std::string(sql_z_lower_refill_position)                                                     ,
//        std::string(sql_insert_into) + std::string(sql_z_lower_top_pallet_work_position)                                            ,//6
//
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("01") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("02") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("03") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("04") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("05") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("06") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("07") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("08") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("09") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("10") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("11") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("12") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("13") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("14") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("15") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("16") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("17") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("18") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("19") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("20") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("21") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("22") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("23") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("24") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("25") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("26") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("27") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("28") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("29") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("30") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("31") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("32") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("33") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("34") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("35") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("36") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("37") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("38") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("39") + std::string(sql_pallet_offset_tail),
//        std::string(sql_insert_into) + std::string(sql_pallet_offset_head) + std::string("40") + std::string(sql_pallet_offset_tail),//46
//
//        std::string(sql_insert_into) + std::string(sql_y_torque_limit)                                                              ,
//        std::string(sql_insert_into) + std::string(sql_z_torque_limit)                                                              ,//48
//        
//        std::string(sql_insert_into) + std::string(sql_z_upper_bottom_pallet_work_position)                                         ,//49
//        std::string(sql_insert_into) + std::string(sql_z_lower_bottom_pallet_work_position)                                         ,//50
//    };
//
//    //찾았으면 그 인덱스의 bool 값을 true로 바꿀용도.
//    std::deque<bool> findList = {
//        false, false, false, false, false, false, false, false, false, false,   //10
//        false, false, false, false, false, false, false, false, false, false,   //20
//        false, false, false, false, false, false, false, false, false, false,   //30
//        false, false, false, false, false, false, false, false, false, false,   //40
//        false, false, false, false, false, false, false, false, //48
//        false, false, //50
//    };
//
//    if (tupleIDs.size() != DB_ROW_COUNT || sqlStrings.size() != DB_ROW_COUNT || findList.size() != DB_ROW_COUNT)
//    {
//        TRACE_CLASS_AND_METHOD_AND_THIS_"DB_ROW_COUNT not match.. returns false.");
//        return false;
//    }
//
//    temp.Format(L"tupleIDs size : %llu, sqlstrings size : %llu, findList size : %llu", tupleIDs.size(), sqlStrings.size(), findList.size());
//    TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
//
//    //첫줄은 column 이름 3개 알려주고, 아래에 쭉 한개씩 const char* 로 저장 가능하다. 개꿀.
//    for (int i = 0; i < column; i++)
//    {
//        const char* data = &results[i][0];
//        temp.Format(L"column : %s", (LPCTSTR)CString(data));
//        TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
//    }
//
//    for (int i = column; i < (row + 1) * column; i++)
//    {
//        if (i % column != 0)
//        {
//            continue;
//        }
//
//        const char* data = &results[i][0];
//        temp.Format(L"data : %s", (LPCTSTR)CString(data));
//        TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
//
//        char* end;
//        const double convertResult = std::strtold(data, &end);
//        if (*end != '\0')
//        {
//            //TRACE_CLASS_AND_METHOD_AND_THIS_"std::strtold err..");
//            //continue;
//        }
//        else
//        {
//            temp.Format(L"convert result : %lf%s", convertResult, convertResult == DBL_MIN ? L"(DBL_MIN)" : L"");
//            TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
//        }
//
//        if (i % column == 0)//id 행에 대해서만 검색
//        {
//            for (size_t j = 0; j < tupleIDs.size(); j++)//튜플 아이디 일치하는거 찾기.
//            {
//                const CString dataCString = CString(data);//Compare 쓰기 위해서 CString 으로 변환.
//                if (dataCString.Compare((LPCTSTR)CString(tupleIDs.at(j))) == 0)//일치하면
//                {
//                    findList.at(j) = true;//이 인덱스는 찾았다고 표시.
//                    temp.Format(L"%llu index on findList found!", j);
//                    TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
//                    break;//브레이크
//                }
//                if (j == tupleIDs.size() - 1)
//                {
//                    temp.Format(L"%s not found..", (LPCTSTR)dataCString);
//                    TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
//                }
//                //TRACE_CLASS_AND_METHOD_AND_THIS_"finding..");
//            }
//        }
//    }
//
//    if (findList.size() != DB_ROW_COUNT)
//    {
//        TRACE_CLASS_AND_METHOD_AND_THIS_"findList size is wrong.. returns false.");
//        return false;
//    }
//
//    BeginTransaction(db);
//    for (int i = 0; i < DB_ROW_COUNT; i++)
//    {
//        if (findList.at(i) == false)//없었던 것 여기서 한번에 추가!
//        {
//            //일치 안했으면 행 추가해야함. 여기서.?
//            CString temp1;
//            temp1.Format(L"trying this : %s", (LPCTSTR)CString(sqlStrings.at(i).c_str()));
//            TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp1);
//
//            const int sqlite3ExecResult = sqlite3_exec(db, sqlStrings.at(i).c_str(), 0, 0, NULL);
//            if (sqlite3ExecResult != SQLITE_OK)
//            {
//                TRACE_CLASS_AND_METHOD_AND_THIS_"create row result is not SQLITE_OK.. returns false.");
//                EndTransaction(db);
//                sqlite3_free_table(results);
//                sqlite3_close(db);
//                return false;
//            }
//        }
//    }
//    EndTransaction(db);
//
//    //column으로 나눈 나머지가 0이면 맨 왼쪽 열.
//
//    sqlite3_free_table(results);
//    sqlite3_close(db);
//
//    return true;
//}

//void SingleTrayFeederDB::closeDB(sqlite3* db)
//{
//    sqlite3_close(db);
//}

#undef CLASSNAME
#undef TRACE_CLASS_AND_METHOD
#undef TRACE_CLASS_AND_METHOD_AND_THIS_
//end of file.