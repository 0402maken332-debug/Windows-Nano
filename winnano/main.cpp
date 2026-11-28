#include <iostream>
#include <fstream>
#include <windows.h>
#include <string>
#include <vector>
HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
SHORT x = 0, y = 0;
std::vector<std::wstring> files;
CONSOLE_SCREEN_BUFFER_INFO csbi;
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
	SHORT width = csbi.dwSize.X;
	DWORD cycle = (files.size() < csbi.srWindow.Bottom) ? files.size() : csbi.srWindow.Bottom-2;
	for (SHORT i = csbi.srWindow.Top; i < cycle; ++i) {
		std::wstring line = files[i];
		if ((SHORT)line.size() < width) {
			line.append(width - line.size(), L' '); // Добиваем строку пробелами до конца экрана
		}
		WriteConsoleOutputCharacterW(hOut, line.c_str(), width, { 0, i }, &n);
	}
	// Затираем строку ниже последней (нужно после Backspace, когда строк стало меньше)
	std::wstring emptyLine(width, L' ');
	WriteConsoleOutputCharacterW(hOut, emptyLine.c_str(), width, { 0, (SHORT)files.size() }, &n);
}

void savefile(const std::string& s) {
	std::wofstream write(s);
	for (auto i : files) {
		write << i << "\n";
	}
	write.close();
}
void editfile(const std::string& s) {
	loadfile(s);
	while (true) {
		render();
		SetConsoleCursorPosition(hOut, { x, y }); // Ставим визуальный курсор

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
		system("cls");
		editfile(s);
	}
	else {
		printhelpcom();
	}
}