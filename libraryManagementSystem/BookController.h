#pragma once
#include <string>
#include <vector>
#include "Book.h"
class BookController {

private:

std::vector<Book>books;

public:

	//this is your read function. it fetches all of the books
	
	const std::vector<Book>& index() const;

	//the save function
	bool store(const std::wstring& title, const std::wstring& author, const std::wstring& isbn);

	//edit or update function
	bool update(int index, const std::wstring& title, const std::wstring& author, const std::wstring& isbn);

	//delete func
	bool destroy(int index);





};