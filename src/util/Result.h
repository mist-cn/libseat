#ifndef LIBSEAT_RESULT_H
#define LIBSEAT_RESULT_H

#include <string>

// 业务失败的分类。界面层只负责把 message 打出来，
// 测试用例可以断言具体的 code。
enum class Code {
    Ok = 0,
    BadInput,         // 输入格式不对
    NotFound,         // 档案不存在
    Disabled,         // 档案已停用
    SlotStarted,      // 时段已开始
    SlotEnded,        // 时段已结束
    Suspended,        // 资格暂停中
    SeatTaken,        // 座位该时段已被占
    StudentConflict,  // 本人该时段已有预约
    InvalidState,     // 当前状态不允许这个操作
    TooEarly,         // 还没到签到时间
    TooLate,          // 已超过 15 分钟窗口
    Overlap,          // 时段重叠
    Referenced,       // 被引用，不能删只能停用
    StorageError      // 落盘失败
};

struct Result {
    bool ok;
    Code code;
    std::string message;

    Result() : ok(true), code(Code::Ok) {}

    static Result success() { return Result(); }

    static Result fail(Code c, const std::string& msg) {
        Result r;
        r.ok = false;
        r.code = c;
        r.message = msg;
        return r;
    }
};

#endif // LIBSEAT_RESULT_H
