#include "AdminController.h"

const std::vector<Admin>& AdminController::index() const {
	return admins;
}

bool AdminController::store(const std::wstring& name, const std::wstring& role) {
	if (name.empty() || role.empty()) {
		return false;
	}

	std::wstring generatedId = L"ADM-" + std::to_wstring(nextId++);
	admins.push_back({ generatedId, name, role });
	return true;
}

bool AdminController::update(int index, const std::wstring& name, const std::wstring& role) {
	if (index < 0 || index >= static_cast<int>(admins.size())) {
		return false;
	}
	if (name.empty() || role.empty()) {
		return false;
	}

	// dont touch the id when updating so it stays the same
	admins[index].name = name;
	admins[index].role = role;
	return true;
}

bool AdminController::destroy(int index) {
	if (index < 0 || index >= static_cast<int>(admins.size())) {
		return false;
	}

	admins.erase(admins.begin() + index);
	return true;
}