#pragma once
#include "STFMagazine.h"
#include "CSqlite3File.h"

//SingleTrayFeeder 데이터베이스를 관리하는 클래스. xml이 그나마 익숙하니까 일단 그걸로 관리. -> db로 넘어갈거야
class SingleTrayFeederDB : CSqlite3File {
public:
	/// <summary>
	/// 티칭 할때마다 호출. 내부적으로 sendAlarm 호출함.
	/// </summary>
	/// <returns>실패시 false</returns>
	bool                            UpdateDB();
	//초기화시 최초에 1회 호출 (CMachineFileDB 클래스)
	bool                            LoadFromTable();
	//초기화시 최초에 1회 호출 (CMachineFileDB 클래스)
	bool                            InitialTable();

private://xml에서 db로 넘어가기.

	/// <summary>
	/// sendalarm 안함.
	/// db 파일이 존재하고, 테이블 안에 각각 name이 일치하고, value가 double타입으로 저장되어 있으면 true.
	/// last_update도 확인? 안함.
	/// </summary>
	/// <param name="columnExist">column이 없는게 있으면 false. 아니면 true.</param>
	/// <returns></returns>
	bool                            isDBValid(bool& columnExist);
	bool                            isDBValid();

	/// <summary>
	/// 내부에서 따로 sendalarm 하지 않는다.
	/// </summary>
	/// <param name="db">openDB 한것만 받아서 내부에서 BeginTransaction, EndTransaction은 한다. 외부에서 sqlite3_close 해줘야해.</param>
	/// <returns></returns>
	bool                            fillTable();

private:
	void                            printDBData();

	//단순히 찾기만 할때 사용.
	bool SearchValue(sqlite3& db, const char* searchTable, const char* conditionColumn, const char* conditionValue, const char* searchColumn);
	bool SearchValue(sqlite3& db, const char* searchTable, const char* conditionColumn, const char* conditionValue, const char* searchColumn, double& searchResult);
	bool SearchValue(sqlite3& db, const char* searchTable, const char* conditionColumn, const char* conditionValue, const char* searchColumn, CString& searchResult);

private:
	static constexpr int DB_COLUMN_COUNT = 3;//DB 수정사항 발생시 값 확인 필요.
	static constexpr int DB_ROW_COUNT = 52;//DB 수정사항 발생시 값 확인 필요.

	static constexpr const char* sql_drop_table =
		"DROP TABLE 'SingleTrayFeederConfig';           "
		;

	static constexpr const char* sql_create_table =
		" CREATE TABLE 'SingleTrayFeederConfig' (       "
		"     'id'          TEXT NOT NULL UNIQUE,       "
		"     'value'	    TEXT NOT NULL DEFAULT null, "
		"     'last_update'	TEXT NOT NULL DEFAULT null, "
		"     PRIMARY KEY   ('id')                      "
		"     );                                        "
		;

	static constexpr const char* sql_insert_into =
		" INSERT INTO 'SingleTrayFeederConfig'          "
		" ('id', 'value', 'last_update')                "
		;

	//2.2250738585072014e-308 = DBL_MIN

	static constexpr const char* DBL_MIN_in_string
		= "2.2250738585072014e-308";

	static constexpr const char* sql_y_transfer_end_position
		= "VALUES ('y_transfer_end_position'            , '2.2250738585072014e-308' , '__init__');";
	static constexpr const char* sql_y_transfer_magazine_position
		= "VALUES ('y_transfer_magazine_position'       , '2.2250738585072014e-308' , '__init__');";
	static constexpr const char* sql_z_upper_refill_position
		= "VALUES ('z_upper_refill_position'            , '2.2250738585072014e-308' , '__init__');";
	static constexpr const char* sql_z_upper_top_pallet_work_position
		= "VALUES ('z_upper_top_pallet_work_position'   , '2.2250738585072014e-308' , '__init__');";
	static constexpr const char* sql_z_lower_refill_position
		= "VALUES ('z_lower_refill_position'            , '2.2250738585072014e-308' , '__init__');";
	static constexpr const char* sql_z_lower_top_pallet_work_position
		= "VALUES ('z_lower_top_pallet_work_position'   , '2.2250738585072014e-308' , '__init__');";

	static constexpr const char* sql_pallet_offset_head
		= "VALUES ('pallet_offset_";

	static constexpr const char* sql_pallet_offset_tail
		= "' , '0.000' , '__init__');";

	static constexpr const char* sql_y_torque_limit
		= "VALUES ('Y_TORQUE_LIMIT'                     , '100'                     , '__init__');";//이거 100.0으로 안해서 버그 있나?

	static constexpr const char* sql_z_torque_limit
		= "VALUES ('Z_TORQUE_LIMIT'                     , '100'                     , '__init__');";

	static constexpr const char* sql_z_upper_bottom_pallet_work_position
		= "VALUES ('z_upper_bottom_pallet_work_position', '2.2250738585072014e-308' , '__init__');";
	static constexpr const char* sql_z_lower_bottom_pallet_work_position
		= "VALUES ('z_lower_bottom_pallet_work_position', '2.2250738585072014e-308' , '__init__');";
	static constexpr const char* sql_z_upper_use_2point_teach
		= "VALUES ('z_upper_use_2point_teach'           ,   '0.0'                     , '__init__');";
	static constexpr const char* sql_z_lower_use_2point_teach
		= "VALUES ('z_lower_use_2point_teach'           ,   '0.0'                     , '__init__');";

	static constexpr const char* db_file_path
		= "C:/Power/i6.0/MCS/MachineConfig/CalibrationData.db";
	static constexpr const char* db_backup_file_path
		= "C:/Power/i6.0/MCS/MachineConfig/CalibrationData_STFbackup.db";

	static constexpr const char* db_table = "SingleTrayFeederConfig";

	static constexpr const char* db_id_column = "id";
	static constexpr const char* db_value_column = "value";
	static constexpr const char* db_last_update_column = "last_update";

	static constexpr const char* y_transfer_end_position = "y_transfer_end_position";
	static constexpr const char* y_transfer_magazine_position = "y_transfer_magazine_position";
	static constexpr const char* z_upper_refill_position = "z_upper_refill_position";
	static constexpr const char* z_upper_top_pallet_work_position = "z_upper_top_pallet_work_position";
	static constexpr const char* z_lower_refill_position = "z_lower_refill_position";
	static constexpr const char* z_lower_top_pallet_work_position = "z_lower_top_pallet_work_position";

	static constexpr const char* y_torque_limit = "Y_TORQUE_LIMIT";
	static constexpr const char* z_torque_limit = "Z_TORQUE_LIMIT";

	static constexpr const char* z_upper_bottom_pallet_work_position = "z_upper_bottom_pallet_work_position";
	static constexpr const char* z_lower_bottom_pallet_work_position = "z_lower_bottom_pallet_work_position";
	static constexpr const char* z_upper_use_2point_teach = "z_upper_use_2point_teach";
	static constexpr const char* z_lower_use_2point_teach = "z_lower_use_2point_teach";

public:
	static SingleTrayFeederDB& GetInstance();

private:
	CString                         getCurrentDateTime();

private:
	/// <summary>
	/// 모든 위치 포인트가 티칭되어있어서 구동이 가능할 때 true. 아니면 false.
	/// </summary>
	bool                            isRunnable;
	bool                            yRunnable;
	bool                            upperZRunnable;
	bool                            lowerZRunnable;

	void                            setRunnable(const bool isRunnable);
	void                            setYRunnable(const bool yRunnable);
	void                            setUpperZRunnable(const bool upperZRunnable);
	void                            setLowerZRunnable(const bool lowerZRunnable);
public:
	bool                            getRunnable() const;
	bool                            getYRunnable() const;
	bool                            getUpperZRunnable() const;
	bool                            getLowerZRunnable() const;
	bool                            getBothZRunnable() const;

private:
	SingleTrayFeederDB();
	~SingleTrayFeederDB();
	SingleTrayFeederDB& operator=(const SingleTrayFeederDB& ref);

public:
	//bool                            getDB();
	//void                            closeDB(sqlite3* db);

};

//end of file.