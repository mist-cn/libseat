#ifndef LIBSEAT_MODELS_H
#define LIBSEAT_MODELS_H

#include <string>
#include "../util/TimeUtil.h"

// ---------------------------------------------------------------------------
// 七个业务对象，字段与《指导书》3.1 节一一对应。
// 这里只放数据，不放任何业务判断 —— 业务判断在 service/ 里。
// ---------------------------------------------------------------------------

// 预约状态：对应指导书 3.2 的状态机
//   Booked ──签到──> CheckedIn ──签退──> Completed
//     ├──取消──> Cancelled
//     └──超时──> NoShow
enum class ResStatus { Booked, CheckedIn, Completed, Cancelled, NoShow };

// 预约来源：V1.0 只有 Normal；V2.0 的候补递补会产生 Waitlist
enum class Source { Normal, Waitlist };

inline std::string statusText(ResStatus s) {
    switch (s) {
        case ResStatus::Booked:    return "Booked";
        case ResStatus::CheckedIn: return "CheckedIn";
        case ResStatus::Completed: return "Completed";
        case ResStatus::Cancelled: return "Cancelled";
        case ResStatus::NoShow:    return "NoShow";
    }
    return "Booked";
}

inline ResStatus parseStatus(const std::string& s) {
    if (s == "CheckedIn") return ResStatus::CheckedIn;
    if (s == "Completed") return ResStatus::Completed;
    if (s == "Cancelled") return ResStatus::Cancelled;
    if (s == "NoShow")    return ResStatus::NoShow;
    return ResStatus::Booked;
}

inline std::string sourceText(Source s) {
    return s == Source::Waitlist ? "WAITLIST" : "NORMAL";
}

inline Source parseSource(const std::string& s) {
    return s == "WAITLIST" ? Source::Waitlist : Source::Normal;
}

// 状态的中文名，给界面用
inline std::string statusCn(ResStatus s) {
    switch (s) {
        case ResStatus::Booked:    return "已预约";
        case ResStatus::CheckedIn: return "已签到";
        case ResStatus::Completed: return "已完成";
        case ResStatus::Cancelled: return "已取消";
        case ResStatus::NoShow:    return "违约释放";
    }
    return "未知";
}

struct Zone {
    std::string id;
    std::string name;
    bool enabled;
    Zone() : enabled(true) {}
};

struct Seat {
    std::string id;
    std::string zoneId;
    std::string label;
    bool enabled;
    Seat() : enabled(true) {}
};

struct Student {
    std::string id;
    std::string name;
    bool enabled;
    Student() : enabled(true) {}
};

// 时段：date 由 start 推导（dayKey(start)），不单独存，避免两处真相
struct Slot {
    std::string id;
    TimePoint start;
    TimePoint end;
    bool enabled;
    Slot() : start(0), end(0), enabled(true) {}
};

struct Reservation {
    std::string id;
    std::string studentId;
    std::string seatId;
    std::string slotId;
    ResStatus status;
    TimePoint createTime;
    bool hasSignIn;
    TimePoint signInTime;
    bool hasSignOut;
    TimePoint signOutTime;
    TimePoint closeTime;
    std::string closeReason;
    Source source;

    Reservation()
        : status(ResStatus::Booked), createTime(0),
          hasSignIn(false), signInTime(0),
          hasSignOut(false), signOutTime(0),
          closeTime(0), source(Source::Normal) {}
};

struct Violation {
    std::string id;
    std::string studentId;
    std::string reservationId;
    TimePoint confirmTime;
    std::string reason;
    Violation() : confirmTime(0) {}
};

struct Suspension {
    std::string id;
    std::string studentId;
    std::string month;          // "2026-10"
    TimePoint startTime;
    TimePoint endTime;
    std::string triggerViolationId;
    Suspension() : startTime(0), endTime(0) {}
};

#endif // LIBSEAT_MODELS_H
