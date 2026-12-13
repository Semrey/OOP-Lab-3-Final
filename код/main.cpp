#include <cstdlib>
#include <iostream>
#include <optional>
#include <string_view>

#include "DefaultRenderStyle.h"
#include "FileRenderStyle.h"
#include "GameRunner.h"
#include "LogMessage.h"
#include "Logger.h"
#include "SingleFileLogPolicy.h"
#include "SplitFileLogPolicy.h"
#include "StyledRenderer.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif


int main(int argc, char** argv) {
#ifdef _WIN32
	SetConsoleCP(CP_UTF8);
	SetConsoleOutputCP(CP_UTF8);

	HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD mode = 0;
	GetConsoleMode(hOut, &mode);
	SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif

	StyledRenderer<DefaultRenderStyle> standard(std::cout);
	bool use_file_style = false;
	bool split_logs = false;
	bool invalid_option = false;
	for (int i = 1; i < argc; ++i) {
		const std::string_view option(argv[i]);
		if (option == "--render=file" && !use_file_style) use_file_style = true;
		else if (option == "--log=split" && !split_logs) split_logs = true;
		else invalid_option = true;
	}

	Logger<SingleFileLogPolicy> single;
	Logger<SplitFileLogPolicy> split;
	ILogger& logger = split_logs ? static_cast<ILogger&>(split) : single;
	LogMessage::Write(&logger, LogCategory::kProgramInfo, "Запуск программы");
	if (invalid_option) {
		standard.ShowInvalidLaunchOptions();
		LogMessage::Write(&logger, LogCategory::kProgramError, "Некорректные параметры запуска");
		LogMessage::Write(&logger, LogCategory::kProgramInfo, "Завершение программы");
		if (logger.HasError()) standard.ShowLogWriteError();
		return EXIT_FAILURE;
	}

	std::optional<StyledRenderer<FileRenderStyle>> configured;
	if (use_file_style) {
		const FileRenderStyle file_style;
		if (!file_style.GetError().empty()) {
			LogMessage::Write(&logger, LogCategory::kProgramError, "Ошибка render.txt: ",
			                  file_style.GetError());
		}
		configured.emplace(std::cout, file_style);
	}
	Renderer& renderer = configured ? static_cast<Renderer&>(*configured) : standard;
	InputHandler input(std::cin);
	if (!input.LoadControls("controls.txt")) {
		renderer.ShowControlsFallback();
		LogMessage::Write(&logger, LogCategory::kProgramError, "Ошибка controls.txt: ",
		                  input.GetControlsError());
	}
	GameRunner(input, renderer, SaveManager(), &logger).RunMenu();
	LogMessage::Write(&logger, LogCategory::kProgramInfo, "Завершение программы");
	if (logger.HasError()) renderer.ShowLogWriteError();
	return 0;
}
