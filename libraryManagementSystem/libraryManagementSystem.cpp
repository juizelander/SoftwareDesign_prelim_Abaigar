#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cwctype>

#include "BookController.h"
#include "AdminController.h"
#include "StudentController.h"
#include "TransactionController.h"

#pragma comment(lib, "comctl32.lib")

HBRUSH g_grayBg = CreateSolidBrush(RGB(235, 238, 242));

// control ids para di magkagulo bawat tab
#define ID_TAB 100

// Books Tab (101 - 107)
#define ID_BK_TITLE  101
#define ID_BK_AUTHOR 102
#define ID_BK_ISBN   103
#define ID_BK_ADD    104
#define ID_BK_UPDATE 105
#define ID_BK_DELETE 106
#define ID_BK_LIST   107

// Admin Tab (201 - 206)
#define ID_AD_NAME   201
#define ID_AD_ROLE   202
#define ID_AD_ADD    203
#define ID_AD_UPDATE 204
#define ID_AD_DELETE 205
#define ID_AD_LIST   206

// Student Tab (301 - 309)
#define ID_ST_ID     301
#define ID_ST_FNAME  302
#define ID_ST_PROG   303
#define ID_ST_YEAR   304
#define ID_ST_DEPT   305
#define ID_ST_ADD    306
#define ID_ST_UPDATE 307
#define ID_ST_DELETE 308
#define ID_ST_LIST   309

// Transaction Tab (401 - 410)
#define ID_TX_BOOK        401
#define ID_TX_STU         402
#define ID_TX_ADM         403
#define ID_TX_BORROW_DATE 404
#define ID_TX_RETURN_DATE 405
#define ID_TX_RETURNED    406
#define ID_TX_ADD         407
#define ID_TX_UPDATE      408
#define ID_TX_DELETE      409
#define ID_TX_LIST        410

// controllers
BookController bookController;
AdminController adminController;
StudentController studentController;
TransactionController txController;

// groups ng controls per tab para madali itago/pakita
std::vector<HWND> bookUi;
std::vector<HWND> adminUi;
std::vector<HWND> studentUi;
std::vector<HWND> txUi;

bool filteringDropdown = false;

// --- INPUT & DATE HELPERS ---

std::wstring ReadBoxText(HWND hWnd, int controlId) {
	HWND hCtrl = GetDlgItem(hWnd, controlId);
	int len = GetWindowTextLengthW(hCtrl);
	if (len == 0) return L"";
	std::wstring text(len + 1, L'\0');
	GetWindowTextW(hCtrl, &text[0], len + 1);
	text.resize(len);
	return text;
}

// kinukuha lang yung unang part bago " | " (e.g. ISBN, studentId, o adminId)
std::wstring GrabCodePrefix(const std::wstring& comboText) {
	size_t sep = comboText.find(L" | ");
	return (sep != std::wstring::npos) ? comboText.substr(0, sep) : comboText;
}

bool MatchTextIgnoreCase(const std::wstring& haystack, const std::wstring& needle) {
	if (needle.empty()) return true;
	if (needle.size() > haystack.size()) return false;
	for (size_t i = 0; i <= haystack.size() - needle.size(); ++i) {
		bool same = true;
		for (size_t j = 0; j < needle.size(); ++j) {
			if (towlower(haystack[i + j]) != towlower(needle[j])) {
				same = false;
				break;
			}
		}
		if (same) return true;
	}
	return false;
}

std::wstring ReadDatePicker(HWND hWnd, int controlId) {
	HWND hDtp = GetDlgItem(hWnd, controlId);
	SYSTEMTIME st = {};
	if (DateTime_GetSystemtime(hDtp, &st) == GDT_VALID) {
		wchar_t buf[16];
		swprintf_s(buf, L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
		return buf;
	}
	return L"";
}

void ResetDateToToday(HWND hWnd, int controlId) {
	HWND hDtp = GetDlgItem(hWnd, controlId);
	SYSTEMTIME st = {};
	GetLocalTime(&st);
	DateTime_SetSystemtime(hDtp, GDT_VALID, &st);
}

void ApplyDateString(HWND hWnd, int controlId, const std::wstring& dateStr) {
	int y = 0, m = 0, d = 0;
	if (swscanf_s(dateStr.c_str(), L"%d-%d-%d", &y, &m, &d) == 3 &&
		y > 0 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
		HWND hDtp = GetDlgItem(hWnd, controlId);
		SYSTEMTIME st = {};
		st.wYear = static_cast<WORD>(y);
		st.wMonth = static_cast<WORD>(m);
		st.wDay = static_cast<WORD>(d);
		DateTime_SetSystemtime(hDtp, GDT_VALID, &st);
	}
	else {
		ResetDateToToday(hWnd, controlId);
	}
}
HFONT MakeUiFont() {
	return CreateFontW(
		-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI"
	);
}

HWND MakeCtrl(std::vector<HWND>& bucket, LPCWSTR className, LPCWSTR text, DWORD style,
	int x, int y, int w, int h, HWND parent, int id = 0) {
	static HFONT hFont = MakeUiFont();
	HWND hCtrl = CreateWindowW(className, text, style, x, y, w, h, parent,
		id ? (HMENU)(INT_PTR)id : NULL, NULL, NULL);
	SendMessageW(hCtrl, WM_SETFONT, (WPARAM)hFont, TRUE);
	bucket.push_back(hCtrl);
	return hCtrl;
}

// --- SEARCHABLE DROPDOWN FILTERS ---

void FilterBookDropdown(HWND hWnd, const std::wstring& filter, bool openList = false) {
	HWND hCombo = GetDlgItem(hWnd, ID_TX_BOOK);
	DWORD sel = (DWORD)SendMessageW(hCombo, CB_GETEDITSEL, 0, 0);
	filteringDropdown = true; // iwas infinite loop pag nag-set ng text
	SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
	for (const auto& book : bookController.index()) {
		std::wstring entry = book.isbn + L" | " + book.title + L" (" + book.author + L")";
		if (MatchTextIgnoreCase(entry, filter)) {
			SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)entry.c_str());
		}
	}
	SetWindowTextW(hCombo, filter.c_str());
	SendMessageW(hCombo, CB_SETEDITSEL, 0, MAKELPARAM(LOWORD(sel), HIWORD(sel)));
	if (openList) {
		SendMessageW(hCombo, CB_SHOWDROPDOWN, TRUE, 0);
		SetCursor(LoadCursor(NULL, IDC_ARROW));
	}
	filteringDropdown = false;
}

void FilterStudentDropdown(HWND hWnd, const std::wstring& filter, bool openList = false) {
	HWND hCombo = GetDlgItem(hWnd, ID_TX_STU);
	DWORD sel = (DWORD)SendMessageW(hCombo, CB_GETEDITSEL, 0, 0);
	filteringDropdown = true;
	SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
	for (const auto& stu : studentController.index()) {
		std::wstring entry = stu.studentId + L" | " + stu.fname + L" (" + stu.program + L")";
		if (MatchTextIgnoreCase(entry, filter)) {
			SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)entry.c_str());
		}
	}
	SetWindowTextW(hCombo, filter.c_str());
	SendMessageW(hCombo, CB_SETEDITSEL, 0, MAKELPARAM(LOWORD(sel), HIWORD(sel)));
	if (openList) {
		SendMessageW(hCombo, CB_SHOWDROPDOWN, TRUE, 0);
		SetCursor(LoadCursor(NULL, IDC_ARROW));
	}
	filteringDropdown = false;
}

void FilterAdminDropdown(HWND hWnd, const std::wstring& filter, bool openList = false) {
	HWND hCombo = GetDlgItem(hWnd, ID_TX_ADM);
	DWORD sel = (DWORD)SendMessageW(hCombo, CB_GETEDITSEL, 0, 0);
	filteringDropdown = true;
	SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
	for (const auto& adm : adminController.index()) {
		std::wstring entry = adm.adminId + L" | " + adm.name + L" (" + adm.role + L")";
		if (MatchTextIgnoreCase(entry, filter)) {
			SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)entry.c_str());
		}
	}
	SetWindowTextW(hCombo, filter.c_str());
	SendMessageW(hCombo, CB_SETEDITSEL, 0, MAKELPARAM(LOWORD(sel), HIWORD(sel)));
	if (openList) {
		SendMessageW(hCombo, CB_SHOWDROPDOWN, TRUE, 0);
		SetCursor(LoadCursor(NULL, IDC_ARROW));
	}
	filteringDropdown = false;
}

void SyncTransactionDropdowns(HWND hWnd) {
	FilterBookDropdown(hWnd, ReadBoxText(hWnd, ID_TX_BOOK), false);
	FilterStudentDropdown(hWnd, ReadBoxText(hWnd, ID_TX_STU), false);
	FilterAdminDropdown(hWnd, ReadBoxText(hWnd, ID_TX_ADM), false);
}

void SwitchTab(HWND hWnd, int tabIdx) {
	for (HWND h : bookUi)    ShowWindow(h, tabIdx == 0 ? SW_SHOW : SW_HIDE);
	for (HWND h : adminUi)   ShowWindow(h, tabIdx == 1 ? SW_SHOW : SW_HIDE);
	for (HWND h : studentUi) ShowWindow(h, tabIdx == 2 ? SW_SHOW : SW_HIDE);
	for (HWND h : txUi)      ShowWindow(h, tabIdx == 3 ? SW_SHOW : SW_HIDE);
	if (tabIdx == 3) SyncTransactionDropdowns(hWnd);
}

// --- CLEAR & REFRESH LISTS ---

void ClearBookInputs(HWND hWnd) {
	SetDlgItemTextW(hWnd, ID_BK_TITLE, L"");
	SetDlgItemTextW(hWnd, ID_BK_AUTHOR, L"");
	SetDlgItemTextW(hWnd, ID_BK_ISBN, L"");
}

void RefreshBookList(HWND hWnd) {
	HWND hList = GetDlgItem(hWnd, ID_BK_LIST);
	SendMessageW(hList, LB_RESETCONTENT, 0, 0);
	for (const auto& book : bookController.index()) {
		std::wstring line = book.title + L"   |   Author: " + book.author + L"   |   ISBN: " + book.isbn;
		SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)line.c_str());
	}
	SyncTransactionDropdowns(hWnd);
}

void ClearAdminInputs(HWND hWnd) {
	SetDlgItemTextW(hWnd, ID_AD_NAME, L"");
	SetDlgItemTextW(hWnd, ID_AD_ROLE, L"");
}

void RefreshAdminList(HWND hWnd) {
	HWND hList = GetDlgItem(hWnd, ID_AD_LIST);
	SendMessageW(hList, LB_RESETCONTENT, 0, 0);
	for (const auto& adm : adminController.index()) {
		std::wstring line = adm.adminId + L"   |   " + adm.name + L"   (" + adm.role + L")";
		SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)line.c_str());
	}
	SyncTransactionDropdowns(hWnd);
}

void ClearStudentInputs(HWND hWnd) {
	SetDlgItemTextW(hWnd, ID_ST_ID, L"");
	SetDlgItemTextW(hWnd, ID_ST_FNAME, L"");
	SetDlgItemTextW(hWnd, ID_ST_PROG, L"");
	SetDlgItemTextW(hWnd, ID_ST_YEAR, L"");
	SetDlgItemTextW(hWnd, ID_ST_DEPT, L"");
}

void RefreshStudentList(HWND hWnd) {
	HWND hList = GetDlgItem(hWnd, ID_ST_LIST);
	SendMessageW(hList, LB_RESETCONTENT, 0, 0);
	for (const auto& stu : studentController.index()) {
		std::wstring line = stu.studentId + L"   |   " + stu.fname + L"   |   " +
			stu.program + L" - " + stu.yearLevel + L"   (" + stu.department + L")";
		SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)line.c_str());
	}
	SyncTransactionDropdowns(hWnd);
}

void ClearTransactionInputs(HWND hWnd) {
	FilterBookDropdown(hWnd, L"", false);
	FilterStudentDropdown(hWnd, L"", false);
	FilterAdminDropdown(hWnd, L"", false);
	ResetDateToToday(hWnd, ID_TX_BORROW_DATE);
	ResetDateToToday(hWnd, ID_TX_RETURN_DATE);
	CheckDlgButton(hWnd, ID_TX_RETURNED, BST_UNCHECKED);
}

void RefreshTransactionList(HWND hWnd) {
	HWND hList = GetDlgItem(hWnd, ID_TX_LIST);
	SendMessageW(hList, LB_RESETCONTENT, 0, 0);

	for (const auto& trn : txController.index()) {
		std::wstring bookLabel = trn.bookTitle.empty() ? trn.bookISBN : (trn.bookTitle + L" [" + trn.bookISBN + L"]");
		std::wstring stuLabel = trn.studentName.empty() ? trn.studentId : (trn.studentName + L" (" + trn.studentId + L")");
		std::wstring returnStatus = trn.isReturned
			? (L"Returned: " + trn.returnDate)
			: L"Status: Borrowed";

		std::wstring line = trn.transactionId + L"   |   " + bookLabel + L"   |   " +
			stuLabel + L"   |   Admin: " + trn.adminId + L"   |   Borrowed: " +
			trn.borrowDate + L"   |   " + returnStatus;
		SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)line.c_str());
	}
}

// --- MINIMAL UI LAYOUT (1280 x 720) ---

void CreateControls(HWND hWnd) {
	static HFONT hTabFont = MakeUiFont();

	HWND hTab = CreateWindowW(WC_TABCONTROLW, L"", WS_CHILD | WS_CLIPSIBLINGS | WS_VISIBLE,
		15, 15, 1235, 650, hWnd, (HMENU)ID_TAB, NULL, NULL);
	SendMessageW(hTab, WM_SETFONT, (WPARAM)hTabFont, TRUE);

	TCITEMW tie = {};
	tie.mask = TCIF_TEXT;
	tie.pszText = (LPWSTR)L"Books";       TabCtrl_InsertItem(hTab, 0, &tie);
	tie.pszText = (LPWSTR)L"Admin";       TabCtrl_InsertItem(hTab, 1, &tie);
	tie.pszText = (LPWSTR)L"Student";     TabCtrl_InsertItem(hTab, 2, &tie);
	tie.pszText = (LPWSTR)L"Transaction"; TabCtrl_InsertItem(hTab, 3, &tie);

	// TAB 0: BOOKS
	MakeCtrl(bookUi, L"STATIC", L"Title:", WS_VISIBLE | WS_CHILD, 40, 68, 90, 22, hWnd);
	MakeCtrl(bookUi, L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 135, 65, 500, 26, hWnd, ID_BK_TITLE);
	MakeCtrl(bookUi, L"STATIC", L"Author:", WS_VISIBLE | WS_CHILD, 40, 108, 90, 22, hWnd);
	MakeCtrl(bookUi, L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 135, 105, 500, 26, hWnd, ID_BK_AUTHOR);
	MakeCtrl(bookUi, L"STATIC", L"ISBN:", WS_VISIBLE | WS_CHILD, 40, 148, 90, 22, hWnd);
	MakeCtrl(bookUi, L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 135, 145, 500, 26, hWnd, ID_BK_ISBN);
	MakeCtrl(bookUi, L"BUTTON", L"Add Book", WS_VISIBLE | WS_CHILD, 135, 188, 115, 34, hWnd, ID_BK_ADD);
	MakeCtrl(bookUi, L"BUTTON", L"Update", WS_VISIBLE | WS_CHILD, 260, 188, 110, 34, hWnd, ID_BK_UPDATE);
	MakeCtrl(bookUi, L"BUTTON", L"Delete", WS_VISIBLE | WS_CHILD, 380, 188, 110, 34, hWnd, ID_BK_DELETE);
	MakeCtrl(bookUi, L"LISTBOX", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL,
		40, 242, 1185, 403, hWnd, ID_BK_LIST);

	// TAB 1: ADMIN
	MakeCtrl(adminUi, L"STATIC", L"Name:", WS_CHILD, 40, 68, 95, 22, hWnd);
	MakeCtrl(adminUi, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 140, 65, 500, 26, hWnd, ID_AD_NAME);
	MakeCtrl(adminUi, L"STATIC", L"Role:", WS_CHILD, 40, 108, 95, 22, hWnd);
	MakeCtrl(adminUi, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 140, 105, 500, 26, hWnd, ID_AD_ROLE);
	MakeCtrl(adminUi, L"STATIC", L"(Admin ID is generated automatically upon registration)", WS_CHILD, 140, 142, 450, 22, hWnd);
	MakeCtrl(adminUi, L"BUTTON", L"Add Admin", WS_CHILD, 140, 178, 115, 34, hWnd, ID_AD_ADD);
	MakeCtrl(adminUi, L"BUTTON", L"Update", WS_CHILD, 265, 178, 110, 34, hWnd, ID_AD_UPDATE);
	MakeCtrl(adminUi, L"BUTTON", L"Delete", WS_CHILD, 385, 178, 110, 34, hWnd, ID_AD_DELETE);
	MakeCtrl(adminUi, L"LISTBOX", L"", WS_CHILD | WS_BORDER | LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL,
		40, 234, 1185, 411, hWnd, ID_AD_LIST);

	// TAB 2: STUDENT
	MakeCtrl(studentUi, L"STATIC", L"Student ID:", WS_CHILD, 40, 56, 100, 22, hWnd);
	MakeCtrl(studentUi, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 145, 53, 500, 26, hWnd, ID_ST_ID);
	MakeCtrl(studentUi, L"STATIC", L"Full Name:", WS_CHILD, 40, 90, 100, 22, hWnd);
	MakeCtrl(studentUi, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 145, 87, 500, 26, hWnd, ID_ST_FNAME);
	MakeCtrl(studentUi, L"STATIC", L"Program:", WS_CHILD, 40, 124, 100, 22, hWnd);
	MakeCtrl(studentUi, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 145, 121, 500, 26, hWnd, ID_ST_PROG);
	MakeCtrl(studentUi, L"STATIC", L"Year Level:", WS_CHILD, 40, 158, 100, 22, hWnd);
	MakeCtrl(studentUi, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 145, 155, 500, 26, hWnd, ID_ST_YEAR);
	MakeCtrl(studentUi, L"STATIC", L"Department:", WS_CHILD, 40, 192, 100, 22, hWnd);
	MakeCtrl(studentUi, L"EDIT", L"", WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 145, 189, 500, 26, hWnd, ID_ST_DEPT);
	MakeCtrl(studentUi, L"BUTTON", L"Add Student", WS_CHILD, 145, 226, 120, 32, hWnd, ID_ST_ADD);
	MakeCtrl(studentUi, L"BUTTON", L"Update", WS_CHILD, 275, 226, 110, 32, hWnd, ID_ST_UPDATE);
	MakeCtrl(studentUi, L"BUTTON", L"Delete", WS_CHILD, 395, 226, 110, 32, hWnd, ID_ST_DELETE);
	MakeCtrl(studentUi, L"LISTBOX", L"", WS_CHILD | WS_BORDER | LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL,
		40, 272, 1185, 373, hWnd, ID_ST_LIST);

	// TAB 3: TRANSACTION
	DWORD comboStyle = WS_CHILD | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL;

	MakeCtrl(txUi, L"STATIC", L"Book Name:", WS_CHILD, 40, 63, 85, 22, hWnd);
	MakeCtrl(txUi, L"COMBOBOX", L"", comboStyle, 130, 60, 485, 260, hWnd, ID_TX_BOOK);

	MakeCtrl(txUi, L"STATIC", L"Student:", WS_CHILD, 40, 103, 85, 22, hWnd);
	MakeCtrl(txUi, L"COMBOBOX", L"", comboStyle, 130, 100, 485, 260, hWnd, ID_TX_STU);

	MakeCtrl(txUi, L"STATIC", L"Admin:", WS_CHILD, 40, 143, 85, 22, hWnd);
	MakeCtrl(txUi, L"COMBOBOX", L"", comboStyle, 130, 140, 485, 260, hWnd, ID_TX_ADM);

	MakeCtrl(txUi, L"STATIC", L"Borrow Date:", WS_CHILD, 650, 63, 95, 22, hWnd);
	HWND hBorrowDtp = MakeCtrl(txUi, DATETIMEPICK_CLASSW, L"", WS_CHILD | DTS_SHORTDATECENTURYFORMAT,
		750, 60, 210, 26, hWnd, ID_TX_BORROW_DATE);
	DateTime_SetFormat(hBorrowDtp, L"yyyy-MM-dd");

	MakeCtrl(txUi, L"STATIC", L"Return Date:", WS_CHILD, 650, 103, 95, 22, hWnd);
	HWND hReturnDtp = MakeCtrl(txUi, DATETIMEPICK_CLASSW, L"", WS_CHILD | DTS_SHORTDATECENTURYFORMAT,
		750, 100, 210, 26, hWnd, ID_TX_RETURN_DATE);
	DateTime_SetFormat(hReturnDtp, L"yyyy-MM-dd");

	MakeCtrl(txUi, L"BUTTON", L"Returned", WS_CHILD | BS_AUTOCHECKBOX, 975, 103, 105, 22, hWnd, ID_TX_RETURNED);


	MakeCtrl(txUi, L"BUTTON", L"Save Entry", WS_CHILD, 130, 185, 125, 34, hWnd, ID_TX_ADD);
	MakeCtrl(txUi, L"BUTTON", L"Edit Entry", WS_CHILD, 265, 185, 135, 34, hWnd, ID_TX_UPDATE);
	MakeCtrl(txUi, L"BUTTON", L"Remove Entry", WS_CHILD, 410, 185, 125, 34, hWnd, ID_TX_DELETE);

	MakeCtrl(txUi, L"LISTBOX", L"", WS_CHILD | WS_BORDER | LBS_NOTIFY | WS_VSCROLL | WS_HSCROLL,
		40, 236, 1185, 409, hWnd, ID_TX_LIST);

	SwitchTab(hWnd, 0);
}

// --- WINDOW PROCEDURE ---

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	switch (message) {
	case WM_CREATE:
		CreateControls(hWnd);
		return 0;

	case WM_NOTIFY: {
		LPNMHDR pnm = (LPNMHDR)lParam;
		if (pnm->idFrom == ID_TAB && pnm->code == TCN_SELCHANGE) {
			SwitchTab(hWnd, TabCtrl_GetCurSel(pnm->hwndFrom));
		}
		return 0;
	}
	case WM_ERASEBKGND:
	{
		RECT clientRect;
		GetClientRect(hWnd, &clientRect);
		FillRect((HDC)wParam, &clientRect, g_grayBg);
		return 1;
	}

	case WM_COMMAND: {
		int wmId = LOWORD(wParam);
		int wmEvent = HIWORD(wParam);

		// live filter habang nagta-type sa dropdown
		if (wmEvent == CBN_EDITCHANGE && !filteringDropdown) {
			if (wmId == ID_TX_BOOK) FilterBookDropdown(hWnd, ReadBoxText(hWnd, ID_TX_BOOK), true);
			else if (wmId == ID_TX_STU) FilterStudentDropdown(hWnd, ReadBoxText(hWnd, ID_TX_STU), true);
			else if (wmId == ID_TX_ADM) FilterAdminDropdown(hWnd, ReadBoxText(hWnd, ID_TX_ADM), true);
			break;
		}

		// pag pinindot ang row sa list, lagay sa fields para madali i-edit
		if (wmEvent == LBN_SELCHANGE) {
			if (wmId == ID_BK_LIST) {
				int sel = (int)SendDlgItemMessageW(hWnd, ID_BK_LIST, LB_GETCURSEL, 0, 0);
				const auto& books = bookController.index();
				if (sel >= 0 && sel < static_cast<int>(books.size())) {
					SetDlgItemTextW(hWnd, ID_BK_TITLE, books[sel].title.c_str());
					SetDlgItemTextW(hWnd, ID_BK_AUTHOR, books[sel].author.c_str());
					SetDlgItemTextW(hWnd, ID_BK_ISBN, books[sel].isbn.c_str());
				}
			}
			else if (wmId == ID_AD_LIST) {
				int sel = (int)SendDlgItemMessageW(hWnd, ID_AD_LIST, LB_GETCURSEL, 0, 0);
				const auto& admins = adminController.index();
				if (sel >= 0 && sel < static_cast<int>(admins.size())) {
					SetDlgItemTextW(hWnd, ID_AD_NAME, admins[sel].name.c_str());
					SetDlgItemTextW(hWnd, ID_AD_ROLE, admins[sel].role.c_str());
				}
			}
			else if (wmId == ID_ST_LIST) {
				int sel = (int)SendDlgItemMessageW(hWnd, ID_ST_LIST, LB_GETCURSEL, 0, 0);
				const auto& students = studentController.index();
				if (sel >= 0 && sel < static_cast<int>(students.size())) {
					SetDlgItemTextW(hWnd, ID_ST_ID, students[sel].studentId.c_str());
					SetDlgItemTextW(hWnd, ID_ST_FNAME, students[sel].fname.c_str());
					SetDlgItemTextW(hWnd, ID_ST_PROG, students[sel].program.c_str());
					SetDlgItemTextW(hWnd, ID_ST_YEAR, students[sel].yearLevel.c_str());
					SetDlgItemTextW(hWnd, ID_ST_DEPT, students[sel].department.c_str());
				}
			}
			else if (wmId == ID_TX_LIST) {
				int sel = (int)SendDlgItemMessageW(hWnd, ID_TX_LIST, LB_GETCURSEL, 0, 0);
				const auto& trns = txController.index();
				if (sel >= 0 && sel < static_cast<int>(trns.size())) {
					FilterBookDropdown(hWnd, trns[sel].bookISBN, false);
					FilterStudentDropdown(hWnd, trns[sel].studentId, false);
					FilterAdminDropdown(hWnd, trns[sel].adminId, false);
					ApplyDateString(hWnd, ID_TX_BORROW_DATE, trns[sel].borrowDate);
					if (trns[sel].isReturned) {
						ApplyDateString(hWnd, ID_TX_RETURN_DATE, trns[sel].returnDate);
					}
					else {
						ResetDateToToday(hWnd, ID_TX_RETURN_DATE);
					}
					CheckDlgButton(hWnd, ID_TX_RETURNED, trns[sel].isReturned ? BST_CHECKED : BST_UNCHECKED);
				}
			}
			break;
		}

		switch (wmId) {
			// BOOKS
		case ID_BK_ADD:
			if (!bookController.store(ReadBoxText(hWnd, ID_BK_TITLE), ReadBoxText(hWnd, ID_BK_AUTHOR), ReadBoxText(hWnd, ID_BK_ISBN))) {
				MessageBoxW(hWnd, L"Please complete all required book fields before adding a record.", L"Validation Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearBookInputs(hWnd);
			RefreshBookList(hWnd);
			break;

		case ID_BK_UPDATE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_BK_LIST, LB_GETCURSEL, 0, 0);
			if (!bookController.update(sel, ReadBoxText(hWnd, ID_BK_TITLE), ReadBoxText(hWnd, ID_BK_AUTHOR), ReadBoxText(hWnd, ID_BK_ISBN))) {
				MessageBoxW(hWnd, L"Please select a book record and complete all required fields to update.", L"Update Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearBookInputs(hWnd);
			RefreshBookList(hWnd);
			RefreshTransactionList(hWnd);
			break;
		}

		case ID_BK_DELETE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_BK_LIST, LB_GETCURSEL, 0, 0);
			if (!bookController.destroy(sel)) {
				MessageBoxW(hWnd, L"Please select a book record to delete.", L"Delete Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearBookInputs(hWnd);
			RefreshBookList(hWnd);
			break;
		}

						 // ADMIN
		case ID_AD_ADD:
			if (!adminController.store(ReadBoxText(hWnd, ID_AD_NAME), ReadBoxText(hWnd, ID_AD_ROLE))) {
				MessageBoxW(hWnd, L"Please enter both the administrator's name and role.", L"Validation Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearAdminInputs(hWnd);
			RefreshAdminList(hWnd);
			break;

		case ID_AD_UPDATE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_AD_LIST, LB_GETCURSEL, 0, 0);
			if (!adminController.update(sel, ReadBoxText(hWnd, ID_AD_NAME), ReadBoxText(hWnd, ID_AD_ROLE))) {
				MessageBoxW(hWnd, L"Please select an administrator record and enter both name and role to update.", L"Update Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearAdminInputs(hWnd);
			RefreshAdminList(hWnd);
			break;
		}

		case ID_AD_DELETE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_AD_LIST, LB_GETCURSEL, 0, 0);
			if (!adminController.destroy(sel)) {
				MessageBoxW(hWnd, L"Please select an administrator record to delete.", L"Delete Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearAdminInputs(hWnd);
			RefreshAdminList(hWnd);
			break;
		}

						 // STUDENT
		case ID_ST_ADD:
			if (!studentController.store(ReadBoxText(hWnd, ID_ST_ID), ReadBoxText(hWnd, ID_ST_FNAME),
				ReadBoxText(hWnd, ID_ST_PROG), ReadBoxText(hWnd, ID_ST_YEAR), ReadBoxText(hWnd, ID_ST_DEPT))) {
				MessageBoxW(hWnd, L"Please complete all required student fields before adding a record.", L"Validation Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearStudentInputs(hWnd);
			RefreshStudentList(hWnd);
			break;

		case ID_ST_UPDATE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_ST_LIST, LB_GETCURSEL, 0, 0);
			if (!studentController.update(sel, ReadBoxText(hWnd, ID_ST_ID), ReadBoxText(hWnd, ID_ST_FNAME),
				ReadBoxText(hWnd, ID_ST_PROG), ReadBoxText(hWnd, ID_ST_YEAR), ReadBoxText(hWnd, ID_ST_DEPT))) {
				MessageBoxW(hWnd, L"Please select a student record and complete all required fields to update.", L"Update Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearStudentInputs(hWnd);
			RefreshStudentList(hWnd);
			RefreshTransactionList(hWnd);
			break;
		}

		case ID_ST_DELETE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_ST_LIST, LB_GETCURSEL, 0, 0);
			if (!studentController.destroy(sel)) {
				MessageBoxW(hWnd, L"Please select a student record to delete.", L"Delete Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearStudentInputs(hWnd);
			RefreshStudentList(hWnd);
			break;
		}

						 // TRANSACTION
		case ID_TX_ADD: {
			std::wstring isbn = GrabCodePrefix(ReadBoxText(hWnd, ID_TX_BOOK));
			std::wstring stuId = GrabCodePrefix(ReadBoxText(hWnd, ID_TX_STU));
			std::wstring admId = GrabCodePrefix(ReadBoxText(hWnd, ID_TX_ADM));
			std::wstring borrowDate = ReadDatePicker(hWnd, ID_TX_BORROW_DATE);
			std::wstring returnDate = ReadDatePicker(hWnd, ID_TX_RETURN_DATE);
			bool isReturned = (IsDlgButtonChecked(hWnd, ID_TX_RETURNED) == BST_CHECKED);

			// kinukuha ang title/name kung may match sa existing lists; kung wala, fallback sa input
			std::wstring bookTitle = L"";
			for (const auto& b : bookController.index()) {
				if (b.isbn == isbn) { bookTitle = b.title; break; }
			}
			std::wstring stuName = L"";
			for (const auto& s : studentController.index()) {
				if (s.studentId == stuId) { stuName = s.fname; break; }
			}
			std::wstring admName = L"";
			for (const auto& a : adminController.index()) {
				if (a.adminId == admId) { admName = a.name; break; }
			}

			if (!txController.store(isbn, bookTitle, stuId, stuName, admId, admName, borrowDate, returnDate, isReturned)) {
				MessageBoxW(hWnd,
					L"Unable to save transaction. Please ensure all required transaction details are provided.",
					L"Validation Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearTransactionInputs(hWnd);
			RefreshTransactionList(hWnd);
			break;
		}

		case ID_TX_UPDATE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_TX_LIST, LB_GETCURSEL, 0, 0);
			std::wstring isbn = GrabCodePrefix(ReadBoxText(hWnd, ID_TX_BOOK));
			std::wstring stuId = GrabCodePrefix(ReadBoxText(hWnd, ID_TX_STU));
			std::wstring admId = GrabCodePrefix(ReadBoxText(hWnd, ID_TX_ADM));
			std::wstring borrowDate = ReadDatePicker(hWnd, ID_TX_BORROW_DATE);
			std::wstring returnDate = ReadDatePicker(hWnd, ID_TX_RETURN_DATE);
			bool isReturned = (IsDlgButtonChecked(hWnd, ID_TX_RETURNED) == BST_CHECKED);

			std::wstring bookTitle = L"";
			for (const auto& b : bookController.index()) {
				if (b.isbn == isbn) { bookTitle = b.title; break; }
			}
			std::wstring stuName = L"";
			for (const auto& s : studentController.index()) {
				if (s.studentId == stuId) { stuName = s.fname; break; }
			}
			std::wstring admName = L"";
			for (const auto& a : adminController.index()) {
				if (a.adminId == admId) { admName = a.name; break; }
			}

			if (!txController.update(sel, isbn, bookTitle, stuId, stuName, admId, admName, borrowDate, returnDate, isReturned)) {
				MessageBoxW(hWnd,
					L"Unable to update transaction. Please select a record and complete all required fields.",
					L"Update Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearTransactionInputs(hWnd);
			RefreshTransactionList(hWnd);
			break;
		}

		case ID_TX_DELETE: {
			int sel = (int)SendDlgItemMessageW(hWnd, ID_TX_LIST, LB_GETCURSEL, 0, 0);
			if (!txController.destroy(sel)) {
				MessageBoxW(hWnd, L"Please select a transaction record to delete.", L"Delete Notice", MB_OK | MB_ICONWARNING);
				break;
			}
			ClearTransactionInputs(hWnd);
			RefreshTransactionList(hWnd);
			break;
		}
		}
		return 0;
	}

	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProc(hWnd, message, wParam, lParam);
}


int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
	INITCOMMONCONTROLSEX icex = {};
	icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
	icex.dwICC = ICC_TAB_CLASSES | ICC_DATE_CLASSES;
	InitCommonControlsEx(&icex);

	WNDCLASSW wc = {};
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = L"LibraryManagerWindow";
	wc.hbrBackground = g_grayBg;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	RegisterClassW(&wc);

	HWND hWnd = CreateWindowW(
		L"LibraryManagerWindow", L"Library Manager (MVC)",
		WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 720,
		NULL, NULL, hInstance, NULL
	);

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	MSG msg = {};
	while (GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	return 0;
}