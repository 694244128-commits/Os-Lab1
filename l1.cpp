#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <sys/statvfs.h>
#include <vector>

namespace {

std::string readCpuName() {
    std::ifstream cpuInfo("/proc/cpuinfo");
    std::string line;
    const std::vector<std::string> keys = {"model name", "Hardware", "Model"};

    while (std::getline(cpuInfo, line)) {
        for (const auto& key : keys) {
            const std::string prefix = key + "\t:";
            const std::string alternatePrefix = key + " :";
            if (line.rfind(prefix, 0) == 0 || line.rfind(alternatePrefix, 0) == 0) {
                const auto separator = line.find(':');
                const auto firstCharacter = line.find_first_not_of(" \t", separator + 1);
                if (firstCharacter == std::string::npos) {
                    return {};
                }
                return line.substr(firstCharacter);
            }
        }
    }

    return "ไม่พบข้อมูล CPU";
}

std::string readOsReleaseValue(const std::string& key) {
    std::ifstream osRelease("/etc/os-release");
    std::string line;
    const std::string prefix = key + "=";

    while (std::getline(osRelease, line)) {
        if (line.rfind(prefix, 0) == 0) {
            std::string value = line.substr(prefix.size());
            if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
                value = value.substr(1, value.size() - 2);
            }
            return value;
        }
    }

    return {};
}

void printMemory() {
    std::ifstream memInfo("/proc/meminfo");
    std::string label;
    unsigned long long totalKb = 0;

    while (memInfo >> label) {
        if (label == "MemTotal:") {
            memInfo >> totalKb;
            break;
        }
        memInfo.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    if (totalKb == 0) {
        std::cout << "หน่วยความจำ: ไม่สามารถอ่านข้อมูลได้\n";
        return;
    }

    const double totalGb = static_cast<double>(totalKb) / (1024.0 * 1024.0);
    std::cout << "หน่วยความจำทั้งหมด: " << std::fixed << std::setprecision(2)
              << totalGb << " GiB\n";
}

void printStorage() {
    struct statvfs storageInfo {};
    if (statvfs("/", &storageInfo) != 0) {
        std::cout << "พื้นที่จัดเก็บข้อมูล: ไม่สามารถอ่านข้อมูลได้\n";
        return;
    }

    const long double totalBytes =
        static_cast<long double>(storageInfo.f_blocks) * storageInfo.f_frsize;
    const long double availableBytes =
        static_cast<long double>(storageInfo.f_bavail) * storageInfo.f_frsize;
    const long double totalGb = totalBytes / (1024.0L * 1024.0L * 1024.0L);
    const long double availableGb = availableBytes / (1024.0L * 1024.0L * 1024.0L);

    std::cout << "พื้นที่จัดเก็บข้อมูลของ /: " << std::fixed << std::setprecision(2)
              << totalGb << " GiB ทั้งหมด, ว่าง " << availableGb << " GiB\n";
}

bool isProcessId(const std::string& name) {
    return !name.empty() &&
           std::all_of(name.begin(), name.end(), [](unsigned char character) {
               return std::isdigit(character) != 0;
           });
}

void printProcesses() {
    std::error_code error;
    std::filesystem::directory_iterator processDirectory("/proc", error);
    if (error) {
        std::cout << "ไม่สามารถอ่านรายการ Process ได้: " << error.message() << '\n';
        return;
    }

    std::cout << "Process ที่กำลังทำงาน (PID - ชื่อ):\n";
    for (const auto& entry : processDirectory) {
        const std::string pid = entry.path().filename().string();
        if (!isProcessId(pid)) {
            continue;
        }

        std::ifstream processNameFile(entry.path() / "comm");
        std::string processName;
        if (std::getline(processNameFile, processName)) {
            std::cout << "  " << pid << " - " << processName << '\n';
        }
    }
}

}  // namespace

int main() {
    std::cout << "ข้อมูลระบบ\n";
    std::cout << "ชื่อ CPU: " << readCpuName() << '\n';
    printMemory();

    const std::string osName = readOsReleaseValue("NAME");
    const std::string osVersion = readOsReleaseValue("VERSION");
    std::cout << "ระบบปฏิบัติการ: "
              << (osName.empty() ? "ไม่พบชื่อระบบปฏิบัติการ" : osName);
    if (!osVersion.empty()) {
        std::cout << " " << osVersion;
    }
    std::cout << '\n';

    printStorage();
    printProcesses();
    return 0;
}
