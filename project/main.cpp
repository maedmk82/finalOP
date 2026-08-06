#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <algorithm>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#endif

// ======================== تنظیمات کنسول ========================
void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);         // پشتیبانی از یونیکد
    system("cls");
#else
    std::cout << "\033[2J\033[H";       // پاک کردن صفحه در ترمینال‌های ANSI
#endif
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    std::cout << "\033[2J\033[H";
#endif
}

// ======================== رنگ‌های ANSI ===========================
namespace Color {
    const std::string RESET   = "\033[0m";
    const std::string RED     = "\033[31m";
    const std::string GREEN   = "\033[32m";
    const std::string YELLOW  = "\033[33m";
    const std::string BLUE    = "\033[34m";
    const std::string MAGENTA = "\033[35m";
    const std::string CYAN    = "\033[36m";
    const std::string WHITE   = "\033[37m";
    const std::string BOLD    = "\033[1m";

    std::string paint(const std::string& text, const std::string& color) {
        return color + text + RESET;
    }
}

// ====================== ساختار پروژه =============================
struct Project {
    std::string name;
    int width;
    int height;
    std::string lastEditTime;   // زمان آخرین ویرایش به صورت رشته

    Project() : width(800), height(600), lastEditTime("N/A") {}
    Project(const std::string& n, int w, int h, const std::string& t)
        : name(n), width(w), height(h), lastEditTime(t) {}
};

// ============== مدیریت پروژه‌های اخیر ============================
class RecentProjectsManager {
    std::vector<Project> recentList;
    const std::string filename = "recent.dat";
    const int MAX_RECENT = 5;

public:
    void load() {
        std::ifstream file(filename);
        if (!file) return;   // فایل وجود ندارد، لیست خالی می‌ماند

        std::string line;
        while (std::getline(file, line)) {
            if (recentList.size() >= MAX_RECENT) break;
            std::istringstream iss(line);
            std::string name, time;
            int w, h;
            char delim;
            if (std::getline(iss, name, '|') &&
                (iss >> w >> delim >> h >> delim) &&
                std::getline(iss, time)) {
                recentList.emplace_back(name, w, h, time);
            }
        }
    }

    void save() const {
        std::ofstream file(filename);
        if (!file) {
            std::cerr << "Error: cannot write to recent.dat\n";
            return;
        }
        for (const auto& proj : recentList) {
            file << proj.name << "|" << proj.width << "|" << proj.height
                 << "|" << proj.lastEditTime << "\n";
        }
    }

    void addProject(const Project& proj) {
        // حذف پروژه تکراری اگر وجود داشته باشد
        recentList.erase(
            std::remove_if(recentList.begin(), recentList.end(),
                [&](const Project& p) { return p.name == proj.name; }),
            recentList.end());
        // اضافه به ابتدای لیست
        recentList.insert(recentList.begin(), proj);
        // نگه‌داشتن تنها MAX_RECENT مورد
        if (recentList.size() > MAX_RECENT)
            recentList.resize(MAX_RECENT);
        save();
    }

    const std::vector<Project>& getList() const { return recentList; }

    Project selectProject(int index) const {
        if (index >= 0 && index < static_cast<int>(recentList.size()))
            return recentList[index];
        return Project();  // بازگشت پروژه پیش‌فرض در صورت نامعتبر بودن
    }

    void display() const {
        if (recentList.empty()) {
            std::cout << Color::paint("No recent projects.\n", Color::YELLOW);
            return;
        }
        std::cout << Color::paint("Recent Projects:\n", Color::CYAN);
        for (size_t i = 0; i < recentList.size(); ++i) {
            std::cout << "  " << i + 1 << ". " << recentList[i].name
                      << " (" << recentList[i].width << "x" << recentList[i].height
                      << ") - Last edit: " << recentList[i].lastEditTime << "\n";
        }
    }
};

// ====================== متغیرهای سراسری =========================
RecentProjectsManager recentMgr;
int defaultWidth  = 800;    // ابعاد پیش‌فرض بوم
int defaultHeight = 600;
Project currentProject;     // پروژه فعال (در این نسخه ساده)

// ====================== ابزارهای کمکی ============================
std::string getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&tt);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

int readInt(const std::string& prompt, int minVal, int maxVal) {
    int value;
    while (true) {
        std::cout << prompt;
        std::string input;
        std::getline(std::cin, input);
        std::istringstream iss(input);
        if (iss >> value && value >= minVal && value <= maxVal) {
            return value;
        }
        std::cout << Color::paint("Invalid input. Please try again.\n", Color::RED);
    }
}

std::string readString(const std::string& prompt) {
    std::cout << prompt;
    std::string input;
    std::getline(std::cin, input);
    return input;
}

// ترسیم کادر ساده با کاراکترهای یونیکد
void drawBox(const std::string& title, const std::vector<std::string>& items,
             bool showNumbers = true) {
    const int width = 40;  // عرض کادر
    std::cout << Color::paint("┌", Color::CYAN)
              << std::string(width - 2, '─')
              << Color::paint("┐\n", Color::CYAN);

    // عنوان
    std::cout << Color::paint("│ ", Color::CYAN)
              << Color::paint(title, Color::BOLD + Color::GREEN);
    int titleLen = title.length();
    std::cout << std::string(width - titleLen - 3, ' ')
              << Color::paint("│\n", Color::CYAN);

    // جداکننده
    std::cout << Color::paint("├", Color::CYAN)
              << std::string(width - 2, '─')
              << Color::paint("┤\n", Color::CYAN);

    // آیتم‌ها
    for (size_t i = 0; i < items.size(); ++i) {
        std::cout << Color::paint("│ ", Color::CYAN);
        if (showNumbers)
            std::cout << Color::paint(std::to_string(i + 1) + ". ", Color::YELLOW);
        std::cout << items[i];
        int printed = (showNumbers ? 4 : 0) + items[i].length(); // تقریبی
        std::cout << std::string(width - printed - 3, ' ')
                  << Color::paint("│\n", Color::CYAN);
    }

    // پایین کادر
    std::cout << Color::paint("└", Color::CYAN)
              << std::string(width - 2, '─')
              << Color::paint("┘\n", Color::CYAN);
}

// ====================== گزینه‌های منو ============================
namespace MenuActions {

    // 1) ایجاد پروژه جدید
    void createNewProject() {
        clearScreen();
        std::cout << Color::paint("=== Create New Project ===\n", Color::BOLD + Color::BLUE);

        std::string name = readString("Enter project name: ");
        if (name.empty()) {
            std::cout << Color::paint("Project name cannot be empty. Operation cancelled.\n", Color::RED);
            return;
        }

        // انتخاب ابعاد
        std::cout << "\nSelect canvas dimensions:\n";
        std::cout << "1. Use default (" << defaultWidth << "x" << defaultHeight << ")\n";
        std::cout << "2. A3 (420x297)\n";
        std::cout << "3. A4 (297x210)\n";
        std::cout << "4. Custom\n";
        int choice = readInt("Your choice (1-4): ", 1, 4);
        int w, h;
        switch (choice) {
            case 1: w = defaultWidth; h = defaultHeight; break;
            case 2: w = 420; h = 297; break;
            case 3: w = 297; h = 210; break;
            case 4:
                w = readInt("Width: ", 10, 10000);
                h = readInt("Height: ", 10, 10000);
                break;
            default: w = defaultWidth; h = defaultHeight;
        }

        // ساخت پروژه و اضافه به لیست اخیر
        currentProject = Project(name, w, h, getCurrentTime());
        recentMgr.addProject(currentProject);

        std::cout << Color::paint("\nProject '" + name + "' created successfully!\n", Color::GREEN);
        std::cout << "Canvas: " << w << "x" << h << "\n";
    }

    // 2) باز کردن پروژه قبلی (زیرمنو)
    void openPreviousProject() {
        clearScreen();
        std::cout << Color::paint("=== Open Previous Project ===\n", Color::BOLD + Color::BLUE);
        std::cout << "1. From recent projects\n";
        std::cout << "2. Browse file system\n";
        std::cout << "3. Back\n";
        int choice = readInt("Your choice: ", 1, 3);

        if (choice == 3) return;

        if (choice == 1) {
            const auto& recent = recentMgr.getList();
            if (recent.empty()) {
                std::cout << Color::paint("No recent projects.\n", Color::YELLOW);
                return;
            }
            recentMgr.display();
            int idx = readInt("Select project number (0 to cancel): ", 0, recent.size());
            if (idx == 0) return;
            currentProject = recentMgr.selectProject(idx - 1);
            // به‌روزرسانی زمان ویرایش و انتقال به بالای لیست
            currentProject.lastEditTime = getCurrentTime();
            recentMgr.addProject(currentProject);
            std::cout << Color::paint("Opened project: " + currentProject.name + "\n", Color::GREEN);
        }
        else if (choice == 2) {
            std::string path = readString("Enter project file path: ");
            if (!std::filesystem::exists(path)) {
                std::cout << Color::paint("File not found.\n", Color::RED);
                return;
            }
            // در این نسخه، فقط بررسی وجود فایل؛ بارگذاری واقعی نیاز به ساختار پیچیده‌تر دارد
            // فرض می‌کنیم نام پروژه از نام فایل استخراج می‌شود
            std::string projName = std::filesystem::path(path).stem().string();
            currentProject = Project(projName, defaultWidth, defaultHeight, getCurrentTime());
            recentMgr.addProject(currentProject);
            std::cout << Color::paint("Opened: " + projName + "\n", Color::GREEN);
        }
    }

    // 3) انتخاب ابعاد بوم (تنظیم پیش‌فرض)
    void selectCanvasDimensions() {
        clearScreen();
        std::cout << Color::paint("=== Select Default Canvas Dimensions ===\n", Color::BOLD + Color::BLUE);
        std::cout << "Current default: " << defaultWidth << "x" << defaultHeight << "\n\n";
        std::cout << "1. A3 (420x297)\n";
        std::cout << "2. A4 (297x210)\n";
        std::cout << "3. Custom\n";
        std::cout << "4. Keep current\n";
        int choice = readInt("Your choice (1-4): ", 1, 4);
        switch (choice) {
            case 1: defaultWidth = 420; defaultHeight = 297; break;
            case 2: defaultWidth = 297; defaultHeight = 210; break;
            case 3:
                defaultWidth  = readInt("Width: ", 10, 10000);
                defaultHeight = readInt("Height: ", 10, 10000);
                break;
            case 4: break;
        }
        std::cout << Color::paint("Default canvas set to " + std::to_string(defaultWidth)
                                  + "x" + std::to_string(defaultHeight) + "\n", Color::GREEN);
    }

    // 4) نمایش پروژه‌های اخیر
    void showRecentProjects() {
        clearScreen();
        std::cout << Color::paint("=== Recent Projects (max 5) ===\n", Color::BOLD + Color::BLUE);
        recentMgr.display();
    }

    // 5) خروج
    void exitProgram() {
        std::cout << Color::paint("Exiting Proteus Startup Menu. Goodbye!\n", Color::MAGENTA);
    }
}

// ====================== منوی اصلی ================================
void showMainMenu() {
    clearScreen();
    drawBox("PROTEUS STARTUP MENU", {
        "Create New Project",
        "Open Previous Project",
        "Select Canvas Dimensions",
        "Recent Projects",
        "Exit"
    });
}

// ====================== برنامه اصلی =============================
int main() {
    setupConsole();

    // بارگذاری پروژه‌های اخیر از فایل
    recentMgr.load();

    bool running = true;
    while (running) {
        showMainMenu();
        int choice = readInt("Please select an option (1-5): ", 1, 5);

        switch (choice) {
            case 1: MenuActions::createNewProject(); break;
            case 2: MenuActions::openPreviousProject(); break;
            case 3: MenuActions::selectCanvasDimensions(); break;
            case 4: MenuActions::showRecentProjects(); break;
            case 5:
                MenuActions::exitProgram();
                running = false;
                break;
        }

        if (running) {
            std::cout << "\nPress Enter to continue...";
            std::cin.get();   // منتظر Enter
        }
    }

    return 0;
}
