#pragma once
#include <string>
#include <vector>
#include "Transaction.h"
class TransactionController {

private:

	std::vector<Transaction>transactions;
	int nextId = 1;

public:

	//this is your read function. it fetches all of the transactions
	const std::vector<Transaction>& index() const;

	//the save function
	bool store(const std::wstring& bookISBN, const std::wstring& bookTitle, const std::wstring& studentId, const std::wstring& studentName, const std::wstring& adminId, const std::wstring& adminName, const std::wstring& borrowDate, const std::wstring& returnDate, bool isReturned);

	//edit or update function
	bool update(int index, const std::wstring& bookISBN, const std::wstring& bookTitle, const std::wstring& studentId, const std::wstring& studentName, const std::wstring& adminId, const std::wstring& adminName, const std::wstring& borrowDate, const std::wstring& returnDate, bool isReturned);

	//delete func
	bool destroy(int index);


};