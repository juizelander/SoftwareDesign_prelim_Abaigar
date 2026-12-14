#pragma once
#include <string>
#include <vector>
#include "Admin.h"
class AdminController {

private:

	std::vector<Admin>admins;
	int nextId = 1;

public:

	//this is your read function. it fetches all of the books
	const std::vector<Admin>& index() const;

	//the save function
	bool store(const std::wstring& name, const std::wstring& role);

	//edit or update function
	bool update(int index, const std::wstring& name, const std::wstring& role);

	//delete func
	bool destroy(int index);


};