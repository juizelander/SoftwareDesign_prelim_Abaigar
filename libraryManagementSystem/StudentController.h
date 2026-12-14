#pragma once
#include <string>
#include <vector>
#include "Student.h"
class StudentController {

private:

	std::vector<Student>students;

public:

	//this is your read function. it fetches all of the books
	const std::vector<Student>& index() const;

	//the save function
	bool store(const std::wstring& studentId, const std::wstring& fname, const std::wstring& program, const std::wstring& yearLevel, const std::wstring& department);

	//edit or update function
	bool update(int index, const std::wstring& studentId, const std::wstring& fname, const std::wstring& program, const std::wstring& yearLevel, const std::wstring& department);

	//delete func
	bool destroy(int index);


};