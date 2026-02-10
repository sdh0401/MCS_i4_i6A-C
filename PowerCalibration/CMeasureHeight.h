#pragma once
#include "GlobalDefine.h"


class CMeasureHeight {

public:
	CMeasureHeight();
	~CMeasureHeight();
	//long Run();
	long Run(long ManualMode);
	CString ConfirmMeasureHeightPosition(CString strHostMsg);
	CString TeachMeasureHeightPosition(CString strHostMsg);
	ORIGIN GetOrigin();
	long MoveXY(long Gantry, long Target, Point_XY pt, double Ratio, double Inpos, long Ms, long TimeOut);
	void MakeFileName();
	CString GetFileName();
	void SetDir(CString Dir);
	void SetHeader(CString Header);
	void SetExtension(CString Ext);
	bool MakeFile();
	bool SaveFile();
	void AddResult(CString result);
	//	CString GetResult(long index);
	void RemoveResult();

	void SetRatio(Ratio_XYRZ ratio);
	void SetDelay(long delay);
	long SendHeightMeasureEnd();
	long BlockSkipCheck();
	long SendHeightMeasureBeforeInsert(long Order, MEASUREHEIGHT measure, double realdata, double Gap, long measureReuslt);
	long MovePrepare();
	long HeightMeasureFromInsertNo(long InsertNo, double RatioXY, long BlockNo);

	void ClearReferenceHeight();
	void SetReferenceHeight(long InsertNo, double Height);
	double GetReferenceHeight(long InsertNo);

	/// <summary>
	/// 축이동 실패 시 내부에서 send alarm.
	/// 개선점1 : 만약에 한 삽입 포인트에 대해서 삽입이후높이검사 행을 여러개 만들면 맨위 행 것만 하고 나머지는 무시된다. (그룹같은것도 안먹음)
	/// 개선점2 : 본 높이검사 때는 결과 txt 파일 출력 및 3 4 7 커맨드 전달 안함.
	/// </summary>
	/// <param name="moveXYRatio"></param>
	/// <param name="isOK">높이검사 결과 NG면 false. 아니면 항상 true</param>
	/// <param name="InsertNo">(=idx)</param>
	/// <returns>끝까지 동작 했으면 NO_ERR</returns>
	long MeasureHeightBeforeInsert(const double moveXYRatio, bool& isOK, const long InsertNo);
	constexpr static int METHOD_AFTER_INSERT = 4;

private:
	CString m_StrFileName, m_StrDir, m_StrHeader, m_StrExtension;
	CStringArray* m_StrArrResult;
	Ratio_XYRZ m_measureRatio;
	long m_measureDelay;
	std::map<long, double> m_ReferenceHeight;

};

extern CMeasureHeight* gcMeasureHeight;
