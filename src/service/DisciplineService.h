#ifndef LIBSEAT_DISCIPLINE_SERVICE_H
#define LIBSEAT_DISCIPLINE_SERVICE_H

#include "../repository/Store.h"
#include "../util/Result.h"

// ---------------------------------------------------------------------------
// 违约与资格（R04）
// ---------------------------------------------------------------------------
struct DisciplineService {
    Store& st;

    explicit DisciplineService(Store& s) : st(s) {}

    // 是否处于暂停期。
    // 期满「自动恢复」就是靠这个判断：now 过了 endTime 自然返回 false，
    // 不需要任何手工「恢复」动作。
    bool isSuspended(const std::string& sid, TimePoint now) const {
        for (std::size_t i = 0; i < st.suspensions.size(); ++i) {
            const Suspension& s = st.suspensions[i];
            if (s.studentId == sid && now >= s.startTime && now < s.endTime)
                return true;
        }
        return false;
    }

    // 查某个学生某月是否已经有过处罚记录（用于「本月不重复处罚」）
    const Suspension* findSuspension(const std::string& sid, const std::string& month) const {
        for (std::size_t i = 0; i < st.suspensions.size(); ++i) {
            if (st.suspensions[i].studentId == sid && st.suspensions[i].month == month)
                return &st.suspensions[i];
        }
        return 0;
    }

    // =======================================================================
    // TODO(你来实现)  ← 指导书 5.8 节
    //
    // 记一次违约，并在「本自然月第 3 次」时生成暂停记录。
    //
    // 步骤：
    //   1) 造一条 Violation：id 用 st.nextVioId()，
    //      studentId / reservationId 取自 r，confirmTime = confirmAt，
    //      reason = "超时未签到"；push 进 st.violations
    //   2) 统计该学生本月的违约数：
    //      monthKey(x.confirmTime) == monthKey(confirmAt) 才算本月
    //   3) 当 count == 3 且 findSuspension(sid, month) 为空时：
    //      造 Suspension：startTime = confirmAt
    //                     endTime   = confirmAt + 7*24*3600
    //                     triggerViolationId = 刚生成的违约 id
    //      注意：是 == 3 不是 >= 3，配合 findSuspension 双重保险，
    //            保证同月第 4 次违约不会把暂停期重新计时。
    // =======================================================================
    void recordViolation(const Reservation& r, TimePoint confirmAt) {
        (void)r;
        (void)confirmAt;
        // TODO: 在这里写你的实现
    }
};

#endif // LIBSEAT_DISCIPLINE_SERVICE_H
