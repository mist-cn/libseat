#ifndef LIBSEAT_REPORT_SERVICE_H
#define LIBSEAT_REPORT_SERVICE_H

#include "../repository/Store.h"

// ---------------------------------------------------------------------------
// 使用报表（R05）
// ---------------------------------------------------------------------------
struct SlotReport {
    std::string slotId;
    int activeBookings;      // 有效预约数
    int checkIns;            // 签到数
    int noShows;             // 违约数
    long long openMinutes;   // 开放座位分钟 = 启用座位数 * 时段分钟
    long long usedMinutes;   // 实际使用分钟

    SlotReport()
        : activeBookings(0), checkIns(0), noShows(0),
          openMinutes(0), usedMinutes(0) {}
};

struct ReportService {
    Store& st;

    explicit ReportService(Store& s) : st(s) {}

    // =======================================================================
    // TODO(你来实现)  ← 指导书 5.9 节
    //
    // 按时段统计：
    //   · 有效预约：status 属于 Booked / CheckedIn / Completed 都算
    //               （NoShow 不算，它已经在「违约」列单独统计，避免重复计数）
    //   · 签到数：hasSignIn 为真
    //   · 违约数：status == NoShow
    //   · openMinutes = 启用座位数 * 时段时长（分钟）
    //   · usedMinutes：对每条已签到的预约
    //        出 = hasSignOut ? signOutTime : slot->end
    //        累加 (出 - signInTime) / 60
    // =======================================================================
    SlotReport buildSlotReport(const std::string& slotId) const {
        (void)slotId;
        return SlotReport();   // TODO: 换成真正的统计
    }

    // =======================================================================
    // TODO(你来实现)
    //
    // 使用率文本：
    //   · openMinutes == 0 → 返回 "暂无数据"
    //   · 否则 100.0 * usedMinutes / openMinutes，保留两位小数 + "%"
    //   例：30 / 300 → "10.00%"
    // =======================================================================
    std::string rateText(const SlotReport& rep) const {
        (void)rep;
        return "TODO";
    }
};

#endif // LIBSEAT_REPORT_SERVICE_H
