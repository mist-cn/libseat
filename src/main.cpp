// ---------------------------------------------------------------------------
// 图书馆座位预约系统 —— 起步骨架 v0.1
//
// 编译：Dev-C++ 打开本文件，F11（编译运行）
//       或命令行： g++ -std=c++11 -Wall -Wextra src/main.cpp -o libseat.exe
//
// 已完成：基础数据、时段、预约、取消、CSV 持久化、业务时钟
// 待完成：签到 / 签退 / 超时检查 / 违约暂停 / 使用报表  ← 搜 "TODO(你来实现)"
// ---------------------------------------------------------------------------
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>

#include "util/Result.h"
#include "util/TimeUtil.h"
#include "domain/Models.h"
#include "repository/Store.h"
#include "service/DisciplineService.h"
#include "service/BookingService.h"
#include "service/AttendanceService.h"
#include "service/ReportService.h"

// ------------------------------------------------------------------ 输入工具

static std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) return "";
    while (!s.empty() && (s[s.size() - 1] == '\r' || s[s.size() - 1] == '\n'))
        s.erase(s.size() - 1);
    return s;
}

static int readInt(const std::string& prompt, int lo, int hi) {
    for (;;) {
        std::string s = readLine(prompt);
        if (s.empty()) { std::cout << "  请输入数字\n"; continue; }
        bool ok = true;
        int v = 0;
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (s[i] < '0' || s[i] > '9') { ok = false; break; }
            v = v * 10 + (s[i] - '0');
            if (v > 100000) { ok = false; break; }
        }
        if (!ok || v < lo || v > hi) {
            std::cout << "  请输入 " << lo << " 到 " << hi << " 之间的数字\n";
            continue;
        }
        return v;
    }
}

// ------------------------------------------------------------------ 业务时钟

static TimePoint loadClock(Store& st) {
    std::ifstream f(st.path("clock.txt").c_str());
    std::string line;
    if (std::getline(f, line)) {
        while (!line.empty() && (line[line.size() - 1] == '\r' || line[line.size() - 1] == '\n'))
            line.erase(line.size() - 1);
        TimePoint t = 0;
        if (parseTime(line, t)) return t;
    }
    return static_cast<TimePoint>(std::time(0));   // 首次运行用系统时间
}

static void saveClock(Store& st, TimePoint t) {
    saveAtomic(st.path("clock.txt"), formatTime(t) + "\r\n");
}

// ------------------------------------------------------------------ 示例数据

static void seedDemo(Store& st) {
    if (!st.seats.empty() || !st.slots.empty()) {
        std::cout << "  已有数据，跳过初始化\n";
        return;
    }
    Zone z; z.id = "Z01"; z.name = "三楼自习区"; z.enabled = true;
    st.zones.push_back(z);

    const char* labels[5] = { "靠窗单人位", "靠窗单人位", "过道位", "四人桌", "四人桌" };
    for (int i = 0; i < 5; ++i) {
        Seat s;
        s.id = std::string("A0") + char('1' + i);
        s.zoneId = "Z01";
        s.label = labels[i];
        s.enabled = true;
        st.seats.push_back(s);
    }

    const char* sids[3] = { "S001", "S002", "S003" };
    const char* snames[3] = { "张甲", "李乙", "王丙" };
    for (int i = 0; i < 3; ++i) {
        Student s;
        s.id = sids[i]; s.name = snames[i]; s.enabled = true;
        st.students.push_back(s);
    }

    Slot sl;
    sl.id = "S0001";
    parseTime("2026-10-05 09:00:00", sl.start);
    parseTime("2026-10-05 10:00:00", sl.end);
    sl.enabled = true;
    st.slots.push_back(sl);
    st.slotSeq = 1;

    st.saveAll();
    std::cout << "  已生成示例数据：区域 Z01、座位 A01-A05、学生 S001-S003、时段 S0001\n";
}

// ------------------------------------------------------------------ 展示

static void showData(Store& st) {
    std::cout << "\n--- 区域 ---\n";
    for (std::size_t i = 0; i < st.zones.size(); ++i)
        std::cout << "  " << st.zones[i].id << "  " << st.zones[i].name
                  << (st.zones[i].enabled ? "" : "  [已停用]") << "\n";

    std::cout << "--- 座位 ---\n";
    for (std::size_t i = 0; i < st.seats.size(); ++i)
        std::cout << "  " << st.seats[i].id << "  " << st.seats[i].zoneId << "  "
                  << st.seats[i].label << (st.seats[i].enabled ? "" : "  [已停用]") << "\n";

    std::cout << "--- 学生 ---\n";
    for (std::size_t i = 0; i < st.students.size(); ++i)
        std::cout << "  " << st.students[i].id << "  " << st.students[i].name
                  << (st.students[i].enabled ? "" : "  [已停用]") << "\n";

    std::cout << "--- 时段 ---\n";
    for (std::size_t i = 0; i < st.slots.size(); ++i)
        std::cout << "  " << st.slots[i].id << "  " << formatTime(st.slots[i].start)
                  << " ~ " << formatTime(st.slots[i].end)
                  << (st.slots[i].enabled ? "" : "  [已停用]") << "\n";

    std::cout << "--- 预约 ---\n";
    if (st.reservations.empty()) std::cout << "  （空）\n";
    for (std::size_t i = 0; i < st.reservations.size(); ++i) {
        const Reservation& r = st.reservations[i];
        std::cout << "  " << r.id << "  " << r.studentId << "  " << r.seatId
                  << "  " << r.slotId << "  " << statusCn(r.status);
        if (r.hasSignIn) std::cout << "  签到:" << formatTime(r.signInTime);
        if (r.hasSignOut) std::cout << "  签退:" << formatTime(r.signOutTime);
        std::cout << "\n";
    }
    std::cout << "\n";
}

// ------------------------------------------------------------------ 数据目录

// Dev-C++ 把 exe 生成在 src/ 下，运行时工作目录就是 src/，
// 这时相对路径 "data" 会落到 src/data（而不是项目根目录的 data）。
// 所以这里优先认「带 .gitkeep 的 data」——那就是仓库里真正的数据目录。
static bool readable(const std::string& p) {
    std::ifstream f(p.c_str());
    return f.good();
}

static std::string detectDataDir() {
    if (readable("data/.gitkeep"))     return "data";
    if (readable("../data/.gitkeep"))  return "../data";
    if (readable("data/seats.csv"))    return "data";
    if (readable("../data/seats.csv")) return "../data";
    return "data";
}

// ------------------------------------------------------------------ 主程序

int main() {
#ifdef _WIN32
    system("chcp 65001 > nul");   // 让控制台按 UTF-8 显示中文
#endif

    Store st;
    st.dir = detectDataDir();
    if (!st.loadAll()) {
        std::cout << "数据文件有 " << st.loadErrors.size() << " 处问题：\n";
        for (std::size_t i = 0; i < st.loadErrors.size(); ++i)
            std::cout << "  - " << st.loadErrors[i] << "\n";
        std::cout << "为避免覆盖已有数据，程序已停止。请先修好这些文件再启动。\n";
        return 1;
    }

    DisciplineService disc(st);
    BookingService booking(st, disc);
    AttendanceService att(st, disc);
    ReportService report(st);

    TimePoint now = loadClock(st);

    for (;;) {
        std::cout << "\n========== 图书馆座位预约系统 v0.1 ==========\n";
        std::cout << "业务时间：" << formatTime(now) << "\n";
        std::cout << "--------------------------------------------\n";
        std::cout << "  1. 查看基础数据\n";
        std::cout << "  2. 新建预约\n";
        std::cout << "  3. 取消预约\n";
        std::cout << "  4. 签到            [TODO]\n";
        std::cout << "  5. 签退            [TODO]\n";
        std::cout << "  6. 检查超时        [TODO]\n";
        std::cout << "  7. 使用报表        [TODO]\n";
        std::cout << "  8. 系统设置\n";
        std::cout << "  0. 退出\n";
        std::cout << "--------------------------------------------\n";

        int c = readInt("请选择：", 0, 8);

        if (c == 0) {
            saveClock(st, now);
            std::cout << "已退出，业务时间已保存。\n";
            break;
        } else if (c == 1) {
            showData(st);
        } else if (c == 2) {
            std::cout << "\n--- 新建预约 ---\n";
            for (std::size_t i = 0; i < st.slots.size(); ++i)
                std::cout << "  时段 " << st.slots[i].id << "  "
                          << formatTime(st.slots[i].start) << " ~ "
                          << formatTime(st.slots[i].end) << "\n";
            std::string sid = readLine("学号：");
            std::string seatId = readLine("座位号：");
            std::string slotId = readLine("时段号：");
            Result r = booking.book(sid, seatId, slotId, now);
            if (r.ok) std::cout << "[结果] 预约成功\n";
            else      std::cout << "[结果] 失败：" << r.message << "\n";
        } else if (c == 3) {
            std::string rid = readLine("预约号：");
            Result r = booking.cancel(rid, now);
            if (r.ok) std::cout << "[结果] 取消成功\n";
            else      std::cout << "[结果] 失败：" << r.message << "\n";
        } else if (c == 4) {
            std::string rid = readLine("预约号：");
            Result r = att.checkIn(rid, now);
            if (r.ok) std::cout << "[结果] 签到成功\n";
            else      std::cout << "[结果] 失败：" << r.message << "\n";
        } else if (c == 5) {
            std::string rid = readLine("预约号：");
            Result r = att.checkOut(rid, now);
            if (r.ok) std::cout << "[结果] 签退成功\n";
            else      std::cout << "[结果] 失败：" << r.message << "\n";
        } else if (c == 6) {
            int n = att.sweepNoShow(now);
            std::cout << "[结果] 本次处理超时预约 " << n << " 条\n";
        } else if (c == 7) {
            std::string slotId = readLine("时段号：");
            SlotReport rep = report.buildSlotReport(slotId);
            std::cout << "  有效预约 " << rep.activeBookings
                      << " / 签到 " << rep.checkIns
                      << " / 违约 " << rep.noShows << "\n";
            std::cout << "  开放座位分钟 " << rep.openMinutes
                      << " / 实际使用分钟 " << rep.usedMinutes << "\n";
            std::cout << "  使用率：" << report.rateText(rep) << "\n";
        } else if (c == 8) {
            std::cout << "\n  1. 设置业务时间\n";
            std::cout << "  2. 生成示例数据\n";
            std::cout << "  3. 重新加载数据\n";
            std::cout << "  0. 返回\n";
            int k = readInt("  请选择：", 0, 3);
            if (k == 1) {
                std::string s = readLine("  输入业务时间（如 2026-10-05 09:16:00）：");
                TimePoint t = 0;
                if (parseTime(s, t)) {
                    now = t;
                    saveClock(st, now);
                    std::cout << "  [结果] 业务时间已设为 " << formatTime(now) << "\n";
                } else {
                    std::cout << "  [结果] 格式不对，应为 2026-10-05 09:16:00\n";
                }
            } else if (k == 2) {
                seedDemo(st);
            } else if (k == 3) {
                st.loadAll();
                std::cout << "  [结果] 已重新加载\n";
            }
        }
    }
    return 0;
}
