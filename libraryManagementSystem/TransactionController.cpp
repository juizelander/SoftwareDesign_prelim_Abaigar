#include "TransactionController.h"

const std::vector<Transaction>& TransactionController::index() const {
	return transactions;
}

bool TransactionController::store(
	const std::wstring& bookISBN,
	const std::wstring& bookTitle,
	const std::wstring& studentId,
	const std::wstring& studentName,
	const std::wstring& adminId,
	const std::wstring& adminName,
	const std::wstring& borrowDate,
	const std::wstring& returnDate,
	bool isReturned
) {
	// para walang makalusot
	if (bookISBN.empty() || bookTitle.empty() || studentId.empty() || studentName.empty() || borrowDate.empty()) {
		return false;
	}

	// auto-generate transact id
	std::wstring txId = L"TX-" + std::to_wstring(nextId++);

	transactions.push_back({
		txId,
		bookISBN,
		bookTitle,
		studentId,
		studentName,
		adminId,
		adminName,
		borrowDate,
		returnDate,
		isReturned
		});
	return true;
}

bool TransactionController::update(
	int index,
	const std::wstring& bookISBN,
	const std::wstring& bookTitle,
	const std::wstring& studentId,
	const std::wstring& studentName,
	const std::wstring& adminId,
	const std::wstring& adminName,
	const std::wstring& borrowDate,
	const std::wstring& returnDate,
	bool isReturned
) {
	if (index < 0 || index >= static_cast<int>(transactions.size())) {
		return false;
	}
	if (bookISBN.empty() || bookTitle.empty() || studentId.empty() || studentName.empty() || borrowDate.empty()) {
		return false;
	}

	// leave transactionId as is para same sa record
	transactions[index].bookISBN = bookISBN;
	transactions[index].bookTitle = bookTitle;
	transactions[index].studentId = studentId;
	transactions[index].studentName = studentName;
	transactions[index].adminId = adminId;
	transactions[index].adminName = adminName;
	transactions[index].borrowDate = borrowDate;
	transactions[index].returnDate = returnDate;
	transactions[index].isReturned = isReturned;
	return true;
}

bool TransactionController::destroy(int index) {
	if (index < 0 || index >= static_cast<int>(transactions.size())) {
		return false;
	}

	transactions.erase(transactions.begin() + index);
	return true;
}