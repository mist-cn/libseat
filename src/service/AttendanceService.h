#ifndef LIBSEAT_ATTENDANCE_SERVICE_H
#define LIBSEAT_ATTENDANCE_SERVICE_H

#include "../repository/Store.h"
#include "../util/Result.h"
#include "DisciplineService.h"

// ---------------------------------------------------------------------------
// 签到 / 签退 / 超时释放（R03）
// 三个函数都是 TODO，规则写在注释里，照着实现就行。
// ---------------------------------------------------------------------------
struct AttendanceService {
    Store& st;
    DisciplineService& disc;

    AttendanceService(Store& s, DisciplineService& d) : st(s), disc(d) {}

    // =======================================================================
    // TODO(你来实现)  ← 指导书 5.5 节
    //
    // 签到窗口： start <= now <= start + 15 分钟，且 now < end
    //   - 注意是「含端点」：09:15:00 必须放行，09:15:01 才拒绝
    //   - 注意「且早于结束」：短于 15 分钟的时段要靠这条兜住
    //
    // 判断顺序（错了会给出误导性提示）：
    //   1) 找不到预约 → fail(NotFound, "预约号不存在")
    //   2) status != Booked → fail(InvalidState, "该预约当前状态不可签到")
    //   3) 找不到时段 → fail(NotFound, "时段数据缺失")
    //   4) now < slot->start      → fail(TooEarly, "尚未到签到时间")
    //   5) now > start+15分钟     → fail(TooLate, "已超过开始后 15 分钟")
    //   6) !(now < slot->end)     → fail(SlotEnded, "该时段已结束，无法签到")
    //   7) 通过：r->status = CheckedIn; r->hasSignIn = true; r->signInTime = now;
    //      然后 st.saveAll()，失败要回滚并返回 StorageError
    // =======================================================================
    Result checkIn(const std::string& resId, TimePoint now) {
        (void)resId;
        (void)now;
        return Result::fail(Code::BadInput, "TODO: checkIn 还没实现（指导书 5.5）");
    }

    // =======================================================================
    // TODO(你来实现)  ← 指导书 5.6 节
    //
    // 签退：
    //   1) 找不到预约 → NotFound
    //   2) status != CheckedIn → InvalidState "只有「已签到」状态可以签退"
    //   3) 实际签退时间 = min(now, slot->end)   ← 超时签退按时段末结算
    //   4) status = Completed; hasSignOut = true; signOutTime = 实际签退时间
    //      closeTime = now; closeReason = 正常签退 / 超时签退
    //   5) saveAll()，失败回滚
    // =======================================================================
    Result checkOut(const std::string& resId, TimePoint now) {
        (void)resId;
        (void)now;
        return Result::fail(Code::BadInput, "TODO: checkOut 还没实现（指导书 5.6）");
    }

    // =======================================================================
    // TODO(你来实现)  ← 指导书 5.7 节
    //
    // 超时检查（要求幂等：跑 N 次和跑 1 次结果一样）
    //   遍历 st.reservations：
    //     · 只处理 status == Booked 的（已签到的跳过 → 幂等的根源）
    //     · 找到时段，limit = slot->start + 15 分钟
    //     · now <= limit 的跳过
    //     · 否则：status = NoShow; closeTime = now;
    //             closeReason = "超时未签到，座位已释放为现场可用";
    //             disc.recordViolation(r, now);   // 记违约 + 判是否暂停
    //   最后如果 changed > 0：st.rebuildIndexes(); st.saveAll();
    //   返回 changed（处理了几条）
    // =======================================================================
    int sweepNoShow(TimePoint now) {
        (void)now;
        return 0;   // TODO: 实现后返回真正处理的条数
    }
};

#endif // LIBSEAT_ATTENDANCE_SERVICE_H
