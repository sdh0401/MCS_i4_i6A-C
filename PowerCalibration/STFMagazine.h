#pragma once
#include <mutex>
#include <array>

struct STFPallet {
	bool isEmpty;
	const int num;
};

enum class STFMagazineType {
	UPPER,
	LOWER,
};

class STFMagazine {
public:
	static constexpr int PALLET_COUNT = 20;

public:
	STFMagazine(const STFMagazineType magazineType);
	const STFMagazineType                               magazineType;

private:
	std::array<STFPallet, STFMagazine::PALLET_COUNT>    pallets;

public:
	void PrintPallets();
	/// <summary>
	/// 
	/// </summary>
	/// <param name="palletNumber">0 ~ 19</param>
	/// <param name="isEmpty"></param>
	void SetPalletEmptyStatus(const int palletNumber, const bool isEmpty);
	bool GetPalletEmptyStatus(const int palletNumber);

private:
	std::mutex      mutex;

};

//end of file.