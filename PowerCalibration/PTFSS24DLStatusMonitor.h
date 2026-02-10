#pragma once
#include <mutex>

class PTFSS24DLStatusMonitor {
public:
	static PTFSS24DLStatusMonitor& GetInstance();

private:
	PTFSS24DLStatusMonitor();
	~PTFSS24DLStatusMonitor();
	PTFSS24DLStatusMonitor& operator=(const PTFSS24DLStatusMonitor& ref);

public:
	void CheckMagazine();
	void ResponseTimeIsOver();

private:
	CWinThread* cWinThreadPointer;
	std::mutex mutex;
	static UINT checkThread(const LPVOID parameter);
	bool isTimeOver;
	void setTimeOver(const bool isTimeOver);
	bool getTimeOver();

};

