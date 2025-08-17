#include <fstream>
#include <mutex>
#include <string>
#include <chrono>
#include <iomanip>
#include <filesystem>
#include <sstream>  // for std::ostringstream
#include <cstring>  // for std::strerror
#include <cerrno>  // for errno

const int MAX_LOG_SIZE = 1024 * 1024 * 100;	// 100 MB

class SimpleLogger {
public:
	static SimpleLogger& Instance() {
		static SimpleLogger instance;
		return instance;
	}

	template <typename T>
	SimpleLogger& operator<<(const T& message) {
		std::lock_guard<std::mutex> lock(logMutex);

		// Check the size of the log file
		if (std::filesystem::exists(logFileName) && std::filesystem::file_size(logFileName) > MAX_LOG_SIZE) {
			archiveLogFile();
		}

		auto now = std::chrono::system_clock::now();
		auto now_c = std::chrono::system_clock::to_time_t(now);
		auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

		std::ostringstream oss;
		oss << std::put_time(std::localtime(&now_c), "[%F %T") << '.' << std::setfill('0') << std::setw(3) << now_ms.count() << "] " << message;
		logFile << oss.str();

		if (logFile.fail()) {
			std::cerr << "Failed to write to log file: " << std::strerror(errno) << std::endl;
		}

		return *this;
	}

	SimpleLogger& operator<<(std::ostream& (*pf)(std::ostream&)) {
		logFile << pf;
		return *this;
	}

private:
	SimpleLogger() {
		std::filesystem::create_directories(logDir);
		logFile.open(logFileName, std::ios::app);
		if (!logFile.is_open()) {
			std::cerr << "Failed to open log file: " << std::strerror(errno) << std::endl;
		}
	}
	~SimpleLogger() { logFile.close(); }

	std::ofstream logFile;
	std::mutex logMutex;
	const std::filesystem::path logDir = "VST_SD/network/";
	const std::filesystem::path logFileName = logDir / "log.txt";

	SimpleLogger(const SimpleLogger&) = delete;
	SimpleLogger& operator=(const SimpleLogger&) = delete;

	void archiveLogFile() {
		// If the log file is too big, archive it and start a new one
		std::filesystem::path newFileName = logFileName.string() + "." + std::to_string(std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()));
		logFile.close();
		std::filesystem::rename(logFileName, newFileName);
		std::string command = "gzip -f " + newFileName.string();
		std::system(command.c_str());
		logFile.open(logFileName);
		if (!logFile.is_open()) {
			std::cerr << "Failed to open log file: " << std::strerror(errno) << std::endl;
		}
	}
};