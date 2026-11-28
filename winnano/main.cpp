#include <iostream>
#include <fstream>
#include <windows.h>
#include <string>
#include <vector>
HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
SHORT x = 0, y = 0;
SHORT top = 0;
std::vector<std::wstring> files;
CONSOLE_SCREEN_BUFFER_INFO csbi;
void enterAltScreen() {
	DWORD mode, n;
	GetConsoleMode(hOut, &mode);
	SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING); // включаем ESC-последовательности
	WriteConsoleW(hOut, L"\x1b[?1049h", 8, &n, nullptr);            // перейти на альтернативный экран
}

void leaveAltScreen() {
	DWORD n;
	WriteConsoleW(hOut, L"\x1b[?1049l", 8, &n, nullptr);            // вернуть обычный экран
}
void printhelpcom() {
	std::cout << "Winnano a text editor like linux nano\n-- winnano txt_filename(test.txt)";
}
// 1. Загрузка файла в память (один раз при запуске)
void loadfile(const std::string& s) {
	std::wifstream read(s);
	std::wstring temp;
	while (std::getline(read, temp)) {
		files.push_back(temp);
	}
	if (files.empty()) {
		files.push_back(L""); // Чтобы можно было писать в пустой файл
	}
}

// 2. Отрисовка вектора на экран
void render() {
	DWORD n;
	GetConsoleScreenBufferInfo(hOut, &csbi);
	SHORT w = csbi.srWindow.Right - csbi.srWindow.Left + 1;
	SHORT h = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
	SHORT textH = h - 1;                     // последняя строка окна — статус

	// прокрутка считается по ОБЛАСТИ ТЕКСТА, а не по всему окну
	if (y < top)          top = y;
	if (y >= top + textH) top = y - textH + 1;

	for (SHORT row = 0; row < textH; ++row) {
		size_t idx = top + row;
		std::wstring line = idx < files.size() ? files[idx] : L"";
		line.resize(w, L' ');
		COORD pos = { 0, (SHORT)(csbi.srWindow.Top + row) };
		WriteConsoleOutputCharacterW(hOut, line.c_str(), w, pos, &n);
		FillConsoleOutputAttribute(hOut, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
			w, pos, &n);   // обычный цвет для текста
	}

	// статус-строка: подсказки + позиция курсора
	std::wstring status = L" Esc - exit | Ctrl+S - save | Ln " + std::to_wstring(y + 1)
		+ L", Col " + std::to_wstring(x + 1);
	status.resize(w, L' ');
	COORD spos = { 0, csbi.srWindow.Bottom };
	WriteConsoleOutputCharacterW(hOut, status.c_str(), w, spos, &n);
	FillConsoleOutputAttribute(hOut, BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE,
		w, spos, &n);       // чёрный текст на белом фоне, как в nano

	SetConsoleCursorPosition(hOut, { x, (SHORT)(csbi.srWindow.Top + y - top) });
}

void savefile(const std::string& s) {
	std::wofstream write(s);
	for (const auto& i : files) {
		write << i << "\n";
	}
	write.close();
}
void editfile(const std::string& s) {
	loadfile(s);
	while (true) {
		render();

		INPUT_RECORD rec; // запись кнопок
		DWORD n;
		ReadConsoleInputW(hIn, &rec, 1, &n); 

		if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) { // если является кнопкой и нажата
			const KEY_EVENT_RECORD& k = rec.Event.KeyEvent; // кнопка
			

			if (k.wVirtualKeyCode == VK_ESCAPE) { // Выход и сохранение по Esc
				system("cls");
				break;
			}
			else if ((k.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) && k.wVirtualKeyCode == 0x53) { // какая-то мега интересная проверка на контрол
				savefile(s);
			}
			else if (k.wVirtualKeyCode == VK_DOWN) {
				if (files.empty() || y + 1 >= (SHORT)files.size()) {
					continue;
				}
				y++;
				if (x > (SHORT)files[y].size()) {
					x = (SHORT)files[y].size();
				}
			}
			else if (k.wVirtualKeyCode == VK_UP) {
				if (y == 0) {// чекаем не улетаем ли мы
					continue;
				}
				else if (x > files[y - 1].size()) {// чекаем не улетаем ли мы
					x = (SHORT)files[y - 1].size();
				}
				y--;
			}
			else if (k.wVirtualKeyCode == VK_RIGHT) {
				if (x == files[y].size()) {// чекаем не улетаем ли мы
					continue;
				}
				x++;
			}
			else if (k.wVirtualKeyCode == VK_LEFT) {
				if (x == 0) { // чекаем не улетаем ли мы
					continue;
				}
				x--;
			}
			else if (k.wVirtualKeyCode == VK_RETURN) {
				std::wstring tail = files[y].substr(x);
				files[y].erase(x);
				files.insert(files.begin() + y + 1, tail);
				y++;
				x = 0;
			}
			else if (k.wVirtualKeyCode == VK_BACK) {
				if (x > 0 and y >= 0) {
					files[y].erase(x-1, 1);
					x--;
				}
				else if (x == 0 and y>0) {
					x = (SHORT)files[y - 1].size();
					files[y - 1] += files[y]; // Переносим остаток текста на верхнюю строку
					files.erase(files.begin() + y); // Удаляем старую строку из вектора
					y--;
				}
				else if (x == 0 and y == 0) {
					continue;
				}
			}
			else if (k.uChar.UnicodeChar >= 32) { // Обычные печатные символы
				files[y].insert(x, 1, k.uChar.UnicodeChar);
				x++; // Сдвигаем курсор вправо после ввода
			}
		}
	}
}
int main(int argc, char* argv[]) {
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);
	if (argc < 2) {
		printhelpcom();
		return 0;
	}
	std::string s = argv[1];
	if (s.substr(s.size() - 4) == ".txt"){
		enterAltScreen();
		editfile(s);
		leaveAltScreen();
	}
	else {
		printhelpcom();
	}
}