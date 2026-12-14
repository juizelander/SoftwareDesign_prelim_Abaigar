#pragma once
#include <string>

struct Transaction {

	std::wstring transactionId;
	std::wstring bookISBN;
	std::wstring bookTitle;
	std::wstring studentId;
	std::wstring studentName;
	std::wstring adminId;
	std::wstring adminName;
	std::wstring borrowDate;
	std::wstring returnDate;
	bool isReturned = false;

};