#include "pch.h"
#include "STFMagazine.h"
#include "Trace.h"
#include "GlobalData.h"

#define CLASSNAME                           STFMagazine
#define TRACE_CLASS_AND_METHOD              TRACE("[PWR] %s::%s", typeid(CLASSNAME).name(), __func__)
#define TRACE_CLASS_AND_METHOD_AND_THIS_    TRACE("[PWR] %s::%s -> %s", typeid(CLASSNAME).name(), __func__, 

STFMagazine::STFMagazine(const STFMagazineType magazineType)
	: mutex(std::mutex())
	, magazineType(magazineType)
	, pallets({
	false, 0,
	false, 1,
	false, 2,
	false, 3,
	false, 4,
	false, 5,
	false, 6,
	false, 7,
	false, 8,
	false, 9,
	false, 10,
	false, 11,
	false, 12,
	false, 13,
	false, 14,
	false, 15,
	false, 16,
	false, 17,
	false, 18,
	false, 19,
		}) {
	return;
}

void STFMagazine::PrintPallets() {
	CString temp1 = CString();
	temp1.Format(L"type : %s | number, E(empty) / N(not_empty) |", this->magazineType == STFMagazineType::UPPER ? L"UPPER" : L"LOWER");
	TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp1);

	CString temp;
	temp.Append(L"[PWR] ");
	for (int i = 0; i < STFMagazine::PALLET_COUNT; i++) {
		temp.AppendFormat(L"| %2d : %s |"
			, (this->magazineType == STFMagazineType::UPPER) ? i : i + STFMagazine::PALLET_COUNT
			, (this->pallets.at(i).isEmpty == true) ? L"E" : L"N"
		);

		if (i % 5 == 4 && i != STFMagazine::PALLET_COUNT - 1) {
			temp.AppendFormat(L"\n[PWR] ");
		}
	}
	TRACE("%s", (CStringA)temp);

	TRACE_CLASS_AND_METHOD_AND_THIS_"returns.");
}

void STFMagazine::SetPalletEmptyStatus(const int palletNumber, const bool isEmpty) {
	CString temp = CString();
	temp.Format(L"palletNumber : %2d, isEmpty : %5s", (this->magazineType == STFMagazineType::UPPER) ? palletNumber : palletNumber + PALLET_COUNT, isEmpty ? L"TRUE" : L"FALSE");
	this->mutex.lock();
	if (this->pallets[palletNumber].isEmpty != isEmpty) {
		this->pallets[palletNumber].isEmpty = isEmpty;
		TRACE_CLASS_AND_METHOD_AND_THIS_(CStringA)temp);
	}
	this->mutex.unlock();
	return;
}

bool STFMagazine::GetPalletEmptyStatus(const int palletNumber) {
	this->mutex.lock();
	const bool result = this->pallets[palletNumber].isEmpty;
	this->mutex.unlock();
	static unsigned long long timeBeforeForUpper = _time_get();
	static unsigned long long timeBeforeForLower = _time_get();
	if (this->magazineType == STFMagazineType::UPPER && result == true && 60000 < _time_elapsed(timeBeforeForUpper)) {
		timeBeforeForUpper = _time_get();
		this->PrintPallets();
	}
	if (this->magazineType == STFMagazineType::LOWER && result == true && 60000 < _time_elapsed(timeBeforeForLower)) {
		timeBeforeForLower = _time_get();
		this->PrintPallets();
	}
	return result;
}

#undef CLASSNAME
#undef TRACE_CLASS_AND_METHOD
#undef TRACE_CLASS_AND_METHOD_AND_THIS_
//end of file.