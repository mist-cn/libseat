#ifndef LIBSEAT_STORE_H
#define LIBSEAT_STORE_H

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <direct.h>
#endif

#include "../domain/Models.h"

// ---------------------------------------------------------------------------
// 存储层：只负责「内存 <-> CSV 文件」，不做任何业务判断。
// 所有写操作都走 saveAtomic（先写 .tmp，再改名），避免写到一半崩掉把原文件毁了。
// ---------------------------------------------------------------------------

inline std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == ',') { out.push_back(cur); cur.clear(); }
        else if (c != '\r') cur += c;
    }
    out.push_back(cur);
    return out;
}

inline std::string joinCsv(const std::vector<std::string>& f) {
    std::string s;
    for (std::size_t i = 0; i < f.size(); ++i) {
        if (i) s += ",";
        s += f[i];
    }
    return s;
}

inline bool saveAtomic(const std::string& path, const std::string& content) {
    std::string tmp = path + ".tmp";
    std::string bak = path + ".bak";

    {
        std::ofstream f(tmp.c_str(), std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(content.data(), static_cast<std::streamsize>(content.size()));
        f.flush();
        if (!f) return false;
    }

    std::remove(bak.c_str());
    std::rename(path.c_str(), bak.c_str());          // 原文件可能不存在，失败也没关系

    if (std::rename(tmp.c_str(), path.c_str()) != 0) {
        std::rename(bak.c_str(), path.c_str());      // 改名失败就把备份还原
        return false;
    }
    return true;
}

struct Store {
    std::vector<Zone>       zones;
    std::vector<Seat>       seats;
    std::vector<Student>    students;
    std::vector<Slot>       slots;
    std::vector<Reservation> reservations;
    std::vector<Violation>  violations;
    std::vector<Suspension> suspensions;

    // 内存索引：(seatId, slotId) -> reservationId，只装「有效预约」（Booked / CheckedIn）
    std::map<std::pair<std::string, std::string>, std::string> activeSeatSlot;
    std::map<std::pair<std::string, std::string>, std::string> activeStudentSlot;

    std::string dir;
    std::vector<std::string> loadErrors;

    int slotSeq, resSeq, vioSeq, susSeq;

    Store() : dir("data"), slotSeq(0), resSeq(0), vioSeq(0), susSeq(0) {}

    std::string path(const std::string& name) const { return dir + "/" + name; }

    // ---------------- 加载 ----------------

    // 文件不存在返回 false（不算错误）；存在则把表头之后的行读进 rows
    static bool readRows(const std::string& p, std::vector<std::vector<std::string> >& rows) {
        std::ifstream f(p.c_str());
        if (!f) return false;
        std::string line;
        bool header = true;
        while (std::getline(f, line)) {
            if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
            if (header) { header = false; continue; }
            if (line.empty()) continue;
            rows.push_back(splitCsv(line));
        }
        return true;
    }

    void err(const std::string& file, int lineNo, const std::string& why) {
        std::ostringstream os;
        os << file << " 第 " << lineNo << " 行：" << why;
        loadErrors.push_back(os.str());
    }

    bool loadZones() {
        std::vector<std::vector<std::string> > rows;
        if (!readRows(path("zones.csv"), rows)) return true;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            if (rows[i].size() != 3) { err("zones.csv", (int)i + 2, "列数不对"); continue; }
            Zone z;
            z.id = rows[i][0]; z.name = rows[i][1]; z.enabled = (rows[i][2] == "1");
            zones.push_back(z);
        }
        return true;
    }

    bool loadSeats() {
        std::vector<std::vector<std::string> > rows;
        if (!readRows(path("seats.csv"), rows)) return true;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            if (rows[i].size() != 4) { err("seats.csv", (int)i + 2, "列数不对"); continue; }
            Seat s;
            s.id = rows[i][0]; s.zoneId = rows[i][1];
            s.label = rows[i][2]; s.enabled = (rows[i][3] == "1");
            seats.push_back(s);
        }
        return true;
    }

    bool loadStudents() {
        std::vector<std::vector<std::string> > rows;
        if (!readRows(path("students.csv"), rows)) return true;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            if (rows[i].size() != 3) { err("students.csv", (int)i + 2, "列数不对"); continue; }
            Student s;
            s.id = rows[i][0]; s.name = rows[i][1]; s.enabled = (rows[i][2] == "1");
            students.push_back(s);
        }
        return true;
    }

    bool loadSlots() {
        std::vector<std::vector<std::string> > rows;
        if (!readRows(path("slots.csv"), rows)) return true;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            if (rows[i].size() != 4) { err("slots.csv", (int)i + 2, "列数不对"); continue; }
            Slot s;
            s.id = rows[i][0];
            if (!parseTime(rows[i][1], s.start) || !parseTime(rows[i][2], s.end)) {
                err("slots.csv", (int)i + 2, "时间格式应为 2026-10-05 09:00:00");
                continue;
            }
            s.enabled = (rows[i][3] == "1");
            slots.push_back(s);
        }
        return true;
    }

    bool loadReservations() {
        std::vector<std::vector<std::string> > rows;
        if (!readRows(path("reservations.csv"), rows)) return true;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const std::vector<std::string>& r = rows[i];
            if (r.size() != 11) { err("reservations.csv", (int)i + 2, "列数不对"); continue; }
            Reservation x;
            x.id = r[0]; x.studentId = r[1]; x.seatId = r[2]; x.slotId = r[3];
            x.status = parseStatus(r[4]);
            if (!parseTime(r[5], x.createTime)) { err("reservations.csv", (int)i + 2, "createTime 非法"); continue; }
            if (!r[6].empty()) { x.hasSignIn = parseTime(r[6], x.signInTime); }
            if (!r[7].empty()) { x.hasSignOut = parseTime(r[7], x.signOutTime); }
            if (!r[8].empty()) { parseTime(r[8], x.closeTime); }
            x.closeReason = r[9];
            x.source = parseSource(r[10]);
            reservations.push_back(x);
        }
        return true;
    }

    bool loadViolations() {
        std::vector<std::vector<std::string> > rows;
        if (!readRows(path("violations.csv"), rows)) return true;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            if (rows[i].size() != 5) { err("violations.csv", (int)i + 2, "列数不对"); continue; }
            Violation v;
            v.id = rows[i][0]; v.studentId = rows[i][1];
            v.reservationId = rows[i][2];
            if (!parseTime(rows[i][3], v.confirmTime)) { err("violations.csv", (int)i + 2, "confirmTime 非法"); continue; }
            v.reason = rows[i][4];
            violations.push_back(v);
        }
        return true;
    }

    bool loadSuspensions() {
        std::vector<std::vector<std::string> > rows;
        if (!readRows(path("suspensions.csv"), rows)) return true;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            if (rows[i].size() != 6) { err("suspensions.csv", (int)i + 2, "列数不对"); continue; }
            Suspension s;
            s.id = rows[i][0]; s.studentId = rows[i][1]; s.month = rows[i][2];
            if (!parseTime(rows[i][3], s.startTime) || !parseTime(rows[i][4], s.endTime)) {
                err("suspensions.csv", (int)i + 2, "时间格式非法"); continue;
            }
            s.triggerViolationId = rows[i][5];
            suspensions.push_back(s);
        }
        return true;
    }

    bool loadAll() {
        loadErrors.clear();
        zones.clear(); seats.clear(); students.clear(); slots.clear();
        reservations.clear(); violations.clear(); suspensions.clear();

        loadZones(); loadSeats(); loadStudents(); loadSlots();
        loadReservations(); loadViolations(); loadSuspensions();

        slotSeq = (int)slots.size();
        resSeq  = (int)reservations.size();
        vioSeq  = (int)violations.size();
        susSeq  = (int)suspensions.size();

        rebuildIndexes();
        return loadErrors.empty();
    }

    // ---------------- 保存 ----------------

    std::string dumpZones() const {
        std::ostringstream os;
        os << "id,name,enabled\r\n";
        for (std::size_t i = 0; i < zones.size(); ++i)
            os << zones[i].id << "," << zones[i].name << "," << (zones[i].enabled ? 1 : 0) << "\r\n";
        return os.str();
    }

    std::string dumpSeats() const {
        std::ostringstream os;
        os << "id,zoneId,label,enabled\r\n";
        for (std::size_t i = 0; i < seats.size(); ++i)
            os << seats[i].id << "," << seats[i].zoneId << "," << seats[i].label
               << "," << (seats[i].enabled ? 1 : 0) << "\r\n";
        return os.str();
    }

    std::string dumpStudents() const {
        std::ostringstream os;
        os << "id,name,enabled\r\n";
        for (std::size_t i = 0; i < students.size(); ++i)
            os << students[i].id << "," << students[i].name << ","
               << (students[i].enabled ? 1 : 0) << "\r\n";
        return os.str();
    }

    std::string dumpSlots() const {
        std::ostringstream os;
        os << "id,start,end,enabled\r\n";
        for (std::size_t i = 0; i < slots.size(); ++i)
            os << slots[i].id << "," << formatTime(slots[i].start) << ","
               << formatTime(slots[i].end) << "," << (slots[i].enabled ? 1 : 0) << "\r\n";
        return os.str();
    }

    std::string dumpReservations() const {
        std::ostringstream os;
        os << "id,studentId,seatId,slotId,status,createTime,signInTime,"
              "signOutTime,closeTime,closeReason,source\r\n";
        for (std::size_t i = 0; i < reservations.size(); ++i) {
            const Reservation& r = reservations[i];
            os << r.id << "," << r.studentId << "," << r.seatId << "," << r.slotId << ","
               << statusText(r.status) << "," << formatTime(r.createTime) << ","
               << (r.hasSignIn ? formatTime(r.signInTime) : std::string("")) << ","
               << (r.hasSignOut ? formatTime(r.signOutTime) : std::string("")) << ","
               << (r.closeTime ? formatTime(r.closeTime) : std::string("")) << ","
               << r.closeReason << "," << sourceText(r.source) << "\r\n";
        }
        return os.str();
    }

    std::string dumpViolations() const {
        std::ostringstream os;
        os << "id,studentId,reservationId,confirmTime,reason\r\n";
        for (std::size_t i = 0; i < violations.size(); ++i) {
            const Violation& v = violations[i];
            os << v.id << "," << v.studentId << "," << v.reservationId << ","
               << formatTime(v.confirmTime) << "," << v.reason << "\r\n";
        }
        return os.str();
    }

    std::string dumpSuspensions() const {
        std::ostringstream os;
        os << "id,studentId,month,startTime,endTime,triggerViolationId\r\n";
        for (std::size_t i = 0; i < suspensions.size(); ++i) {
            const Suspension& s = suspensions[i];
            os << s.id << "," << s.studentId << "," << s.month << ","
               << formatTime(s.startTime) << "," << formatTime(s.endTime) << ","
               << s.triggerViolationId << "\r\n";
        }
        return os.str();
    }

    bool saveAll() {
#ifdef _WIN32
        _mkdir(dir.c_str());   // 目录不存在就建一个，已存在会失败但无所谓
#endif
        bool ok = true;
        ok = ok && saveAtomic(path("zones.csv"), dumpZones());
        ok = ok && saveAtomic(path("seats.csv"), dumpSeats());
        ok = ok && saveAtomic(path("students.csv"), dumpStudents());
        ok = ok && saveAtomic(path("slots.csv"), dumpSlots());
        ok = ok && saveAtomic(path("reservations.csv"), dumpReservations());
        ok = ok && saveAtomic(path("violations.csv"), dumpViolations());
        ok = ok && saveAtomic(path("suspensions.csv"), dumpSuspensions());
        return ok;
    }

    // ---------------- 索引 ----------------

    static bool isActive(ResStatus s) {
        return s == ResStatus::Booked || s == ResStatus::CheckedIn;
    }

    void rebuildIndexes() {
        activeSeatSlot.clear();
        activeStudentSlot.clear();
        for (std::size_t i = 0; i < reservations.size(); ++i) {
            const Reservation& r = reservations[i];
            if (!isActive(r.status)) continue;
            activeSeatSlot[std::make_pair(r.seatId, r.slotId)] = r.id;
            activeStudentSlot[std::make_pair(r.studentId, r.slotId)] = r.id;
        }
    }

    // ---------------- 查找 ----------------

    Zone*    findZone(const std::string& id)    { return findIn(zones, id); }
    Seat*    findSeat(const std::string& id)    { return findIn(seats, id); }
    Student* findStudent(const std::string& id) { return findIn(students, id); }
    Slot*    findSlot(const std::string& id)    { return findIn(slots, id); }

    Reservation* findReservation(const std::string& id) {
        for (std::size_t i = 0; i < reservations.size(); ++i)
            if (reservations[i].id == id) return &reservations[i];
        return 0;
    }

    template <typename T>
    static T* findIn(std::vector<T>& v, const std::string& id) {
        for (std::size_t i = 0; i < v.size(); ++i)
            if (v[i].id == id) return &v[i];
        return 0;
    }

    // ---------------- 编号 ----------------

    static std::string makeId(const std::string& prefix, int seq, int width) {
        std::ostringstream os;
        os << prefix << std::setw(width) << std::setfill('0') << seq;
        return os.str();
    }

    std::string nextSlotId() { return makeId("S", ++slotSeq, 4); }
    std::string nextResId()  { return makeId("R", ++resSeq, 6); }
    std::string nextVioId()  { return makeId("V", ++vioSeq, 6); }
    std::string nextSusId()  { return makeId("P", ++susSeq, 4); }
};

#endif // LIBSEAT_STORE_H
