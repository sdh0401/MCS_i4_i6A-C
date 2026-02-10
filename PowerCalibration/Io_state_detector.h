#pragma once
#include <mutex>

/// <summary>
/// 레드마인 #2384 참고.
/// Singleton 패턴 적용.
/// std::mutex 처음 써봤는데 실제로 차단 되는지 따로 코드 짜서 확인 예정입니다.
/// </summary>
class Io_state_detector {

public:
	static Io_state_detector& GetInstance();

private:
	Io_state_detector();
	~Io_state_detector();
	Io_state_detector& operator=(const Io_state_detector& ref);

public:
	Io_state_detector& Go() const;
	//Stop 함수를 만들고 SetRunning을 private으로 숨긴 이유는 혹시 외부에서 SetRunning(true)를 하는 실수를 막기위해서. true는 Run함수에서 시작할때만 할 예정.
	void Stop();
	//true 할 경우 패널 스위치를 눌러도 장비가 반응하지 않는다. ex)문열기, 생산시작 등이 불가함
	void set_monopolize_panel_switch(const bool is_monopolize);

private:
	std::mutex mtx;
	//이 변수에 값을 할당하는 지점은 생성자 & setRunning 함수 외에는 없어야 합니다. (mutex를 이용해서 thread-safe하게 처리함)
	bool isRunning;
	bool is_monopolize_panel_switch;
	bool isEnd;

private:
	/// <summary>
	/// 무한루프돌면서 Panel Switch(START,STOP,RESET,DOOR)가 눌리고, 떼질때마다 커맨드를 보내주는 함수. 파라미터는 따로 안받을 예정.
	/// 추가로 TOWER_LAMP가 켜지거나 꺼졌을 때 관련 커맨드 날려주기(직접 켜고 끄기 안함. 그거는 기존 커맨드로 해결)
	/// + 컨베이어 6개 신호에 대해서도 켜지고 꺼질 때 커맨드 날림.
	/// </summary>
	/// <param name="parameter">안쓰는 파라미터</param>
	/// <returns>의미 없는 값.</returns>
	static UINT Run(LPVOID parameter);
	//setRunning(true)는 static UINT Run에서만 처음에 딱 한번 해야됩니다. 조심!
	void setRunning(const bool isRunning);
	bool getRunning();
	void setEnd(const bool isEnd);
	bool getEnd();
	bool get_monopolize_panel_switch();

};

