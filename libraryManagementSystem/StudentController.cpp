#include "StudentController.h"
const std::vector<Student>& StudentController::index() const {
	return students;
}
bool StudentController::store(const std::wstring& studentId, const std::wstring& fname, const std::wstring& program, const std::wstring& yearLevel, const std::wstring& department) {
	if (studentId.empty() || fname.empty() || program.empty() || yearLevel.empty() || department.empty()) {
		return false;
	}
	students.push_back({ studentId, fname, program, yearLevel, department });
	return true;
}
bool StudentController::update(int index, const std::wstring& studentId, const std::wstring& fname, const std::wstring& program, const std::wstring& yearLevel, const std::wstring& department) {
	if (index < 0 || index >= static_cast<int>(students.size())) {
		return false;
	}
	if (studentId.empty() || fname.empty() || program.empty() || yearLevel.empty() || department.empty()) {
		return false;
	}
	students[index].studentId = studentId;
	students[index].fname = fname;
	students[index].program = program;
	students[index].yearLevel = yearLevel;
	students[index].department = department;
	return true;
}
bool StudentController::destroy(int index) {
	if (index < 0 || index >= static_cast<int>(students.size())) {
		return false;
	}
	students.erase(students.begin() + index);
	return true;
}