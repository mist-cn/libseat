#ifndef LIBSEAT_BOOKING_SERVICE_H
#define LIBSEAT_BOOKING_SERVICE_H

#include "../repository/Store.h"
#include "../util/Result.h"
#include "DisciplineService.h"

// ---------------------------------------------------------------------------
// 时段与预约（R01 / R02）
// 这一段已经写完了，当作「样板」看：
//   所有校验都在写数据之前 → 失败零修改
//   校验通过后只有一处写入 → 一眼能看出不会留半截
// ---------------------------------------------------------------------------
struct BookingService {
    Store& st;
    DisciplineService& disc;

    BookingService(Store& s, DisciplineService& d) : st(s), disc(d) {}

    // R01：建时段，同日不允许重叠
    Result createSlot(const std::string& startStr, const std::string& endStr) {
        TimePoint a = 0, b = 0;
        if (!parseTime(startStr, a) || !parseTime(endStr, b))
            return Result::fail(Code::BadInput, "时间格式应为 2026-10-05 09:00:00");
        if (!(a < b))
            return Result::fail(Code::BadInput, "结束时间必须晚于开始时间");

        for (std::size_t i = 0; i < st.slots.size(); ++i) {
            const Slot& s = st.slots[i];
            if (!s.enabled) continue;
            if (dayKey(s.start) != dayKey(a)) continue;          // 只比同一天
            if (overlaps(a, b, s.start, s.end))
                return Result::fail(Code::Overlap,
                    "与已有时间段 " + s.id + " 重叠，同日时段不允许重叠");
        }

        Slot s;
        s.id = st.nextSlotId();
        s.start = a;
        s.end = b;
        s.enabled = true;
        st.slots.push_back(s);

        if (!st.saveAll()) {                    // 落盘失败 → 回滚内存
            st.slots.pop_back();
            return Result::fail(Code::StorageError, "保存失败，本次时段未创建");
        }
        return Result::success();
    }

    // R02：预约
    Result book(const std::string& studentId, const std::string& seatId,
                const std::string& slotId, TimePoint now) {
        // 1. 档案存在性与启用状态
        Student* stu = st.findStudent(studentId);
        if (!stu)          return Result::fail(Code::NotFound, "学号不存在");
        if (!stu->enabled) return Result::fail(Code::Disabled, "该学生档案已停用");

        Seat* seat = st.findSeat(seatId);
        if (!seat)          return Result::fail(Code::NotFound, "座位号不存在");
        if (!seat->enabled) return Result::fail(Code::Disabled, "该座位已停用");

        Slot* slot = st.findSlot(slotId);
        if (!slot)          return Result::fail(Code::NotFound, "时段不存在");
        if (!slot->enabled) return Result::fail(Code::Disabled, "该时段已停用");

        // 2. 时间与资格（R03：只受理尚未开始的时段）
        if (!(now < slot->start))
            return Result::fail(Code::SlotStarted,
                "该时段已开始，本系统只受理尚未开始时段的预约");
        if (disc.isSuspended(studentId, now))
            return Result::fail(Code::Suspended, "预约资格暂停中");

        // 3. 冲突（查索引，O(log n)）
        if (st.activeSeatSlot.count(std::make_pair(seatId, slotId)))
            return Result::fail(Code::SeatTaken, "该座位该时段已被预约");
        if (st.activeStudentSlot.count(std::make_pair(studentId, slotId)))
            return Result::fail(Code::StudentConflict, "你在该时段已有有效预约");

        // 4. 全部通过，才开始写
        Reservation r;
        r.id = st.nextResId();
        r.studentId = studentId;
        r.seatId = seatId;
        r.slotId = slotId;
        r.status = ResStatus::Booked;
        r.createTime = now;
        r.source = Source::Normal;

        st.reservations.push_back(r);
        st.rebuildIndexes();

        if (!st.saveAll()) {
            st.reservations.pop_back();
            st.rebuildIndexes();
            return Result::fail(Code::StorageError, "保存失败，本次预约未生效");
        }
        return Result::success();
    }

    // R02：取消（开始前才允许）
    Result cancel(const std::string& resId, TimePoint now) {
        Reservation* r = st.findReservation(resId);
        if (!r) return Result::fail(Code::NotFound, "预约号不存在");
        if (r->status != ResStatus::Booked)
            return Result::fail(Code::InvalidState, "只有「已预约」状态可以取消");

        Slot* slot = st.findSlot(r->slotId);
        if (!slot) return Result::fail(Code::NotFound, "时段数据缺失");
        if (!(now < slot->start))
            return Result::fail(Code::SlotStarted, "该时段已开始，无法取消");

        ResStatus oldStatus = r->status;
        r->status = ResStatus::Cancelled;
        r->closeTime = now;
        r->closeReason = "学生主动取消";
        st.rebuildIndexes();                     // 取消后不再占冲突位

        if (!st.saveAll()) {
            r->status = oldStatus;               // 回滚
            r->closeTime = 0;
            r->closeReason.clear();
            st.rebuildIndexes();
            return Result::fail(Code::StorageError, "保存失败，取消未生效");
        }
        // V2.0 的候补递补就挂在这个位置（见指导书第 9 章）
        return Result::success();
    }
};

#endif // LIBSEAT_BOOKING_SERVICE_H
